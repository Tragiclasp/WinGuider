#include "HttpService/AIService.h"
#include <QEventLoop>
#include <QHash>
#include <QJsonDocument>
#include <QMetaObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QThread>
#include <QTimer>
#include <QUrlQuery>
#include <memory>
#include <QtConcurrent/QtConcurrent>

// per-request stream buffer for parsing SSE-like event frames
static QHash<WinGuider::Core::HttpService::AIService::RequestId, QByteArray> s_streamBuffers;
// per-request connection storage to prevent early destruction
static QHash<WinGuider::Core::HttpService::AIService::RequestId, QPair<QMetaObject::Connection, QMetaObject::Connection>> s_connections;

namespace {
    using namespace WinGuider::Core::HttpService;

    QString extractApiMessage(const QJsonObject &obj) {
        const QStringList keys = {
            QStringLiteral("msg"),
            QStringLiteral("message"),
            QStringLiteral("error_message"),
            QStringLiteral("error")
        };

        for (const auto &key : keys) {
            if (obj.contains(key) && obj.value(key).isString()) {
                const QString value = obj.value(key).toString().trimmed();
                if (!value.isEmpty()) return value;
            }
        }

        if (obj.contains("last_error") && obj.value("last_error").isObject()) {
            return extractApiMessage(obj.value("last_error").toObject());
        }

        return {};
    }

    bool isActionableAgentMessage(const QString &message) {
        const QString normalized = message.toLower();
        return normalized.contains("token")
            || normalized.contains("auth")
            || normalized.contains("unauthorized")
            || normalized.contains("forbidden")
            || normalized.contains("permission")
            || normalized.contains("ssl")
            || normalized.contains("tls")
            || normalized.contains("certificate")
            || normalized.contains("proxy")
            || normalized.contains(QStringLiteral("配置"))
            || normalized.contains(QStringLiteral("权限"))
            || normalized.contains(QStringLiteral("密钥"))
            || normalized.contains(QStringLiteral("证书"));
    }

    void enrichAgentResponse(HttpResponse &resp) {
        const QByteArray trimmed = resp.data.trimmed();
        if (trimmed.isEmpty() || !trimmed.startsWith('{')) {
            return;
        }

        QJsonParseError parseErr;
        const QJsonDocument doc = QJsonDocument::fromJson(trimmed, &parseErr);
        if (parseErr.error != QJsonParseError::NoError || !doc.isObject()) {
            if (!resp.hasError()) {
                resp.errorCategory = ErrorCategory::InvalidResponse;
                resp.handlingAction = ErrorHandlingAction::InlineNotice;
                resp.userMessage = QStringLiteral("The agent service returned an invalid response.");
            }
            return;
        }

        const QJsonObject obj = doc.object();
        const int code = obj.value("code").toInt(0);
        const QString apiMessage = extractApiMessage(obj);

        if (code != 0) {
            resp.errorCategory = ErrorCategory::ApiBusiness;
            if (resp.handlingAction == ErrorHandlingAction::None) {
                resp.handlingAction = isActionableAgentMessage(apiMessage)
                    ? ErrorHandlingAction::DialogRequired
                    : ErrorHandlingAction::InlineNotice;
            }
            resp.userMessage = apiMessage.isEmpty()
                ? QStringLiteral("The agent service returned an error.")
                : apiMessage;
        } else if (resp.userMessage.isEmpty() && !apiMessage.isEmpty() && resp.hasError()) {
            resp.userMessage = apiMessage;
        }
    }

    HttpResponse getWithHeadersSync(const QUrl &url,
                                    const QHash<QByteArray, QByteArray> &headers,
                                    const int timeoutMs) {
        HttpResponse resp;

        QNetworkAccessManager manager;
        QNetworkRequest request(url);
        request.setRawHeader("Accept", "application/json");
        for (auto it = headers.constBegin(); it != headers.constEnd(); ++it) {
            request.setRawHeader(it.key(), it.value());
        }

        QNetworkReply *reply = manager.get(request);
        QByteArray bufferedData;
        QObject::connect(reply, &QNetworkReply::readyRead, [&]() {
            bufferedData.append(reply->readAll());
        });

        QEventLoop loop;
        QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);

