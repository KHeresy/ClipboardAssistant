#pragma once

#include "IClipboardModule.h"
#include <QApplication>
#include <QCoreApplication>
#include <QImage>
#include <QInputDialog>
#include <QList>
#include <QMap>
#include <QMimeData>
#include <QMimeDatabase>
#include <QSettings>
#include <QUrl>
#include <memory>
#include <optional>

struct AiAccountConfig {
    QString id;
    QString displayName;
    QString apiKey;
    QString model;
    QString baseUrl;
    QString customSuffix;
    QString systemPrompt;
    QString apiType = "Chat";
    QString authMode = "Bearer";
    bool isAzure = false;
};

struct AiAccountDefaults {
    QString model;
    QString baseUrl;
    QString customSuffix;
    QString systemPrompt = "You are a helpful assistant.";
    QString apiType = "Chat";
    QString authMode = "Bearer";
};

namespace AiAccountStore {

inline QString normalizeAuthMode(const QString& value)
{
    return value.trimmed().compare("api-key", Qt::CaseInsensitive) == 0 ? "api-key" : "Bearer";
}

inline std::unique_ptr<QSettings> openSettings(const ModuleHostContext& ctx)
{
    const QString org = !ctx.settingsOrganization.isEmpty()
        ? ctx.settingsOrganization
        : QCoreApplication::organizationName();
    const QString app = !ctx.settingsApplication.isEmpty()
        ? ctx.settingsApplication
        : QCoreApplication::applicationName();
    return std::make_unique<QSettings>(org, app);
}

inline QMap<QString, AiAccountConfig> loadAccounts(const ModuleHostContext& ctx,
                                                   const QString& groupPath,
                                                   const AiAccountDefaults& defaults)
{
    QMap<QString, AiAccountConfig> accounts;
    auto settings = openSettings(ctx);
    settings->beginGroup(groupPath);
    const QStringList ids = settings->childGroups();
    for (const QString& id : ids) {
        settings->beginGroup(id);
        AiAccountConfig acc;
        acc.id = id;
        acc.displayName = settings->value("Name").toString().trimmed();
        acc.apiKey = settings->value("Key").toString().trimmed();
        acc.model = settings->value("Model", defaults.model).toString().trimmed();
        acc.systemPrompt = settings->value("SystemPrompt", defaults.systemPrompt).toString().trimmed();
        acc.baseUrl = settings->value("Url", defaults.baseUrl).toString().trimmed();
        acc.customSuffix = settings->value("Suffix", defaults.customSuffix).toString().trimmed();
        acc.apiType = settings->value("ApiType", defaults.apiType).toString();
        acc.authMode = normalizeAuthMode(settings->value("AuthMode", defaults.authMode).toString());
        acc.isAzure = settings->value("IsAzure", false).toBool();
        accounts.insert(id, acc);
        settings->endGroup();
    }
    settings->endGroup();
    return accounts;
}

inline void saveAccounts(const ModuleHostContext& ctx,
                         const QString& groupPath,
                         const QMap<QString, AiAccountConfig>& accounts,
                         bool includeOpenAiFields)
{
    auto settings = openSettings(ctx);
    settings->remove(groupPath);
    settings->beginGroup(groupPath);
    for (auto it = accounts.cbegin(); it != accounts.cend(); ++it) {
        settings->beginGroup(it.key());
        settings->setValue("Name", it.value().displayName);
        settings->setValue("Key", it.value().apiKey);
        settings->setValue("Model", it.value().model);
        settings->setValue("SystemPrompt", it.value().systemPrompt);
        settings->setValue("Url", it.value().baseUrl);
        settings->setValue("Suffix", it.value().customSuffix);
        settings->setValue("AuthMode", normalizeAuthMode(it.value().authMode));
        if (includeOpenAiFields) {
            settings->setValue("ApiType", it.value().apiType);
            settings->setValue("IsAzure", it.value().isAzure);
        }
        settings->endGroup();
    }
    settings->endGroup();
}

inline ParameterDefinition buildAccountParameterDefinition(const ModuleHostContext& ctx,
                                                           const QString& groupPath,
                                                           const QString& notConfiguredText,
                                                           const QString& label,
                                                           const QString& description)
{
    QStringList optionNames;
    QStringList optionIds;

    auto settings = openSettings(ctx);
    settings->beginGroup(groupPath);
    for (const QString& id : settings->childGroups()) {
        const QString name = settings->value(id + "/Name").toString().trimmed();
        optionNames << (name.isEmpty() ? id : name);
        optionIds << id;
    }
    settings->endGroup();

    if (optionNames.isEmpty()) {
        optionNames << notConfiguredText;
        optionIds << QString();
    }

    ParameterDefinition def;
    def.id = "Account";
    def.name = label;
    def.type = ParameterType::Choice;
    def.defaultValue = optionIds.first().isEmpty() ? QVariant(optionNames.first()) : QVariant(optionIds.first());
    def.options = optionNames;
    def.optionValues = optionIds;
    def.description = description;
    return def;
}

inline std::optional<AiAccountConfig> resolveAccountForExecution(const ModuleHostContext& ctx,
                                                                 const QString& groupPath,
                                                                 const AiAccountDefaults& defaults,
                                                                 const QString& targetAccountOrId,
                                                                 const QString& notConfiguredError,
                                                                 const QString& selectTitle,
                                                                 const QString& selectPromptTemplate,
                                                                 const QString& noSelectionError,
                                                                 QString& errorOut)
{
    const QMap<QString, AiAccountConfig> accounts = loadAccounts(ctx, groupPath, defaults);
    if (accounts.isEmpty()) {
        errorOut = notConfiguredError;
        return std::nullopt;
    }

    // Prefer stable account ID match first.
    if (!targetAccountOrId.isEmpty() && accounts.contains(targetAccountOrId)) {
        return accounts.value(targetAccountOrId);
    }

    // Backward compatibility: match by display name.
    QStringList accountNames;
    QMap<QString, QString> nameToId;
    for (auto it = accounts.cbegin(); it != accounts.cend(); ++it) {
        const QString display = it.value().displayName.isEmpty() ? it.key() : it.value().displayName;
        if (display == targetAccountOrId) {
            return it.value();
        }
        accountNames << display;
        nameToId.insert(display, it.key());
    }

    if (accounts.size() == 1) {
        return accounts.cbegin().value();
    }

    bool ok = false;
    const QString selected = QInputDialog::getItem(
        QApplication::activeWindow(),
        selectTitle,
        selectPromptTemplate.arg(targetAccountOrId),
        accountNames,
        0,
        false,
        &ok);
    if (!ok || selected.isEmpty() || !nameToId.contains(selected)) {
        errorOut = noSelectionError;
        return std::nullopt;
    }

    return accounts.value(nameToId.value(selected));
}

inline QString mergeSystemPrompt(const QString& accountPrompt,
                                 const QString& actionPrompt,
                                 const QString& promptMode)
{
    QString result = actionPrompt;
    if (promptMode == "Append") {
        if (!accountPrompt.isEmpty() && !actionPrompt.isEmpty()) {
            result = accountPrompt + "\n" + actionPrompt;
        } else if (actionPrompt.isEmpty()) {
            result = accountPrompt;
        }
    } else if (actionPrompt.isEmpty()) {
        result = accountPrompt;
    }
    return result.isEmpty() ? QStringLiteral("You are a helpful assistant.") : result;
}

inline QList<QImage> extractImagesFromMimeData(const QMimeData* data)
{
    QList<QImage> images;
    if (!data) return images;

    if (data->hasImage()) {
        const QImage img = qvariant_cast<QImage>(data->imageData());
        if (!img.isNull()) {
            images.append(img);
        }
    }

    if (data->hasUrls()) {
        QMimeDatabase db;
        for (const QUrl& url : data->urls()) {
            const QString localPath = url.toLocalFile();
            if (localPath.isEmpty()) continue;
            if (!db.mimeTypeForFile(localPath).name().startsWith("image/")) continue;
            QImage img(localPath);
            if (!img.isNull()) {
                images.append(img);
            }
        }
    }

    return images;
}

} // namespace AiAccountStore

