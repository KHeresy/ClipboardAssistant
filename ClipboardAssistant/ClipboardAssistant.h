#pragma once

#include <QWidget>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QList>
#include <QMap>
#include <QListWidget>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QSet>
#include <QShortcut>
#include <QPointer>
#include <QProgressDialog>
#include <QShowEvent>
#include <QTimer>
#include "ui_ClipboardAssistant.h"
#include "ActionSet.h"
#include "../Common/IClipboardModule.h"

class ModuleManager;
class HotkeyManager;

class ClipboardAssistant : public QWidget
{
    Q_OBJECT

public:
    ClipboardAssistant(QWidget *parent = nullptr);
    ~ClipboardAssistant();

protected:
    void showEvent(QShowEvent *event) override;
    void closeEvent(QCloseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    bool nativeEvent(const QByteArray &eventType, void *message, qintptr *result) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    void onClipboardChanged();
    void onBtnCopyOutputClicked();
    void onBtnPasteClicked();
    void onBtnSettingsClicked();
    void onBtnCancelClicked();
    void onCheckAlwaysOnTopToggled(bool checked);
    void onSpinInputFontSizeChanged(int size);
    void onSpinOutputFontSizeChanged(int size);
    void onTrayIconActivated(QSystemTrayIcon::ActivationReason reason);
    void onImageDownloaded(QNetworkReply* reply, QString originalUrl);
    void showProgressDialog();
    
    // New slots for dynamic ActionSets
    void onBtnAddActionSetClicked();
    void onBtnImportActionSetClicked();
    void onBtnExportAllClicked();
    void onExportActionSet(const QString& asid);
    void onRunActionSet(IClipboardModule* module, QString actionSetId);
    void onEditActionSet(IClipboardModule* module, QString actionSetId);
    void onDeleteActionSet(IClipboardModule* module, QString actionSetId);

private:
    void loadModules();
    void stopActivePipelineAndModules();
    void reloadActionSets(); // Helper to refresh list
    void loadSettings();
    void saveSettings();
    void clearLayout(QLayout* layout);
    void updateButtonsState();
    void setupTrayIcon();
    bool registerGlobalHotkey();
    void unregisterGlobalHotkey();
    void processHtmlImages(QString html);
    void onCaptureHotkey(); // Helper for screen capture

    Ui::ClipboardAssistantClass *ui;
    QSystemTrayIcon* m_trayIcon = nullptr;
    QMenu* m_trayMenu = nullptr;
    ModuleManager* m_moduleManager = nullptr;
    HotkeyManager* m_hotkeyManager = nullptr;
    QPointer<class PipelineExecutor> m_currentExecutor;
    QList<QShortcut*> m_localShortcuts;
    QNetworkAccessManager* m_networkManager;
    QString m_currentHtml;
    QImage m_currentImage;
    QSet<QString> m_pendingDownloads;

    struct ActionSetWidgets {
        QPointer<QPushButton> mainButton;
        QPointer<QLabel> lblContent;
    };

    void updateActionSetShortcuts();
    void addActionSetWidget(const ActionSet& info);
    void setupActionSetWidget(QListWidgetItem* item, const ActionSet& info);
    QMap<QString, ActionSet> m_actionSetMap;
    QMap<QString, ActionSetWidgets> m_actionSetWidgets;
    
    QTimer* m_progressTimer;
    QPointer<QProgressDialog> m_progressDlg;

    // For callback access
    void handleModuleOutput(const QString& text, bool append, bool isFinal);
    void handleModuleError(const QString& msg);
    void closeProgressReporter();
};