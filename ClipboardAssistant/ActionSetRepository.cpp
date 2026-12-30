#include "ActionSetRepository.h"
#include <QCoreApplication>
#include <QUuid>

namespace {
IClipboardModule* findModuleById(const QList<ModuleInfo>& modules, const QString& moduleId)
{
    for (const auto& mi : modules) {
        if (mi.module && mi.module->id() == moduleId) {
            return mi.module;
        }
    }
    return nullptr;
}
}

QList<ActionSet> ActionSetRepository::loadFromSettings(QSettings& settings)
{
    QList<ActionSet> result;
    const int size = settings.beginReadArray("Actions");
    for (int i = 0; i < size; ++i) {
        settings.setArrayIndex(i);
        ActionSet info;
        info.actionSetId = settings.value("ActionSetId").toString();
        if (info.actionSetId.isEmpty()) {
            info.actionSetId = QUuid::createUuid().toString();
        }
        info.name = settings.value("Name").toString();
        info.customShortcut = QKeySequence(settings.value("Shortcut").toString());
        info.isCustomShortcutGlobal = settings.value("IsGlobal", false).toBool();
        info.isAutoCopy = settings.value("IsAutoCopy", false).toBool();
        info.isCaptureScreen = settings.value("IsCaptureScreen", false).toBool();
        info.isCaptureCopy = settings.value("IsCaptureCopy", false).toBool();
        info.completionAction = settings.value("CompletionAction", CA_ShowResult).toInt();
        info.autoClose = settings.value("AutoClose", false).toBool();
        info.startHidden = settings.value("StartHidden", false).toBool();

        const int stepsSize = settings.beginReadArray("Steps");
        for (int j = 0; j < stepsSize; ++j) {
            settings.setArrayIndex(j);
            ModuleActionInstance step;
            step.moduleId = settings.value("Module").toString();
            if (step.moduleId.isEmpty()) {
                step.moduleId = settings.value("Plugin").toString(); // Legacy compatibility
            }
            settings.beginGroup("Params");
            for (const QString& key : settings.childKeys()) {
                step.parameters[key] = settings.value(key);
            }
            settings.endGroup();
            info.actions.append(step);
        }
        settings.endArray();
        result.append(info);
    }
    settings.endArray();
    return result;
}

void ActionSetRepository::saveToSettings(QSettings& settings, const QList<ActionSet>& actionSets)
{
    settings.remove("Actions");
    settings.beginWriteArray("Actions");
    for (int i = 0; i < actionSets.size(); ++i) {
        const ActionSet& info = actionSets[i];
        settings.setArrayIndex(i);
        settings.setValue("ActionSetId", info.actionSetId);
        settings.setValue("Name", info.name);
        settings.setValue("Shortcut", info.customShortcut.toString());
        settings.setValue("IsGlobal", info.isCustomShortcutGlobal);
        settings.setValue("IsAutoCopy", info.isAutoCopy);
        settings.setValue("IsCaptureScreen", info.isCaptureScreen);
        settings.setValue("IsCaptureCopy", info.isCaptureCopy);
        settings.setValue("CompletionAction", info.completionAction);
        settings.setValue("AutoClose", info.autoClose);
        settings.setValue("StartHidden", info.startHidden);

        settings.beginWriteArray("Steps");
        for (int j = 0; j < info.actions.size(); ++j) {
            settings.setArrayIndex(j);
            settings.setValue("Module", info.actions[j].moduleId);
            settings.beginGroup("Params");
            for (auto it = info.actions[j].parameters.cbegin(); it != info.actions[j].parameters.cend(); ++it) {
                settings.setValue(it.key(), it.value());
            }
            settings.endGroup();
        }
        settings.endArray();
    }
    settings.endArray();
}

