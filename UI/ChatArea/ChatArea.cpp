#include "ChatArea.h"

#include <QCheckBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QLabel>
#include <QRegularExpression>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollArea>
#include <QScrollBar>
#include <QShortcut>
#include <QStyle>
#include <QTextEdit>
#include <QTimer>
#include <QVBoxLayout>

#include "HttpService/AIService.h"
#include "MessageView.h"
#include "OperationArea.h"

namespace {
    QString extractTextFromValue(const QJsonValue &value, int depth = 0) {
        if (depth > 6 || value.isUndefined() || value.isNull()) {
            return {};
        }

        if (value.isString()) {
            const QString text = value.toString().trimmed();
            if ((text.startsWith('{') && text.endsWith('}')) || (text.startsWith('[') && text.endsWith(']'))) {
                QJsonParseError parseError;
                const QJsonDocument nestedDocument = QJsonDocument::fromJson(text.toUtf8(), &parseError);
                if (parseError.error == QJsonParseError::NoError) {
                    if (nestedDocument.isObject()) {
                        const QString nestedText = extractTextFromValue(nestedDocument.object(), depth + 1);
                        if (!nestedText.isEmpty()) {
                            return nestedText;
                        }
                    }
                    if (nestedDocument.isArray()) {
                        const QString nestedText = extractTextFromValue(nestedDocument.array(), depth + 1);
                        if (!nestedText.isEmpty()) {
                            return nestedText;
                        }
                    }
                }
            }
            return text;
        }

        if (value.isArray()) {
            QStringList parts;
            const QJsonArray array = value.toArray();
            for (const QJsonValue &item : array) {
                const QString extracted = extractTextFromValue(item, depth + 1);
                if (!extracted.isEmpty() && !parts.contains(extracted)) {
                    parts << extracted;
                }
            }
            return parts.join(QStringLiteral("\n"));
        }

        if (value.isObject()) {
            const QJsonObject object = value.toObject();
            const QStringList preferredKeys = {
                QStringLiteral("content"),
                QStringLiteral("text"),
                QStringLiteral("answer"),
                QStringLiteral("output"),
                QStringLiteral("message"),
                QStringLiteral("msg"),
                QStringLiteral("delta"),
                QStringLiteral("data")
            };

            for (const QString &key : preferredKeys) {
                if (!object.contains(key)) {
                    continue;
                }

                const QString extracted = extractTextFromValue(object.value(key), depth + 1);
                if (!extracted.isEmpty()) {
                    return extracted;
                }
            }

            QStringList parts;
            for (auto iterator = object.constBegin(); iterator != object.constEnd(); ++iterator) {
                const QString key = iterator.key().toLower();
                if (key == QStringLiteral("id")
                    || key.endsWith(QStringLiteral("_id"))
                    || key == QStringLiteral("role")
                    || key == QStringLiteral("type")
                    || key == QStringLiteral("status")
                    || key == QStringLiteral("index")
                    || key == QStringLiteral("meta_data")
                    || key == QStringLiteral("source")
                    || key == QStringLiteral("mode")
                    || key == QStringLiteral("last_error")) {
                    continue;
                }

                const QString extracted = extractTextFromValue(iterator.value(), depth + 1);
                if (!extracted.isEmpty() && !parts.contains(extracted)) {
                    parts << extracted;
                }
            }
            return parts.join(QStringLiteral("\n"));
        }

        return {};
    }

    MessageView::Role roleFromString(const QString &roleText) {
        const QString lowered = roleText.trimmed().toLower();
        if (lowered.contains(QStringLiteral("assistant")) || lowered.contains(QStringLiteral("bot")) || lowered.contains(QStringLiteral("model"))) {
            return MessageView::Role::Assistant;
        }
        if (lowered.contains(QStringLiteral("user")) || lowered.contains(QStringLiteral("human"))) {
            return MessageView::Role::User;
        }
        return MessageView::Role::System;
    }

    void refreshButtonStyle(QPushButton *button, const bool active) {
        button->setObjectName(active ? QStringLiteral("modeActiveButton") : QString());
        button->style()->unpolish(button);
        button->style()->polish(button);
        button->update();
    }

