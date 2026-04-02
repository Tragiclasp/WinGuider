//
// Created by homat on 2026/1/13.
//

#ifndef WINGUIDER_MAIN_WINDOW_H
#define WINGUIDER_MAIN_WINDOW_H

#include <QMainWindow>

namespace WinGuider {
    QT_BEGIN_NAMESPACE

    namespace Ui {
        class MainWindow;
    }

    QT_END_NAMESPACE

    class MainWindow final : public QMainWindow {
        Q_OBJECT

    public:
        explicit MainWindow(QWidget *parent = nullptr);

        ~MainWindow() override;

    signals:
        void conversationChanged(int index);
        void textFieldAvailableChanged(bool available);
        void currentConversationChanged(const QString &name, const QString &id);

    private slots:
        void onNewConversation();
        void onConversationChanged(int index);
        void onDeleteConversation();
        void showUserActionRequiredDialog(const QString &title, const QString &message);

    private:
        void applyTheme();
        void connectEvent();
        void updateConversations();

    private:
        Ui::MainWindow *ui;

        QString m_conversationId;
        const QString m_botId;
        const QString m_userId;
    };
} // WinGuider

#endif //WINGUIDER_MAIN_WINDOW_H