QJsonObject ActionSetRepository::toJson(const ActionSet& info)
{
    QJsonObject obj;
    obj["Name"] = info.name;
    obj["Shortcut"] = info.customShortcut.toString();
    obj["IsGlobal"] = info.isCustomShortcutGlobal;
    obj["IsAutoCopy"] = info.isAutoCopy;
    obj["IsCaptureScreen"] = info.isCaptureScreen;
    obj["IsCaptureCopy"] = info.isCaptureCopy;
    obj["CompletionAction"] = info.completionAction;
    obj["AutoClose"] = info.autoClose;
    obj["StartHidden"] = info.startHidden;

    QJsonArray steps;
    for (const auto& step : info.actions) {
        QJsonObject sObj;
        sObj["Module"] = step.moduleId;
        sObj["Params"] = QJsonObject::fromVariantMap(step.parameters);
        steps.append(sObj);
    }
    obj["Steps"] = steps;
    return obj;
}

QJsonArray ActionSetRepository::toJsonArray(const QList<ActionSet>& actionSets)
{
    QJsonArray array;
    for (const auto& info : actionSets) {
        array.append(toJson(info));
    }
    return array;
}

QList<ActionSet> ActionSetRepository::importFromJson(const QJsonDocument& doc,
                                                     const QList<ModuleInfo>& modules,
                                                     QMap<QString, QString>& usedShortcuts,
                                                     QStringList& reports)
{
    QList<ActionSet> imported;

    auto processValue = [&](const QJsonValue& value) {
        if (!value.isObject()) {
            reports << QCoreApplication::translate("ActionSetRepository", "Skipped: Action entry is not a JSON object.");
            return;
        }

        const QJsonObject obj = value.toObject();
        if (!obj.contains("Name") || !obj["Name"].isString() || obj["Name"].toString().trimmed().isEmpty()) {
            reports << QCoreApplication::translate("ActionSetRepository", "Skipped: Missing or invalid 'Name' field.");
            return;
        }

        ActionSet info;
        info.actionSetId = QUuid::createUuid().toString();
        info.name = obj["Name"].toString().trimmed();

        const QString shortcutStr = obj.value("Shortcut").toString();
        info.customShortcut = QKeySequence(shortcutStr);
        const QString normalizedShortcut = info.customShortcut.toString(QKeySequence::PortableText);
        if (!normalizedShortcut.isEmpty()) {
            if (usedShortcuts.contains(normalizedShortcut)) {
                reports << QCoreApplication::translate("ActionSetRepository", "Action '%1': Shortcut '%2' duplicates '%3'.")
                               .arg(info.name, normalizedShortcut, usedShortcuts.value(normalizedShortcut));
            } else {
                usedShortcuts.insert(normalizedShortcut, info.name);
            }
        }

        info.isCustomShortcutGlobal = obj.value("IsGlobal").toBool();
        info.isAutoCopy = obj.value("IsAutoCopy").toBool();
        info.isCaptureScreen = obj.value("IsCaptureScreen").toBool();
        info.isCaptureCopy = obj.value("IsCaptureCopy").toBool();
        info.completionAction = obj.value("CompletionAction").toInt(CA_ShowResult);
        if (info.completionAction < CA_ShowResult || info.completionAction > CA_Paste) {
            reports << QCoreApplication::translate("ActionSetRepository", "Action '%1': Invalid 'CompletionAction' (%2), reset to Show Result.")
                           .arg(info.name).arg(info.completionAction);
            info.completionAction = CA_ShowResult;
        }
        info.autoClose = obj.value("AutoClose").toBool();
        info.startHidden = obj.value("StartHidden").toBool();

        if (!obj.contains("Steps") || !obj["Steps"].isArray()) {
            reports << QCoreApplication::translate("ActionSetRepository", "Action '%1': Missing or invalid 'Steps' array. Action skipped.")
                           .arg(info.name);
            return;
        }

        const QJsonArray steps = obj["Steps"].toArray();
        IClipboardModule* prevModule = nullptr;
        for (int i = 0; i < steps.size(); ++i) {
            if (!steps[i].isObject()) {
                reports << QCoreApplication::translate("ActionSetRepository", "Action '%1': Step %2 is not a JSON object. Step skipped.")
                               .arg(info.name).arg(i + 1);
                continue;
            }
            const QJsonObject sObj = steps[i].toObject();
            QString moduleId = sObj.value("Module").toString();
            if (moduleId.isEmpty()) {
                moduleId = sObj.value("Plugin").toString(); // Legacy compatibility
            }
            if (moduleId.isEmpty()) {
                reports << QCoreApplication::translate("ActionSetRepository", "Action '%1': Step %2 is missing 'Module' field. Step skipped.")
                               .arg(info.name).arg(i + 1);
                continue;
            }

            IClipboardModule* module = findModuleById(modules, moduleId);
            if (!module) {
                reports << QCoreApplication::translate("ActionSetRepository", "Action '%1': Module '%2' not found. Step skipped.")
                               .arg(info.name, moduleId);
                continue;
            }

            if (prevModule && (prevModule->supportedOutputs() & module->supportedInputs()) == IClipboardModule::None) {
                reports << QCoreApplication::translate("ActionSetRepository", "Action '%1': Step %2 ('%3') may be incompatible with previous step ('%4').")
                               .arg(info.name).arg(i + 1).arg(module->name(), prevModule->name());
            }

            QVariantMap validatedParams;
            if (sObj.contains("Params") && !sObj["Params"].isObject()) {
                reports << QCoreApplication::translate("ActionSetRepository", "Action '%1': Step %2 'Params' is not an object. Using defaults.")
                               .arg(info.name).arg(i + 1);
            } else {
                const QJsonObject rawParams = sObj.value("Params").toObject();
                validatedParams = rawParams.toVariantMap();
                for (const auto& def : module->actionParameterDefinitions()) {
                    if (!rawParams.contains(def.id)) continue;
                    const QJsonValue jv = rawParams.value(def.id);
                    bool validType = true;
                    switch (def.type) {
                    case ParameterType::Bool:
                        validType = jv.isBool();
                        break;
                    case ParameterType::Number:
                        validType = jv.isDouble() && (jv.toDouble() == static_cast<double>(jv.toInt()));
                        break;
                    case ParameterType::Decimal:
                        validType = jv.isDouble();
                        break;
                    case ParameterType::Choice:
                        validType = jv.isString();
                        if (validType && !def.options.isEmpty()) {
                            const QString choiceStr = jv.toString();
                            const bool inOptions = def.options.contains(choiceStr);
                            const bool inValues = def.optionValues.contains(choiceStr);
                            if (!inOptions && !inValues) {
                                reports << QCoreApplication::translate("ActionSetRepository", "Action '%1': Step %2 param '%3' value '%4' is not in allowed options.")
                                               .arg(info.name).arg(i + 1).arg(def.id, choiceStr);
                            }
                        }
                        break;
                    case ParameterType::String:
                    case ParameterType::Text:
                    case ParameterType::Password:
                    case ParameterType::File:
                    case ParameterType::Directory:
                        validType = jv.isString();
                        break;
                    }
                    if (!validType) {
                        reports << QCoreApplication::translate("ActionSetRepository", "Action '%1': Step %2 param '%3' has invalid type. Reset to default.")
                                       .arg(info.name).arg(i + 1).arg(def.id);
                        validatedParams[def.id] = def.defaultValue;
                    }
                }
            }

            ModuleActionInstance step;
            step.moduleId = moduleId;
            step.parameters = validatedParams;
            info.actions.append(step);
            prevModule = module;
        }

        if (info.actions.isEmpty()) {
            reports << QCoreApplication::translate("ActionSetRepository", "Action '%1' has no valid steps and was not imported.")
                           .arg(info.name);
        } else {
            imported.append(info);
        }
    };

    if (doc.isArray()) {
        const QJsonArray arr = doc.array();
        for (int i = 0; i < arr.size(); ++i) {
            processValue(arr[i]);
        }
    } else if (doc.isObject()) {
        const QJsonObject root = doc.object();
        if (root.contains("Actions") && root["Actions"].isArray()) {
            const QJsonArray arr = root["Actions"].toArray();
            for (int i = 0; i < arr.size(); ++i) {
                processValue(arr[i]);
            }
        } else {
            processValue(root);
        }
    } else {
        reports << QCoreApplication::translate("ActionSetRepository", "Skipped: JSON root must be an object or array.");
    }

    return imported;
}

