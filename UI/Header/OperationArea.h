//
// Created by homat on 2026/1/29.
//

#ifndef WINGUIDER_OPERATIONAREA_H
#define WINGUIDER_OPERATIONAREA_H

#include <QWidget>

#include "HttpService.h"
#include "WinOperation.h"

namespace WinGuider {
    QT_BEGIN_NAMESPACE

    namespace Ui {
        class OperationArea;
    }

    QT_END_NAMESPACE

    class OperationArea final : public QWidget {
        Q_OBJECT

    public:
        explicit OperationArea(QWidget *parent = nullptr);

        ~OperationArea() override;

    signals:
        void chatEventReceived(const QString &event, const QJsonObject &data);
        void chatChunkReceived(const QByteArray &chunk);
        void chatComplete(const WinGuider::Core::HttpService::HttpResponse &resp);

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
        void startExecute(const QJsonObject &commandObject);
        QString appendWaitingUserMessage(const QString &content);
        QString takeWaitingUserMessage(const QString &uuid);

    private:
        Ui::OperationArea *ui;
        QMap<QString, QString> m_waitingUserMessages;

        QString m_conversationId;
        const QString m_botId;
        const QString m_userId;

        bool isConversationAvailable;

        Core::WinOperation::BasicCmdArg basicArg;
    };
} // WinGuider

#endif //WINGUIDER_OPERATIONAREA_H