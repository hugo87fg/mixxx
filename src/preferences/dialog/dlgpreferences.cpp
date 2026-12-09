#include "preferences/dialog/dlgpreferences.h"

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
// windows.h must come first
#include <dwmapi.h>
#ifdef _MSC_VER
#pragma comment(lib, "dwmapi.lib")
#endif
#endif

#include <QApplication>
#include <QDialog>
#include <QEvent>
#include <QMoveEvent>
#include <QPalette>
#include <QResizeEvent>
#include <QGuiApplication>
#include <QLabel>
#include <QIcon>
#include <QLineEdit>
#include <QPainter>
#include <QPixmap>
#include <QSplitter>
#include <QVBoxLayout>
#include <QScreen>
#include <QScrollArea>
#include <QSlider>
#include <QStyle>
#include <QStyleFactory>
#include <QStyleHints>
#include <QtGlobal>

#include "controllers/dlgprefcontrollers.h"
#include "library/library.h"
#include "library/trackcollectionmanager.h"
#include "moc_dlgpreferences.cpp"
#include "preferences/dialog/dlgpreflibrary.h"
#include "preferences/dialog/dlgprefsound.h"
#include "util/color/color.h"
#include "util/desktophelper.h"

#ifdef __VINYLCONTROL__
#include "preferences/dialog/dlgprefvinyl.h"
#endif // __VINYLCONTROL__

#include "preferences/dialog/dlgprefautodj.h"
#include "preferences/dialog/dlgprefcolors.h"
#include "preferences/dialog/dlgprefdeck.h"
#include "preferences/dialog/dlgprefeffects.h"
#include "preferences/dialog/dlgprefinterface.h"
#include "preferences/dialog/dlgprefmixer.h"
#include "preferences/dialog/dlgprefwaveform.h"
#include "util/cmdlineargs.h"
#include "waveform/waveformwidgetfactory.h"

#ifdef __BROADCAST__
#include "preferences/dialog/dlgprefbroadcast.h"
#endif // __BROADCAST__

#include "preferences/dialog/dlgprefbeats.h"
#include "preferences/dialog/dlgprefkey.h"
#include "preferences/dialog/dlgprefrecord.h"
#include "preferences/dialog/dlgprefreplaygain.h"

#ifdef __MODPLUG__
#include "preferences/dialog/dlgprefmodplug.h"
#endif // __MODPLUG__

#ifdef Q_OS_MACOS
#include "util/darkappearance.h"
#endif
#include "util/widgethelper.h"

