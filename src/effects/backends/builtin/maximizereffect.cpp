#include "effects/backends/builtin/maximizereffect.h"

#include <algorithm>
#include <cmath>

#include "util/math.h"

namespace {
constexpr double kDefaultReleaseMs = 80;
constexpr double kDefaultCeilingDB = -0.3;

double calculateReleaseCoeff(double releaseMs, double sampleRate) {
    return std::exp(-1000.0 / (releaseMs * sampleRate));
}
} // anonymous namespace

// static
QString MaximizerEffect::getId() {
    return "org.mixxx.effects.maximizer";
}

// static
EffectManifestPointer MaximizerEffect::getManifest() {
    auto pManifest = EffectManifestPointer::create();
    pManifest->setId(getId());
    pManifest->setName(QObject::tr("Maximizer"));
    pManifest->setShortName(QObject::tr("Maximizer"));
    pManifest->setAuthor("The Mixxx Team");
    pManifest->setVersion("1.0");
    pManifest->setDescription(QObject::tr(
            "A look-ahead limiter that makes the signal louder without "
            "letting it go over the ceiling"));
    pManifest->setEffectRampsFromDry(true);
    pManifest->setMetaknobDefault(0.0);

    EffectManifestParameterPointer gain = pManifest->addParameter();
    gain->setId("gain");
    gain->setName(QObject::tr("Gain (dB)"));
    gain->setShortName(QObject::tr("Gain"));
    gain->setDescription(QObject::tr(
            "The Gain knob raises the level of the signal that goes into the "
            "limiter. The more gain, the louder the result and the more the "
            "peaks are limited"));
    gain->setValueScaler(EffectManifestParameter::ValueScaler::Linear);
    gain->setUnitsHint(EffectManifestParameter::UnitsHint::Decibel);
    gain->setDefaultLinkType(EffectManifestParameter::LinkType::Linked);
    gain->setRange(0, 0, 18);

    EffectManifestParameterPointer ceiling = pManifest->addParameter();
    ceiling->setId("ceiling");
    ceiling->setName(QObject::tr("Ceiling (dBFS)"));
    ceiling->setShortName(QObject::tr("Ceiling"));
    ceiling->setDescription(QObject::tr(
            "The Ceiling knob sets the maximum level of the output signal. "
            "The output never goes over it"));
    ceiling->setValueScaler(EffectManifestParameter::ValueScaler::Linear);
    ceiling->setUnitsHint(EffectManifestParameter::UnitsHint::Decibel);
    ceiling->setDefaultLinkType(EffectManifestParameter::LinkType::None);
    ceiling->setNeutralPointOnScale(1);
    ceiling->setRange(-12, kDefaultCeilingDB, 0);

    EffectManifestParameterPointer release = pManifest->addParameter();
    release->setId("release");
    release->setName(QObject::tr("Release (ms)"));
    release->setShortName(QObject::tr("Release"));
    release->setDescription(QObject::tr(
            "The Release knob sets how fast the gain recovers after a peak. "
            "Short times sound louder but may distort the bass, long times "
            "are more transparent"));
    release->setValueScaler(EffectManifestParameter::ValueScaler::Logarithmic);
    release->setUnitsHint(EffectManifestParameter::UnitsHint::Millisecond);
    release->setDefaultLinkType(EffectManifestParameter::LinkType::None);
    release->setRange(5, kDefaultReleaseMs, 1000);

    return pManifest;
}

MaximizerGroupState::MaximizerGroupState(const mixxx::EngineParameters& engineParameters)
        : EffectState(engineParameters),
          delay(kMaxLookaheadFrames * 2, CSAMPLE_ZERO),
          required(kMaxLookaheadFrames + 1, 1.0),
          smoothed(kMaxLookaheadFrames + 1, 1.0) {
    clear(engineParameters);
}

void MaximizerGroupState::clear(const mixxx::EngineParameters& engineParameters) {
    const double sampleRate = engineParameters.sampleRate();
    lookaheadFrames = std::clamp(
            static_cast<int>(std::lround(sampleRate * kLookaheadMs / 1000.0)),
            16,
            kMaxLookaheadFrames);
    windowSize = lookaheadFrames + 1;

    std::fill(delay.begin(), delay.end(), CSAMPLE_ZERO);
    std::fill(required.begin(), required.end(), 1.0);
    std::fill(smoothed.begin(), smoothed.end(), 1.0);
    delayPos = 0;
    requiredPos = 0;
    smoothedPos = 0;
    releaseState = 1.0;
    smoothedSum = static_cast<double>(windowSize);

    previousReleaseMs = kDefaultReleaseMs;
    releaseCoeff = calculateReleaseCoeff(previousReleaseMs, sampleRate);
    previousSampleRate = engineParameters.sampleRate();
}

