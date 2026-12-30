#include "PipelineExecutor.h"
#include <QDebug>
#include <QMetaObject>
#include <QPointer>

QMimeData* PipelineExecutor::cloneMimeData(const QMimeData* source)
{
    auto* copy = new QMimeData();
    if (!source) return copy;

    if (source->hasText()) copy->setText(source->text());
    if (source->hasHtml()) copy->setHtml(source->html());
    if (source->hasImage()) copy->setImageData(source->imageData());
    if (source->hasUrls()) copy->setUrls(source->urls());
    if (source->hasFormat("text/rtf")) copy->setData("text/rtf", source->data("text/rtf"));
    return copy;
}

IClipboardModule* PipelineExecutor::findModule(const QString& moduleId) const
{
    for (const auto& mi : m_modules) {
        if (mi.module && mi.moduleId == moduleId) {
            return mi.module;
        }
        if (mi.module && mi.moduleId.isEmpty() && mi.module->id() == moduleId) {
            return mi.module;
        }
    }
    return nullptr;
}

PipelineExecutor::PipelineExecutor(const ActionSet& actionSet,
                                   const QMimeData* initialData,
                                   const QList<ModuleInfo>& modules,
                                   const QMap<QString, QVariantMap>& globalSettings,
                                   QObject* parent)
    : QObject(parent)
    , m_actionSet(actionSet)
    , m_modules(modules)
    , m_globalSettings(globalSettings)
    , m_currentData(cloneMimeData(initialData))
{
}

PipelineExecutor::~PipelineExecutor()
{
    delete m_currentData;
    delete m_nextData;
}

void PipelineExecutor::start()
{
    executeNext();
}

void PipelineExecutor::stop()
{
    if (m_cancelled) return;
    m_cancelled = true;
    if (m_activeModule) {
        m_activeModule->abort();
        m_activeModule = nullptr;
    }
    emit cancelled();
    deleteLater();
}

void PipelineExecutor::onTextData(const QString& text, bool isFinal)
{
    if (m_cancelled) return;

    QPointer<PipelineExecutor> self(this);
    QMetaObject::invokeMethod(this, [self, text, isFinal]() {
        if (!self || self->m_cancelled) return;
        const bool append = !self->m_firstChunk;
        if (self->m_firstChunk) self->m_firstChunk = false;
        self->m_accumulatedText += text;
        emit self->textOutput(text, append, isFinal);
    });
}

void PipelineExecutor::onMimeData(const QMimeData* data)
{
    if (m_cancelled || !data) return;
    delete m_nextData;
    m_nextData = cloneMimeData(data);
}

void PipelineExecutor::onError(const QString& msg)
{
    if (m_cancelled) return;
    m_cancelled = true;
    m_activeModule = nullptr;

    QPointer<PipelineExecutor> self(this);
    QMetaObject::invokeMethod(this, [self, msg]() {
        if (!self) return;
        emit self->errorOccurred(msg);
        self->deleteLater();
    });
}

void PipelineExecutor::onFinished()
{
    if (m_cancelled) return;
    QMetaObject::invokeMethod(this, &PipelineExecutor::executeNext, Qt::QueuedConnection);
}

void PipelineExecutor::executeNext()
{
    if (m_cancelled) return;

    if (m_currentIdx >= m_actionSet.actions.size()) {
        m_activeModule = nullptr;
        emit completed(m_actionSet);
        deleteLater();
        return;
    }

    const ModuleActionInstance& action = m_actionSet.actions[m_currentIdx++];
    IClipboardModule* module = findModule(action.moduleId);
    if (!module) {
        onError(tr("Module not found: ") + action.moduleId);
        return;
    }

    if (m_previousModule && (m_previousModule->supportedOutputs() & module->supportedInputs()) == IClipboardModule::None) {
        qWarning() << "Pipeline step compatibility warning:"
                   << m_previousModule->id() << "->" << module->id();
    }

    if (m_currentIdx > 1) {
        delete m_currentData;
        if (m_nextData) {
            // Explicit mime data from the previous step takes precedence (preserves images/HTML/URLs/RTF).
            m_currentData = m_nextData;
            m_nextData = nullptr;
        } else {
            // Fallback to the accumulated text output from the previous step.
            m_currentData = new QMimeData();
            m_currentData->setText(m_accumulatedText);
        }
    }
    m_accumulatedText.clear();
    m_firstChunk = true;

    m_activeModule = module;
    m_previousModule = module;
    emit stepStarted(m_currentIdx, m_actionSet.actions.size(), module->name());

    module->process(m_currentData, action.parameters, m_globalSettings.value(module->id()), this);
}
