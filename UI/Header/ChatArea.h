#ifndef WINGUIDER_CHATAREA_H
#define WINGUIDER_CHATAREA_H

#include <QWidget>

#include "MessageView.h"

class OperationArea;
class QCheckBox;
class QFrame;
class QTextEdit;
class QPushButton;
class QPropertyAnimation;
class QResizeEvent;
class QScrollArea;
class QTimer;
class QVBoxLayout;

class ChatArea : public QWidget {
    Q_OBJECT

public:
    enum class Mode {
        Chat,
        Operate
    };

    explicit ChatArea(QWidget *parent = nullptr);

    void setConversation(const QString &conversationId, const QString &conversationName);
    void setSessionSettings(const QString &botId, const QString &userId);
    void addSystemMessage(const QString &text);

    [[nodiscard]] QString botId() const;
    [[nodiscard]] QString userId() const;

private slots:
    void sendCurrentMessage();
    void flushPendingStreamText();

private:
    void setMode(Mode mode);
    void setChatBusy(bool busy);
    void clearMessages();
    void addWelcomeMessage();
    MessageView *appendMessage(MessageView::Role role, const QString &text);
    void loadConversationHistory();
    void startChatRequest(const QString &text);
    void applyAssistantResponseContent(const QString &rawText, bool activateCommands);
    void toggleOperationOverlay(bool visible, bool animated = true);
    void updateOperationOverlayGeometry(bool visible);
    void scrollToBottom();

protected:
    void resizeEvent(QResizeEvent *event) override;

    QScrollArea *m_messageScrollArea = nullptr;
    QWidget *m_messageContainer = nullptr;
    QVBoxLayout *m_messagesLayout = nullptr;
    QTextEdit *m_inputEdit = nullptr;
    QPushButton *m_sendButton = nullptr;
    QPushButton *m_operateModeButton = nullptr;
    QCheckBox *m_autoExecuteCheckBox = nullptr;
    QPushButton *m_closeOperateButton = nullptr;
    QFrame *m_inputCard = nullptr;
    QFrame *m_operationOverlay = nullptr;
    QPropertyAnimation *m_overlayAnimation = nullptr;
    OperationArea *m_operationArea = nullptr;
    MessageView *m_pendingAssistantMessage = nullptr;
    QTimer *m_streamFlushTimer = nullptr;
    QTimer *m_thinkingTimer = nullptr;

    QString m_conversationId;
    QString m_conversationName;
    QString m_botId;
    QString m_userId;
    QString m_streamedReply;
    QString m_pendingUiDelta;
    QString m_lastAppliedCommandScript;
    int m_thinkingDotCount = 0;
    Mode m_mode = Mode::Chat;
    bool m_operationOverlayVisible = false;
    bool m_isChatBusy = false;
};

#endif // WINGUIDER_CHATAREA_H
