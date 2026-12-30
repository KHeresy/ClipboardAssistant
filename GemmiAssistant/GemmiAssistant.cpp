#include "GemmiAssistant.h"
#include "../Common/Version.h"
#include "../Common/AiAccountStore.h"
#include "GemmiSettings.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkRequest>
#include <QBuffer>
#include <QMimeData>
#include <QImage>
#include <QInputDialog>
#include <QApplication>
#include <QCoreApplication>
#include <QSettings>
#include <QUrlQuery>

namespace {
QString normalizeAuthMode(const QString& value)
{
    return value.trimmed().compare("api-key", Qt::CaseInsensitive) == 0 ? "api-key" : "Bearer";
}

QUrl buildGeminiUrl(QString baseUrl, QString suffix, const QString& model, const QString& key, const QString& authMode)
{
    if (baseUrl.endsWith('/')) baseUrl.chop(1);
    if (suffix.isEmpty()) suffix = "/models/{model}:generateContent";
    if (!suffix.startsWith('/')) suffix = "/" + suffix;
    suffix.replace("{model}", model);

    QUrl url(baseUrl + suffix);
    if (authMode == "api-key") {
        QUrlQuery query(url);
        if (!query.hasQueryItem("key")) query.addQueryItem("key", key);
        url.setQuery(query);
    }
    return url;
}
}

GemmiAssistant::GemmiAssistant()
{
    m_networkManager = new QNetworkAccessManager(this);
}

QString GemmiAssistant::id() const { return "kheresy.GemmiAssistant"; }
QString GemmiAssistant::name() const { return tr("Gemmi Assistant"); }
QString GemmiAssistant::version() const { return QStringLiteral(CLIPBOARD_ASSISTANT_VERSION_STR); }

void GemmiAssistant::showConfiguration(QWidget* parent)
{
    GemmiSettings(m_hostContext, parent).exec();
}

QList<ParameterDefinition> GemmiAssistant::actionParameterDefinitions() const
{
    return {
        AiAccountStore::buildAccountParameterDefinition(
            m_hostContext,
            "Gemmi/Accounts",
            QCoreApplication::translate("GemmiAssistant", "Default (Not Configured)"),
            QCoreApplication::translate("GemmiAssistant", "Account"),
            QCoreApplication::translate("GemmiAssistant", "Select which Gemmi account to use")),
        {"Prompt", QCoreApplication::translate("GemmiAssistant", "System Prompt"), ParameterType::Text, "", {}, QCoreApplication::translate("GemmiAssistant", "The prompt to send to the AI")},
        {"PromptMode", QCoreApplication::translate("GemmiAssistant", "Prompt Mode"), ParameterType::Choice, "Override", {"Override", "Append"}, QCoreApplication::translate("GemmiAssistant", "Choose whether to override or append to account default prompt")},
        {"MaxTokens", QCoreApplication::translate("GemmiAssistant", "Max Tokens"), ParameterType::Number, 0, {}, QCoreApplication::translate("GemmiAssistant", "Maximum tokens to generate (0 for model default)"), 0.0, 128000.0, 1.0, 0, true},
        {"OverrideModel", QCoreApplication::translate("GemmiAssistant", "Override Model"), ParameterType::String, "", {}, QCoreApplication::translate("GemmiAssistant", "Leave empty to use account default model"), {}, {}, {}, 4, true},
        {"Temperature", QCoreApplication::translate("GemmiAssistant", "Temperature"), ParameterType::Decimal, 1.0, {}, QCoreApplication::translate("GemmiAssistant", "What sampling temperature to use"), 0.0, 2.0, 0.1, 2, true},
        {"TopP", QCoreApplication::translate("GemmiAssistant", "Top P"), ParameterType::Decimal, 1.0, {}, QCoreApplication::translate("GemmiAssistant", "Nucleus sampling probability"), 0.0, 1.0, 0.05, 2, true},
        {"RawJsonParams", QCoreApplication::translate("GemmiAssistant", "Raw JSON Params"), ParameterType::Text, "", {}, QCoreApplication::translate("GemmiAssistant", "Optional raw JSON parameters to merge into the request body"), {}, {}, {}, 4, true}
    };
}

QList<ParameterDefinition> GemmiAssistant::globalParameterDefinitions() const
{
    return {};
}

QList<ModuleActionTemplate> GemmiAssistant::actionTemplates() const
{
    return { {"summarize", QCoreApplication::translate("GemmiAssistant", "Summarize"), {{"Prompt", "Summarize text:"}}} };
}

void GemmiAssistant::abort()
{
    if (!m_currentReply) return;
    m_currentReply->disconnect();
    m_currentReply->abort();
    m_currentReply->deleteLater();
    m_currentReply = nullptr;
}

