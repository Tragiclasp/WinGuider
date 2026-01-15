#include "HttpService/AIService.h"
#include <QJsonDocument>
#include <QHash>

// per-request stream buffer for parsing SSE-like event frames
static QHash<WinGuider::Core::HttpService::AIService::RequestId, QByteArray> s_streamBuffers;

namespace WinGuider::Core::HttpService::AIService {
    WinGuider::Core::HttpService::HttpResponse createConversationSync(const QJsonObject &payload, int timeoutMs) {
        const QUrl url(API_URL + "/v1/conversation/create");
        const QJsonDocument doc(payload);
        const QByteArray body = doc.toJson(QJsonDocument::Compact);

        QHash<QByteArray, QByteArray> headers;
        headers.insert("Authorization", QByteArray("Bearer ") + API_TOKEN.toUtf8());

        return HttpService::instance()->postSyncWithHeaders(url, body, headers, "application/json", timeoutMs);
    }

    RequestId createConversationAsync(const QJsonObject &payload,
                                      const std::function<void(const WinGuider::Core::HttpService::HttpResponse &)>& onComplete,
                                      const int timeoutMs) {
        const QUrl url(API_URL + "/v1/conversation/create");
        const QJsonDocument doc(payload);
        const QByteArray body = doc.toJson(QJsonDocument::Compact);

        QHash<QByteArray, QByteArray> headers;
        headers.insert("Authorization", QByteArray("Bearer ") + API_TOKEN.toUtf8());

        const RequestId reqId = HttpService::instance()->postAsyncWithHeaders(url, body, headers, "application/json", timeoutMs);

        // 连接完成回调
        QMetaObject::Connection finishedConn = QObject::connect(HttpService::instance(), &HttpService::requestFinished,
                                         [reqId, onComplete, &finishedConn](HttpService::RequestId id, const WinGuider::Core::HttpService::HttpResponse &resp) mutable {
                                             if (id != reqId) return;
                                             if (onComplete) onComplete(resp);
                                             QObject::disconnect(finishedConn);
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

        return HttpService::instance()->postSyncWithHeaders(url, body, headers, "application/json", timeoutMs);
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

        QMetaObject::Connection finishedConn = QObject::connect(HttpService::instance(), &HttpService::requestFinished,
                                         [reqId, onComplete, &finishedConn](HttpService::RequestId id, const WinGuider::Core::HttpService::HttpResponse &resp) mutable {
                                             if (id != reqId) return;
                                             if (onComplete) onComplete(resp);
                                             QObject::disconnect(finishedConn);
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

        return HttpService::instance()->postSyncWithHeaders(url, body, headers, "application/json", timeoutMs);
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

        QMetaObject::Connection finishedConn = QObject::connect(HttpService::instance(), &HttpService::requestFinished,
                                         [reqId, onComplete, &finishedConn](HttpService::RequestId id, const WinGuider::Core::HttpService::HttpResponse &resp) mutable {
                                             if (id != reqId) return;
                                             if (onComplete) onComplete(resp);
                                             QObject::disconnect(finishedConn);
                                         });

        return reqId;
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

        return HttpService::instance()->postSyncWithHeaders(url, body, headers, "application/json", timeoutMs);
    }

    RequestId chatAsync(const QString &conversationId,
                        const QString &botId,
                        const QString &userId,
                        const QString &query,
                        const QJsonArray &files,
                        const bool stream,
                        const std::function<void(const QString &event, const QJsonObject &)>& onEvent,
                        const std::function<void(const QByteArray &)>& onChunk,
                        const std::function<void(const WinGuider::Core::HttpService::HttpResponse &)>& onComplete,
                        const int timeoutMs) {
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

        const RequestId reqId = HttpService::instance()->postAsyncWithHeaders(url, body, headers, "application/json", timeoutMs);

        // 连接流数据回调（rawReplyReady）与完成回调

        QMetaObject::Connection chunkConn = QObject::connect(HttpService::instance(), &HttpService::rawReplyReady,
                                                             [reqId, onChunk, onEvent](
                                                         HttpService::RequestId id, const QByteArray &chunk) mutable {
                                                                 if (id != reqId) return;
                                                                 if (onChunk && !chunk.isEmpty()) onChunk(chunk);

                                                                 if (!onEvent || chunk.isEmpty()) return;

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

                                                                     onEvent(eventName, obj);
                                                                 }
                                                             });

        QMetaObject::Connection finishedConn = QObject::connect(HttpService::instance(), &HttpService::requestFinished,
                                         [reqId, onComplete, &chunkConn, &finishedConn](HttpService::RequestId id, const WinGuider::Core::HttpService::HttpResponse &resp) mutable {
                                             if (id != reqId) return;
                                             if (onComplete) onComplete(resp);
                                             QObject::disconnect(chunkConn);
                                             QObject::disconnect(finishedConn);
                                             // 清理解析缓冲
                                             s_streamBuffers.remove(reqId);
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

        return HttpService::instance()->postSyncWithHeaders(url, body, headers, "application/json", timeoutMs);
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

        QMetaObject::Connection finishedConn = QObject::connect(HttpService::instance(), &HttpService::requestFinished,
                                         [reqId, onComplete, &finishedConn](HttpService::RequestId id, const WinGuider::Core::HttpService::HttpResponse &resp) mutable {
                                             if (id != reqId) return;
                                             if (onComplete) onComplete(resp);
                                             QObject::disconnect(finishedConn);
                                         });

        return reqId;
    }
}

namespace WinGuider::Core::HttpService::AIService::Test {
    int AIServiceTest(int &argc, char *argv[]) {
        return 0;
    }
}
