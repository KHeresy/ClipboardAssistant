#include "PipelineExecutor.h"
#include <QMetaObject>
#include <QApplication>
#include <QPointer>
#include <QTimer>
#include "ui_ClipboardAssistant.h"

PipelineExecutor::PipelineExecutor(ClipboardAssistant* parent, const ClipboardAssistant::ActionSetInfo& info, const QMimeData* initialData)
    : m_parent(parent), m_info(info), m_currentIdx(0) {
    m_currentData = new QMimeData();
    if (initialData) {
        if (initialData->hasText()) m_currentData->setText(initialData->text());
        if (initialData->hasHtml()) m_currentData->setHtml(initialData->html());
        if (initialData->hasImage()) m_currentData->setImageData(initialData->imageData());
        if (initialData->hasUrls()) m_currentData->setUrls(initialData->urls());
        if (initialData->hasFormat("text/rtf")) m_currentData->setData("text/rtf", initialData->data("text/rtf"));
    }
}

PipelineExecutor::~PipelineExecutor() {
    delete m_currentData;
    delete m_nextData;
}

void PipelineExecutor::start() {
    executeNext();
}

void PipelineExecutor::stop() {
    if (m_cancelled) return;
    m_cancelled = true;
    if (m_parent && m_parent->m_currentExecutor == this) {
        m_parent->m_currentExecutor = nullptr;
    }
    deleteLater();
}

void PipelineExecutor::onTextData(const QString& text, bool isFinal) {
    if (m_cancelled || !m_parent) return;

    QPointer<PipelineExecutor> self(this);
    QMetaObject::invokeMethod(m_parent, [self, text, isFinal]() {
        if (!self || !self->m_parent || self->m_cancelled) return;
        self->m_parent->handleModuleOutput(text, !self->m_firstChunk, isFinal);
        if (self->m_firstChunk) self->m_firstChunk = false;
        self->m_accumulatedText += text;
    });
}

void PipelineExecutor::onMimeData(const QMimeData* data) {
    if (m_cancelled) return;
    if (m_nextData) delete m_nextData;
    m_nextData = new QMimeData();
    if (data->hasText()) m_nextData->setText(data->text());
    if (data->hasHtml()) m_nextData->setHtml(data->html());
    if (data->hasImage()) m_nextData->setImageData(data->imageData());
    if (data->hasUrls()) m_nextData->setUrls(data->urls());
    if (data->hasFormat("text/rtf")) m_nextData->setData("text/rtf", data->data("text/rtf"));
}

void PipelineExecutor::onError(const QString& msg) {
    if (m_cancelled) return;
    m_cancelled = true; // 發生錯誤，整個 Pipeline 停止
    
    if (!m_parent) {
        deleteLater();
        return;
    }

    QPointer<PipelineExecutor> self(this);
    QMetaObject::invokeMethod(m_parent, [self, msg]() {
        if (!self || !self->m_parent) return;
        self->m_parent->handleModuleError(msg);
        if (self->m_parent->m_currentExecutor == self) self->m_parent->m_currentExecutor = nullptr;
        self->deleteLater();
    });
}

void PipelineExecutor::onFinished() {
    if (m_cancelled) return;
    // 使用 QueuedConnection 確保 executeNext 在目前插件的工作徹底結束後才跑
    QMetaObject::invokeMethod(this, &PipelineExecutor::executeNext, Qt::QueuedConnection);
}

void PipelineExecutor::executeNext() {
    if (m_cancelled || !m_parent) return;

    if (m_currentIdx >= m_info.actions.size()) {
        QPointer<PipelineExecutor> self(this);
        QMetaObject::invokeMethod(m_parent, [self]() {
            if (!self || !self->m_parent || self->m_cancelled) return;

            // Perform Completion Action
            if (self->m_info.completionAction == ClipboardAssistant::CA_CopyToClipboard || 
                self->m_info.completionAction == ClipboardAssistant::CA_Paste) 
            {
                self->m_parent->onBtnCopyOutputClicked();
            }

            if (self->m_info.completionAction == ClipboardAssistant::CA_Paste) {
                QTimer::singleShot(500, []() { ClipboardAssistant::sendCtrlV(); });
            }

            if (self->m_info.autoClose) {
                self->m_parent->hide();
            } else {
                self->m_parent->ui->btnCancel->setVisible(false);
                self->m_parent->ui->labelStatus->setText(tr("Pipeline Done."));
                self->m_parent->ui->progressBar->setVisible(false);
                
                // If it was hidden and we are in "Show Result" mode, show it now
                if (self->m_info.startHidden && self->m_info.completionAction == ClipboardAssistant::CA_ShowResult) {
                    self->m_parent->show();
                    self->m_parent->activateWindow();
                }
            }

            self->m_parent->closeProgressReporter();
            self->m_parent->m_activeModule = nullptr;
            if (self->m_parent->m_currentExecutor == self) self->m_parent->m_currentExecutor = nullptr;
            self->deleteLater();
        });
        return;
    }

    const auto& action = m_info.actions[m_currentIdx++];
    IClipboardModule* module = nullptr;
    for (const auto& mi : m_parent->m_modules) {
        if (!mi.module) continue;
        if (mi.module->id() == action.moduleId) {
            module = mi.module;
            break;
        }
    }
    
    if (!module) {
        onError(tr("Module not found: ") + action.moduleId);
        return;
    }

    m_parent->m_activeModule = module;
    m_parent->ui->labelStatus->setText(QString("[%1/%2] %3...")
        .arg(m_currentIdx)
        .arg(m_info.actions.size())
        .arg(module->name()));
    m_firstChunk = true;

    if (m_currentIdx > 1) {
        delete m_currentData;
        if (m_nextData) {
            m_currentData = m_nextData;
            m_nextData = nullptr;
            // Update accumulated text from the new data object to ensure consistency if checked elsewhere
            if (m_currentData->hasText()) m_accumulatedText = m_currentData->text(); 
        } else {
            m_currentData = new QMimeData();
            m_currentData->setText(m_accumulatedText);
        }
        m_accumulatedText.clear();
    }

    // 啟動下一個插件
    module->process(m_currentData, action.parameters, m_parent->m_globalSettingsMap[module->id()], this);
}