namespace {

#if defined(Q_OS_WIN) && QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
// The Mixxx style on Windows is based on the "windowsvista" style which
// ignores the dark mode of the system. Use a dark palette for the dialog
// if the system color scheme is dark.
bool systemUsesDarkColorScheme() {
    return QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;
}

QPalette darkPalette() {
    QPalette palette;
    const QColor window(45, 45, 45);
    const QColor base(30, 30, 30);
    const QColor text(230, 230, 230);
    const QColor disabledText(127, 127, 127);
    palette.setColor(QPalette::Window, window);
    palette.setColor(QPalette::WindowText, text);
    palette.setColor(QPalette::Base, base);
    palette.setColor(QPalette::AlternateBase, window);
    palette.setColor(QPalette::ToolTipBase, base);
    palette.setColor(QPalette::ToolTipText, text);
    palette.setColor(QPalette::PlaceholderText, disabledText);
    palette.setColor(QPalette::Text, text);
    palette.setColor(QPalette::Button, window);
    palette.setColor(QPalette::ButtonText, text);
    palette.setColor(QPalette::BrightText, Qt::red);
    palette.setColor(QPalette::Light, QColor(80, 80, 80));
    palette.setColor(QPalette::Midlight, QColor(65, 65, 65));
    palette.setColor(QPalette::Mid, QColor(38, 38, 38));
    palette.setColor(QPalette::Dark, QColor(25, 25, 25));
    palette.setColor(QPalette::Shadow, Qt::black);
    palette.setColor(QPalette::Link, QColor(80, 160, 255));
    palette.setColor(QPalette::Highlight, QColor(214, 20, 30));
    palette.setColor(QPalette::HighlightedText, Qt::white);
    palette.setColor(QPalette::Disabled, QPalette::Text, disabledText);
    palette.setColor(QPalette::Disabled, QPalette::ButtonText, disabledText);
    palette.setColor(QPalette::Disabled, QPalette::WindowText, disabledText);
    return palette;
}
#endif

#if defined(Q_OS_WIN) && QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
// Dark design: sidebar with search, rounded cards, red accent
QString designStyleSheet() {
    return QStringLiteral(R"(
QDialog { background: #0d0c0d; }
QDialog, QDialog QWidget { font-family: 'Open Sans', 'Segoe UI'; font-size: 13px; }
QFrame#prefCard { background: #171517; border: 1px solid #2a2729; border-radius: 12px; }
QFrame#prefCard QLabel { background: transparent; }
QFrame#prefDivider { background: #2a2729; border: 0; }
QLabel#prefPageSubtitle { color: #8f8982; font-size: 13px; padding: 0 2px 10px 2px; }
QLabel#prefPageTitle { font-size: 22px; font-weight: 700; color: #f2ede7; padding: 2px 2px 2px 2px; }
QWidget#prefSidebar { background: #141214; }
QLineEdit#prefSearch { background: #0d0c0d; border: 1px solid #2c282b; border-radius: 8px; padding: 2px 10px; min-height: 22px; color: #f2ede7; }
QTreeWidget#contentsTreeWidget { background: #141214; border: 0; outline: 0; }
QTreeWidget#contentsTreeWidget::item { height: 34px; border-radius: 8px; padding-left: 8px; color: #a8a29b; }
QTreeWidget#contentsTreeWidget::item:hover { background: #1d1a1c; }
QTreeWidget#contentsTreeWidget::item:selected { background: #2b2326; color: #ffffff; }
QScrollArea { background: transparent; border: 0; }
QScrollArea > QWidget { background: transparent; }
QScrollArea > QWidget > QWidget { background: transparent; }
QComboBox, QSpinBox, QDoubleSpinBox, QLineEdit { background: #121011; border: 1px solid #38343a; border-radius: 8px; padding: 3px 10px; min-height: 26px; color: #f2ede7; }
QComboBox QAbstractItemView { background: #171517; border: 1px solid #38343a; selection-background-color: #d6141e; }
QGroupBox { border: 1px solid #2a2729; border-radius: 10px; margin-top: 14px; padding-top: 10px; }
QGroupBox::title { subcontrol-origin: margin; left: 12px; color: #d6141e; font-weight: 700; }
QPushButton { background: transparent; border: 1px solid #38343a; border-radius: 8px; padding: 5px 18px; min-height: 24px; color: #d8d2cb; font-weight: 600; }
QPushButton:hover { background: #1f1c20; }
QPushButton:disabled { color: #6a645e; }
QPushButton[primary="true"] { background: #d6141e; border: 0; color: #ffffff; }
QPushButton[primary="true"]:hover { background: #e3222c; }
QScrollBar:vertical { background: transparent; width: 10px; margin: 0; }
QScrollBar::handle:vertical { background: #3a363c; border-radius: 5px; min-height: 30px; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QScrollBar:horizontal { background: transparent; height: 10px; margin: 0; }
QScrollBar::handle:horizontal { background: #3a363c; border-radius: 5px; min-width: 30px; }
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }
)");
}

// Small square used instead of an icon in the list of pages: grey, red when selected
QIcon bulletIcon() {
    const auto makePixmap = [](const QColor& color) {
        QPixmap pixmap(18, 18);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);
        painter.setBrush(color);
        painter.drawRoundedRect(QRectF(5, 5, 8, 8), 2, 2);
        return pixmap;
    };
    QIcon icon;
    icon.addPixmap(makePixmap(QColor(90, 86, 84)), QIcon::Normal);
    icon.addPixmap(makePixmap(QColor(214, 20, 30)), QIcon::Selected);
    return icon;
}

// Hides the tree items that don't match the search text. Returns true if the
// item (or any of its children) is still visible.
bool filterTreeItem(QTreeWidgetItem* pItem, const QString& text) {
    bool visible = text.isEmpty() || pItem->text(0).contains(text, Qt::CaseInsensitive);
    for (int i = 0; i < pItem->childCount(); ++i) {
        visible = filterTreeItem(pItem->child(i), text) || visible;
    }
    pItem->setHidden(!visible);
    return visible;
}
#endif

// The palette the dialog should use: the dark one if the system uses a dark
// color scheme (Windows only), otherwise the application palette.
QPalette preferredPalette() {
#if defined(Q_OS_WIN) && QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    if (systemUsesDarkColorScheme()) {
        return darkPalette();
    }
#endif
    return QApplication::palette();
}

} // namespace

DlgPreferences::DlgPreferences(
        std::shared_ptr<mixxx::ScreensaverManager> pScreensaverManager,
        std::shared_ptr<mixxx::skin::SkinLoader> pSkinLoader,
        std::shared_ptr<SoundManager> pSoundManager,
        std::shared_ptr<ControllerManager> pControllerManager,
        std::shared_ptr<VinylControlManager> pVCManager,
        std::shared_ptr<EffectsManager> pEffectsManager,
        std::shared_ptr<SettingsManager> pSettingsManager,
        std::shared_ptr<Library> pLibrary,
        bool includeWaveformPreferences)
        : m_allPages(),
          m_pConfig(pSettingsManager->settings()),
          m_pageSizeHint(QSize(0, 0)) {
    setupUi(this);

#if defined(Q_OS_WIN) && QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    // Must happen before the icon variant is chosen from the palette below.
    const bool darkScheme = systemUsesDarkColorScheme();
    m_darkDesign = darkScheme;
    if (darkScheme) {
        setPalette(darkPalette());
    }
#endif
    fixSliderStyle();
    contentsTreeWidget->setHeaderHidden(true);

    // Add '&' to default button labels to always have Alt shortcuts, indpependent
    // of operating system.
    //: Preferences standard buttons: consider the other buttons to choose a unique Alt hotkey (&)
    buttonBox->button(QDialogButtonBox::Help)->setText(tr("&Help"));
    //: Preferences standard buttons: consider the other buttons to choose a unique Alt hotkey (&)
    buttonBox->button(QDialogButtonBox::RestoreDefaults)->setText(tr("&Restore Defaults"));
    //: Preferences standard buttons: consider the other buttons to choose a unique Alt hotkey (&)
    buttonBox->button(QDialogButtonBox::Apply)->setText(tr("&Apply"));
    //: Preferences standard buttons: consider the other buttons to choose a unique Alt hotkey (&)
    buttonBox->button(QDialogButtonBox::Cancel)->setText(tr("&Cancel"));
    //: Preferences standard buttons: consider the other buttons to choose a unique Alt hotkey (&)
    buttonBox->button(QDialogButtonBox::Ok)->setText(tr("&Ok"));

    connect(buttonBox,
            QOverload<QAbstractButton*>::of(&QDialogButtonBox::clicked),
            this,
            &DlgPreferences::slotButtonPressed);

    connect(contentsTreeWidget,
            &QTreeWidget::currentItemChanged,
            this,
            &DlgPreferences::changePage);

    while (pagesWidget->count() > 0) {
        pagesWidget->removeWidget(pagesWidget->currentWidget());
    }

    // Check the text color of the palette for whether to use dark or light icons
    if (!Color::isDimColor(palette().text().color())) {
        m_iconsPath.setPath(":/images/preferences/light/");
    } else {
        m_iconsPath.setPath(":/images/preferences/dark/");
    }

    // Construct page widgets and associated sidebar items
    m_pSoundDlg = std::make_unique<DlgPrefSound>(this, pSoundManager, m_pConfig);
    m_soundPage = PreferencesPage(
            m_pSoundDlg.get(),
            new QTreeWidgetItem(contentsTreeWidget, QTreeWidgetItem::Type));
    addPageWidget(m_soundPage,
            tr("Sound Hardware"),
            "ic_preferences_soundhardware.svg");

    DlgPrefLibrary* plibraryPage = new DlgPrefLibrary(this, m_pConfig, pLibrary);
    connect(plibraryPage,
            &DlgPrefLibrary::scanLibrary,
            pLibrary->trackCollectionManager(),
            &TrackCollectionManager::startLibraryScan);
    addPageWidget(PreferencesPage(plibraryPage,
                          new QTreeWidgetItem(contentsTreeWidget, QTreeWidgetItem::Type)),
            tr("Library"),
            "ic_preferences_library.svg");

    QTreeWidgetItem* pControllerRootItem =
            new QTreeWidgetItem(contentsTreeWidget, QTreeWidgetItem::Type);
    m_pControllersDlg = new DlgPrefControllers(
            this, m_pConfig, pControllerManager, pControllerRootItem);
    addPageWidget(PreferencesPage(m_pControllersDlg,
                          pControllerRootItem),
            tr("Controllers"),
            "ic_preferences_controllers.svg");

#ifdef __VINYLCONTROL__
    // It's important for this to be before the connect for wsound.
    // TODO(rryan) determine why/if this is still true
    addPageWidget(PreferencesPage(
                          new DlgPrefVinyl(this, pVCManager, m_pConfig),
                          new QTreeWidgetItem(contentsTreeWidget, QTreeWidgetItem::Type)),
            tr("Vinyl Control"),
            "ic_preferences_vinyl.svg");
#endif // __VINYLCONTROL__

#ifdef MIXXX_USE_QML
    if (!CmdlineArgs::Instance().isQml())
#endif
    {
        DlgPrefInterface* pInterfacePage = new DlgPrefInterface(this,
                pScreensaverManager,
                pSkinLoader,
                m_pConfig);
        connect(pInterfacePage,
                &DlgPrefInterface::tooltipModeChanged,
                this,
                &DlgPreferences::tooltipModeChanged);
        connect(pInterfacePage,
                &DlgPrefInterface::reloadUserInterface,
                this,
                &DlgPreferences::reloadUserInterface,
                Qt::DirectConnection);
        connect(pInterfacePage,
                &DlgPrefInterface::menuBarAutoHideChanged,
                this,
                &DlgPreferences::menuBarAutoHideChanged,
                Qt::DirectConnection);
        addPageWidget(PreferencesPage(pInterfacePage,
                              new QTreeWidgetItem(
                                      contentsTreeWidget, QTreeWidgetItem::Type)),
                tr("Interface"),
                "ic_preferences_interface.svg");
    }

    // The shared native page is used by both legacy and LateNightQML. In QML
    // mode QmlApplication initializes the factory as the preferences backend
    // before constructing this dialog.
    if (includeWaveformPreferences && WaveformWidgetFactory::isCreated()) {
        addPageWidget(PreferencesPage(
                              new DlgPrefWaveform(this, m_pConfig, pLibrary),
                              new QTreeWidgetItem(contentsTreeWidget, QTreeWidgetItem::Type)),
                tr("Waveforms"),
                "ic_preferences_waveforms.svg");
    }

    addPageWidget(PreferencesPage(
                          new DlgPrefColors(this, m_pConfig, pLibrary),
                          new QTreeWidgetItem(contentsTreeWidget, QTreeWidgetItem::Type)),
            tr("Colors"),
            "ic_preferences_colors.svg");

    addPageWidget(PreferencesPage(
                          new DlgPrefDeck(this, m_pConfig),
                          new QTreeWidgetItem(contentsTreeWidget, QTreeWidgetItem::Type)),
            tr("Decks"),
            "ic_preferences_decks.svg");

    addPageWidget(PreferencesPage(
                          new DlgPrefMixer(this, pEffectsManager, m_pConfig),
                          new QTreeWidgetItem(contentsTreeWidget, QTreeWidgetItem::Type)),
            tr("Mixer"),
            "ic_preferences_crossfader.svg");

    addPageWidget(PreferencesPage(
                          new DlgPrefEffects(this, m_pConfig, pEffectsManager),
                          new QTreeWidgetItem(contentsTreeWidget, QTreeWidgetItem::Type)),
            tr("Effects"),
            "ic_preferences_effects.svg");

    addPageWidget(PreferencesPage(
                          new DlgPrefAutoDJ(this, m_pConfig),
                          new QTreeWidgetItem(contentsTreeWidget, QTreeWidgetItem::Type)),
            tr("Auto DJ"),
            "ic_preferences_autodj.svg");

#ifdef __BROADCAST__
    addPageWidget(PreferencesPage(
                          new DlgPrefBroadcast(this, pSettingsManager->broadcastSettings()),
                          new QTreeWidgetItem(contentsTreeWidget, QTreeWidgetItem::Type)),
            tr("Live Broadcasting"),
            "ic_preferences_broadcast.svg");
#endif // __BROADCAST__

    addPageWidget(PreferencesPage(
                          new DlgPrefRecord(this, m_pConfig),
                          new QTreeWidgetItem(contentsTreeWidget, QTreeWidgetItem::Type)),
            tr("Recording"),
            "ic_preferences_recording.svg");

    addPageWidget(PreferencesPage(
                          new DlgPrefBeats(this, m_pConfig),
                          new QTreeWidgetItem(contentsTreeWidget, QTreeWidgetItem::Type)),
            tr("Beat Detection"),
            "ic_preferences_bpmdetect.svg");

    addPageWidget(PreferencesPage(
                          new DlgPrefKey(this, m_pConfig),
                          new QTreeWidgetItem(contentsTreeWidget, QTreeWidgetItem::Type)),
            tr("Key Detection"),
            "ic_preferences_keydetect.svg");
    addPageWidget(PreferencesPage(
                          new DlgPrefReplayGain(this, m_pConfig),
                          new QTreeWidgetItem(contentsTreeWidget, QTreeWidgetItem::Type)),
            tr("Normalization"),
            "ic_preferences_replaygain.svg");

#ifdef __MODPLUG__
    addPageWidget(PreferencesPage(
                          new DlgPrefModplug(this, m_pConfig),
                          new QTreeWidgetItem(contentsTreeWidget, QTreeWidgetItem::Type)),
            tr("Modplug Decoder"),
            "ic_preferences_modplug.svg");
#endif // __MODPLUG__

    // Find accept and apply buttons
    const auto buttons = buttonBox->buttons();
    for (QAbstractButton* button : buttons) {
        QDialogButtonBox::ButtonRole role = buttonBox->buttonRole(button);
        if (role == QDialogButtonBox::ButtonRole::ApplyRole) {
            m_pApplyButton = button;
        } else if (role == QDialogButtonBox::ButtonRole::AcceptRole) {
            m_pAcceptButton = button;
        }
    }

    labelWarning->hide();
    labelWarningIcon->hide();
    labelWarning->setText(tr(
            "<font color='#BB0000'><b>Some preferences pages have errors. "
            "To apply the changes please first fix the issues.</b></font>"));
    QIcon icon = style()->standardIcon(QStyle::SP_MessageBoxWarning);
    labelWarningIcon->setPixmap(icon.pixmap(16));

#if defined(Q_OS_WIN) && QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    if (darkScheme) {
        // The windowsvista style does not use the palette for most widgets.
        // Use the fusion style for the dialog and its pages instead.
        QStyle* pFusionStyle = QStyleFactory::create(QStringLiteral("fusion"));
        if (pFusionStyle) {
            pFusionStyle->setParent(this);
            setStyle(pFusionStyle);
            // Setting a style resets the palette of a widget to the style's
            // default (light) one, so set the dark palette explicitly on the
            // dialog and on every child afterwards.
            const QPalette dark = darkPalette();
            setPalette(dark);

            // Page title above the page contents
            m_pPageTitleLabel = new QLabel(layoutWidget);
            m_pPageTitleLabel->setObjectName(QStringLiteral("prefPageTitle"));
            m_pPageSubtitleLabel = new QLabel(layoutWidget);
            m_pPageSubtitleLabel->setObjectName(QStringLiteral("prefPageSubtitle"));
            if (auto* pLayout = qobject_cast<QVBoxLayout*>(layoutWidget->layout())) {
                pLayout->insertWidget(0, m_pPageTitleLabel);
                pLayout->insertWidget(1, m_pPageSubtitleLabel);
            }
            m_pPageSubtitleLabel->hide();

            // Search box above the list of categories
            auto* pSidebar = new QWidget();
            pSidebar->setObjectName(QStringLiteral("prefSidebar"));
            auto* pSidebarLayout = new QVBoxLayout(pSidebar);
            pSidebarLayout->setContentsMargins(10, 12, 10, 10);
            pSidebarLayout->setSpacing(10);
            auto* pSearch = new QLineEdit(pSidebar);
            pSearch->setObjectName(QStringLiteral("prefSearch"));
            pSearch->setPlaceholderText(tr("Search settings…"));
            pSearch->setClearButtonEnabled(true);
            pSidebarLayout->addWidget(pSearch);
            // Moving the tree out of the splitter leaves the page area as the
            // only item, so insert the sidebar before it.
            pSidebarLayout->addWidget(contentsTreeWidget);
            splitter->insertWidget(0, pSidebar);
            pSidebar->setMinimumWidth(240);
            pSidebar->setMaximumWidth(320);
            splitter->setSizes({270, 1000});
            setMinimumWidth(1160);
            contentsTreeWidget->setIconSize(QSize(18, 18));
            contentsTreeWidget->setIndentation(12);
            connect(pSearch, &QLineEdit::textChanged, this, [this](const QString& text) {
                for (int i = 0; i < contentsTreeWidget->topLevelItemCount(); ++i) {
                    filterTreeItem(contentsTreeWidget->topLevelItem(i), text.trimmed());
                }
            });

            // Only "Cancel" and "Apply" (red) as in the design
            if (m_pAcceptButton) {
                m_pAcceptButton->hide();
            }
            if (m_pApplyButton) {
                m_pApplyButton->setProperty("primary", true);
            }

            // Group the settings of the sound hardware page in cards
            m_pSoundDlg->applyCardLayout();

            // Colored squares instead of icons in the list of pages
            for (const PreferencesPage& page : std::as_const(m_allPages)) {
                if (page.pTreeItem) {
                    page.pTreeItem->setIcon(0, bulletIcon());
                }
            }

            const auto children = findChildren<QWidget*>();
            for (QWidget* pChild : children) {
                pChild->setStyle(pFusionStyle);
                pChild->setPalette(dark);
            }
            setStyleSheet(designStyleSheet());
        }
    }
#endif

    // Install event handler to generate closeDlg signal
    installEventFilter(this);

    // If we don't call this explicitly, then we default to showing the sound
    // hardware page but the tree item is not selected.
    showSoundHardwarePage();
}

DlgPreferences::~DlgPreferences() {
    // store last geometry in mixxx.cfg
    if (m_geometry.size() == 4) {
        m_pConfig->set(ConfigKey("[Preferences]", "geometry"),
                m_geometry.join(","));
    }

    // When DlgPrefControllers is deleted it manually deletes the controller tree items,
    // which makes QTreeWidgetItem trigger this signal. Currently PreferencesPage
    // instances in m_allPages are destroyed along with pDlg objects. This disconnect
    // is kept as a safety measure.
    disconnect(contentsTreeWidget, &QTreeWidget::currentItemChanged, this, &DlgPreferences::changePage);
    // Need to explicitly delete rather than relying on child auto-deletion
    // because otherwise the QStackedWidget will delete the controller
    // preference pages (and DlgPrefControllers dynamically generates and
    // deletes them).
    delete m_pControllersDlg;
}

void DlgPreferences::changePage(QTreeWidgetItem* pCurrent, QTreeWidgetItem* pPrevious) {
    if (!pCurrent) {
        pCurrent = pPrevious;
    }

    if (m_pControllersDlg->handleTreeItemClick(pCurrent)) {
        // Do nothing. m_controllersPage handled this click.
        return;
    }

    for (const PreferencesPage& page : std::as_const(m_allPages)) {
        if (pCurrent == page.pTreeItem) {
            switchToPage(pCurrent->text(0), page.pDlg);
            break;
        }
    }
}

void DlgPreferences::showSoundHardwarePage(
        std::optional<mixxx::preferences::SoundHardwareTab> tab) {
    switchToPage(m_soundPage.pTreeItem->text(0), m_soundPage.pDlg);
    contentsTreeWidget->setCurrentItem(m_soundPage.pTreeItem);
    if (tab.has_value()) {
        m_pSoundDlg->selectIOTab(*tab);
    }
}

void DlgPreferences::showSoundHardwareInputPage() {
    showSoundHardwarePage(mixxx::preferences::SoundHardwareTab::Input);
}

bool DlgPreferences::eventFilter(QObject* o, QEvent* e) {
    // Send a close signal if dialog is closing
    if (e->type() == QEvent::Hide) {
        onHide();
    }

    if (e->type() == QEvent::Show) {
        onShow();
    }

    // Standard event processing
    return QWidget::eventFilter(o, e);
}

void DlgPreferences::changeEvent(QEvent* pEvent) {
    static bool s_inPaletteUpdate = false;
    if (s_inPaletteUpdate) {
        QDialog::changeEvent(pEvent);
        return;
    }

    if (pEvent->type() == QEvent::PaletteChange ||
            pEvent->type() == QEvent::ApplicationPaletteChange ||
            pEvent->type() == QEvent::ThemeChange) {
        struct ResetFlag {
            bool& flag;
            explicit ResetFlag(bool& f)
                    : flag(f) {
                flag = true;
            }
            ~ResetFlag() {
                flag = false;
            }
        } resetFlag(s_inPaletteUpdate);

        // Re-apply macOS system slider styles based on the current theme mode
        fixSliderStyle();

        const QPalette appPalette = preferredPalette();
        if (palette() != appPalette) {
            setPalette(appPalette);
        }
        // Update m_iconsPath based on the new palette's text color
        if (!Color::isDimColor(appPalette.text().color())) {
            m_iconsPath.setPath(":/images/preferences/light/");
        } else {
            m_iconsPath.setPath(":/images/preferences/dark/");
        }

        // Reload tree item icons for all pages
        for (const PreferencesPage& page : std::as_const(m_allPages)) {
            if (page.pTreeItem && !page.iconFile.isEmpty()) {
#if defined(Q_OS_WIN) && QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
                if (m_darkDesign) {
                    continue;
                }
#endif
                page.pTreeItem->setIcon(0, QIcon(m_iconsPath.filePath(page.iconFile)));
            }
        }

        const QList<QWidget*> children = findChildren<QWidget*>();
        for (QWidget* pChild : children) {
            pChild->setPalette(appPalette);
            if (pChild->style()) {
                pChild->style()->unpolish(pChild);
                pChild->style()->polish(pChild);
            }
            pChild->update();
        }
    }
    QDialog::changeEvent(pEvent);
}

void DlgPreferences::onHide() {
    // Notify children that we are about to hide.
    emit closeDlg();
}

void DlgPreferences::onShow() {
#if defined(Q_OS_WIN) && QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    if (systemUsesDarkColorScheme()) {
        // Dark title bar (DWMWA_USE_IMMERSIVE_DARK_MODE, DWMWA_CAPTION_COLOR,
        // DWMWA_TEXT_COLOR)
        const HWND hwnd = reinterpret_cast<HWND>(winId());
        const BOOL dark = TRUE;
        DwmSetWindowAttribute(hwnd, 20, &dark, sizeof(dark));
        const COLORREF black = RGB(0, 0, 0);
        DwmSetWindowAttribute(hwnd, 35, &black, sizeof(black));
        const COLORREF text = RGB(242, 237, 231);
        DwmSetWindowAttribute(hwnd, 36, &text, sizeof(text));
    }
#endif
    // init m_geometry
    if (m_geometry.length() < 4) {
        // load default values (optimum size)
        m_geometry = m_pConfig->getValue(
                                      ConfigKey("[Preferences]", "geometry"))
                             .split(",");
        if (m_geometry.length() < 4) {
            // Warning! geometry does NOT include the frame/title.
            QRect defaultGeometry = getDefaultGeometry();
            m_geometry.clear();
            m_geometry.append(QString::number(defaultGeometry.left()));
            m_geometry.append(QString::number(defaultGeometry.top()));
            m_geometry.append(QString::number(defaultGeometry.width()));
            m_geometry.append(QString::number(defaultGeometry.height()));
        }
    }
    int newX = m_geometry[0].toInt();
    int newY = m_geometry[1].toInt();
    int newWidth = m_geometry[2].toInt();
    int newHeight = m_geometry[3].toInt();

    const QScreen* const pScreen =
            mixxx::widgethelper::getScreenForWidgetOrApplication(*this);
    QRect screenAvailableGeometry;
    VERIFY_OR_DEBUG_ASSERT(pScreen) {
        qWarning() << "Assuming screen size of 800x600px.";
        screenAvailableGeometry = QRect(0, 0, 800, 600);
    }
    else {
        screenAvailableGeometry = pScreen->availableGeometry();
    }

    // Make sure the entire window is visible on screen and is not occluded by taskbar
    // Note: Window geometry excludes window decoration
    int windowDecorationWidth = frameGeometry().width() - geometry().width();
    int windowDecorationHeight = frameGeometry().height() - geometry().height();
    if (windowDecorationWidth <= 0) {
        windowDecorationWidth = 2;
    }
    if (windowDecorationHeight <= 0) {
        windowDecorationHeight = 30;
    }
    int availableWidth = screenAvailableGeometry.width() - windowDecorationWidth;
    int availableHeight = screenAvailableGeometry.height() - windowDecorationHeight;
    newWidth = std::min(newWidth, availableWidth);
    newHeight = std::min(newHeight, availableHeight);
    int minX = screenAvailableGeometry.x();
    int minY = screenAvailableGeometry.y();
    int maxX = screenAvailableGeometry.x() + availableWidth - newWidth;
    int maxY = screenAvailableGeometry.y() + availableHeight - newHeight;
    newX = std::clamp(newX, minX, maxX);
    newY = std::clamp(newY, minY, maxY);
    m_geometry[0] = QString::number(newX);
    m_geometry[1] = QString::number(newY);
    m_geometry[2] = QString::number(newWidth);
    m_geometry[3] = QString::number(newHeight);

    // Update geometry with last values
#ifdef __WINDOWS__
    resize(m_geometry[2].toInt(), m_geometry[3].toInt());
#else  // __WINDOWS__
    // On linux, when the window is opened for the first time by the window manager,
    // QT does not have information about the frame size so the offset is zero.
    // As such, the first time it opens the window does not include the offset,
    // so it is moved from the last position it had.
    // Excluding the offset from the saved value tries to fix that.
    int offsetX = geometry().left() - frameGeometry().left();
    int offsetY = geometry().top() - frameGeometry().top();
    newX += offsetX;
    newY += offsetY;
    setGeometry(newX,   // x position
            newY,       // y position
            newWidth,   // width
            newHeight); // height
#endif // __LINUX__ / __MACOS__
    // Move is also needed on linux.
    move(newX, newY);

    // Notify children that we are about to show.
    emit showDlg();
}

void DlgPreferences::slotButtonPressed(QAbstractButton* pButton) {
    QDialogButtonBox::ButtonRole role = buttonBox->buttonRole(pButton);
    DlgPreferencePage* pCurrentPage = currentPage();
    switch (role) {
    case QDialogButtonBox::ResetRole:
        // Only reset to defaults on the current page.
        if (pCurrentPage) {
            pCurrentPage->slotResetToDefaults();
        }
        break;
    case QDialogButtonBox::ApplyRole:
        emit applyPreferences();
        if (!pendingConfigValidOnAllPages()) {
            return;
        }
        break;
    case QDialogButtonBox::AcceptRole:
        emit applyPreferences();
        if (!pendingConfigValidOnAllPages()) {
            return;
        }
        accept();
        // Same as Apply but close the dialog
        break;
    case QDialogButtonBox::RejectRole:
        emit cancelPreferences();
        reject();
        break;
    case QDialogButtonBox::HelpRole:
        if (pCurrentPage) {
            QUrl helpUrl = pCurrentPage->helpUrl();
            DEBUG_ASSERT(helpUrl.isValid());
            mixxx::DesktopHelper::openUrl(helpUrl);
        }
        break;
    default:
        break;
    }
}

bool DlgPreferences::pendingConfigValidOnAllPages() {
    for (const PreferencesPage& page : std::as_const(m_allPages)) {
        if (page.pDlg && !page.pDlg->okayToClose()) {
            // If any page is not okay to close, eg. with an invalid sound config,
            // switch to it and don't accept.
            // Fixes https://github.com/mixxxdj/mixxx/issues/6077
            // and may help with other pages in the future.
            contentsTreeWidget->setCurrentItem(page.pTreeItem);
            return false;
        }
    }
    return true;
}

void DlgPreferences::addPageWidget(const PreferencesPage& page,
        const QString& pageTitle,
        const QString& iconFile) {
    PreferencesPage pageCopy = page;
    pageCopy.iconFile = iconFile;
    // Configure the tree button linked to the page
#if defined(Q_OS_WIN) && QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    pageCopy.pTreeItem->setIcon(
            0, m_darkDesign ? bulletIcon() : QIcon(m_iconsPath.filePath(iconFile)));
#else
    pageCopy.pTreeItem->setIcon(0, QIcon(m_iconsPath.filePath(iconFile)));
#endif
    pageCopy.pTreeItem->setText(0, pageTitle);
    pageCopy.pTreeItem->setTextAlignment(0, Qt::AlignLeft | Qt::AlignVCenter);
    pageCopy.pTreeItem->setFlags(Qt::ItemIsSelectable | Qt::ItemIsEnabled);

    connect(this, &DlgPreferences::showDlg, pageCopy.pDlg, &DlgPreferencePage::slotShow);
    connect(this, &DlgPreferences::closeDlg, pageCopy.pDlg, &DlgPreferencePage::slotHide);
    connect(this, &DlgPreferences::showDlg, pageCopy.pDlg, &DlgPreferencePage::slotUpdate);

    connect(this, &DlgPreferences::applyPreferences, pageCopy.pDlg, &DlgPreferencePage::slotApply);
    connect(this,
            &DlgPreferences::cancelPreferences,
            pageCopy.pDlg,
            &DlgPreferencePage::slotCancel);
    connect(this,
            &DlgPreferences::resetToDefaults,
            pageCopy.pDlg,
            &DlgPreferencePage::slotResetToDefaults);

    // Add a new scroll area to the stacked pages widget containing the page
    QScrollArea* sa = new QScrollArea(pagesWidget);
    sa->setWidgetResizable(true);

    sa->setWidget(pageCopy.pDlg);
    pagesWidget->addWidget(sa);
    m_allPages.append(pageCopy);

    int iframe = 2 * sa->frameWidth();
    m_pageSizeHint = m_pageSizeHint.expandedTo(
            pageCopy.pDlg->sizeHint() + QSize(iframe, iframe));
    fixSliderStyle();
}

DlgPreferencePage* DlgPreferences::currentPage() {
    QObject* pObject = pagesWidget->currentWidget();
    for (int i = 0; i < 2; ++i) {
        if (pObject == nullptr) {
            return nullptr;
        }
        QObjectList children = pObject->children();
        if (children.isEmpty()) {
            return nullptr;
        }
        pObject = children[0];
    }
    return qobject_cast<DlgPreferencePage*>(pObject);
}

void DlgPreferences::removePageWidget(DlgPreferencePage* pWidget) {
    QWidget* pParent = pWidget->parentWidget();
    VERIFY_OR_DEBUG_ASSERT(pParent) {
        return;
    }

    QWidget* pScrollArea = pParent->parentWidget();
    VERIFY_OR_DEBUG_ASSERT(pScrollArea) {
        return;
    }

    const int index = pagesWidget->indexOf(pScrollArea);
    VERIFY_OR_DEBUG_ASSERT(index >= 0 && index < m_allPages.size()) {
        return;
    }

    m_allPages.removeAt(index);
    pagesWidget->removeWidget(pScrollArea);
    delete pScrollArea;
}

void DlgPreferences::expandTreeItem(QTreeWidgetItem* pItem) {
    contentsTreeWidget->expandItem(pItem);
}

void DlgPreferences::switchToPage(const QString& pageTitle, DlgPreferencePage* pWidget) {
#ifdef __APPLE__
    // According to Apple's Human Interface Guidelines, settings dialogs have to
    // "Update the window’s title to reflect the currently visible pane."
    // This also solves the problem of the changed in terminology, Settings instead
    // of Preferences, since macOS Ventura.
    setWindowTitle(pageTitle);
#else
    Q_UNUSED(pageTitle);
#endif
    pagesWidget->setCurrentWidget(pWidget->parentWidget()->parentWidget());
    if (m_pPageTitleLabel) {
        m_pPageTitleLabel->setText(pageTitle);
    }
    if (m_pPageSubtitleLabel) {
        const bool isSoundPage = pWidget == m_soundPage.pDlg;
        m_pPageSubtitleLabel->setText(isSoundPage
                        ? tr("Choose your sound card and adjust the latency.")
                        : QString());
        m_pPageSubtitleLabel->setVisible(isSoundPage);
    }

    QPushButton* pButton = buttonBox->button(QDialogButtonBox::Help);
    VERIFY_OR_DEBUG_ASSERT(pButton) {
        return;
    }

    if (pWidget->helpUrl().isValid()) {
        pButton->show();
    } else {
        pButton->hide();
    }
}

void DlgPreferences::moveEvent(QMoveEvent* e) {
    if (m_geometry.length() == 4) {
#ifdef __WINDOWS__
        Q_UNUSED(e);
        m_geometry[0] = QString::number(frameGeometry().left());
        m_geometry[1] = QString::number(frameGeometry().top());
#else
        // Warning! geometry does NOT include the frame/title.
        int offsetX = geometry().left() - frameGeometry().left();
        int offsetY = geometry().top() - frameGeometry().top();
        m_geometry[0] = QString::number(e->pos().x() - offsetX);
        m_geometry[1] = QString::number(e->pos().y() - offsetY);
#endif
    }
}

void DlgPreferences::resizeEvent(QResizeEvent* e) {
    if (m_geometry.length() == 4) {
        m_geometry[2] = QString::number(e->size().width());
        m_geometry[3] = QString::number(e->size().height());
    }
}

QRect DlgPreferences::getDefaultGeometry() {
    adjustSize();
    const auto* const pScreen =
            mixxx::widgethelper::getScreenForWidgetOrApplication(*this);
    VERIFY_OR_DEBUG_ASSERT(pScreen) {
        return QRect();
    }
    QSize optimumSize = pScreen->size();

    if (frameSize() == size()) {
        // This code is reached in Gnome 2.3
        qDebug() << "guess the size of the window decoration";
        optimumSize -= QSize(2, 30);
    } else {
        optimumSize -= (frameSize() - size());
    }

    QSize staticSize = size() - pagesWidget->size();
    optimumSize = optimumSize.boundedTo(staticSize + m_pageSizeHint);

    QRect optimumRect = geometry();
    optimumRect.setSize(optimumSize);

    return optimumRect;
}

void DlgPreferences::fixSliderStyle() {
#ifdef Q_OS_MACOS
    // Only used on macOS where the default slider style has several issues:
    // - the handle is semi-transparent
    // - the slider is higher than the space we give it, which causes that:
    //   - the groove is not correctly centered vertically
    //   - the handle is cut off at the top
    // The style below is based on sliders in the macOS system settings dialogs.
    const QString styleSheetStr = darkAppearance() ? R"--(
QSlider::handle:horizontal {
    background-color: #8f8c8b; 
    border-radius: 4px;
    width: 8px;
    margin: -8px;
} 
QSlider::handle:horizontal::pressed {
    background-color: #a9a7a7;
}
QSlider::groove:horizontal {
    background: #1e1e1e; 
    height: 4px;
    border-radius: 2px;
    margin-left: 8px; 
    margin-right: 8px;
}
)--"
                                                   : R"--(
QSlider::handle:horizontal {
    background-color: #ffffff;
    border-radius: 4px;
    border: 1px solid #d4d3d3;
    width: 7px;
    margin: -8px;
}
QSlider::handle:horizontal::pressed {
    background-color: #ececec;
}
QSlider::groove:horizontal {
    background: #c6c5c5;
    height: 4px;
    border-radius: 2px;
    margin-left: 8px;
    margin-right: 8px;
}
)--";

    const QList<QSlider*> sliders = findChildren<QSlider*>();
    for (QSlider* pSlider : sliders) {
        pSlider->setStyleSheet(styleSheetStr);
    }
#endif // Q_OS_MACOS
}
