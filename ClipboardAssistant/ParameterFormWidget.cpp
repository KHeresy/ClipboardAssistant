#include "ParameterFormWidget.h"
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTextEdit>
#include <QToolButton>
#include <QVBoxLayout>

ParameterFormWidget::ParameterFormWidget(QWidget* parent)
    : QWidget(parent)
{
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
}

void ParameterFormWidget::clear()
{
    m_defs.clear();
    m_widgets.clear();

    QLayout* root = layout();
    if (!root) return;
    while (QLayoutItem* item = root->takeAt(0)) {
        if (QWidget* w = item->widget()) {
            w->deleteLater();
        } else if (QLayout* childLayout = item->layout()) {
            while (QLayoutItem* sub = childLayout->takeAt(0)) {
                if (QWidget* sw = sub->widget()) {
                    sw->deleteLater();
                }
                delete sub;
            }
        }
        delete item;
    }
}

void ParameterFormWidget::setParameters(const QList<ParameterDefinition>& defs, const QVariantMap& values)
{
    clear();
    m_defs = defs;

    auto* root = qobject_cast<QVBoxLayout*>(layout());
    if (!root || defs.isEmpty()) return;

    auto* form = new QFormLayout();
    auto* advancedForm = new QFormLayout();
    bool hasAdvanced = false;

    for (const auto& def : defs) {
        QWidget* widget = nullptr;
        const QVariant val = values.value(def.id, def.defaultValue);

        switch (def.type) {
        case ParameterType::String: {
            auto* e = new QLineEdit(this);
            e->setText(val.toString());
            widget = e;
            break;
        }
        case ParameterType::Password: {
            auto* e = new QLineEdit(this);
            e->setEchoMode(QLineEdit::Password);
            e->setText(val.toString());
            widget = e;
            break;
        }
        case ParameterType::Text: {
            auto* e = new QTextEdit(this);
            e->setPlainText(val.toString());
            e->setMaximumHeight(80);
            widget = e;
            break;
        }
        case ParameterType::Bool: {
            auto* c = new QCheckBox(this);
            c->setChecked(val.toBool());
            widget = c;
            break;
        }
        case ParameterType::Choice: {
            auto* c = new QComboBox(this);
            const bool hasSeparateValues = !def.optionValues.isEmpty() && def.optionValues.size() == def.options.size();
            if (hasSeparateValues) {
                for (int i = 0; i < def.options.size(); ++i) {
                    c->addItem(def.options[i], def.optionValues[i]);
                }
                const QString target = val.toString();
                int idx = c->findData(target);
                if (idx < 0) {
                    idx = c->findText(target);
                }
                if (idx >= 0) {
                    c->setCurrentIndex(idx);
                }
            } else {
                c->addItems(def.options);
                c->setCurrentText(val.toString());
            }
            widget = c;
            break;
        }
        case ParameterType::Number: {
            auto* s = new QSpinBox(this);
            s->setRange(def.minimumValue.isValid() ? def.minimumValue.toInt() : -999999,
                        def.maximumValue.isValid() ? def.maximumValue.toInt() : 999999);
            s->setSingleStep(def.stepValue.isValid() ? qMax(1, def.stepValue.toInt()) : 1);
            s->setValue(val.toInt());
            widget = s;
            break;
        }
        case ParameterType::Decimal: {
            auto* s = new QDoubleSpinBox(this);
            s->setRange(def.minimumValue.isValid() ? def.minimumValue.toDouble() : -999999.0,
                        def.maximumValue.isValid() ? def.maximumValue.toDouble() : 999999.0);
            s->setDecimals(def.decimals);
            s->setSingleStep(def.stepValue.isValid() ? def.stepValue.toDouble() : 0.1);
            s->setValue(val.toDouble());
            widget = s;
            break;
        }
        case ParameterType::File:
        case ParameterType::Directory: {
            auto* container = new QWidget(this);
            auto* h = new QHBoxLayout(container);
            h->setContentsMargins(0, 0, 0, 0);
            auto* e = new QLineEdit(container);
            e->setText(val.toString());
            e->setObjectName("PathEdit");
            auto* b = new QPushButton("...", container);
            b->setFixedWidth(30);
            h->addWidget(e);
            h->addWidget(b);
            connect(b, &QPushButton::clicked, this, [this, e, def]() {
                const QString p = (def.type == ParameterType::File)
                    ? QFileDialog::getOpenFileName(this, tr("Select File"), e->text())
                    : QFileDialog::getExistingDirectory(this, tr("Select Directory"), e->text());
                if (!p.isEmpty()) {
                    e->setText(QDir::toNativeSeparators(p));
                }
            });
            widget = container;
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
            m_widgets.insert(def.id, widget);
        }
    }

    root->addLayout(form);
    if (hasAdvanced) {
        auto* toggle = new QToolButton(this);
        toggle->setText(tr("Advanced Settings"));
        toggle->setCheckable(true);
        toggle->setChecked(false);
        toggle->setToolButtonStyle(Qt::ToolButtonTextOnly);

        auto* advancedWidget = new QWidget(this);
        advancedWidget->setVisible(false);
        auto* advancedLayout = new QVBoxLayout(advancedWidget);
        advancedLayout->setContentsMargins(0, 0, 0, 0);
        advancedLayout->addLayout(advancedForm);

        connect(toggle, &QToolButton::toggled, advancedWidget, &QWidget::setVisible);
        root->addWidget(toggle);
        root->addWidget(advancedWidget);
    }
}

QVariantMap ParameterFormWidget::values() const
{
    QVariantMap result;
    for (const auto& def : m_defs) {
        QWidget* widget = m_widgets.value(def.id);
        if (!widget) continue;

        QVariant val;
        switch (def.type) {
        case ParameterType::String:
        case ParameterType::Password:
            if (auto* e = qobject_cast<QLineEdit*>(widget)) val = e->text();
            break;
        case ParameterType::Text:
            if (auto* e = qobject_cast<QTextEdit*>(widget)) val = e->toPlainText();
            break;
        case ParameterType::Bool:
            if (auto* c = qobject_cast<QCheckBox*>(widget)) val = c->isChecked();
            break;
        case ParameterType::Choice:
            if (auto* c = qobject_cast<QComboBox*>(widget)) {
                const QVariant dataVal = c->currentData();
                if (dataVal.isValid() && !dataVal.toString().isEmpty()) {
                    val = dataVal.toString();
                } else {
                    val = c->currentText();
                }
            }
            break;
        case ParameterType::Number:
            if (auto* s = qobject_cast<QSpinBox*>(widget)) val = s->value();
            break;
        case ParameterType::Decimal:
            if (auto* s = qobject_cast<QDoubleSpinBox*>(widget)) val = s->value();
            break;
        case ParameterType::File:
        case ParameterType::Directory:
            if (auto* e = widget->findChild<QLineEdit*>("PathEdit")) val = e->text();
            break;
        }
        result.insert(def.id, val);
    }
    return result;
}

