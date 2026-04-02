#include "HttpService/AIService.h"
#include <QJsonDocument>
#include <QHash>
#include <memory>
#include <QThread>
#include <QtConcurrent/QtConcurrent>
#include <QMetaObject>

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

        // 使用共享指针存储连接，避免局部引用问题
        auto connPtr = std::make_shared<QPair<QMetaObject::Connection, QMetaObject::Connection>>();
        // 复制回调函数到堆上，确保有效性
        auto onEventCopy = std::make_shared<std::function<void(const QString &, const QJsonObject &)>>(onEvent);
        auto onChunkCopy = std::make_shared<std::function<void(const QByteArray &)>>(onChunk);
        auto onCompleteCopy = std::make_shared<std::function<void(const WinGuider::Core::HttpService::HttpResponse &)>>(onComplete);

        // 在新线程中处理连接数据流与完成回调的逻辑
        QFuture<void> future = QtConcurrent::run([reqId, onEventCopy, onChunkCopy, onCompleteCopy, connPtr]() {
            // 为了安全地在新线程中处理连接，我们使用QMetaObject::invokeMethod确保在正确的线程中执行
            QMetaObject::invokeMethod(HttpService::instance(), [reqId, onEventCopy, onChunkCopy, onCompleteCopy, connPtr]() {
                // 连接流数据回调（rawReplyReady）
                connPtr->first = QObject::connect(HttpService::instance(), &HttpService::rawReplyReady,
                    [reqId, onEventCopy, onChunkCopy, connPtr](HttpService::RequestId id, const QByteArray &chunk) {
                         if (id != reqId) return;
                         if (onChunkCopy && *onChunkCopy && !chunk.isEmpty()) (*onChunkCopy)(chunk);

                         if (!onEventCopy || !*onEventCopy || chunk.isEmpty()) return;

                         // 按 SSE / chunked event-stream 格式解析：
                         // event: <name>\n data: <json>\n\n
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
                             for (QByteArray &line: lines) {
                                 if (line.startsWith("event:")) {
                                     QByteArray v = line.mid(static_cast<qsizetype>(strlen("event:")));
                                     eventName = QString::fromUtf8(v).trimmed();
                                 } else if (line.startsWith("data:")) {
                                     QByteArray v = line.mid(static_cast<qsizetype>(strlen("data:")));
                                     if (!dataBuf.isEmpty()) dataBuf.append('\n');
                                     dataBuf.append(v);
                                 }
                             }

                             if (eventName.isEmpty())
                                 eventName = QStringLiteral("message");

                             // 尝试解析 data 为 JSON
                             QJsonParseError parseErr;
                             QJsonDocument doc = QJsonDocument::fromJson(
                                 dataBuf, &parseErr);
                             QJsonObject obj;
                             if (parseErr.error == QJsonParseError::NoError && doc.
                                 isObject()) {
                                 obj = doc.object();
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

                // 连接完成回调
                connPtr->second = QObject::connect(HttpService::instance(), &HttpService::requestFinished,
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
                     // 清理解析缓冲和连接
                     s_streamBuffers.remove(reqId);
                     s_connections.remove(reqId);
                 });

                // 存储连接信息
                s_connections[reqId] = *connPtr;
            }, Qt::QueuedConnection); // 使用QueuedConnection确保在目标对象的线程中执行
        });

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