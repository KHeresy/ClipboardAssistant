#pragma once

#include <QDialog>
#include <QMap>
#include "../Common/AiAccountStore.h"
#include "ui_OpenAISettings.h"

class OpenAISettings : public QDialog
{
    Q_OBJECT

public:
    explicit OpenAISettings(const ModuleHostContext& hostContext, QWidget *parent = nullptr);
    ~OpenAISettings();

    void accept() override;

private slots:
    void onAddAccount();
    void onRemoveAccount();
    void onAccountSelected();
    void updateHelp();
    void onFieldChanged();
    void onTestAccount();

private:
    void loadAccounts();
    void saveCurrentToMap();

    Ui::OpenAISettingsClass *ui;
    ModuleHostContext m_hostContext;
    class QNetworkAccessManager* m_networkManager = nullptr;
    QMap<QString, AiAccountConfig> m_accounts;
    QString m_currentAccountId;
    bool m_loading = false;
};