        QTimer timer;
        timer.setSingleShot(true);
        QObject::connect(&timer, &QTimer::timeout, [&]() {
            reply->abort();
            loop.quit();
        });
        timer.start(timeoutMs);

        loop.exec();

        resp.statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        resp.networkError = reply->error();
        resp.errorString = reply->errorString();
        resp.data = bufferedData;
        resp.data.append(reply->readAll());
        if (resp.networkError != QNetworkReply::NoError && resp.userMessage.isEmpty()) {
            resp.errorCategory = ErrorCategory::Network;
            resp.handlingAction = ErrorHandlingAction::InlineNotice;
            resp.userMessage = reply->errorString();
        }

        reply->deleteLater();
        enrichAgentResponse(resp);
        return resp;
    }

    QJsonObject extractDataObject(const HttpResponse &resp) {
        QJsonParseError parseError;
        const QJsonDocument document = QJsonDocument::fromJson(resp.data, &parseError);
        if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
            return {};
        }
        return document.object().value(QStringLiteral("data")).toObject();
    }

    QString extractTextValue(const QJsonValue &value, int depth = 0) {
        if (depth > 6 || value.isUndefined() || value.isNull()) {
            return {};
        }

        if (value.isString()) {
            const QString text = value.toString().trimmed();
            if ((text.startsWith('{') && text.endsWith('}')) || (text.startsWith('[') && text.endsWith(']'))) {
                QJsonParseError parseError;
                const QJsonDocument nestedDocument = QJsonDocument::fromJson(text.toUtf8(), &parseError);
                if (parseError.error == QJsonParseError::NoError) {
                    if (nestedDocument.isObject()) {
                        return extractTextValue(nestedDocument.object(), depth + 1);
                    }
                    if (nestedDocument.isArray()) {
                        return extractTextValue(nestedDocument.array(), depth + 1);
                    }
                }
            }
            return text;
        }

        if (value.isArray()) {
            QStringList parts;
            for (const QJsonValue &item : value.toArray()) {
                const QString extracted = extractTextValue(item, depth + 1).trimmed();
                if (!extracted.isEmpty() && !parts.contains(extracted)) {
                    parts << extracted;
                }
            }
            return parts.join(QStringLiteral("\n"));
        }

        if (value.isObject()) {
            const QJsonObject object = value.toObject();
            const QString msgType = object.value(QStringLiteral("msg_type")).toString().trimmed().toLower();
            if (msgType == QStringLiteral("knowledge_recall")
                || msgType == QStringLiteral("tool_response")
                || msgType == QStringLiteral("workflow")
                || msgType == QStringLiteral("verbose")) {
                return {};
            }

            const QStringList preferredKeys = {
                QStringLiteral("content"),
                QStringLiteral("text"),
                QStringLiteral("answer"),
                QStringLiteral("output"),
                QStringLiteral("data")
            };
            for (const QString &key : preferredKeys) {
                if (!object.contains(key)) {
                    continue;
                }
                const QString extracted = extractTextValue(object.value(key), depth + 1).trimmed();
                if (!extracted.isEmpty()) {
                    return extracted;
                }
            }
        }

        return {};
    }

    QString extractAssistantAnswerText(const HttpResponse &resp, const QString &chatId) {
        QJsonParseError parseError;
        const QJsonDocument document = QJsonDocument::fromJson(resp.data, &parseError);
        if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
            return {};
        }

        QString bestText;
        const QJsonArray messageArray = document.object().value(QStringLiteral("data")).toArray();
        for (const QJsonValue &value : messageArray) {
            if (!value.isObject()) {
                continue;
            }

            const QJsonObject messageObject = value.toObject();
            if (!chatId.isEmpty() && messageObject.value(QStringLiteral("chat_id")).toString().trimmed() != chatId) {
                continue;
            }

            const QString role = messageObject.value(QStringLiteral("role")).toString().trimmed().toLower();
            const QString type = messageObject.value(QStringLiteral("type")).toString().trimmed().toLower();
            const QString contentType = messageObject.value(QStringLiteral("content_type")).toString().trimmed().toLower();

            if (!(role == QStringLiteral("assistant") || type == QStringLiteral("answer"))) {
                continue;
            }
            if (!contentType.isEmpty() && contentType != QStringLiteral("text")) {
                continue;
            }

            const QString text = extractTextValue(messageObject.value(QStringLiteral("content"))).trimmed();
            if (!text.isEmpty() && text.size() >= bestText.size()) {
                bestText = text;
            }
        }

        return bestText;
    }

    bool isFinalChatStatus(const QString &status) {
        const QString normalized = status.trimmed().toLower();
        return normalized == QStringLiteral("completed")
            || normalized == QStringLiteral("failed")
            || normalized == QStringLiteral("cancelled")
            || normalized == QStringLiteral("canceled")
            || normalized == QStringLiteral("requires_action");
    }
}

