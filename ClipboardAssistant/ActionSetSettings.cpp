#include "ActionSetSettings.h"
#include "ParameterFormWidget.h"
#include "ui_ActionSetSettings.h"
#include <QMenu>
#include <QVBoxLayout>

ActionSetSettings::ActionSetSettings(const QList<ModuleInfo>& modules, QWidget *parent) :
    QWidget(parent),
    ui(new Ui::ActionSetSettings),
    m_modules(modules)
{
    ui->setupUi(this);
    
    // 事件連結
    connect(ui->btnAdd, &QPushButton::clicked, this, &ActionSetSettings::onAddAction);
    connect(ui->btnRem, &QPushButton::clicked, this, &ActionSetSettings::onRemoveAction);
    connect(ui->btnUp, &QPushButton::clicked, this, &ActionSetSettings::onMoveUp);
    connect(ui->btnDown, &QPushButton::clicked, this, &ActionSetSettings::onMoveDown);
    connect(ui->listActions, &QListWidget::currentRowChanged, this, &ActionSetSettings::onActionSelected);
    connect(ui->checkGlobal, &QCheckBox::toggled, ui->checkAutoCopy, &QCheckBox::setEnabled);
    connect(ui->checkAutoClose, &QCheckBox::toggled, ui->checkStartHidden, &QCheckBox::setEnabled);
    connect(ui->checkCaptureScreen, &QCheckBox::toggled, ui->checkCaptureCopy, &QCheckBox::setEnabled);

    connect(ui->checkAutoCopy, &QCheckBox::toggled, this, [this](bool checked) {
        if (checked && ui->checkCaptureScreen->isChecked()) {
            ui->checkCaptureScreen->setChecked(false);
        }
    });
    connect(ui->checkCaptureScreen, &QCheckBox::toggled, this, [this](bool checked) {
        if (checked && ui->checkAutoCopy->isChecked()) {
            ui->checkAutoCopy->setChecked(false);
        }
    });
    
    connect(ui->listActions->model(), &QAbstractItemModel::rowsMoved, this, [this]() {
        QList<ModuleActionInstance> newActions;
        for(int i=0; i<ui->listActions->count(); ++i) {
            int oldIdx = ui->listActions->item(i)->data(Qt::UserRole).toInt();
            newActions.append(m_actions[oldIdx]);
        }
        m_actions = newActions;
        updateActionList();
    });
}

ActionSetSettings::~ActionSetSettings() { delete ui; }

QString ActionSetSettings::name() const { return ui->editName->text(); }
void ActionSetSettings::setName(const QString &name) { ui->editName->setText(name); }
QKeySequence ActionSetSettings::shortcut() const { return ui->editShortcut->keySequence(); }
void ActionSetSettings::setShortcut(const QKeySequence &shortcut) { ui->editShortcut->setKeySequence(shortcut); }
bool ActionSetSettings::isGlobal() const { return ui->checkGlobal->isChecked(); }
void ActionSetSettings::setIsGlobal(bool isGlobal) { ui->checkGlobal->setChecked(isGlobal); ui->checkAutoCopy->setEnabled(isGlobal); }
bool ActionSetSettings::isAutoCopy() const { return ui->checkAutoCopy->isChecked(); }
void ActionSetSettings::setIsAutoCopy(bool isAutoCopy) { ui->checkAutoCopy->setChecked(isAutoCopy); }

bool ActionSetSettings::isCaptureScreen() const { return ui->checkCaptureScreen->isChecked(); }
void ActionSetSettings::setIsCaptureScreen(bool capture) { ui->checkCaptureScreen->setChecked(capture); ui->checkCaptureCopy->setEnabled(capture); }

bool ActionSetSettings::isCaptureCopy() const { return ui->checkCaptureCopy->isChecked(); }
void ActionSetSettings::setIsCaptureCopy(bool copy) { ui->checkCaptureCopy->setChecked(copy); }

int ActionSetSettings::completionAction() const { return ui->comboCompletion->currentIndex(); }
void ActionSetSettings::setCompletionAction(int action) { ui->comboCompletion->setCurrentIndex(action); }

bool ActionSetSettings::isAutoClose() const { return ui->checkAutoClose->isChecked(); }
void ActionSetSettings::setIsAutoClose(bool autoClose) { ui->checkAutoClose->setChecked(autoClose); ui->checkStartHidden->setEnabled(autoClose); }

bool ActionSetSettings::isStartHidden() const { return ui->checkStartHidden->isChecked(); }
void ActionSetSettings::setIsStartHidden(bool startHidden) { ui->checkStartHidden->setChecked(startHidden); }

void ActionSetSettings::setActions(const QList<ModuleActionInstance>& actions) {
    m_actions = actions;
    updateActionList();
    if (!m_actions.isEmpty()) ui->listActions->setCurrentRow(0);
}

QList<ModuleActionInstance> ActionSetSettings::getActions() const {
    const_cast<ActionSetSettings*>(this)->saveCurrentParams();
    return m_actions;
}

