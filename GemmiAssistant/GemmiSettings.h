#pragma once

#include <QDialog>
#include <QMap>
#include "../Common/AiAccountStore.h"
#include "ui_GemmiSettings.h"

class GemmiSettings : public QDialog
{
    Q_OBJECT

public:
    explicit GemmiSettings(const ModuleHostContext& hostContext, QWidget* parent = nullptr);
    ~GemmiSettings();

    void accept() override;

private slots:
    void onAddAccount();
    void onRemoveAccount();
    void onAccountSelected();
    void onFieldChanged();
    void onTestAccount();
    void updateHelp();

private:
    void loadAccounts();
    void saveCurrentToMap();

    Ui::GemmiSettingsClass* ui;
    ModuleHostContext m_hostContext;
    class QNetworkAccessManager* m_networkManager = nullptr;
    QMap<QString, AiAccountConfig> m_accounts;
    QString m_currentAccountId;
    bool m_loading = false;
};