void GemmiAssistant::process(const QMimeData* data, const QVariantMap& actionParams, const QVariantMap& globalParams, IModuleCallback* callback)
{
    Q_UNUSED(globalParams);
    abort();

    const QString targetAccount = actionParams.value("Account").toString();
    QString prompt = actionParams.value("Prompt").toString();
    const QString promptMode = actionParams.value("PromptMode").toString();

    const AiAccountDefaults defaults{
        "gemini-2.0-flash",
        "https://generativelanguage.googleapis.com/v1beta",
        "/models/{model}:generateContent",
        "You are a helpful assistant.",
        "Chat",
        "api-key"
    };

    QString resolveError;
    const auto accountOpt = AiAccountStore::resolveAccountForExecution(
        m_hostContext,
        "Gemmi/Accounts",
        defaults,
        targetAccount,
        QCoreApplication::translate("GemmiAssistant", "Account not found or not configured. Please check Module Settings."),
        QCoreApplication::translate("GemmiAssistant", "Select Gemmi Account"),
        QCoreApplication::translate("GemmiAssistant", "Account '%1' not found. Please select an account:"),
        QCoreApplication::translate("GemmiAssistant", "No account selected."),
        resolveError);
    if (!accountOpt) {
        callback->onError(resolveError);
        return;
    }

    const AiAccountConfig& account = *accountOpt;
    const QString key = account.apiKey;
    QString model = account.model;
    const QString urlStr = account.baseUrl;
    const QString suffix = account.customSuffix;
    const QString authMode = normalizeAuthMode(account.authMode);
    const QString accountSystemPrompt = account.systemPrompt;

    prompt = AiAccountStore::mergeSystemPrompt(accountSystemPrompt, prompt, promptMode);

    const QString overrideModel = actionParams.value("OverrideModel").toString().trimmed();
    if (!overrideModel.isEmpty()) model = overrideModel;

    if (key.isEmpty()) {
        callback->onError(QCoreApplication::translate("GemmiAssistant", "API Key is empty for the selected account."));
        return;
    }
    if (model.isEmpty()) {
        callback->onError(QCoreApplication::translate("GemmiAssistant", "Model is empty for the selected account."));
        return;
    }

    const QString inputText = (data->hasText() ? data->text() : QString());
    const QList<QImage> images = AiAccountStore::extractImagesFromMimeData(data);
    QJsonArray parts;
    if (!inputText.isEmpty()) {
        QJsonObject textPart;
        textPart["text"] = inputText;
        parts.append(textPart);
    }

    for (const QImage& img : images) {
        QByteArray ba;
        QBuffer buf(&ba);
        buf.open(QIODevice::WriteOnly);
        img.save(&buf, "PNG");

        QJsonObject part;
        QJsonObject inlineData;
        inlineData["mime_type"] = "image/png";
        inlineData["data"] = QString::fromLatin1(ba.toBase64());
        part["inline_data"] = inlineData;
        parts.append(part);
    }

    if (parts.isEmpty()) {
        callback->onError(QCoreApplication::translate("GemmiAssistant", "No content to process"));
        return;
    }

    QJsonObject json;
    QJsonObject userContent;
    userContent["role"] = "user";
    userContent["parts"] = parts;
    QJsonArray contents;
    contents.append(userContent);
    json["contents"] = contents;

    if (!prompt.isEmpty()) {
        QJsonObject systemInstruction;
        QJsonArray systemParts;
        QJsonObject systemText;
        systemText["text"] = prompt;
        systemParts.append(systemText);
        systemInstruction["parts"] = systemParts;
        json["system_instruction"] = systemInstruction;
    }

    const int maxTokens = actionParams.value("MaxTokens").toInt();
    QJsonObject generationConfig;
    if (maxTokens > 0) generationConfig["maxOutputTokens"] = maxTokens;
    if (actionParams.contains("Temperature")) generationConfig["temperature"] = actionParams.value("Temperature").toDouble();
    if (actionParams.contains("TopP")) generationConfig["topP"] = actionParams.value("TopP").toDouble();
    if (!generationConfig.isEmpty()) json["generationConfig"] = generationConfig;

    const QString rawJson = actionParams.value("RawJsonParams").toString().trimmed();
    if (!rawJson.isEmpty()) {
        const QJsonDocument rawDoc = QJsonDocument::fromJson(rawJson.toUtf8());
        if (rawDoc.isObject()) {
            const QJsonObject rawObj = rawDoc.object();
            for (auto it = rawObj.begin(); it != rawObj.end(); ++it) json[it.key()] = it.value();
        }
    }

    const QUrl url = buildGeminiUrl(urlStr, suffix, model, key, authMode);
    QNetworkRequest req(url);
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    if (authMode == "api-key") req.setRawHeader("x-goog-api-key", key.toUtf8());
    else req.setRawHeader("Authorization", "Bearer " + key.toUtf8());

    m_currentReply = m_networkManager->post(req, QJsonDocument(json).toJson());
    QNetworkReply* reply = m_currentReply;

    connect(reply, &QNetworkReply::finished, [this, reply, callback]() {
        if (m_currentReply == reply) m_currentReply = nullptr;
        reply->disconnect();

        const QByteArray body = reply->readAll();
        if (reply->error() != QNetworkReply::NoError && reply->error() != QNetworkReply::OperationCanceledError) {
            callback->onError(reply->errorString() + "\n" + QString::fromUtf8(body));
            reply->deleteLater();
            return;
        }

        const QJsonDocument doc = QJsonDocument::fromJson(body);
        QString text;
        if (doc.isObject()) {
            const QJsonArray candidates = doc.object().value("candidates").toArray();
            if (!candidates.isEmpty()) {
                const QJsonObject first = candidates.first().toObject();
                const QJsonArray responseParts = first.value("content").toObject().value("parts").toArray();
                for (const QJsonValue& v : responseParts) {
                    text += v.toObject().value("text").toString();
                }
            }
        }

        if (!text.isEmpty()) callback->onTextData(text, true);
        else callback->onTextData(QString(), true);
        callback->onFinished();
        reply->deleteLater();
    });
}
