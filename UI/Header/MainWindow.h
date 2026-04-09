#ifndef WINGUIDER_MAINWINDOW_H
#define WINGUIDER_MAINWINDOW_H

#include <QMainWindow>

class ChatArea;
class QLabel;
class QListWidget;
class QListWidgetItem;
class QPushButton;
class QFrame;
class QPropertyAnimation;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;

private slots:
    void showSettingsDialog();
    void toggleSidebar();
    void createConversation();
    void deleteCurrentConversation();
    void activateConversation(QListWidgetItem *item);

private:
    void setupUi();
    void loadSettings();
    void refreshConversationList(const QString &preferredConversationId = QString());
    void updateHeaderTitle(const QString &conversationName);

    ChatArea *m_chatArea = nullptr;
    QLabel *m_titleLabel = nullptr;
    QListWidget *m_conversationList = nullptr;
    QFrame *m_sidebarFrame = nullptr;
    QPushButton *m_toggleSidebarButton = nullptr;
    QPropertyAnimation *m_sidebarAnimation = nullptr;
    int m_sidebarExpandedWidth = 300;
    bool m_isSidebarVisible = true;
};

#endif // WINGUIDER_MAINWINDOW_H
