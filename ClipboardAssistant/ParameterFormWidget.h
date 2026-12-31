#pragma once

#include <QList>
#include <QMap>
#include <QVariantMap>
#include <QWidget>
#include "../Common/IClipboardModule.h"

class ParameterFormWidget : public QWidget {
    Q_OBJECT
public:
    explicit ParameterFormWidget(QWidget* parent = nullptr);

    void setParameters(const QList<ParameterDefinition>& defs, const QVariantMap& values);
    QVariantMap values() const;
    void clear();

private:
    QList<ParameterDefinition> m_defs;
    QMap<QString, QWidget*> m_widgets;
};

