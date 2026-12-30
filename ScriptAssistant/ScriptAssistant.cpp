#include "ScriptAssistant.h"
#include "../Common/Version.h"
#include <QCoreApplication>
#include <QJSEngine>
#include <QJSValue>
#include <QMetaObject>
#include <QMimeData>
#include <atomic>
#include <mutex>

struct ScriptRunState {
    std::mutex mutex;
    QJSEngine* activeEngine = nullptr;
    std::atomic<bool> cancelled{false};
    std::atomic<bool> timedOut{false};

    void interrupt() {
        std::lock_guard<std::mutex> lock(mutex);
        if (activeEngine) {
            activeEngine->setInterrupted(true);
        }
    }
};

ScriptAssistant::ScriptAssistant()
{
    m_timeoutTimer = new QTimer(this);
    m_timeoutTimer->setSingleShot(true);
}

ScriptAssistant::~ScriptAssistant()
{
    abort();
    if (m_workerThread) {
        m_workerThread->wait(2000);
    }
}

QString ScriptAssistant::id() const { return "kheresy.ScriptAssistant"; }

QString ScriptAssistant::name() const { return tr("Script Assistant"); }
QString ScriptAssistant::version() const { return QStringLiteral(CLIPBOARD_ASSISTANT_VERSION_STR); }

QList<ParameterDefinition> ScriptAssistant::actionParameterDefinitions() const
{
    return {
        {"Script", QCoreApplication::translate("ScriptAssistant", "Script"), ParameterType::Text,
         "function process(text) {\n    return text;\n}",
         {}, QCoreApplication::translate("ScriptAssistant", "JavaScript code. Must contain a 'process(text)' function.")},
        {"TimeoutMs", QCoreApplication::translate("ScriptAssistant", "Timeout (ms)"), ParameterType::Number,
         5000, {}, QCoreApplication::translate("ScriptAssistant", "Maximum execution time in milliseconds before interrupting the script."),
         100, 60000, 500, 0, true}
    };
}

QList<ModuleActionTemplate> ScriptAssistant::actionTemplates() const
{
    QList<ModuleActionTemplate> list;
    list.append({"upper", tr("To Upper Case"), {{"Script", "function process(text) {\n    return text.toUpperCase();\n}"}}});
    list.append({"format_json", tr("Format JSON"), {{"Script", "function process(text) {\n    try {\n        var obj = JSON.parse(text);\n        return JSON.stringify(obj, null, 4);\n    } catch (e) {\n        return \"Invalid JSON: \" + e.message;\n    }\n}"}}});
    return list;
}

void ScriptAssistant::abort()
{
    if (m_timeoutTimer) {
        m_timeoutTimer->stop();
        m_timeoutTimer->disconnect(this);
    }
    if (m_currentState) {
        m_currentState->cancelled.store(true);
        m_currentState->interrupt();
        m_currentState.reset();
    }
}

void ScriptAssistant::process(const QMimeData* data, const QVariantMap& actionParams, const QVariantMap& globalParams, IModuleCallback* callback)
{
    Q_UNUSED(globalParams);
    if (!data->hasText()) {
        callback->onError(QCoreApplication::translate("ScriptAssistant", "No text found in clipboard."));
        return;
    }

    abort();

    const QString script = actionParams.value("Script").toString();
    const QString input = data->text();
    const int timeoutMs = qBound(100, actionParams.value("TimeoutMs", 5000).toInt(), 60000);

    auto state = std::make_shared<ScriptRunState>();
    m_currentState = state;

    connect(m_timeoutTimer, &QTimer::timeout, this, [this, state, callback, timeoutMs]() {
        if (m_currentState != state || state->cancelled.load()) return;
        state->timedOut.store(true);
        state->cancelled.store(true);
        state->interrupt();
        m_currentState.reset();
        callback->onError(QCoreApplication::translate("ScriptAssistant", "Script execution timed out after %1 ms.").arg(timeoutMs));
    });
    m_timeoutTimer->start(timeoutMs);

    QThread* thread = QThread::create([this, state, script, input, callback]() {
        // Fresh engine per execution to prevent global state leakage across runs.
        QJSEngine engine;
        {
            std::lock_guard<std::mutex> lock(state->mutex);
            if (state->cancelled.load()) return;
            state->activeEngine = &engine;
        }

        QString outputText;
        QString errorText;

        const QJSValue evalResult = engine.evaluate(script);
        if (state->cancelled.load()) {
            // Interrupted while evaluating.
        } else if (evalResult.isError()) {
            errorText = QCoreApplication::translate("ScriptAssistant", "Script Syntax Error: ") + evalResult.toString();
        } else {
            QJSValue processFunc = engine.globalObject().property("process");
            if (!processFunc.isCallable()) {
                errorText = QCoreApplication::translate("ScriptAssistant", "Script must define a 'process(text)' function.");
            } else {
                QJSValueList args;
                args << input;
                const QJSValue funcResult = processFunc.call(args);
                if (state->cancelled.load()) {
                    // Interrupted while executing process().
                } else if (funcResult.isError()) {
                    errorText = QCoreApplication::translate("ScriptAssistant", "Script Execution Error: ") + funcResult.toString();
                } else {
                    outputText = funcResult.toString();
                }
            }
        }

        {
            std::lock_guard<std::mutex> lock(state->mutex);
            state->activeEngine = nullptr;
        }

        if (state->cancelled.load()) return;

        QMetaObject::invokeMethod(this, [this, state, callback, outputText, errorText]() {
            if (m_currentState != state || state->cancelled.load()) return;
            if (m_timeoutTimer) m_timeoutTimer->stop();
            m_currentState.reset();

            if (!errorText.isEmpty()) {
                callback->onError(errorText);
            } else {
                callback->onTextData(outputText, true);
                callback->onFinished();
            }
        }, Qt::QueuedConnection);
    });

    m_workerThread = thread;
    connect(thread, &QThread::finished, thread, &QObject::deleteLater);
    thread->start();
}
