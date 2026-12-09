#pragma once

#include <QList>
#include <QPushButton>
#include <QString>
#include <QWidget>

#include "preferences/usersettings.h"
#include "widget/wbasewidget.h"

class QDomNode;
class SkinContext;

/// Mime type of a folder dragged from the library sidebar
constexpr const char* kFolderDragMimeType = "application/x-mixxx-library-folder";

/// A button of WFolderShortcuts: accepts a folder dropped on it.
class FolderShortcutButton : public QPushButton {
    Q_OBJECT
  public:
    explicit FolderShortcutButton(QWidget* pParent);

  signals:
    void folderDropped(const QString& path);

  protected:
    void dragEnterEvent(QDragEnterEvent* pEvent) override;
    void dragMoveEvent(QDragMoveEvent* pEvent) override;
    void dropEvent(QDropEvent* pEvent) override;
};

/// A row of buttons that jump to a favorite folder of the library. A folder is
/// assigned to a button by dragging it from the library sidebar on the button.
class WFolderShortcuts : public QWidget, public WBaseWidget {
    Q_OBJECT
  public:
    static constexpr int kRowCount = 2;
    static constexpr int kButtonsPerRow = 6;
    static constexpr int kButtonCount = kRowCount * kButtonsPerRow;

    WFolderShortcuts(QWidget* pParent, UserSettingsPointer pConfig);

    void setup(const QDomNode& node, const SkinContext& context);

  signals:
    void openFolder(const QString& path);

  private slots:
    void slotButtonClicked(int index);
    void slotFolderDropped(int index, const QString& path);
    void slotContextMenu(int index, const QPoint& pos);

  private:
    ConfigKey configKey(int index) const;
    QString folderPath(int index) const;
    void setFolderPath(int index, const QString& path);
    void updateButton(int index);

    UserSettingsPointer m_pConfig;
    QList<FolderShortcutButton*> m_buttons;
};