namespace WinGuider::Core::HttpService::AIService {
    WinGuider::Core::HttpService::HttpResponse createConversationSync(
        const QString &bot_id,
        const QString &name,
        const int timeoutMs) {
        const QUrl url(API_URL + "/v1/conversation/create");
        QJsonObject payload;
        payload.insert("bot_id", bot_id);
        payload.insert("name", name);
        // Ensure messages field exists (some servers expect an array)
        payload.insert("messages", QJsonArray());
        const QByteArray body = QJsonDocument(payload).toJson(QJsonDocument::Compact);

        qDebug() << "AIService::createConversationSync -> URL:" << url.toString();
        qDebug() << "AIService::createConversationSync -> Request body:" << QString::fromUtf8(body);

        QHash<QByteArray, QByteArray> headers;
        headers.insert("Authorization", QByteArray("Bearer ") + API_TOKEN.toUtf8());

        auto resp = HttpService::instance()->postSyncWithHeaders(url, body, headers, "application/json", timeoutMs);
        enrichAgentResponse(resp);
        qDebug() << "AIService::createConversationSync -> Response status:" << resp.statusCode << "error:" << resp.errorString;
        if (!resp.data.isEmpty()) qDebug() << "AIService::createConversationSync -> Response body:" << QString::fromUtf8(resp.data);
        else qDebug() << "AIService::createConversationSync -> Response body is empty";

        return resp;
    }

    RequestId createConversationAsync(
        const QString &bot_id,
        const QString &name,
        const std::function<void(const WinGuider::Core::HttpService::HttpResponse &)>& onComplete,
        const int timeoutMs) {
        const QUrl url(API_URL + "/v1/conversation/create");
        QJsonObject payload;
        payload.insert("bot_id", bot_id);
        payload.insert("name", name);
        const QByteArray body = QJsonDocument(payload).toJson(QJsonDocument::Compact);

        QHash<QByteArray, QByteArray> headers;
        headers.insert("Authorization", QByteArray("Bearer ") + API_TOKEN.toUtf8());

        const RequestId reqId = HttpService::instance()->postAsyncWithHeaders(url, body, headers, "application/json", timeoutMs);

        // 连接完成回调
        auto finishedConn = std::make_shared<QMetaObject::Connection>();
        *finishedConn = QObject::connect(HttpService::instance(), &HttpService::requestFinished,
                                         [reqId, onComplete, finishedConn](HttpService::RequestId id, const WinGuider::Core::HttpService::HttpResponse &resp) mutable {
                                             if (id != reqId) return;
                                             auto normalizedResp = resp;
                                             enrichAgentResponse(normalizedResp);
                                             if (onComplete) onComplete(normalizedResp);
                                             QObject::disconnect(*finishedConn);
                                         });

        return reqId;
    }