void MaximizerGroupState::updateReleaseIfChanged(
        const mixxx::EngineParameters& engineParameters, double releaseMs) {
    if (engineParameters.sampleRate() != previousSampleRate) {
        // The lookahead time in frames depends on the sample rate
        clear(engineParameters);
    }
    if (releaseMs != previousReleaseMs) {
        releaseCoeff = calculateReleaseCoeff(releaseMs, engineParameters.sampleRate());
        previousReleaseMs = releaseMs;
    }
}

void MaximizerEffect::loadEngineEffectParameters(
        const QMap<QString, EngineEffectParameterPointer>& parameters) {
    m_pGain = parameters.value("gain");
    m_pCeiling = parameters.value("ceiling");
    m_pRelease = parameters.value("release");
}

void MaximizerEffect::processChannel(
        MaximizerGroupState* pState,
        const CSAMPLE* pInput,
        CSAMPLE* pOutput,
        const mixxx::EngineParameters& engineParameters,
        const EffectEnableState enableState,
        const GroupFeatureState& groupFeatures) {
    Q_UNUSED(groupFeatures);

    const SINT numSamples = engineParameters.samplesPerBuffer();
    const int channelCount = engineParameters.channelCount();
    if (channelCount != 2) {
        // Only stereo is supported
        if (pOutput != pInput) {
            std::copy(pInput, pInput + numSamples, pOutput);
        }
        return;
    }

    if (enableState == EffectEnableState::Enabling) {
        pState->clear(engineParameters);
    } else {
        pState->updateReleaseIfChanged(engineParameters, m_pRelease->value());
    }

    const double drive = db2ratio(m_pGain->value());
    const double ceiling = db2ratio(m_pCeiling->value());
    const CSAMPLE ceilingSample = static_cast<CSAMPLE>(ceiling);

    const int lookahead = pState->lookaheadFrames;
    const int window = pState->windowSize;
    CSAMPLE* const pDelay = pState->delay.data();
    double* const pRequired = pState->required.data();
    double* const pSmoothed = pState->smoothed.data();
    int delayPos = pState->delayPos;
    int requiredPos = pState->requiredPos;
    int smoothedPos = pState->smoothedPos;
    double releaseState = pState->releaseState;
    double smoothedSum = pState->smoothedSum;
    const double releaseCoeff = pState->releaseCoeff;

    for (SINT i = 0; i < numSamples; i += 2) {
        // Input with gain, kept in the delay line
        const CSAMPLE left = static_cast<CSAMPLE>(pInput[i] * drive);
        const CSAMPLE right = static_cast<CSAMPLE>(pInput[i + 1] * drive);
        const CSAMPLE delayedLeft = pDelay[delayPos * 2];
        const CSAMPLE delayedRight = pDelay[delayPos * 2 + 1];
        pDelay[delayPos * 2] = left;
        pDelay[delayPos * 2 + 1] = right;
        if (++delayPos >= lookahead) {
            delayPos = 0;
        }

        // The gain this frame needs to stay under the ceiling. Both channels
        // use the same gain so the stereo image does not move.
        const double peak = std::max(std::abs(static_cast<double>(left)),
                std::abs(static_cast<double>(right)));
        pRequired[requiredPos] = peak > ceiling ? ceiling / peak : 1.0;
        if (++requiredPos >= window) {
            requiredPos = 0;
        }

        // Lowest gain needed by the frame being output and the following
        // `lookahead` frames
        double minGain = pRequired[0];
        for (int k = 1; k < window; ++k) {
            minGain = std::min(minGain, pRequired[k]);
        }

        // Release: the gain goes down at once and comes back slowly. It never
        // gets higher than minGain, so the ceiling is still respected.
        if (minGain < releaseState) {
            releaseState = minGain;
        } else {
            releaseState = minGain + (releaseState - minGain) * releaseCoeff;
        }

        // The average over the window makes the gain change smoothly. It is
        // not higher than any gain the window frames required.
        smoothedSum += releaseState - pSmoothed[smoothedPos];
        pSmoothed[smoothedPos] = releaseState;
        if (++smoothedPos >= window) {
            smoothedPos = 0;
        }
        const double gain = smoothedSum / window;

        // The clamp only removes floating point rounding
        pOutput[i] = std::clamp(
                static_cast<CSAMPLE>(delayedLeft * gain), -ceilingSample, ceilingSample);
        pOutput[i + 1] = std::clamp(
                static_cast<CSAMPLE>(delayedRight * gain), -ceilingSample, ceilingSample);
    }

    pState->delayPos = delayPos;
    pState->requiredPos = requiredPos;
    pState->smoothedPos = smoothedPos;
    pState->releaseState = releaseState;
    pState->smoothedSum = smoothedSum;
}
