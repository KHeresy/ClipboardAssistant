#include "ExternalAppAssistant.h"
#include "../Common/Version.h"
#include <QMimeData>
#include <QDir>

ExternalAppAssistant::ExternalAppAssistant(QObject* parent) : QObject(parent)
{
}

QString ExternalAppAssistant::id() const { return "kheresy.ExternalAppAssistant"; }

QString ExternalAppAssistant::name() const { return tr("External App Assistant"); }
QString ExternalAppAssistant::version() const { return QStringLiteral(CLIPBOARD_ASSISTANT_VERSION_STR); }

QList<ParameterDefinition> ExternalAppAssistant::actionParameterDefinitions() const
{
    return {
        {"Executable", tr("Executable Path"), ParameterType::File, "", {}, tr("Full path to the .exe file")},
        {"WorkingDirectory", tr("Working Directory"), ParameterType::Directory, "", {}, tr("Directory to run the app in")},
        {"Arguments", tr("Arguments"), ParameterType::String, "{text}", {}, tr("Command line arguments. Each argument is parsed before replacing {text} to avoid command injection.")},
        {"PassInputViaStdin", tr("Pass Clipboard via Stdin"), ParameterType::Bool, false, {}, tr("Write clipboard text to standard input instead of command line arguments.")},
        {"CaptureOutput", tr("Capture Output"), ParameterType::Bool, true, {}, tr("If checked, the app's output will be displayed as the result.")}
    };
}

QList<ModuleActionTemplate> ExternalAppAssistant::actionTemplates() const
{
    QList<ModuleActionTemplate> list;
    list.append({"notepad", tr("Open in Notepad"), {{"Executable", "notepad.exe"}, {"Arguments", "{text}"}, {"PassInputViaStdin", false}, {"CaptureOutput", false}}});
    return list;
}

void ExternalAppAssistant::abort() {
    if (m_process) {
        // 重要：切斷所有可能回傳給 callback 的訊號連線
        m_process->disconnect();
        m_process->kill();
        m_process->deleteLater();
        m_process = nullptr;
    }
}

void ExternalAppAssistant::process(const QMimeData* data, const QVariantMap& actionParams, const QVariantMap& globalParams, IModuleCallback* callback)
{
    Q_UNUSED(globalParams);
    if (!data->hasText()) { callback->onError(tr("No text in clipboard")); return; }

    const QString exe = actionParams.value("Executable").toString().trimmed();
    const QString workingDir = actionParams.value("WorkingDirectory").toString();
    const QString argsStr = actionParams.value("Arguments").toString();
    const bool passViaStdin = actionParams.value("PassInputViaStdin", false).toBool();
    const bool captureOutput = actionParams.value("CaptureOutput", true).toBool();
    const QString text = data->text();

    if (exe.isEmpty()) { callback->onError(tr("Executable path is empty")); return; }

    // Parse argument tokens BEFORE substituting clipboard text so untrusted quotes/shell metacharacters
    // cannot split into extra arguments or inject shell commands.
    QStringList args;
    if (!(passViaStdin && argsStr.trimmed() == "{text}")) {
        args = QProcess::splitCommand(argsStr);
        for (QString& arg : args) {
            arg.replace("{text}", text);
        }
    }

    // 啟動前先清理舊的
    abort();

    QProcess* proc = new QProcess(this);
    m_process = proc;
    if (!workingDir.isEmpty()) proc->setWorkingDirectory(workingDir);

    connect(proc, &QProcess::finished, this, [this, proc, callback, captureOutput](int exitCode, QProcess::ExitStatus status) {
        Q_UNUSED(exitCode);
        if (m_process != proc) return; // 已經被 abort 清理
        m_process = nullptr;

        if (status == QProcess::CrashExit) {
            callback->onError(tr("External app crashed."));
        } else {
            if (captureOutput) {
                const QString output = QString::fromLocal8Bit(proc->readAllStandardOutput());
                const QString error = QString::fromLocal8Bit(proc->readAllStandardError());
                if (!output.isEmpty()) callback->onTextData(output, false);
                if (!error.isEmpty()) callback->onTextData(tr("\nError:\n") + error, false);
            }
            callback->onTextData("", true);
            callback->onFinished();
        }
        proc->deleteLater();
    });

    connect(proc, &QProcess::errorOccurred, this, [this, proc, callback](QProcess::ProcessError error) {
        Q_UNUSED(error);
        if (m_process != proc) return;
        const QString errMsg = proc->errorString();
        m_process = nullptr;
        proc->deleteLater();
        callback->onError(tr("Process error: ") + errMsg);
    });

    proc->start(exe, args);

    if (!proc->waitForStarted()) {
        if (m_process == proc) {
            const QString errMsg = proc->errorString();
            m_process = nullptr;
            proc->deleteLater();
            callback->onError(tr("Failed to start process: ") + errMsg);
        }
        return;
    }

    if (passViaStdin) {
        proc->write(text.toUtf8());
        proc->closeWriteChannel();
    }

    if (captureOutput) {
        callback->onTextData(tr("Started external application...\n"), false);
    } else {
        // 重要：如果不捕捉輸出，啟動後就斷開所有訊號，避免進程結束時再次觸發 callback
        proc->disconnect();
        m_process = nullptr;
        connect(proc, &QProcess::finished, proc, &QObject::deleteLater);
        callback->onTextData(tr("External application started."), true);
        callback->onFinished();
    }
}