    WinGuider::Core::HttpService::HttpResponse retrieveConversationSync(const QString &conversationId,
                                                                        bool withMessages,
                                                                        bool withContextFragments,
                                                                        int timeoutMs) {
        const QUrl url(API_URL + "/v1/conversation/retrieve");

        QJsonObject payload;
        payload.insert("conversation_id", conversationId);
        payload.insert("with_messages", withMessages);
        payload.insert("with_context_fragments", withContextFragments);

        const QJsonDocument doc(payload);
        const QByteArray body = doc.toJson(QJsonDocument::Compact);

        QHash<QByteArray, QByteArray> headers;
        headers.insert("Authorization", QByteArray("Bearer ") + API_TOKEN.toUtf8());

        auto resp = HttpService::instance()->postSyncWithHeaders(url, body, headers, "application/json", timeoutMs);
        enrichAgentResponse(resp);
        return resp;
    }

    RequestId retrieveConversationAsync(const QString &conversationId,
                                        const bool withMessages,
                                        const bool withContextFragments,
                                        const std::function<void(const WinGuider::Core::HttpService::HttpResponse &)> &onComplete,
                                        const int timeoutMs) {
        const QUrl url(API_URL + "/v1/conversation/retrieve");

        QJsonObject payload;
        payload.insert("conversation_id", conversationId);
        payload.insert("with_messages", withMessages);
        payload.insert("with_context_fragments", withContextFragments);

        const QJsonDocument doc(payload);
        const QByteArray body = doc.toJson(QJsonDocument::Compact);

        QHash<QByteArray, QByteArray> headers;
        headers.insert("Authorization", QByteArray("Bearer ") + API_TOKEN.toUtf8());

        const RequestId reqId = HttpService::instance()->postAsyncWithHeaders(url, body, headers, "application/json", timeoutMs);

        auto finishedConn = std::make_shared<QMetaObject::Connection>();
        *finishedConn = QObject::connect(HttpService::instance(), &HttpService::requestFinished,
                                         [reqId, onComplete, finishedConn](HttpService::RequestId id, const WinGuider::Core::HttpService::HttpResponse &resp) mutable {
                                             if (id != reqId) return;
                                             auto normalizedResp = resp;
                                             enrichAgentResponse(normalizedResp);
                                             if (onComplete) onComplete(normalizedResp);
                                             QObject::disconnect(*finishedConn);
                                         });

        return reqId;
    }

    WinGuider::Core::HttpService::HttpResponse clearConversationContextSync(const QString &conversationId,
                                                                            int timeoutMs) {
        const QUrl url(API_URL + "/v1/conversation/clear_context");

        QJsonObject payload;
        payload.insert("conversation_id", conversationId);

        const QJsonDocument doc(payload);
        const QByteArray body = doc.toJson(QJsonDocument::Compact);

        QHash<QByteArray, QByteArray> headers;
        headers.insert("Authorization", QByteArray("Bearer ") + API_TOKEN.toUtf8());

        auto resp = HttpService::instance()->postSyncWithHeaders(url, body, headers, "application/json", timeoutMs);
        enrichAgentResponse(resp);
        return resp;
    }

    RequestId clearConversationContextAsync(const QString &conversationId,
                                            const std::function<void(const WinGuider::Core::HttpService::HttpResponse &)>& onComplete,
                                            const int timeoutMs) {
        const QUrl url(API_URL + "/v1/conversation/clear_context");

        QJsonObject payload;
        payload.insert("conversation_id", conversationId);

        const QJsonDocument doc(payload);
        const QByteArray body = doc.toJson(QJsonDocument::Compact);

        QHash<QByteArray, QByteArray> headers;
        headers.insert("Authorization", QByteArray("Bearer ") + API_TOKEN.toUtf8());

        const RequestId reqId = HttpService::instance()->postAsyncWithHeaders(url, body, headers, "application/json", timeoutMs);

        auto finishedConn = std::make_shared<QMetaObject::Connection>();
        *finishedConn = QObject::connect(HttpService::instance(), &HttpService::requestFinished,
                                         [reqId, onComplete, finishedConn](HttpService::RequestId id, const WinGuider::Core::HttpService::HttpResponse &resp) mutable {
                                             if (id != reqId) return;
                                             auto normalizedResp = resp;
                                             enrichAgentResponse(normalizedResp);
                                             if (onComplete) onComplete(normalizedResp);
                                             QObject::disconnect(*finishedConn);
                                         });

        return reqId;
    }