    QString extractAssistantDisplayContent(const QJsonObject &payload) {
        const QString role = payload.value(QStringLiteral("role")).toString().trimmed().toLower();
        const QString type = payload.value(QStringLiteral("type")).toString().trimmed().toLower();
        const QString contentType = payload.value(QStringLiteral("content_type")).toString().trimmed().toLower();

        if (!role.isEmpty() && role != QStringLiteral("assistant")) {
            return {};
        }
        if (!type.isEmpty() && type != QStringLiteral("answer")) {
            return {};
        }
        if (!contentType.isEmpty() && contentType != QStringLiteral("text")) {
            return {};
        }

        const QString content = payload.value(QStringLiteral("content")).toString();
        const QString trimmed = content.trimmed();
        if (trimmed.isEmpty()) {
            return {};
        }

        if ((trimmed.startsWith('{') && trimmed.endsWith('}')) || (trimmed.startsWith('[') && trimmed.endsWith(']'))) {
            QJsonParseError parseError;
            const QJsonDocument document = QJsonDocument::fromJson(trimmed.toUtf8(), &parseError);
            if (parseError.error == QJsonParseError::NoError && document.isObject()) {
                const QJsonObject object = document.object();
                const QString msgType = object.value(QStringLiteral("msg_type")).toString().trimmed().toLower();
                if (msgType == QStringLiteral("generate_answer_finish")
                    || msgType == QStringLiteral("knowledge_recall")
                    || msgType == QStringLiteral("tool_response")
                    || msgType == QStringLiteral("workflow")
                    || msgType == QStringLiteral("verbose")) {
                    return {};
                }
            }
        }

        return content;
    }

    struct AssistantResponseRenderResult {
        QString displayText;
        QString commandScript;
        bool hasCommands = false;
    };

    AssistantResponseRenderResult renderAssistantResponse(const QString &rawText) {
        AssistantResponseRenderResult result;
        result.displayText = rawText;

        static const QRegularExpression codeBlockRegex(
            QStringLiteral("```(?:[A-Za-z0-9_+-]+)?\\s*([\\s\\S]*?)```"));

        QRegularExpressionMatchIterator iterator = codeBlockRegex.globalMatch(rawText);
        if (!iterator.hasNext()) {
            return result;
        }

        QString display;
        QStringList commands;
        int lastIndex = 0;

        while (iterator.hasNext()) {
            const QRegularExpressionMatch match = iterator.next();
            display += rawText.mid(lastIndex, match.capturedStart() - lastIndex);
            display += QObject::tr("Executing commands");

            const QString blockText = match.captured(1).trimmed();
            QJsonParseError parseError;
            const QJsonDocument document = QJsonDocument::fromJson(blockText.toUtf8(), &parseError);
            if (parseError.error == QJsonParseError::NoError && document.isObject()) {
                const QJsonArray commandArray = document.object().value(QStringLiteral("commands")).toArray();
                for (const QJsonValue &value : commandArray) {
                    const QString command = value.toString().trimmed();
                    if (!command.isEmpty()) {
                        commands << command;
                    }
                }
            }

            lastIndex = match.capturedEnd();
        }

        display += rawText.mid(lastIndex);
        display.replace(QRegularExpression(QStringLiteral("\\n{3,}")), QStringLiteral("\n\n"));
        result.displayText = display.trimmed();
        result.commandScript = commands.join(QStringLiteral("\n"));
        result.hasCommands = !result.commandScript.isEmpty();
        return result;
    }
}

