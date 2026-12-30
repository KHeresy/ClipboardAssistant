#include "OpenAIAssistant.h"
#include "../Common/Version.h"
#include "../Common/AiAccountStore.h"
#include "OpenAISettings.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QUrl>
#include <QNetworkRequest>
#include <QBuffer>
#include <QMimeData>
#include <QImage>
#include <QSettings>
#include <QInputDialog>
#include <QApplication>
#include <QCoreApplication>
#include <memory>

namespace {
QString normalizeAuthMode(const QString& value)
{
    return value.trimmed().compare("api-key", Qt::CaseInsensitive) == 0 ? "api-key" : "Bearer";
}

bool isChatApiType(const QString& value)
{
    const QString v = value.trimmed().toLower();
    if (v.contains("completion") || v.contains("legacy")) return false;
    return true;
}

QUrl buildRequestUrl(QString urlStr, QString suffix, const QString& apiType, bool isAzure)
{
    if (urlStr.endsWith('/')) urlStr.chop(1);
    if (suffix.trimmed().isEmpty()) suffix = (isChatApiType(apiType) ? "/chat/completions" : "/completions");
    if (!suffix.startsWith('/')) suffix = "/" + suffix;

    if (!isAzure) return QUrl(urlStr + suffix);

    QUrl url(urlStr);
    if (!url.isValid()) return QUrl(urlStr);

    QString path = url.path();
    const bool hasEndpoint = path.contains("/chat/completions", Qt::CaseInsensitive)
        || path.contains("/completions", Qt::CaseInsensitive);

    if (!hasEndpoint) {
        if (path.endsWith('/')) path.chop(1);
        url.setPath(path + suffix);
    }

    return url;
}
}

OpenAIAssistant::OpenAIAssistant()
{
    m_networkManager = new QNetworkAccessManager(this);
}

QString OpenAIAssistant::id() const { return "kheresy.OpenAIAssistant"; }

QString OpenAIAssistant::name() const { return tr("OpenAI Assistant"); }
QString OpenAIAssistant::version() const { return QStringLiteral(CLIPBOARD_ASSISTANT_VERSION_STR); }

void OpenAIAssistant::showConfiguration(QWidget* parent) {
    OpenAISettings(m_hostContext, parent).exec();
}

QList<ParameterDefinition> OpenAIAssistant::actionParameterDefinitions() const {
    return {
        AiAccountStore::buildAccountParameterDefinition(
            m_hostContext,
            "OpenAI/Accounts",
            QCoreApplication::translate("OpenAIAssistant", "Default (Not Configured)"),
            QCoreApplication::translate("OpenAIAssistant", "Account"),
            QCoreApplication::translate("OpenAIAssistant", "Select which OpenAI account to use")),
        {"Prompt", QCoreApplication::translate("OpenAIAssistant", "System Prompt"), ParameterType::Text, "", {}, QCoreApplication::translate("OpenAIAssistant", "The prompt to send to the AI")},
        {"PromptMode", QCoreApplication::translate("OpenAIAssistant", "Prompt Mode"), ParameterType::Choice, "Override", {"Override", "Append"}, QCoreApplication::translate("OpenAIAssistant", "Choose whether to override or append to account default prompt")},
        {"MaxTokens", QCoreApplication::translate("OpenAIAssistant", "Max Tokens"), ParameterType::Number, 0, {}, QCoreApplication::translate("OpenAIAssistant", "Maximum tokens to generate (0 for model default)"), 0.0, 128000.0, 1.0, 0, true},
        {"OverrideModel", QCoreApplication::translate("OpenAIAssistant", "Override Model"), ParameterType::String, "", {}, QCoreApplication::translate("OpenAIAssistant", "Leave empty to use account default model"), {}, {}, {}, 4, true},
        {"Temperature", QCoreApplication::translate("OpenAIAssistant", "Temperature"), ParameterType::Decimal, 1.0, {}, QCoreApplication::translate("OpenAIAssistant", "What sampling temperature to use (0 to 2)"), 0.0, 2.0, 0.1, 2, true},
        {"TopP", QCoreApplication::translate("OpenAIAssistant", "Top P"), ParameterType::Decimal, 1.0, {}, QCoreApplication::translate("OpenAIAssistant", "Nucleus sampling probability (0 to 1)"), 0.0, 1.0, 0.05, 2, true},
        {"FrequencyPenalty", QCoreApplication::translate("OpenAIAssistant", "Frequency Penalty"), ParameterType::Decimal, 0.0, {}, QCoreApplication::translate("OpenAIAssistant", "Penalize new tokens based on their existing frequency in the text (-2.0 to 2.0)"), -2.0, 2.0, 0.1, 2, true},
        {"PresencePenalty", QCoreApplication::translate("OpenAIAssistant", "Presence Penalty"), ParameterType::Decimal, 0.0, {}, QCoreApplication::translate("OpenAIAssistant", "Penalize new tokens based on whether they appear in the text so far (-2.0 to 2.0)"), -2.0, 2.0, 0.1, 2, true},
        {"ReasoningEffort", QCoreApplication::translate("OpenAIAssistant", "Reasoning Effort"), ParameterType::Choice, "medium", {"low", "medium", "high"}, QCoreApplication::translate("OpenAIAssistant", "For reasoning models (o1/o3), sets how much effort to spend on thinking"), {}, {}, {}, 4, true},
        {"ResponseFormat", QCoreApplication::translate("OpenAIAssistant", "Response Format"), ParameterType::Choice, "Text", {"Text", "JSON Object"}, QCoreApplication::translate("OpenAIAssistant", "The format that the model must output"), {}, {}, {}, 4, true},
        {"RawJsonParams", QCoreApplication::translate("OpenAIAssistant", "Raw JSON Params"), ParameterType::Text, "", {}, QCoreApplication::translate("OpenAIAssistant", "Optional raw JSON parameters to merge into the request body"), {}, {}, {}, 4, true}
    };
}

