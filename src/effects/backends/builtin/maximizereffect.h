#pragma once

#include <vector>

#include "effects/backends/effectprocessor.h"
#include "engine/effects/engineeffect.h"
#include "engine/effects/engineeffectparameter.h"
#include "util/class.h"
#include "util/defs.h"
#include "util/types.h"

/// State of the Maximizer for one group (deck, bus...). All buffers are
/// allocated here, in the constructor, never in the audio thread.
class MaximizerGroupState : public EffectState {
  public:
    /// Enough for the lookahead time at up to 192 kHz
    static constexpr int kMaxLookaheadFrames = 512;
    static constexpr double kLookaheadMs = 2.0;

    explicit MaximizerGroupState(const mixxx::EngineParameters& engineParameters);

    void clear(const mixxx::EngineParameters& engineParameters);
    void updateReleaseIfChanged(
            const mixxx::EngineParameters& engineParameters, double releaseMs);

    int lookaheadFrames;
    int windowSize;
    /// Audio delayed by the lookahead time (interleaved stereo)
    std::vector<CSAMPLE> delay;
    /// Gain required by each of the last `windowSize` frames
    std::vector<double> required;
    /// Gain after the release smoothing, for the last `windowSize` frames
    std::vector<double> smoothed;
    int delayPos;
    int requiredPos;
    int smoothedPos;
    double releaseState;
    double smoothedSum;
    double releaseCoeff;
    double previousReleaseMs;
    mixxx::audio::SampleRate previousSampleRate;
};

/// A look-ahead brickwall limiter that raises the loudness of a track without
/// letting the signal go over the ceiling.
///
/// The audio is delayed by a short look-ahead time. For every frame the gain
/// needed to keep it under the ceiling is the minimum of the gains required by
/// the following look-ahead frames. After the release smoothing, that gain is
/// averaged over the look-ahead window so it changes smoothly (no distortion)
/// but is always low enough when a peak arrives.
class MaximizerEffect : public EffectProcessorImpl<MaximizerGroupState> {
  public:
    MaximizerEffect() = default;

    static QString getId();
    static EffectManifestPointer getManifest();

    void loadEngineEffectParameters(
            const QMap<QString, EngineEffectParameterPointer>& parameters) override;

    void processChannel(
            MaximizerGroupState* pState,
            const CSAMPLE* pInput,
            CSAMPLE* pOutput,
            const mixxx::EngineParameters& engineParameters,
            const EffectEnableState enableState,
            const GroupFeatureState& groupFeatures) override;

  private:
    QString debugString() const {
        return getId();
    }

    EngineEffectParameterPointer m_pGain;
    EngineEffectParameterPointer m_pCeiling;
    EngineEffectParameterPointer m_pRelease;

    DISALLOW_COPY_AND_ASSIGN(MaximizerEffect);
};