ChatArea::ChatArea(QWidget *parent)
    : QWidget(parent) {
    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(16);

    m_messageScrollArea = new QScrollArea(this);
    m_messageScrollArea->setWidgetResizable(true);
    m_messageScrollArea->setFrameShape(QFrame::NoFrame);
    m_messageScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    rootLayout->addWidget(m_messageScrollArea, 12);

    m_messageContainer = new QWidget(m_messageScrollArea);
    m_messagesLayout = new QVBoxLayout(m_messageContainer);
    m_messagesLayout->setContentsMargins(14, 14, 14, 14);
    m_messagesLayout->setSpacing(12);
    m_messagesLayout->addStretch();
    m_messageScrollArea->setWidget(m_messageContainer);

    m_streamFlushTimer = new QTimer(this);
    m_streamFlushTimer->setInterval(24);
    m_streamFlushTimer->setSingleShot(false);
    connect(m_streamFlushTimer, &QTimer::timeout, this, &ChatArea::flushPendingStreamText);

    m_thinkingTimer = new QTimer(this);
    m_thinkingTimer->setInterval(320);
    m_thinkingTimer->setSingleShot(false);
    connect(m_thinkingTimer, &QTimer::timeout, this, [this]() {
        if (m_pendingAssistantMessage == nullptr || !m_streamedReply.isEmpty() || !m_pendingUiDelta.isEmpty()) {
            m_thinkingTimer->stop();
            return;
        }

        m_thinkingDotCount = (m_thinkingDotCount + 1) % 4;
        const QString dots(m_thinkingDotCount, QChar('.'));
        m_pendingAssistantMessage->setText(tr("Thinking%1").arg(dots));
    });

    m_inputCard = new QFrame(this);
    m_inputCard->setObjectName(QStringLiteral("cardFrame"));
    auto *inputCardLayout = new QVBoxLayout(m_inputCard);
    inputCardLayout->setContentsMargins(12, 12, 12, 12);
    inputCardLayout->setSpacing(10);

    auto *modeLayout = new QHBoxLayout();
    modeLayout->setSpacing(8);
    m_operateModeButton = new QPushButton(tr("Operate"), m_inputCard);
    connect(m_operateModeButton, &QPushButton::clicked, this, [this]() { setMode(Mode::Operate); });
    modeLayout->addWidget(m_operateModeButton);

    m_autoExecuteCheckBox = new QCheckBox(tr("Auto run"), m_inputCard);
    m_autoExecuteCheckBox->setToolTip(tr("Automatically run assistant commands without opening the operate panel."));
    modeLayout->addWidget(m_autoExecuteCheckBox);
    modeLayout->addStretch();
    inputCardLayout->addLayout(modeLayout);

    auto *chatInputRow = new QWidget(m_inputCard);
    auto *chatInputLayout = new QHBoxLayout(chatInputRow);
    chatInputLayout->setContentsMargins(0, 0, 0, 0);
    chatInputLayout->setSpacing(8);

    m_inputEdit = new QTextEdit(chatInputRow);
    m_inputEdit->setPlaceholderText(tr("Type your message here..."));
    m_inputEdit->setMinimumHeight(72);
    m_inputEdit->setMaximumHeight(140);
    chatInputLayout->addWidget(m_inputEdit, 1);

    m_sendButton = new QPushButton(tr("Send"), chatInputRow);
    m_sendButton->setObjectName(QStringLiteral("primaryButton"));
    connect(m_sendButton, &QPushButton::clicked, this, &ChatArea::sendCurrentMessage);
    chatInputLayout->addWidget(m_sendButton, 0, Qt::AlignBottom);

    auto *sendShortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Return), m_inputEdit);
    connect(sendShortcut, &QShortcut::activated, this, &ChatArea::sendCurrentMessage);
    inputCardLayout->addWidget(chatInputRow);

    auto *footnoteLabel = new QLabel(tr("AI may produce inaccurate information. Please verify important details before acting on them."), m_inputCard);
    footnoteLabel->setWordWrap(true);
    footnoteLabel->setObjectName(QStringLiteral("secondaryLabel"));
    inputCardLayout->addWidget(footnoteLabel);

    rootLayout->addWidget(m_inputCard);

    m_operationOverlay = new QFrame(this);
    m_operationOverlay->setObjectName(QStringLiteral("panelFrame"));
    m_operationOverlay->hide();

    auto *overlayLayout = new QVBoxLayout(m_operationOverlay);
    overlayLayout->setContentsMargins(14, 14, 14, 14);
    overlayLayout->setSpacing(10);

    auto *overlayHeaderLayout = new QHBoxLayout();
    auto *overlayTitle = new QLabel(tr("Operate Panel"), m_operationOverlay);
    overlayTitle->setStyleSheet(QStringLiteral("font-size: 12pt; font-weight: 600; background-color: transparent;"));
    overlayHeaderLayout->addWidget(overlayTitle);
    overlayHeaderLayout->addStretch();

    m_closeOperateButton = new QPushButton(QStringLiteral("×"), m_operationOverlay);
    m_closeOperateButton->setFixedSize(32, 32);
    m_closeOperateButton->setToolTip(tr("Close operate panel"));
    m_closeOperateButton->setStyleSheet(QStringLiteral("font-size: 16pt; font-weight: 700; padding: 0;"));
    connect(m_closeOperateButton, &QPushButton::clicked, this, [this]() { setMode(Mode::Chat); });
    overlayHeaderLayout->addWidget(m_closeOperateButton);
    overlayLayout->addLayout(overlayHeaderLayout);

    auto *operationScrollArea = new QScrollArea(m_operationOverlay);
    operationScrollArea->setWidgetResizable(true);
    operationScrollArea->setFrameShape(QFrame::NoFrame);
    operationScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    operationScrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

    m_operationArea = new OperationArea();
    operationScrollArea->setWidget(m_operationArea);
    overlayLayout->addWidget(operationScrollArea, 1);

    m_overlayAnimation = new QPropertyAnimation(m_operationOverlay, "geometry", this);
    m_overlayAnimation->setDuration(220);
    m_overlayAnimation->setEasingCurve(QEasingCurve::OutCubic);
    connect(m_overlayAnimation, &QPropertyAnimation::finished, this, [this]() {
        if (!m_operationOverlayVisible && m_operationOverlay != nullptr) {
            m_operationOverlay->hide();
        }
    });

    setMode(Mode::Chat);
    updateOperationOverlayGeometry(false);
    addWelcomeMessage();
}

