
#ifndef WINGUIDER_CHATAREA_H
#define WINGUIDER_CHATAREA_H

#include <QWidget>

#include "HttpService/AIService.h"

namespace WinGuider {
    QT_BEGIN_NAMESPACE

    namespace Ui {
        class ChatArea;
    }

    QT_END_NAMESPACE

    class ChatArea : public QWidget {
        Q_OBJECT

    public:
        explicit ChatArea(QWidget *parent = nullptr);

        ~ChatArea() override;

    signals:
        void conversationChanged(int index);
        void chatEventReceived(const QString &event, const QJsonObject &data);
        void chatChunkReceived(const QByteArray &chunk);
        void chatComplete(const WinGuider::Core::HttpService::HttpResponse &resp);

    private slots:
        void onNewConversation();
        void onConversationChanged(int index);
        void onDeleteConversation();
        void onSendMessage();
        void onChatEventReceived(const QString &event, const QJsonObject &data);
        void onChatChunkReceived(const QByteArray &chunk);
        void onChatComplete(const WinGuider::Core::HttpService::HttpResponse &resp);

    private:
        void connectEvent();
        void updateConversations();
        void setTextFieldEnabled(bool enabled);
        QString appendWaitingUserMessage(const QString &content);
        QString takeWaitingUserMessage(const QString &uuid);

    private:
        Ui::ChatArea *ui;

        QString m_conversationId;
        const QString m_botId;
        const QString m_userId;

        bool isConversationAvailable;
        QMap<QString, QString> m_waitingUserMessages;
    };
} // WinGuider

#endif //WINGUIDER_CHATAREA_H