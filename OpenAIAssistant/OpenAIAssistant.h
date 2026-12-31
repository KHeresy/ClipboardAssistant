#pragma once

#include "openaiassistant_global.h"
#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include "../Common/IClipboardModule.h"

class OPENAIASSISTANT_EXPORT OpenAIAssistant : public QObject, public IClipboardModule
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID IClipboardModule_iid)
    Q_INTERFACES(IClipboardModule)

public:
    OpenAIAssistant();
    
    QString id() const override;
    QString name() const override;
    QString version() const override;
    
    QList<ParameterDefinition> actionParameterDefinitions() const override;
    QList<ParameterDefinition> globalParameterDefinitions() const override;
    QList<ModuleActionTemplate> actionTemplates() const override;

    void setHostContext(const ModuleHostContext& context) override { m_hostContext = context; }

    DataTypes supportedInputs() const override { return Text | Image; }
    DataTypes supportedOutputs() const override { return Text; }
    bool supportsStreaming() const override { return true; }
    void abort() override;

    void process(const QMimeData* data, const QVariantMap& actionParams, const QVariantMap& globalParams, IModuleCallback* callback) override;

    bool hasConfiguration() const override { return true; }
    void showConfiguration(QWidget* parent) override;

private:
    ModuleHostContext m_hostContext;
    QNetworkAccessManager* m_networkManager = nullptr;
    QNetworkReply* m_currentReply = nullptr;
};