void ChatArea::setConversation(const QString &conversationId, const QString &conversationName) {
    m_conversationId = conversationId;
    m_conversationName = conversationName;

    clearMessages();
    if (m_conversationId.isEmpty()) {
        addWelcomeMessage();
        addSystemMessage(tr("Create or select a conversation from the sidebar to begin."));
        return;
    }

    addSystemMessage(tr("Loading conversation history for \"%1\"...").arg(m_conversationName));
    loadConversationHistory();
}

void ChatArea::setSessionSettings(const QString &botId, const QString &userId) {
    m_botId = botId.trimmed();
    m_userId = userId.trimmed();
    if (m_userId.isEmpty()) {
        m_userId = QStringLiteral("desktop-user");
    }
}

void ChatArea::addSystemMessage(const QString &text) {
    appendMessage(MessageView::Role::System, text);
}

QString ChatArea::botId() const {
    return m_botId;
}

QString ChatArea::userId() const {
    return m_userId;
}

void ChatArea::sendCurrentMessage() {
    if (m_isChatBusy) {
        addSystemMessage(tr("The assistant is still replying. Please wait a moment."));
        return;
    }

    const QString text = m_inputEdit->toPlainText().trimmed();
    if (text.isEmpty()) {
        return;
    }

    if (m_conversationId.isEmpty()) {
        addSystemMessage(tr("Please create or select a conversation first."));
        return;
    }

    if (m_botId.isEmpty()) {
        addSystemMessage(tr("Please set the Bot ID from Settings before sending requests."));
        return;
    }

    m_inputEdit->clear();
    startChatRequest(text);
}

void ChatArea::setMode(const Mode mode) {
    m_mode = mode;
    m_operationOverlayVisible = (mode == Mode::Operate);
    refreshButtonStyle(m_operateModeButton, mode == Mode::Operate);
    toggleOperationOverlay(m_operationOverlayVisible, true);
}

void ChatArea::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    updateOperationOverlayGeometry(m_operationOverlayVisible);
}

void ChatArea::setChatBusy(const bool busy) {
    m_isChatBusy = busy;
    m_sendButton->setEnabled(!busy);
    m_inputEdit->setReadOnly(busy);
}

void ChatArea::clearMessages() {
    if (m_messagesLayout == nullptr) {
        return;
    }

    while (m_messagesLayout->count() > 1) {
        QLayoutItem *item = m_messagesLayout->takeAt(0);
        if (item == nullptr) {
            continue;
        }

        if (QWidget *widget = item->widget()) {
            widget->deleteLater();
        }
        delete item;
    }

    m_pendingAssistantMessage = nullptr;
    m_streamedReply.clear();
    m_pendingUiDelta.clear();
    m_thinkingDotCount = 0;
    if (m_streamFlushTimer != nullptr) {
        m_streamFlushTimer->stop();
    }
    if (m_thinkingTimer != nullptr) {
        m_thinkingTimer->stop();
    }
}

