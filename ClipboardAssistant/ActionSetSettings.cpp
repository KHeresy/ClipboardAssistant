#include "ActionSetSettings.h"
#include "ui_ActionSetSettings.h"
#include <QLineEdit>
#include <QTextEdit>
#include <QCheckBox>
#include <QComboBox>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QFileDialog>
#include <QDir>
#include <QPushButton>
#include <QMenu>
#include <QScrollArea>
#include <QToolButton>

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
    if (m_lastRow < 0 || m_lastRow >= m_actions.size()) return;
    QVariantMap values;
    for (const auto& def : m_currentDefs) {
        QWidget* widget = m_paramWidgets.value(def.id);
        if (!widget) continue;
        QVariant val;
        switch (def.type) {
            case ParameterType::String: case ParameterType::Password: val = qobject_cast<QLineEdit*>(widget)->text(); break;
            case ParameterType::Text: val = qobject_cast<QTextEdit*>(widget)->toPlainText(); break;
            case ParameterType::Bool: val = qobject_cast<QCheckBox*>(widget)->isChecked(); break;
            case ParameterType::Choice: val = qobject_cast<QComboBox*>(widget)->currentText(); break;
            case ParameterType::Number: val = qobject_cast<QSpinBox*>(widget)->value(); break;
            case ParameterType::Decimal: val = qobject_cast<QDoubleSpinBox*>(widget)->value(); break;
            case ParameterType::File: case ParameterType::Directory: 
                if (QLineEdit* le = widget->findChild<QLineEdit*>("PathEdit")) val = le->text(); 
                break;
        }
        values.insert(def.id, val);
    }
    m_actions[m_lastRow].parameters = values;
}

void ActionSetSettings::loadParamsForAction(int row) {
    m_lastRow = row;
    m_paramWidgets.clear();
    m_currentDefs.clear();
    
    // 清除 ScrollArea 的內容
    QWidget* oldWidget = ui->scrollArea->takeWidget();
    if (oldWidget) oldWidget->deleteLater();

    if (row < 0 || row >= m_actions.size()) return;
    
    ModuleActionInstance& action = m_actions[row];
    IClipboardModule* module = nullptr;
    for (const auto& info : m_modules) {
        if (!info.module) continue;
        if (info.module->id() == action.moduleId) { module = info.module; break; }
    }
    if (!module) return;

    QWidget* container = new QWidget();
    QVBoxLayout* mainVBox = new QVBoxLayout(container);
    QFormLayout* form = new QFormLayout();
    QFormLayout* advancedForm = new QFormLayout();
    bool hasAdvanced = false;
    
    m_currentDefs = module->actionParameterDefinitions();
    for (const auto& def : m_currentDefs) {
        QWidget* widget = nullptr;
        QVariant val = action.parameters.value(def.id, def.defaultValue);
        switch (def.type) {
            case ParameterType::String: { QLineEdit* e = new QLineEdit(container); e->setText(val.toString()); widget = e; break; }
            case ParameterType::Password: { QLineEdit* e = new QLineEdit(container); e->setEchoMode(QLineEdit::Password); e->setText(val.toString()); widget = e; break; }
            case ParameterType::Text: { QTextEdit* e = new QTextEdit(container); e->setPlainText(val.toString()); e->setMaximumHeight(80); widget = e; break; }
            case ParameterType::Bool: { QCheckBox* c = new QCheckBox(container); c->setChecked(val.toBool()); widget = c; break; }
            case ParameterType::Choice: { QComboBox* c = new QComboBox(container); c->addItems(def.options); c->setCurrentText(val.toString()); widget = c; break; }
            case ParameterType::Number: {
                QSpinBox* s = new QSpinBox(container);
                s->setRange(def.minimumValue.isValid() ? def.minimumValue.toInt() : -999999, def.maximumValue.isValid() ? def.maximumValue.toInt() : 999999);
                s->setSingleStep(def.stepValue.isValid() ? qMax(1, def.stepValue.toInt()) : 1);
                s->setValue(val.toInt());
                widget = s;
                break;
            }
            case ParameterType::Decimal: {
                QDoubleSpinBox* s = new QDoubleSpinBox(container);
                s->setRange(def.minimumValue.isValid() ? def.minimumValue.toDouble() : -999999.0, def.maximumValue.isValid() ? def.maximumValue.toDouble() : 999999.0);
                s->setDecimals(def.decimals);
                s->setSingleStep(def.stepValue.isValid() ? def.stepValue.toDouble() : 0.1);
                s->setValue(val.toDouble());
                widget = s;
                break;
            }
            case ParameterType::File: case ParameterType::Directory: {
                QWidget* c = new QWidget(container); QHBoxLayout* h = new QHBoxLayout(c); h->setContentsMargins(0,0,0,0);
                QLineEdit* e = new QLineEdit(c); e->setText(val.toString()); e->setObjectName("PathEdit");
                QPushButton* b = new QPushButton("...", c); b->setFixedWidth(30); h->addWidget(e); h->addWidget(b);
                connect(b, &QPushButton::clicked, [this, e, def]() {
                    QString p = (def.type == ParameterType::File) ? QFileDialog::getOpenFileName(this, tr("Select File"), e->text()) : QFileDialog::getExistingDirectory(this, tr("Select Directory"), e->text());
                    if (!p.isEmpty()) e->setText(QDir::toNativeSeparators(p));
                });
                widget = c; break;
            }
        }
        if (widget) { 
            widget->setToolTip(def.description);
            if (def.advanced) {
                advancedForm->addRow(tr("%1:").arg(def.name), widget);
                hasAdvanced = true;
            } else {
                form->addRow(tr("%1:").arg(def.name), widget);
            }
            m_paramWidgets.insert(def.id, widget); 
        }
    }
    mainVBox->addLayout(form);
    if (hasAdvanced) {
        QToolButton* toggle = new QToolButton(container);
        toggle->setText(tr("Advanced Settings"));
        toggle->setCheckable(true);
        toggle->setChecked(false);
        toggle->setToolButtonStyle(Qt::ToolButtonTextOnly);
        QWidget* advancedWidget = new QWidget(container);
        advancedWidget->setVisible(false);
        QVBoxLayout* advancedLayout = new QVBoxLayout(advancedWidget);
        advancedLayout->setContentsMargins(0, 0, 0, 0);
        advancedLayout->addLayout(advancedForm);
        connect(toggle, &QToolButton::toggled, advancedWidget, &QWidget::setVisible);
        mainVBox->addWidget(toggle);
        mainVBox->addWidget(advancedWidget);
    }
    mainVBox->addStretch();
    ui->scrollArea->setWidget(container);
}