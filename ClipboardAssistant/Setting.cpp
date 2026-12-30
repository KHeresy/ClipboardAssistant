#include "Setting.h"
#include <QSettings>
#include <QLabel>
#include <QVBoxLayout>
#include <QPushButton>
#include <QLineEdit>
#include <QTextEdit>
#include <QCheckBox>
#include <QComboBox>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QToolButton>

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QMessageBox>
#include <QStringList>

namespace {
QString resolveAutoStartExecutablePath()
{
    const QString rawPath = QCoreApplication::applicationFilePath();
    const QFileInfo exeInfo(rawPath);
    QDir versionDir = exeInfo.dir();
    if (versionDir.dirName().compare("current", Qt::CaseInsensitive) != 0) {
        QDir appDir = versionDir;
        if (appDir.cdUp()) {
            const QString appDirPath = QDir::cleanPath(appDir.absolutePath());
            if (appDirPath.contains("/scoop/apps/", Qt::CaseInsensitive)) {
                const QString currentExePath = QDir::cleanPath(appDir.filePath("current/" + exeInfo.fileName()));
                if (QFileInfo::exists(currentExePath)) {
                    return QDir::toNativeSeparators(currentExePath);
                }
            }
        }
    }
    return QDir::toNativeSeparators(rawPath);
}
}

