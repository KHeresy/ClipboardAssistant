#pragma once

#include "scriptassistant_global.h"
#include <QObject>
#include <QPointer>
#include <QThread>
#include <QTimer>
#include <memory>
#include "../Common/IClipboardModule.h"

struct ScriptRunState;

class SCRIPTASSISTANT_EXPORT ScriptAssistant : public QObject, public IClipboardModule
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID IClipboardModule_iid)
    Q_INTERFACES(IClipboardModule)

public:
    ScriptAssistant();
    ~ScriptAssistant() override;

    QString id() const override;
    QString name() const override;
    QString version() const override;

    QList<ParameterDefinition> actionParameterDefinitions() const override;
    QList<ModuleActionTemplate> actionTemplates() const override;

    DataTypes supportedInputs() const override { return Text; }
    DataTypes supportedOutputs() const override { return Text; }
    bool supportsStreaming() const override { return false; }

    void abort() override;
    void process(const QMimeData* data, const QVariantMap& actionParams, const QVariantMap& globalParams, IModuleCallback* callback) override;

private:
    std::shared_ptr<ScriptRunState> m_currentState;
    QPointer<QThread> m_workerThread;
    QTimer* m_timeoutTimer = nullptr;
};