void ChatArea::addWelcomeMessage() {
    appendMessage(
        MessageView::Role::Assistant,
        tr("Hello! I am your desktop assistant. Use Chat mode for AI conversation, or switch to Operate mode to run Windows automation commands from the built-in core module."));
}

MessageView *ChatArea::appendMessage(const MessageView::Role role, const QString &text) {
    auto *view = new MessageView(role, text, m_messageContainer);
    m_messagesLayout->insertWidget(m_messagesLayout->count() - 1, view);
    scrollToBottom();
    return view;
}

void ChatArea::loadConversationHistory() {
    using namespace WinGuider::Core::HttpService;

    const QString requestedConversationId = m_conversationId;
    AIService::retrieveConversationAsync(
        requestedConversationId,
        true,
        false,
        [this, requestedConversationId](const HttpResponse &response) {
            if (requestedConversationId != m_conversationId) {
                return;
            }

            clearMessages();

            if (response.hasError()) {
                addWelcomeMessage();
                addSystemMessage(response.userMessage.isEmpty()
                    ? tr("Unable to load the remote conversation history.")
                    : response.userMessage);
                return;
            }

            QJsonParseError parseError;
            const QJsonDocument document = QJsonDocument::fromJson(response.data, &parseError);
            if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
                addWelcomeMessage();
                return;
            }

            const QJsonObject rootObject = document.object();
            const QJsonArray messages = rootObject.value(QStringLiteral("data")).toObject().value(QStringLiteral("messages")).toArray();

            bool hasHistory = false;
            for (const QJsonValue &value : messages) {
                if (!value.isObject()) {
                    continue;
                }

                const QJsonObject messageObject = value.toObject();
                const QString roleText = messageObject.value(QStringLiteral("role")).toString(
                    messageObject.value(QStringLiteral("type")).toString());
                const QString content = extractTextFromValue(messageObject.value(QStringLiteral("content")));

                if (content.isEmpty()) {
                    continue;
                }

                const AssistantResponseRenderResult rendered = renderAssistantResponse(content);
                appendMessage(roleFromString(roleText), rendered.displayText.isEmpty() ? content : rendered.displayText);
                hasHistory = true;
            }

            if (!hasHistory) {
                addWelcomeMessage();
            }
        });
}