Setting::Setting(const QList<ModuleInfo>& modules, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::SettingClass)
{
    ui->setupUi(this);
    ui->labelAbout->setText(ui->labelAbout->text().arg(QCoreApplication::applicationVersion()));
    m_moduleInfos = modules;

    // Load Hotkey
    QSettings settings("Heresy", "ClipboardAssistant");
    QString hotkeyStr = settings.value("GlobalHotkey", "Ctrl+Alt+V").toString();
    ui->keySequenceEdit->setKeySequence(QKeySequence(hotkeyStr));
    ui->checkBoxEnableHotkey->setChecked(settings.value("EnableGlobalHotkey", true).toBool());
    
    QString captureHotkeyStr = settings.value("CaptureHotkey", "Ctrl+Alt+S").toString();
    ui->keySequenceEditCapture->setKeySequence(QKeySequence(captureHotkeyStr));
    ui->checkBoxEnableCaptureHotkey->setChecked(settings.value("EnableCaptureHotkey", true).toBool());

    ui->checkBoxAutoCopy->setChecked(settings.value("AutoCopy", false).toBool());
    ui->checkBoxCloseOnEsc->setChecked(settings.value("CloseOnEsc", false).toBool());
    ui->checkBoxStartMinimized->setChecked(settings.value("StartMinimized", false).toBool());
    ui->checkBoxShowAfterCapture->setChecked(settings.value("ShowAfterCapture", false).toBool());

    // UI Logic: Enable/Disable dependent options
    connect(ui->checkBoxEnableHotkey, &QCheckBox::toggled, ui->checkBoxAutoCopy, &QWidget::setEnabled);
    connect(ui->checkBoxEnableHotkey, &QCheckBox::toggled, ui->keySequenceEdit, &QWidget::setEnabled);
    ui->checkBoxAutoCopy->setEnabled(ui->checkBoxEnableHotkey->isChecked());

    connect(ui->checkBoxEnableCaptureHotkey, &QCheckBox::toggled, ui->checkBoxShowAfterCapture, &QWidget::setEnabled);
    connect(ui->checkBoxEnableCaptureHotkey, &QCheckBox::toggled, ui->keySequenceEditCapture, &QWidget::setEnabled);
    ui->checkBoxShowAfterCapture->setEnabled(ui->checkBoxEnableCaptureHotkey->isChecked());

    // Language selection
    ui->comboBoxLanguage->addItem(tr("System Default"), "");
    ui->comboBoxLanguage->addItem(tr("English"), "en");
    QDir transDir(QApplication::applicationDirPath() + "/translations");
    for (const QString& f : transDir.entryList({"ClipboardAssistant_*.qm"}, QDir::Files)) {
        QString langCode = f.mid(QString("ClipboardAssistant_").length());
        langCode.chop(3); // remove .qm
        if (langCode == "en") continue; // Avoid duplicate English
        QLocale loc(langCode);
        ui->comboBoxLanguage->addItem(loc.nativeLanguageName(), langCode);
    }
    QString currentLang = settings.value("Language", "").toString();
    int langIdx = ui->comboBoxLanguage->findData(currentLang);
    if (langIdx >= 0) ui->comboBoxLanguage->setCurrentIndex(langIdx);

    // Auto-start check
    QSettings bootSettings("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run", QSettings::NativeFormat);
    ui->checkBoxAutoStart->setChecked(bootSettings.contains("ClipboardAssistant"));

    // Setup Modules
    ui->listPlugins->clear();
    m_failedModuleInfos.clear();
    for (const auto& info : modules) {
        if (!info.module) {
            m_failedModuleInfos.append(info);
            continue;
        }

        IClipboardModule* module = info.module;
        m_modules.append(module);
        QListWidgetItem* item = new QListWidgetItem(module->name(), ui->listPlugins);
        item->setToolTip(tr("ID: %1").arg(module->id()));
        
        QWidget* page = new QWidget();
        QVBoxLayout* layout = new QVBoxLayout(page);
        
        // Header: Name, ID and Version
        QLabel* title = new QLabel(QString("<b>%1</b> (<i>%2</i>) v%3").arg(module->name(), module->id(), module->version()));
        layout->addWidget(title);

        // Source Info
        QString sourceText = !info.sourceDescription.isEmpty()
            ? info.sourceDescription
            : (info.hostOwnsModule() ? tr("<i>Built-in Module</i>") : tr("<i>External Module: %1</i>").arg(info.filePath));
        sourceText += QString("<br />ID: %1").arg(module->id());
        QLabel* sourceLabel = new QLabel(sourceText);
        sourceLabel->setStyleSheet("color: gray;");
        layout->addWidget(sourceLabel);

        layout->addSpacing(10);

        // Capabilities
        auto dataTypeToString = [](IClipboardModule::DataTypes types) {
            QStringList parts;
            if (types.testFlag(IClipboardModule::Text)) parts << tr("Text");
            if (types.testFlag(IClipboardModule::Image)) parts << tr("Image");
            if (types.testFlag(IClipboardModule::Rtf)) parts << tr("RTF");
            if (types.testFlag(IClipboardModule::File)) parts << tr("File");
            return parts.isEmpty() ? tr("None") : parts.join(", ");
        };

        QLabel* capTitle = new QLabel(tr("<b>Module Capabilities:</b>"));
        layout->addWidget(capTitle);
        
        layout->addWidget(new QLabel(tr(" - Inputs: %1").arg(dataTypeToString(module->supportedInputs()))));
        layout->addWidget(new QLabel(tr(" - Outputs: %1").arg(dataTypeToString(module->supportedOutputs()))));
        layout->addWidget(new QLabel(tr(" - Streaming: %1").arg(module->supportsStreaming() ? tr("Yes") : tr("No"))));

        layout->addSpacing(10);

        // Global Parameters
        QList<ParameterDefinition> gDefs = module->globalParameterDefinitions();
        if (!gDefs.isEmpty()) {
            m_paramDefs[module] = gDefs;
            QLabel* gTitle = new QLabel(tr("<b>Module Configuration:</b>"));
            layout->addWidget(gTitle);

            QFormLayout* form = new QFormLayout();
            QFormLayout* advancedForm = new QFormLayout();
            bool hasAdvanced = false;
            QMap<QString, QWidget*> widgets;
            
            QSettings ps("Heresy", "ClipboardAssistant");
            ps.beginGroup("Modules/" + module->id() + "/Global");

            for (const auto& def : gDefs) {
                QWidget* widget = nullptr;
                QVariant val = ps.value(def.id, def.defaultValue);

                switch (def.type) {
                case ParameterType::String: {
                    QLineEdit* e = new QLineEdit(page); e->setText(val.toString()); widget = e; break;
                }
                case ParameterType::Password: {
                    QLineEdit* e = new QLineEdit(page); e->setEchoMode(QLineEdit::Password); e->setText(val.toString()); widget = e; break;
                }
                case ParameterType::Text: {
                    QTextEdit* e = new QTextEdit(page); e->setPlainText(val.toString()); e->setMaximumHeight(80); widget = e; break;
                }
                case ParameterType::Bool: {
                    QCheckBox* c = new QCheckBox(page); c->setChecked(val.toBool()); widget = c; break;
                }
                case ParameterType::Choice: {
                    QComboBox* c = new QComboBox(page); c->addItems(def.options); c->setCurrentText(val.toString()); widget = c; break;
                }
                case ParameterType::Number: {
                    QSpinBox* s = new QSpinBox(page);
                    s->setRange(def.minimumValue.isValid() ? def.minimumValue.toInt() : -999999, def.maximumValue.isValid() ? def.maximumValue.toInt() : 999999);
                    s->setSingleStep(def.stepValue.isValid() ? qMax(1, def.stepValue.toInt()) : 1);
                    s->setValue(val.toInt());
                    widget = s;
                    break;
                }
                case ParameterType::Decimal: {
                    QDoubleSpinBox* s = new QDoubleSpinBox(page);
                    s->setRange(def.minimumValue.isValid() ? def.minimumValue.toDouble() : -999999.0, def.maximumValue.isValid() ? def.maximumValue.toDouble() : 999999.0);
                    s->setDecimals(def.decimals);
                    s->setSingleStep(def.stepValue.isValid() ? def.stepValue.toDouble() : 0.1);
                    s->setValue(val.toDouble());
                    widget = s;
                    break;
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
                    widgets.insert(def.id, widget);
                }
            }
            ps.endGroup();
            layout->addLayout(form);
            if (hasAdvanced) {
                QToolButton* toggle = new QToolButton(page);
                toggle->setText(tr("Advanced Settings"));
                toggle->setCheckable(true);
                toggle->setChecked(false);
                toggle->setToolButtonStyle(Qt::ToolButtonTextOnly);
                QWidget* advancedWidget = new QWidget(page);
                advancedWidget->setVisible(false);
                QVBoxLayout* advancedLayout = new QVBoxLayout(advancedWidget);
                advancedLayout->setContentsMargins(0, 0, 0, 0);
                advancedLayout->addLayout(advancedForm);
                connect(toggle, &QToolButton::toggled, advancedWidget, &QWidget::setVisible);
                layout->addWidget(toggle);
                layout->addWidget(advancedWidget);
            }
            m_paramWidgets[module] = widgets;
        }

        if (module->hasConfiguration()) {
            QPushButton* btn = new QPushButton(tr("Advanced Configuration"), page);
            connect(btn, &QPushButton::clicked, [module, this]() {
                module->showConfiguration(this);
            });
            layout->addWidget(btn);
        }
        
        layout->addStretch();
        ui->stackedWidgetPlugins->addWidget(page);
    }

    connect(ui->listPlugins, &QListWidget::currentRowChanged, this, &Setting::onModuleSelected);
    ui->buttonFailedModules->setVisible(!m_failedModuleInfos.isEmpty());
    
    if (ui->listPlugins->count() > 0) {
        ui->listPlugins->setCurrentRow(0);
    }
}

Setting::~Setting()
{
    delete ui;
}

QKeySequence Setting::getHotkey() const
{
    return ui->keySequenceEdit->keySequence();
}

void Setting::setHotkey(const QKeySequence& sequence)
{
    ui->keySequenceEdit->setKeySequence(sequence);
}

bool Setting::isHotkeyEnabled() const {
    return ui->checkBoxEnableHotkey->isChecked();
}

void Setting::setHotkeyEnabled(bool enabled) {
    ui->checkBoxEnableHotkey->setChecked(enabled);
}

bool Setting::isCaptureHotkeyEnabled() const {
    return ui->checkBoxEnableCaptureHotkey->isChecked();
}

void Setting::setCaptureHotkeyEnabled(bool enabled) {
    ui->checkBoxEnableCaptureHotkey->setChecked(enabled);
}

QKeySequence Setting::getCaptureHotkey() const {
    return ui->keySequenceEditCapture->keySequence();
}

void Setting::setCaptureHotkey(const QKeySequence& sequence) {
    ui->keySequenceEditCapture->setKeySequence(sequence);
}

bool Setting::isShowAfterCaptureEnabled() const {
    return ui->checkBoxShowAfterCapture->isChecked();
}

void Setting::setShowAfterCaptureEnabled(bool enabled) {
    ui->checkBoxShowAfterCapture->setChecked(enabled);
}

void Setting::onModuleSelected(int row)
{
    if (row >= 0 && row < ui->stackedWidgetPlugins->count() - 1) {
        ui->stackedWidgetPlugins->setCurrentIndex(row + 1); 
    }
}

void Setting::slotFailedModules()
{
    if (m_failedModuleInfos.isEmpty()) {
        return;
    }

    QStringList failedModules;
    for (const auto& info : m_failedModuleInfos) {
        const QString reportedApi = info.reportedApiVersion >= 0
            ? QString::number(info.reportedApiVersion)
            : tr("N/A");
        QString detail = tr("Module: %1\nReason: %2\nAPI Version: expected %3, reported %4")
            .arg(info.filePath,
                 info.loadError.isEmpty() ? tr("Unknown error") : info.loadError,
                 QString::number(info.expectedApiVersion),
                 reportedApi);
        if (!info.loaderError.isEmpty() && info.loaderError != info.loadError) {
            detail += tr("\nLoader Error: %1").arg(info.loaderError);
        }
        failedModules << detail;
    }

    QMessageBox::warning(this,
        tr("Failed Modules"),
        failedModules.join("\n\n"));
}

void Setting::accept()
{
    QSettings settings("Heresy", "ClipboardAssistant");
    
    QString oldLang = settings.value("Language", "").toString();
    QString newLang = ui->comboBoxLanguage->currentData().toString();

    settings.setValue("GlobalHotkey", ui->keySequenceEdit->keySequence().toString());
    settings.setValue("EnableGlobalHotkey", ui->checkBoxEnableHotkey->isChecked());
    settings.setValue("CaptureHotkey", ui->keySequenceEditCapture->keySequence().toString());
    settings.setValue("EnableCaptureHotkey", ui->checkBoxEnableCaptureHotkey->isChecked());
    
    settings.setValue("AutoCopy", ui->checkBoxAutoCopy->isChecked());
    settings.setValue("CloseOnEsc", ui->checkBoxCloseOnEsc->isChecked());
    settings.setValue("StartMinimized", ui->checkBoxStartMinimized->isChecked());
    settings.setValue("ShowAfterCapture", ui->checkBoxShowAfterCapture->isChecked());
    settings.setValue("Language", newLang);

    // Save Auto-start
    QSettings bootSettings("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run", QSettings::NativeFormat);
    if (ui->checkBoxAutoStart->isChecked()) {
        const QString appPath = resolveAutoStartExecutablePath();
        bootSettings.setValue("ClipboardAssistant", "\"" + appPath + "\"");
    } else {
        bootSettings.remove("ClipboardAssistant");
    }

    // Save Module Global Parameters
    for (IClipboardModule* module : m_modules) {
        if (!m_paramWidgets.contains(module)) continue;
        
        settings.beginGroup("Modules/" + module->id() + "/Global");
        const auto& widgets = m_paramWidgets[module];
        const auto& defs = m_paramDefs[module];

        for (const auto& def : defs) {
            QWidget* widget = widgets.value(def.id);
            if (!widget) continue;

            QVariant val;
            switch (def.type) {
            case ParameterType::String:
            case ParameterType::Password:
                val = qobject_cast<QLineEdit*>(widget)->text(); break;
            case ParameterType::Text:
                val = qobject_cast<QTextEdit*>(widget)->toPlainText(); break;
            case ParameterType::Bool:
                val = qobject_cast<QCheckBox*>(widget)->isChecked(); break;
            case ParameterType::Choice:
                val = qobject_cast<QComboBox*>(widget)->currentText(); break;
            case ParameterType::Number:
                val = qobject_cast<QSpinBox*>(widget)->value(); break;
            case ParameterType::Decimal:
                val = qobject_cast<QDoubleSpinBox*>(widget)->value(); break;
            }
            settings.setValue(def.id, val);
        }
        settings.endGroup();
    }

    if (oldLang != newLang) {
        if (QMessageBox::question(this, tr("Restart Required"),
            tr("Language changed. Do you want to restart the application now to apply changes?")) == QMessageBox::Yes) {
            QProcess::startDetached(QCoreApplication::applicationFilePath(), QCoreApplication::arguments());
            QCoreApplication::quit();
        }
    }

    QDialog::accept();
}
