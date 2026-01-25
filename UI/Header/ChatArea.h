
#ifndef WINGUIDER_CHATAREA_H
#define WINGUIDER_CHATAREA_H

#include <QWidget>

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

    private slots:
        void onNewConversation();
        void onConversationChanged(int index);
        void onDeleteConversation();

    private:
        void connectEvent();
        void updateConversations();
        void setTextFieldEnabled(bool enabled);

    private:
        Ui::ChatArea *ui;

    private:
        QString m_conversationId;
        const QString m_botId;
        const QString m_userId;
    };
} // WinGuider

#endif //WINGUIDER_CHATAREA_H