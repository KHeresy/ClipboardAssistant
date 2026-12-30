#pragma once

#include <QList>
#include <QMap>
#include <QMimeData>
#include <QObject>
#include <QVariantMap>
#include "ActionSet.h"
#include "../Common/IClipboardModule.h"

class PipelineExecutor : public QObject, public IModuleCallback {
    Q_OBJECT
public:
    PipelineExecutor(const ActionSet& actionSet,
                     const QMimeData* initialData,
                     const QList<ModuleInfo>& modules,
                     const QMap<QString, QVariantMap>& globalSettings,
                     QObject* parent = nullptr);
    ~PipelineExecutor() override;

    void start();
    void stop();

    void onTextData(const QString& text, bool isFinal) override;
    void onMimeData(const QMimeData* data) override;
    void onError(const QString& msg) override;
    void onFinished() override;

signals:
    void stepStarted(int currentStep, int totalSteps, const QString& moduleName);
    void textOutput(const QString& text, bool append, bool isFinal);
    void errorOccurred(const QString& message);
    void completed(const ActionSet& actionSet);
    void cancelled();

private slots:
    void executeNext();

private:
    static QMimeData* cloneMimeData(const QMimeData* source);
    IClipboardModule* findModule(const QString& moduleId) const;

    ActionSet m_actionSet;
    QList<ModuleInfo> m_modules;
    QMap<QString, QVariantMap> m_globalSettings;
    IClipboardModule* m_activeModule = nullptr;
    IClipboardModule* m_previousModule = nullptr;
    int m_currentIdx = 0;
    QMimeData* m_currentData = nullptr;
    QMimeData* m_nextData = nullptr;
    QString m_accumulatedText;
    bool m_firstChunk = true;
    bool m_cancelled = false;
};