void ChatArea::startChatRequest(const QString &text) {
    using namespace WinGuider::Core::HttpService;

    appendMessage(MessageView::Role::User, text);
    m_pendingAssistantMessage = nullptr;
    m_streamedReply.clear();
    m_pendingUiDelta.clear();
    m_lastAppliedCommandScript.clear();
    m_thinkingDotCount = 0;
    if (m_streamFlushTimer != nullptr) {
        m_streamFlushTimer->stop();
    }
    if (m_thinkingTimer != nullptr) {
        m_thinkingTimer->stop();
    }
    setChatBusy(true);

    const QString requestedConversationId = m_conversationId;
    AIService::chatAsync(
        requestedConversationId,
        m_botId,
        m_userId,
        text,
        QJsonObject{{QStringLiteral("source"), QStringLiteral("desktop")}, {QStringLiteral("mode"), m_mode == Mode::Chat ? QStringLiteral("chat") : QStringLiteral("operate")}},
        true,
        [this, requestedConversationId](const QString &eventName, const QJsonObject &payload) {
            if (requestedConversationId != m_conversationId) {
                return;
            }

            const QString normalizedEvent = eventName.trimmed().toLower();

            if (normalizedEvent == QStringLiteral("error")) {
                const QString errorText = payload.value(QStringLiteral("msg")).toString().trimmed();
                if (!errorText.isEmpty()) {
                    QMetaObject::invokeMethod(this, [this, errorText]() {
                        addSystemMessage(errorText);
                    }, Qt::QueuedConnection);
                }
                return;
            }

            if (normalizedEvent == QStringLiteral("conversation.chat.in_progress")) {
                QMetaObject::invokeMethod(this, [this]() {
                    m_streamedReply.clear();
                    m_pendingUiDelta.clear();
                    if (m_streamFlushTimer != nullptr) {
                        m_streamFlushTimer->stop();
                    }
                    if (m_thinkingTimer != nullptr) {
                        m_thinkingTimer->stop();
                    }
                    if (m_pendingAssistantMessage == nullptr) {
                        m_pendingAssistantMessage = appendMessage(MessageView::Role::Assistant, tr("Thinking"));
                    } else {
                        m_pendingAssistantMessage->setText(tr("Thinking"));
                    }
                    m_thinkingDotCount = 0;
                    if (m_thinkingTimer != nullptr) {
                        m_thinkingTimer->start();
                    }
                    scrollToBottom();
                }, Qt::QueuedConnection);
                return;
            }

            if (normalizedEvent == QStringLiteral("conversation.message.delta")) {
                const QString deltaText = extractAssistantDisplayContent(payload);
                if (!deltaText.isEmpty()) {
                    QMetaObject::invokeMethod(this, [this, deltaText]() {
                        if (m_pendingAssistantMessage == nullptr) {
                            m_pendingAssistantMessage = appendMessage(MessageView::Role::Assistant, QString());
                        }
                        if (m_thinkingTimer != nullptr && m_thinkingTimer->isActive()) {
                            m_thinkingTimer->stop();
                        }
                        m_pendingUiDelta += deltaText;
                        if (m_streamFlushTimer != nullptr && !m_streamFlushTimer->isActive()) {
                            m_streamFlushTimer->start();
                        }
                    }, Qt::QueuedConnection);
                }
                return;
            }

            if (normalizedEvent == QStringLiteral("conversation.message.completed")) {
                const QString completedText = extractAssistantDisplayContent(payload);
                if (!completedText.isEmpty()) {
                    QMetaObject::invokeMethod(this, [this, completedText]() {
                        if (m_streamFlushTimer != nullptr && m_streamFlushTimer->isActive()) {
                            m_streamFlushTimer->stop();
                        }
                        if (m_thinkingTimer != nullptr && m_thinkingTimer->isActive()) {
                            m_thinkingTimer->stop();
                        }
                        m_pendingUiDelta.clear();
                        if (m_pendingAssistantMessage == nullptr) {
                            m_pendingAssistantMessage = appendMessage(MessageView::Role::Assistant, QString());
                        }
                        m_streamedReply = completedText;
                        applyAssistantResponseContent(m_streamedReply, true);
                        scrollToBottom();
                    }, Qt::QueuedConnection);
                }
                return;
            }

            if (normalizedEvent == QStringLiteral("conversation.chat.completed")) {
                QMetaObject::invokeMethod(this, [this]() {
                    flushPendingStreamText();
                    scrollToBottom();
                }, Qt::QueuedConnection);
                return;
            }
        },
        [](const QByteArray &) {
        },
        [this, requestedConversationId](const HttpResponse &response) {
            if (requestedConversationId != m_conversationId) {
                return;
            }

            QMetaObject::invokeMethod(this, [this, response]() {
                if (m_streamFlushTimer != nullptr && m_streamFlushTimer->isActive()) {
                    m_streamFlushTimer->stop();
                }
                if (m_thinkingTimer != nullptr && m_thinkingTimer->isActive()) {
                    m_thinkingTimer->stop();
                }
                flushPendingStreamText();
                setChatBusy(false);

                QString finalText = m_streamedReply.trimmed();
                if (finalText.isEmpty()) {
                    finalText = response.userMessage.trimmed();
                }
                if (finalText.isEmpty() && response.hasError()) {
                    finalText = tr("The request finished without a readable error message.");
                }

                if (!finalText.isEmpty()) {
                    if (m_pendingAssistantMessage != nullptr) {
                        applyAssistantResponseContent(finalText, true);
                        m_pendingAssistantMessage = nullptr;
                    } else {
                        const AssistantResponseRenderResult rendered = renderAssistantResponse(finalText);
                        appendMessage(response.hasError() ? MessageView::Role::System : MessageView::Role::Assistant,
                                      rendered.displayText.isEmpty() ? finalText : rendered.displayText);
                        if (!response.hasError() && rendered.hasCommands && m_operationArea != nullptr) {
                            m_operationArea->setCommandScript(rendered.commandScript);
                            setMode(Mode::Operate);
                        }
                    }
                }

                m_pendingUiDelta.clear();
                scrollToBottom();
            }, Qt::QueuedConnection);
        });
}

