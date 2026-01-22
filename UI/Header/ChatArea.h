//
// Created by homat on 2026/1/15.
//

#ifndef WINGUIDER_CHATAREA_H
#define WINGUIDER_CHATAREA_H

#include <QWidget>
#include <QString>
#include "HttpService/AIService.h"
#include "ConversationManager.h"

namespace WinGuider {
    QT_BEGIN_NAMESPACE

    namespace Ui {
        class ChatArea;
    }

    QT_END_NAMESPACE

    class ChatArea final : public QWidget {
        Q_OBJECT

    public:
        explicit ChatArea(QWidget *parent = nullptr);

        ~ChatArea() override;

    private slots:
        void onNewConversation();
        void onConversationChanged(int index);
        void onSendMessage();
        void setConversationContext(const QString &convId, const QString &botId, const QString &userId);
        void onEventReceived(const QString &event, const QJsonObject &data);
        static void onChunkReceived(const QByteArray &chunk);
        void onChatComplete(const WinGuider::Core::HttpService::HttpResponse &resp);

    private:
        void applyTheme() const;
        void displayTime(const qint64 &time);
        void displayMessage(const QString &role, const QString &content);
        void displayStreamingDelta(const QString &delta);
        void loadConversations() const;
        void updateConversationUI();
        QString appendWaitingUserMessage(const QString &content);
        QString takeWaitingUserMessage(const QString &uuid);

        Ui::ChatArea *ui;
        QString m_conversationId;
        QString m_botId;
        QString m_userId;
        QMap<QString, QString> m_waitingUserMessages;
        WinGuider::Core::HttpService::AIService::RequestId m_currentRequestId = 0;
        QString m_currentStreamingBuffer;  // 用于拼接 message.delta
    };
} // WinGuider

#endif // WINGUIDER_CHATAREA_H
