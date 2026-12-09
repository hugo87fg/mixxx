#include "widget/wfoldershortcuts.h"

#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QMenu>
#include <QMimeData>
#include <QStyle>

#include "moc_wfoldershortcuts.cpp"

namespace {

const QString kConfigGroup = QStringLiteral("[Library]");

QString folderDisplayName(const QString& path) {
    const QFileInfo info(path);
    const QString name = info.fileName();
    // A drive or root folder has no name
    return name.isEmpty() ? QDir::toNativeSeparators(path) : name;
}

} // namespace

FolderShortcutButton::FolderShortcutButton(QWidget* pParent)
        : QPushButton(pParent) {
    setAcceptDrops(true);
    setFocusPolicy(Qt::NoFocus);
    setContextMenuPolicy(Qt::CustomContextMenu);
    setObjectName(QStringLiteral("FolderShortcutButton"));
}

void FolderShortcutButton::dragEnterEvent(QDragEnterEvent* pEvent) {
    if (pEvent->mimeData()->hasFormat(QLatin1String(kFolderDragMimeType))) {
        pEvent->acceptProposedAction();
    }
}

void FolderShortcutButton::dragMoveEvent(QDragMoveEvent* pEvent) {
    if (pEvent->mimeData()->hasFormat(QLatin1String(kFolderDragMimeType))) {
        pEvent->acceptProposedAction();
    }
}

void FolderShortcutButton::dropEvent(QDropEvent* pEvent) {
    if (!pEvent->mimeData()->hasFormat(QLatin1String(kFolderDragMimeType))) {
        return;
    }
    const QString path = QString::fromUtf8(
            pEvent->mimeData()->data(QLatin1String(kFolderDragMimeType)));
    pEvent->acceptProposedAction();
    if (!path.isEmpty()) {
        emit folderDropped(path);
    }
}

WFolderShortcuts::WFolderShortcuts(QWidget* pParent, UserSettingsPointer pConfig)
        : QWidget(pParent),
          WBaseWidget(this),
          m_pConfig(pConfig) {
    setObjectName(QStringLiteral("FolderShortcuts"));
    auto* pLayout = new QVBoxLayout(this);
    pLayout->setContentsMargins(0, 2, 0, 2);
    pLayout->setSpacing(4);

    setStyleSheet(QStringLiteral(
            "QPushButton#FolderShortcutButton { background: #1c1a1d; border: 1px solid #38343a;"
            " border-radius: 4px; color: #d8d2cb; padding: 2px 10px; text-align: left; }"
            "QPushButton#FolderShortcutButton:hover { border-color: #d6141e; }"
            "QPushButton#FolderShortcutButton[assigned=\"false\"] { color: #6f6a64;"
            " border-style: dashed; }"));

    QHBoxLayout* pRowLayout = nullptr;
    for (int i = 0; i < kButtonCount; ++i) {
        if (i % kButtonsPerRow == 0) {
            pRowLayout = new QHBoxLayout();
            pRowLayout->setContentsMargins(0, 0, 0, 0);
            pRowLayout->setSpacing(4);
            pLayout->addLayout(pRowLayout);
        }
        auto* pButton = new FolderShortcutButton(this);
        pButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        pRowLayout->addWidget(pButton, 1);
        m_buttons.append(pButton);
        connect(pButton, &QPushButton::clicked, this, [this, i]() {
            slotButtonClicked(i);
        });
        connect(pButton, &FolderShortcutButton::folderDropped, this, [this, i](const QString& path) {
            slotFolderDropped(i, path);
        });
        connect(pButton, &QWidget::customContextMenuRequested, this, [this, i, pButton](const QPoint& pos) {
            slotContextMenu(i, pButton->mapToGlobal(pos));
        });
        updateButton(i);
    }
}

void WFolderShortcuts::setup(const QDomNode& node, const SkinContext& context) {
    Q_UNUSED(node);
    Q_UNUSED(context);
}

ConfigKey WFolderShortcuts::configKey(int index) const {
    return ConfigKey(kConfigGroup, QStringLiteral("FolderShortcut%1").arg(index + 1));
}

QString WFolderShortcuts::folderPath(int index) const {
    return m_pConfig ? m_pConfig->getValueString(configKey(index)) : QString();
}

void WFolderShortcuts::setFolderPath(int index, const QString& path) {
    if (m_pConfig) {
        m_pConfig->setValue(configKey(index), path);
    }
    updateButton(index);
}

void WFolderShortcuts::updateButton(int index) {
    FolderShortcutButton* pButton = m_buttons.at(index);
    const QString path = folderPath(index);
    const bool assigned = !path.isEmpty();
    if (assigned) {
        pButton->setText(folderDisplayName(path));
        pButton->setToolTip(
                tr("Open %1\nRight click to remove").arg(QDir::toNativeSeparators(path)));
    } else {
        pButton->setText(tr("+ Drop a folder here"));
        pButton->setToolTip(tr("Drag a folder from the library tree on this button"));
    }
    pButton->setProperty("assigned", assigned);
    // Re-apply the style because the property changed
    pButton->style()->unpolish(pButton);
    pButton->style()->polish(pButton);
}

void WFolderShortcuts::slotButtonClicked(int index) {
    const QString path = folderPath(index);
    if (!path.isEmpty()) {
        emit openFolder(path);
    }
}

void WFolderShortcuts::slotFolderDropped(int index, const QString& path) {
    setFolderPath(index, path);
}

void WFolderShortcuts::slotContextMenu(int index, const QPoint& pos) {
    if (folderPath(index).isEmpty()) {
        return;
    }
    QMenu menu(this);
    QAction* pClear = menu.addAction(tr("Remove this shortcut"));
    if (menu.exec(pos) == pClear) {
        setFolderPath(index, QString());
    }
}