void ChatArea::applyAssistantResponseContent(const QString &rawText, const bool activateCommands) {
    const AssistantResponseRenderResult rendered = renderAssistantResponse(rawText);
    const QString displayText = rendered.displayText.isEmpty() ? rawText.trimmed() : rendered.displayText;

    if (m_pendingAssistantMessage == nullptr) {
        m_pendingAssistantMessage = appendMessage(MessageView::Role::Assistant, QString());
    }
    m_pendingAssistantMessage->setText(displayText);

    if (!activateCommands || !rendered.hasCommands || m_operationArea == nullptr) {
        return;
    }

    if (m_lastAppliedCommandScript == rendered.commandScript) {
        return;
    }
    m_lastAppliedCommandScript = rendered.commandScript;

    m_operationArea->setCommandScript(rendered.commandScript);

    if (m_autoExecuteCheckBox != nullptr && m_autoExecuteCheckBox->isChecked()) {
        QTimer::singleShot(0, this, [this]() {
            if (m_operationArea != nullptr) {
                m_operationArea->runLoadedCommands();
            }
        });
        return;
    }

    setMode(Mode::Operate);
}

void ChatArea::toggleOperationOverlay(const bool visible, const bool animated) {
    if (m_operationOverlay == nullptr || m_inputCard == nullptr) {
        return;
    }

    const int sideMargin = 8;
    const int bottomGap = 8;
    const int availableHeight = qMax(240, height() - 16);
    const int preferredHeight = qMax(460, (height() * 4) / 5);
    const int overlayHeight = qMin(availableHeight, preferredHeight);
    const int overlayWidth = qMax(320, width() - sideMargin * 2);
    const int shownTop = qMax(4, height() - overlayHeight - bottomGap);
    const QRect shownRect(sideMargin, shownTop, overlayWidth, overlayHeight);
    const QRect hiddenRect(sideMargin, height() + 4, overlayWidth, overlayHeight);

    m_operationOverlay->raise();

    if (!animated || m_overlayAnimation == nullptr) {
        m_operationOverlay->setGeometry(visible ? shownRect : hiddenRect);
        m_operationOverlay->setVisible(visible);
        return;
    }

    m_overlayAnimation->stop();
    m_operationOverlay->setVisible(true);
    m_overlayAnimation->setStartValue(m_operationOverlay->isVisible() ? m_operationOverlay->geometry() : hiddenRect);
    m_overlayAnimation->setEndValue(visible ? shownRect : hiddenRect);
    m_overlayAnimation->start();
}

void ChatArea::updateOperationOverlayGeometry(const bool visible) {
    toggleOperationOverlay(visible, false);
}

void ChatArea::flushPendingStreamText() {
    if (m_pendingUiDelta.isEmpty()) {
        if (m_streamFlushTimer != nullptr) {
            m_streamFlushTimer->stop();
        }
        return;
    }

    if (m_pendingAssistantMessage == nullptr) {
        m_pendingAssistantMessage = appendMessage(MessageView::Role::Assistant, QString());
    }

    m_streamedReply += m_pendingUiDelta;
    m_pendingUiDelta.clear();
    const AssistantResponseRenderResult rendered = renderAssistantResponse(m_streamedReply);
    m_pendingAssistantMessage->setText(rendered.displayText.isEmpty() ? m_streamedReply : rendered.displayText);
    scrollToBottom();

    if (m_streamFlushTimer != nullptr && m_pendingUiDelta.isEmpty()) {
        m_streamFlushTimer->stop();
    }
}

void ChatArea::scrollToBottom() {
    QTimer::singleShot(0, this, [this]() {
        if (m_messageScrollArea != nullptr && m_messageScrollArea->verticalScrollBar() != nullptr) {
            m_messageScrollArea->verticalScrollBar()->setValue(m_messageScrollArea->verticalScrollBar()->maximum());
        }
    });
}
