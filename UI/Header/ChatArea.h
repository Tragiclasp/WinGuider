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
        void chatEventReceived(const QString &event, const QJsonObject &data);
        void chatChunkReceived(const QByteArray &chunk);
        void chatComplete(const WinGuider::Core::HttpService::HttpResponse &resp);
        void userAttentionRequired(const QString &title, const QString &message);

    private slots:
        void onSendMessage();
        void onChatEventReceived(const QString &event, const QJsonObject &data);
        void onChatChunkReceived(const QByteArray &chunk);
        void onChatComplete(const WinGuider::Core::HttpService::HttpResponse &resp);
    public slots:
        void setTextFieldEnabled(bool enabled);
        void setConversation(const QString &name, const QString &id);

    private:
        void connectEvent();
        void applyTheme();
        void startChatRequest(const QString &message, const QString &uuid);
        void resetRequestState(bool clearPendingMessage);
        QString appendWaitingUserMessage(const QString &content);
        QString takeWaitingUserMessage(const QString &uuid);

    private:
        Ui::ChatArea *ui;
        QMap<QString, QString> m_waitingUserMessages;

        QString m_conversationId;
        const QString m_botId;
        const QString m_userId;
        QString m_pendingMessage;
        QString m_pendingUuid;

        bool isConversationAvailable;
        bool m_waitingForChatCreated = false;
        bool m_errorReportedForCurrentRequest = false;
        int m_retryCount = 0;
    };
} // WinGuider

#endif //WINGUIDER_CHATAREA_H