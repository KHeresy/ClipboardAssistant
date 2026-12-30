#pragma once

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QList>
#include <QMap>
#include <QSettings>
#include <QStringList>
#include "ActionSet.h"

class ActionSetRepository {
public:
    static QList<ActionSet> loadFromSettings(QSettings& settings);
    static void saveToSettings(QSettings& settings, const QList<ActionSet>& actionSets);

    static QJsonObject toJson(const ActionSet& actionSet);
    static QJsonArray toJsonArray(const QList<ActionSet>& actionSets);
    static QList<ActionSet> importFromJson(const QJsonDocument& doc,
                                           const QList<ModuleInfo>& modules,
                                           QMap<QString, QString>& usedShortcuts,
                                           QStringList& reports);
};

