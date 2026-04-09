#ifndef WINGUIDER_AI_SERVICE_H
#define WINGUIDER_AI_SERVICE_H

#include "HttpService.h"
#include <QJsonObject>
#include <QJsonArray>
#include <functional>

namespace WinGuider::Core::HttpService::AIService {
    const QString API_TOKEN = "pat_inF9vhDILYifBcoFFOnzTv2clsUFaapjpQB9354fOAxiDaIAvHGzyguU9iOhmSqO";
    const QString API_URL = "https://api.coze.cn";
    const QString DEFAULT_BOT_ID = "7599715890418352143";

    // 创建会话（同步）。传入完整的请求 body（参照 API 文档）。
    WinGuider::Core::HttpService::HttpResponse createConversationSync(const QString &bot_id, const QString &name, int timeoutMs = 30000);

    // 查看会话信息（同步）。
    // conversationId: 会话 ID
    // withMessages: 是否返回消息
    // withContextFragments: 是否返回上下文片段
    WinGuider::Core::HttpService::HttpResponse retrieveConversationSync(const QString &conversationId,
                                                                        bool withMessages = false,
                                                                        bool withContextFragments = false,
                                                                        int timeoutMs = 30000);

    // 清除会话上下文（同步）。仅删除上下文片段，不删除会话本身。
    // conversationId: 会话 ID
    WinGuider::Core::HttpService::HttpResponse clearConversationContextSync(const QString &conversationId,
                                                                            int timeoutMs = 30000);

    // 在指定会话中发起对话（同步）。
    // conversationId: 会话 ID
    // botId: 智能体 ID
    // userId: 用户 ID
    // query: 用户输入文本
    // files: 可选的文件数组（多模态）
    // stream: 是否使用流式返回（对同步方法无实际流式行为）
    WinGuider::Core::HttpService::HttpResponse chatSync(const QString &conversationId,
                                                       const QString &botId,
                                                       const QString &userId,
                                                       const QString &query,
                                                       const QJsonArray &files = QJsonArray(),
                                                       bool stream = false,
                                                       int timeoutMs = 30000);

    // 取消正在进行中的对话（同步）。需要 conversation_id 和 chat_id。
    WinGuider::Core::HttpService::HttpResponse cancelChatSync(const QString &conversationId,
                                                             const QString &chatId,
                                                             int timeoutMs = 30000);

    // 异步接口集合：所有方法返回 HttpService::RequestId，用于后续可能的取消或追踪。
    using RequestId = WinGuider::Core::HttpService::HttpService::RequestId;

    // 创建会话（异步）
    RequestId createConversationAsync(const QString &bot_id, const QString &name,
                                      const std::function<void(const WinGuider::Core::HttpService::HttpResponse &)>& onComplete,
                                      int timeoutMs = 30000);

    // 查看会话信息（异步）
    RequestId retrieveConversationAsync(const QString &conversationId,
                                        bool withMessages,
                                        bool withContextFragments,
                                        const std::function<void(const WinGuider::Core::HttpService::HttpResponse &)> &onComplete,
                                        int timeoutMs = 30000);

    // 清除会话上下文（异步）
    RequestId clearConversationContextAsync(const QString &conversationId,
                                            const std::function<void(const WinGuider::Core::HttpService::HttpResponse &)>& onComplete,
                                            int timeoutMs = 30000);

    // 发起对话（异步）。如果 stream 为 true，可通过 onEvent 接收解析后的事件流，或通过 onChunk 接收原始字节流。
    // onEvent: 每接收到解析出的事件（event name + JSON data）时回调
    // onChunk: 每次收到原始流式数据块时回调（可用于低级解析）
    // onComplete: 请求完成时回调（包含最终响应）
    RequestId chatAsync(const QString &conversationId,
                        const QString &botId,
                        const QString &userId,
                        const QString &message,
                        const QJsonObject &meta_data,
                        bool stream,
                        const std::function<void(const QString &event, const QJsonObject &)>& onEvent,
                        const std::function<void(const QByteArray &)>& onChunk,
                        const std::function<void(const WinGuider::Core::HttpService::HttpResponse &)>& onComplete,
                        int timeoutMs = 30000);

    // 取消对话（异步）
    RequestId cancelChatAsync(const QString &conversationId,
                              const QString &chatId,
                              const std::function<void(const WinGuider::Core::HttpService::HttpResponse &)>& onComplete,
                              int timeoutMs = 30000);

    // Delete conversation (synchronous)
    WinGuider::Core::HttpService::HttpResponse deleteConversationSync(const QString &conversationId, int timeoutMs = 30000);
}

#endif //WINGUIDER_AI_SERVICE_H