bool ActionSetSettings::validate(QString* errorMessage) const
{
    const_cast<ActionSetSettings*>(this)->saveCurrentParams();

    if (name().trimmed().isEmpty()) {
        if (errorMessage) *errorMessage = tr("Action set name cannot be empty.");
        return false;
    }

    if (m_actions.isEmpty()) {
        if (errorMessage) *errorMessage = tr("Please add at least one step to this action set.");
        return false;
    }

    auto findModule = [this](const QString& moduleId) -> IClipboardModule* {
        for (const auto& info : m_modules) {
            if (!info.module) continue;
            const QString id = !info.moduleId.isEmpty() ? info.moduleId : info.module->id();
            if (id == moduleId) return info.module;
        }
        return nullptr;
    };

    IClipboardModule* prevModule = nullptr;
    for (int i = 0; i < m_actions.size(); ++i) {
        const auto& step = m_actions[i];
        IClipboardModule* module = findModule(step.moduleId);
        if (!module) {
            if (errorMessage) {
                *errorMessage = tr("Step %1 references an unavailable module: %2")
                                    .arg(i + 1)
                                    .arg(step.moduleId);
            }
            return false;
        }

        if (prevModule && (prevModule->supportedOutputs() & module->supportedInputs()) == IClipboardModule::None) {
            if (errorMessage) {
                *errorMessage = tr("Step %1 (%2) is incompatible with the output of step %3 (%4).")
                                    .arg(i + 1)
                                    .arg(module->name())
                                    .arg(i)
                                    .arg(prevModule->name());
            }
            return false;
        }
        prevModule = module;
    }

    return true;
}

void ActionSetSettings::updateActionList() {
    ui->listActions->blockSignals(true);
    int current = ui->listActions->currentRow();
    ui->listActions->clear();
    for (int i = 0; i < m_actions.size(); ++i) {
        QString displayName = m_actions[i].moduleId;
        for (const auto& info : m_modules) {
            if (!info.module) continue;
            if (info.module->id() == m_actions[i].moduleId) {
                displayName = info.module->name();
                break;
            }
        }
        QListWidgetItem* item = new QListWidgetItem(QString("%1. %2").arg(i + 1).arg(displayName), ui->listActions);
        item->setData(Qt::UserRole, i);
    }
    ui->listActions->setCurrentRow(current);
    ui->listActions->blockSignals(false);
}

void ActionSetSettings::onAddAction() {
    QMenu menu(this);
    for (const auto& info : m_modules) {
        if (!info.module) continue;
        QMenu* sub = menu.addMenu(info.module->name());
        QAction* actNew = sub->addAction(tr("New %1 Action").arg(info.module->name()));
        connect(actNew, &QAction::triggered, [this, info]() {
            saveCurrentParams();
            m_actions.append({info.module->id(), {}});
            updateActionList();
            ui->listActions->setCurrentRow(m_actions.size() - 1);
        });
        auto templates = info.module->actionTemplates();
        if (!templates.isEmpty()) {
            sub->addSeparator();
            for (const auto& tmpl : templates) {
                QAction* act = sub->addAction(tmpl.name);
                connect(act, &QAction::triggered, [this, info, tmpl]() {
                    saveCurrentParams();
                    m_actions.append({info.module->id(), tmpl.defaultParameters});
                    updateActionList();
                    ui->listActions->setCurrentRow(m_actions.size() - 1);
                });
            }
        }
    }
    menu.exec(QCursor::pos());
}

void ActionSetSettings::onRemoveAction() {
    int row = ui->listActions->currentRow();
    if (row >= 0) {
        m_actions.removeAt(row);
        m_lastRow = -1;
        updateActionList();
        loadParamsForAction(-1);
    }
}

void ActionSetSettings::onMoveUp() {
    int row = ui->listActions->currentRow();
    if (row > 0) {
        saveCurrentParams();
        m_actions.swapItemsAt(row, row - 1);
        updateActionList();
        ui->listActions->setCurrentRow(row - 1);
    }
}

void ActionSetSettings::onMoveDown() {
    int row = ui->listActions->currentRow();
    if (row >= 0 && row < m_actions.size() - 1) {
        saveCurrentParams();
        m_actions.swapItemsAt(row, row + 1);
        updateActionList();
        ui->listActions->setCurrentRow(row + 1);
    }
}

void ActionSetSettings::onActionSelected(int row) {
    if (row == m_lastRow) return;
    saveCurrentParams();
    loadParamsForAction(row);
}

void ActionSetSettings::saveCurrentParams() {
    if (m_lastRow < 0 || m_lastRow >= m_actions.size() || !m_paramForm) return;
    m_actions[m_lastRow].parameters = m_paramForm->values();
}

void ActionSetSettings::loadParamsForAction(int row) {
    m_lastRow = row;
    m_paramForm = nullptr;

    QWidget* oldWidget = ui->scrollArea->takeWidget();
    if (oldWidget) oldWidget->deleteLater();

    if (row < 0 || row >= m_actions.size()) return;

    ModuleActionInstance& action = m_actions[row];
    IClipboardModule* module = nullptr;
    for (const auto& info : m_modules) {
        if (!info.module) continue;
        const QString id = !info.moduleId.isEmpty() ? info.moduleId : info.module->id();
        if (id == action.moduleId) {
            module = info.module;
            break;
        }
    }
    if (!module) return;

    QWidget* container = new QWidget();
    QVBoxLayout* mainVBox = new QVBoxLayout(container);
    m_paramForm = new ParameterFormWidget(container);
    m_paramForm->setParameters(module->actionParameterDefinitions(), action.parameters);
    mainVBox->addWidget(m_paramForm);
    mainVBox->addStretch();
    ui->scrollArea->setWidget(container);
}