    WinGuider::Core::HttpService::HttpResponse deleteConversationSync(const QString &conversationId, int timeoutMs) {
        const QUrl url(API_URL + "/v1/conversations/" + conversationId);

        QHash<QByteArray, QByteArray> headers;
        headers.insert("Authorization", QByteArray("Bearer ") + API_TOKEN.toUtf8());

        auto resp = HttpService::instance()->deleteSyncWithHeaders(url, headers, timeoutMs);
        enrichAgentResponse(resp);
        return resp;
    }

    WinGuider::Core::HttpService::HttpResponse chatSync(const QString &conversationId,
                                                       const QString &botId,
                                                       const QString &userId,
                                                       const QString &query,
                                                       const QJsonArray &files,
                                                       bool stream,
                                                       int timeoutMs) {
        const QUrl url(API_URL + "/v3/chat");

        QJsonObject payload;
        payload.insert("conversation_id", conversationId);
        payload.insert("bot_id", botId);
        payload.insert("user_id", userId);
        payload.insert("query", query);
        payload.insert("stream", stream);
        if (!files.isEmpty()) {
            payload.insert("files", files);
        }

        const QJsonDocument doc(payload);
        const QByteArray body = doc.toJson(QJsonDocument::Compact);

        QHash<QByteArray, QByteArray> headers;
        headers.insert("Authorization", QByteArray("Bearer ") + API_TOKEN.toUtf8());

        auto resp = HttpService::instance()->postSyncWithHeaders(url, body, headers, "application/json", timeoutMs);
        enrichAgentResponse(resp);
        return resp;
    }