QList<ParameterDefinition> OpenAIAssistant::globalParameterDefinitions() const {
    // We use the internal account management instead of global host-managed params
    return {};
}

QList<ModuleActionTemplate> OpenAIAssistant::actionTemplates() const {
    QList<ModuleActionTemplate> list;
    list.append({"summarize", QCoreApplication::translate("OpenAIAssistant", "Summarize"), {{"Prompt", "Summarize text:"}}});
    return list;
}

void OpenAIAssistant::abort() {
    if (m_currentReply) {
        m_currentReply->disconnect();
        m_currentReply->abort();
        m_currentReply->deleteLater();
        m_currentReply = nullptr;
    }
}

void OpenAIAssistant::process(const QMimeData* data, const QVariantMap& actionParams, const QVariantMap& globalParams, IModuleCallback* callback) {
    abort();

    const QString targetAccount = actionParams.value("Account").toString();
    QString prompt = actionParams.value("Prompt").toString();
    const QString promptMode = actionParams.value("PromptMode").toString();

    const AiAccountDefaults defaults{
        "gpt-3.5-turbo",
        "https://api.openai.com/v1",
        "",
        "You are a helpful assistant.",
        "Chat",
        "Bearer"
    };

    QString resolveError;
    const auto accountOpt = AiAccountStore::resolveAccountForExecution(
        m_hostContext,
        "OpenAI/Accounts",
        defaults,
        targetAccount,
        QCoreApplication::translate("OpenAIAssistant", "Account not found or not configured. Please check Module Settings."),
        QCoreApplication::translate("OpenAIAssistant", "Select OpenAI Account"),
        QCoreApplication::translate("OpenAIAssistant", "Account '%1' not found. Please select an account:"),
        QCoreApplication::translate("OpenAIAssistant", "No account selected."),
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
    const QString apiType = account.apiType;
    const QString authMode = normalizeAuthMode(account.authMode);
    const QString accountSystemPrompt = account.systemPrompt;
    const bool isAz = account.isAzure;

    prompt = AiAccountStore::mergeSystemPrompt(accountSystemPrompt, prompt, promptMode);

    // Override model if specified in action
    QString overrideModel = actionParams.value("OverrideModel").toString();
    if (!overrideModel.isEmpty()) model = overrideModel;

    if (key.isEmpty()) { callback->onError(QCoreApplication::translate("OpenAIAssistant", "API Key is empty for the selected account.")); return; }

    const QString inputText = (data->hasText() ? data->text() : QString());
    const QList<QImage> images = AiAccountStore::extractImagesFromMimeData(data);
    QJsonArray content;
    if (!inputText.isEmpty()) {
        QJsonObject o; o["type"] = "text"; o["text"] = inputText; content.append(o);
    }
    for (const QImage& img : images) {
        QByteArray ba; QBuffer buf(&ba); buf.open(QIODevice::WriteOnly); img.save(&buf, "PNG");
        QJsonObject o; o["type"] = "image_url";
        QJsonObject u; u["url"] = "data:image/png;base64," + QString::fromLatin1(ba.toBase64());
        o["image_url"] = u; content.append(o);
    }

    if (content.isEmpty()) { callback->onError(QCoreApplication::translate("OpenAIAssistant", "No content to process")); return; }

    const bool hasImage = !images.isEmpty();

    QJsonArray msgs;
    QJsonObject sys; sys["role"] = "system"; sys["content"] = prompt; msgs.append(sys);
    QJsonObject usr; usr["role"] = "user";
    if (hasImage) usr["content"] = content;
    else usr["content"] = inputText;
    msgs.append(usr);

    const bool chatApi = isChatApiType(apiType);

    QJsonObject json; json["model"]=model; json["stream"]=true;

    if (chatApi) {
        json["messages"] = msgs;
        if (actionParams.value("ResponseFormat").toString() == "JSON Object") {
            QJsonObject fmt; fmt["type"] = "json_object"; json["response_format"] = fmt;
        }
    } else {
        QString fullPrompt = prompt + "\n\n";
        if (data->hasText()) fullPrompt += data->text();
        json["prompt"] = fullPrompt;
    }
    
    int maxTokens = actionParams.value("MaxTokens").toInt();
    if (maxTokens > 0) {
        if (chatApi) json["max_tokens"] = maxTokens;
        else json["max_tokens"] = maxTokens;
    }
    
    const bool isGeminiCompat = urlStr.contains("generativelanguage.googleapis.com", Qt::CaseInsensitive);

    if (actionParams.contains("Temperature")) json["temperature"] = actionParams.value("Temperature").toDouble();
    if (actionParams.contains("TopP")) json["top_p"] = actionParams.value("TopP").toDouble();
    if (!isGeminiCompat && actionParams.contains("FrequencyPenalty")) json["frequency_penalty"] = actionParams.value("FrequencyPenalty").toDouble();
    if (!isGeminiCompat && actionParams.contains("PresencePenalty")) json["presence_penalty"] = actionParams.value("PresencePenalty").toDouble();
    
    if (actionParams.contains("ReasoningEffort") && (model.contains("o1") || model.contains("o3") || model.contains("gpt-5.4") || model.contains("o5"))) {
        json["reasoning_effort"] = actionParams.value("ReasoningEffort").toString();
    }

    QString rawJson = actionParams.value("RawJsonParams").toString().trimmed();
    if (!rawJson.isEmpty()) {
        QJsonDocument doc = QJsonDocument::fromJson(rawJson.toUtf8());
        if (doc.isObject()) {
            QJsonObject rawObj = doc.object();
            for (auto it = rawObj.begin(); it != rawObj.end(); ++it) json[it.key()] = it.value();
        }
    }
    
    QUrl url = buildRequestUrl(urlStr, suffix, apiType, isAz);

    QNetworkRequest req(url);
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    if (authMode == "api-key") req.setRawHeader("api-key", key.toUtf8()); 
    else req.setRawHeader("Authorization", "Bearer " + key.toUtf8());

    m_currentReply = m_networkManager->post(req, QJsonDocument(json).toJson());

    QNetworkReply* reply = m_currentReply;
    auto buf = std::make_shared<QByteArray>();

    connect(reply, &QNetworkReply::readyRead, [reply, callback, buf, apiType]() {
        const bool chatApi = isChatApiType(apiType);
        while(reply->canReadLine()) {
            QByteArray line = reply->readLine().trimmed();
            if (line.startsWith("data: ")) {
                QByteArray d = line.mid(6); if (d == "[DONE]") continue;
                QJsonDocument doc = QJsonDocument::fromJson(d);
                if (doc.isObject()) {
                    QJsonArray choices = doc.object()["choices"].toArray();
                    if (!choices.isEmpty()) {
                        QJsonObject choice = choices[0].toObject();
                        QString text;
                        if (chatApi) text = choice["delta"].toObject()["content"].toString();
                        else text = choice["text"].toString();
                        
                        if (!text.isEmpty()) callback->onTextData(text, false);
                        if (choice["finish_reason"].toString() == "length") {
                            callback->onError(QCoreApplication::translate("OpenAIAssistant", "\n\n[Warning: Message truncated due to Max Tokens limit.]"));
                        }
                    }
                }
            } else buf->append(line);
        }
    });

    connect(reply, &QNetworkReply::finished, [this, reply, callback, buf, apiType]() {
        const bool chatApi = isChatApiType(apiType);
        if (m_currentReply == reply) m_currentReply = nullptr;
        reply->disconnect();
        if (reply->error() != QNetworkReply::NoError && reply->error() != QNetworkReply::OperationCanceledError) {
            callback->onError(reply->errorString() + "\n" + QString::fromUtf8(*buf));
        } else {
            if (!buf->isEmpty()) {
                QJsonDocument doc = QJsonDocument::fromJson(*buf);
                QJsonArray choices = doc.object()["choices"].toArray();
                if (!choices.isEmpty()) {
                    if (chatApi) callback->onTextData(choices[0].toObject()["message"].toObject()["content"].toString(), true);
                    else callback->onTextData(choices[0].toObject()["text"].toString(), true);
                }
            }
            callback->onTextData("", true); 
            callback->onFinished();
        }
        reply->deleteLater();
    });
}