    RequestId chatAsync(const QString &conversationId,
                        const QString &botId,
                        const QString &userId,
                        const QString &message,
                        const QJsonObject &meta_data,
                        const bool stream,
                        const std::function<void(const QString &event, const QJsonObject &)>& onEvent,
                        const std::function<void(const QByteArray &)>& onChunk,
                        const std::function<void(const WinGuider::Core::HttpService::HttpResponse &)>& onComplete,
                        const int timeoutMs) {
        const QUrl url(API_URL + "/v3/chat?conversation_id=" + conversationId);

        QJsonObject payload;
        const QJsonArray messages = {
            QJsonObject {
                {"role", "user"},
                {"content", message},
                {"content_type", "text"}
            }
        };
        payload.insert("bot_id", botId);
        payload.insert("user_id", userId);
        payload.insert("additional_messages", messages);
        payload.insert("meta_data", meta_data);
        payload.insert("stream", stream);

        const QJsonDocument doc(payload);
        const QByteArray body = doc.toJson(QJsonDocument::Compact);

        QHash<QByteArray, QByteArray> headers;
        headers.insert("Authorization", QByteArray("Bearer ") + API_TOKEN.toUtf8());

        const RequestId reqId = HttpService::instance()->postAsyncWithHeaders(url, body, headers, "application/json", timeoutMs);

        auto connPtr = std::make_shared<QPair<QMetaObject::Connection, QMetaObject::Connection>>();
        auto onEventCopy = std::make_shared<std::function<void(const QString &, const QJsonObject &)>>(onEvent);
        auto onChunkCopy = std::make_shared<std::function<void(const QByteArray &)>>(onChunk);
        auto onCompleteCopy = std::make_shared<std::function<void(const WinGuider::Core::HttpService::HttpResponse &)>>(onComplete);

        if (stream) {
            connPtr->first = QObject::connect(HttpService::instance(), &HttpService::rawReplyReady,
                HttpService::instance(),
                [reqId, onEventCopy, onChunkCopy](HttpService::RequestId id, const QByteArray &chunk) {
                    if (id != reqId) return;
                    if (onChunkCopy && *onChunkCopy && !chunk.isEmpty()) (*onChunkCopy)(chunk);

                    if (!onEventCopy || !*onEventCopy || chunk.isEmpty()) return;

                    QByteArray &buf = s_streamBuffers[reqId];
                    buf.append(chunk);

                    while (true) {
                        qsizetype idx = buf.indexOf("\n\n");
                        int sepLen = 2;
                        if (idx == -1) {
                            idx = buf.indexOf("\r\n\r\n");
                            if (idx != -1) sepLen = 4;
                        }
                        if (idx == -1) break;

                        QByteArray eventBlock = buf.left(idx);
                        buf.remove(0, idx + sepLen);

                        QList<QByteArray> lines = eventBlock.split('\n');
                        QString eventName;
                        QByteArray dataBuf;
                        for (QByteArray &line : lines) {
                            line = line.trimmed();
                            if (line.startsWith("event:")) {
                                QByteArray v = line.mid(static_cast<qsizetype>(strlen("event:")));
                                eventName = QString::fromUtf8(v).trimmed();
                            } else if (line.startsWith("data:")) {
                                QByteArray v = line.mid(static_cast<qsizetype>(strlen("data:")));
                                if (!dataBuf.isEmpty()) dataBuf.append('\n');
                                dataBuf.append(v.trimmed());
                            }
                        }

                        if (eventName.isEmpty())
                            eventName = QStringLiteral("message");

                        QJsonParseError parseErr;
                        QJsonDocument eventDocument = QJsonDocument::fromJson(dataBuf, &parseErr);
                        QJsonObject obj;
                        if (parseErr.error == QJsonParseError::NoError && eventDocument.isObject()) {
                            obj = eventDocument.object();
                        } else {
                            obj.insert("_raw", QString::fromUtf8(dataBuf));
                        }

                        try {
                            (*onEventCopy)(eventName, obj);
                        } catch (...) {
                            qWarning() << "Exception in onEvent callback";
                        }
                    }
                });

            connPtr->second = QObject::connect(HttpService::instance(), &HttpService::requestFinished,
                HttpService::instance(),
                [reqId, onCompleteCopy, connPtr](HttpService::RequestId id, const WinGuider::Core::HttpService::HttpResponse &resp) {
                    if (id != reqId) return;
                    try {
                        auto normalizedResp = resp;
                        enrichAgentResponse(normalizedResp);
                        if (onCompleteCopy && *onCompleteCopy) (*onCompleteCopy)(normalizedResp);
                    } catch (...) {
                        qWarning() << "Exception in onComplete callback";
                    }
                    QObject::disconnect(connPtr->first);
                    QObject::disconnect(connPtr->second);
                    s_streamBuffers.remove(reqId);
                    s_connections.remove(reqId);
                });

            s_connections[reqId] = *connPtr;
            return reqId;
        }

        connPtr->second = QObject::connect(HttpService::instance(), &HttpService::requestFinished,
            HttpService::instance(),
            [reqId, conversationId, timeoutMs, onEventCopy, onCompleteCopy, connPtr](HttpService::RequestId id, const WinGuider::Core::HttpService::HttpResponse &resp) {
                if (id != reqId) return;

                auto normalizedResp = resp;
                enrichAgentResponse(normalizedResp);
                qInfo().noquote() << "[AIService::chatAsync][non-stream] initial status:" << normalizedResp.statusCode << "error:" << normalizedResp.errorString;
                qInfo().noquote() << "[AIService::chatAsync][non-stream] initial body:" << QString::fromUtf8(normalizedResp.data.left(1024));

                QObject::disconnect(connPtr->second);

                if (normalizedResp.hasError()) {
                    if (onCompleteCopy && *onCompleteCopy) {
                        (*onCompleteCopy)(normalizedResp);
                    }
                    s_connections.remove(reqId);
                    return;
                }

                const QJsonObject chatObject = extractDataObject(normalizedResp);
                const QString chatId = chatObject.value(QStringLiteral("id")).toString().trimmed();
                if (chatId.isEmpty()) {
                    if (onCompleteCopy && *onCompleteCopy) {
                        (*onCompleteCopy)(normalizedResp);
                    }
                    s_connections.remove(reqId);
                    return;
                }

                if (onEventCopy && *onEventCopy) {
                    (*onEventCopy)(QStringLiteral("conversation.chat.in_progress"), chatObject);
                }

                QFuture<void> future = QtConcurrent::run([reqId, conversationId, chatId, timeoutMs, onEventCopy, onCompleteCopy]() {
                    QHash<QByteArray, QByteArray> pollHeaders;
                    pollHeaders.insert("Authorization", QByteArray("Bearer ") + API_TOKEN.toUtf8());

                    QString deliveredText;
                    HttpResponse latestStatusResp;
                    HttpResponse latestMessageResp;

                    for (int attempt = 0; attempt < 120; ++attempt) {
                        QUrl statusUrl(API_URL + "/v3/chat/retrieve");
                        QUrlQuery statusQuery;
                        statusQuery.addQueryItem(QStringLiteral("conversation_id"), conversationId);
                        statusQuery.addQueryItem(QStringLiteral("chat_id"), chatId);
                        statusUrl.setQuery(statusQuery);
                        latestStatusResp = getWithHeadersSync(statusUrl, pollHeaders, timeoutMs);
                        const QJsonObject statusObject = extractDataObject(latestStatusResp);
                        const QString status = statusObject.value(QStringLiteral("status")).toString().trimmed().toLower();

                        QUrl messageUrl(API_URL + "/v3/chat/message/list");
                        QUrlQuery messageQuery;
                        messageQuery.addQueryItem(QStringLiteral("conversation_id"), conversationId);
                        messageQuery.addQueryItem(QStringLiteral("chat_id"), chatId);
                        messageUrl.setQuery(messageQuery);
                        latestMessageResp = getWithHeadersSync(messageUrl, pollHeaders, timeoutMs);

                        const QString latestText = extractAssistantAnswerText(latestMessageResp, chatId);
                        if (!latestText.isEmpty() && latestText.size() > deliveredText.size()) {
                            const QString deltaText = latestText.mid(deliveredText.size());
                            deliveredText = latestText;

                            if (onEventCopy && *onEventCopy) {
                                QMetaObject::invokeMethod(HttpService::instance(), [onEventCopy, conversationId, chatId, deltaText]() {
                                    QJsonObject deltaObject{
                                        {QStringLiteral("conversation_id"), conversationId},
                                        {QStringLiteral("chat_id"), chatId},
                                        {QStringLiteral("role"), QStringLiteral("assistant")},
                                        {QStringLiteral("type"), QStringLiteral("answer")},
                                        {QStringLiteral("content_type"), QStringLiteral("text")},
                                        {QStringLiteral("content"), deltaText}
                                    };
                                    qInfo().noquote() << "[AIService::chatAsync][non-stream] synthetic delta:" << QJsonDocument(deltaObject).toJson(QJsonDocument::Compact);
                                    (*onEventCopy)(QStringLiteral("conversation.message.delta"), deltaObject);
                                }, Qt::QueuedConnection);
                            }
                        }

                        if (isFinalChatStatus(status)) {
                            if (onEventCopy && *onEventCopy) {
                                QMetaObject::invokeMethod(HttpService::instance(), [onEventCopy, statusObject]() {
                                    (*onEventCopy)(QStringLiteral("conversation.chat.completed"), statusObject);
                                }, Qt::QueuedConnection);
                            }

                            HttpResponse finalResp = latestMessageResp.data.isEmpty() ? latestStatusResp : latestMessageResp;
                            if (onCompleteCopy && *onCompleteCopy) {
                                QMetaObject::invokeMethod(HttpService::instance(), [onCompleteCopy, finalResp]() mutable {
                                    auto responseCopy = finalResp;
                                    enrichAgentResponse(responseCopy);
                                    (*onCompleteCopy)(responseCopy);
                                }, Qt::QueuedConnection);
                            }

                            QMetaObject::invokeMethod(HttpService::instance(), [reqId]() {
                                s_streamBuffers.remove(reqId);
                                s_connections.remove(reqId);
                            }, Qt::QueuedConnection);
                            return;
                        }

                        QThread::msleep(350);
                    }

                    HttpResponse timeoutResp = latestStatusResp;
                    if (timeoutResp.userMessage.isEmpty()) {
                        timeoutResp.userMessage = QStringLiteral("The agent response is taking too long. Please try again.");
                    }
                    timeoutResp.errorCategory = ErrorCategory::Timeout;
                    timeoutResp.handlingAction = ErrorHandlingAction::InlineNotice;
                    timeoutResp.retryable = true;

                    if (onCompleteCopy && *onCompleteCopy) {
                        QMetaObject::invokeMethod(HttpService::instance(), [onCompleteCopy, timeoutResp]() {
                            (*onCompleteCopy)(timeoutResp);
                        }, Qt::QueuedConnection);
                    }

                    QMetaObject::invokeMethod(HttpService::instance(), [reqId]() {
                        s_streamBuffers.remove(reqId);
                        s_connections.remove(reqId);
                    }, Qt::QueuedConnection);
                });

                Q_UNUSED(future);
            });

        s_connections[reqId] = *connPtr;
        return reqId;
    }

    WinGuider::Core::HttpService::HttpResponse cancelChatSync(const QString &conversationId,
                                                             const QString &chatId,
                                                             int timeoutMs) {
        const QUrl url(API_URL + "/v3/chat/cancel");

        QJsonObject payload;
        payload.insert("conversation_id", conversationId);
        payload.insert("chat_id", chatId);

        const QJsonDocument doc(payload);
        const QByteArray body = doc.toJson(QJsonDocument::Compact);

        QHash<QByteArray, QByteArray> headers;
        headers.insert("Authorization", QByteArray("Bearer ") + API_TOKEN.toUtf8());

        auto resp = HttpService::instance()->postSyncWithHeaders(url, body, headers, "application/json", timeoutMs);
        enrichAgentResponse(resp);
        return resp;
    }

    RequestId cancelChatAsync(const QString &conversationId,
                              const QString &chatId,
                              const std::function<void(const WinGuider::Core::HttpService::HttpResponse &)>& onComplete,
                              const int timeoutMs) {
        const QUrl url(API_URL + "/v3/chat/cancel");

        QJsonObject payload;
        payload.insert("conversation_id", conversationId);
        payload.insert("chat_id", chatId);

        const QJsonDocument doc(payload);
        const QByteArray body = doc.toJson(QJsonDocument::Compact);

        QHash<QByteArray, QByteArray> headers;
        headers.insert("Authorization", QByteArray("Bearer ") + API_TOKEN.toUtf8());

        const RequestId reqId = HttpService::instance()->postAsyncWithHeaders(url, body, headers, "application/json", timeoutMs);

        auto finishedConn = std::make_shared<QMetaObject::Connection>();
        *finishedConn = QObject::connect(HttpService::instance(), &HttpService::requestFinished,
                                         [reqId, onComplete, finishedConn](HttpService::RequestId id, const WinGuider::Core::HttpService::HttpResponse &resp) mutable {
                                             if (id != reqId) return;
                                             auto normalizedResp = resp;
                                             enrichAgentResponse(normalizedResp);
                                             if (onComplete) onComplete(normalizedResp);
                                             QObject::disconnect(*finishedConn);
                                         });

        return reqId;
    }
}

namespace WinGuider::Core::HttpService::AIService::Test {
    int AIServiceTest(int &argc, char *argv[]) {
        return 0;
    }
}