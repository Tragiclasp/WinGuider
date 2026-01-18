
#include "ChatArea.h"
#include "ui_ChatArea.h"
#include "ThemeManager.h"
#include <QDebug>
#include <QInputDialog>
#include <QMessageBox>
#include <QPointer>
#include <QTextBlock>

namespace WinGuider {
    ChatArea::ChatArea(QWidget *parent) : QWidget(parent), ui(new Ui::ChatArea), m_botId("7594006942637490227"), m_userId("WinGuiderUser") {
        ui->setupUi(this);
        applyTheme();

        // 加载会话列表（阻止信号以避免多次触发）
        ui->conversationComboBox->blockSignals(true);
        loadConversations();
        ui->conversationComboBox->blockSignals(false);

        // 如果有会话，手动选中第一个
        if (ui->conversationComboBox->count() > 0) {
            ui->conversationComboBox->setCurrentIndex(0);
            onConversationChanged(0);
        }
    }
    
    void ChatArea::applyTheme() const {
        const auto &themeManager = ThemeManager::instance();
        
        // Apply message display styles
        ui->messageDisplay->setReadOnly(true);
        ui->messageDisplay->setStyleSheet(themeManager.generateStyleSheet("QTextEdit"));
        
        // Apply input field styles
        ui->inputField->setStyleSheet(themeManager.generateStyleSheet("QLineEdit"));
        
        // Apply send button styles
        ui->sendButton->setStyleSheet(themeManager.generateStyleSheet("QPushButton_Primary"));
    }

    ChatArea::~ChatArea() {
        delete ui;
    }

    void ChatArea::onSendMessage() {
        const QString message = ui->inputField->text();
        if (message.isEmpty()) return;

        // 检查是否已选择会话
        if (m_conversationId.isEmpty()) {
            QMessageBox::warning(this, "No Conversation", "Please create or select a conversation first.");
            return;
        }

        appendWaitingUserMessage(message);
    }

    void ChatArea::setConversationContext(const QString &convId, const QString &botId, const QString &userId) {
        m_conversationId = convId;
        m_botId = botId;
        m_userId = userId;
    }

    void ChatArea::onEventReceived(const QString &event, const QJsonObject &data) {
        qDebug() << "Event:" << event << "Data:" << data;
        if (event == "conversation.message.delta") {
            // 处理文本增量（打字机效果）
            if (data.contains("content")) {
                const QJsonValue dv = data.value("content");
                QString deltaText;
                if (dv.isString()) {
                    deltaText = dv.toString();
                    qDebug() << "Delta parsed as string";
                } else if (dv.isObject()) {
                    const QJsonObject dobj = dv.toObject();
                    if (dobj.contains("text") && dobj.value("text").isString()) {
                        deltaText = dobj.value("text").toString();
                        qDebug() << "Delta parsed from object.text";
                    } else if (dobj.contains("content") && dobj.value("content").isString()) {
                        deltaText = dobj.value("content").toString();
                        qDebug() << "Delta parsed from object.content";
                    }
                }

                if (!deltaText.isEmpty()) {
                    displayStreamingDelta(deltaText);
                } else {
                    qDebug() << "Delta present but could not parse text; raw delta:" << dv;
                }
            }
        }
        else if (event == "conversation.message.completed") {
            // 消息完成：显示完整消息
            if (data.contains("content")) {
                const QString msg = data.value("content").toString();
                qDebug() << "Recommended:" << msg;
            }
        }
        else if (event == "conversation.chat.created") {
            if (data.contains("meta_data")) {
                const QJsonObject msgObj = data.value("meta_data").toObject();
                // 获取完整内容
                if (const QString uuid = msgObj.value("uuid").toString(); !uuid.isEmpty()) {
                    const auto content = takeWaitingUserMessage(uuid);

                    // 显示用户消息
                    displayMessage("You", takeWaitingUserMessage(content));
                    ui->inputField->clear();
                    ui->inputField->setFocus();

                    // 清空缓冲
                    m_currentStreamingBuffer.clear();
                }
            }
        }
        else if (event == "conversation.chat.completed") {
            // 对话完成（业务层面）
            qDebug() << "Chat completed";
            // 消息完成：显示时间戳
            if (data.contains("completed_at")) {
                displayTime(data.value("completed_at").toInteger());
            }
        }
        else if (event == "conversation.chat.failed") {
            // 对话失败
            if (data.contains("last_error")) {
                const QJsonObject errObj = data.value("last_error").toObject();
                const QString errMsg = errObj.value("msg").toString();
                ui->messageDisplay->append("Error: " + errMsg);
            }
        }
        else if (event == "conversation.chat.requires_action") {
            // 需要工具调用（此处可扩展）
            qDebug() << "Requires action:" << data;
        }
        else if (event == "done") {
            // 流式传输正常结束
            qDebug() << "Stream done";
        }
    }

    void ChatArea::onChunkReceived(const QByteArray &chunk) {
        // 可选：用于低级数据处理
        qDebug() << "Raw chunk received, size:" << chunk.size();
        // 显示前 100 个字符用于调试
        if (!chunk.isEmpty()) {
            qDebug() << "Chunk preview:" << chunk.left(100);
        }
    }

    void ChatArea::onChatComplete(const WinGuider::Core::HttpService::HttpResponse &resp) {
        qDebug() << "Chat request complete. Status:" << resp.statusCode;
        if (resp.statusCode >= 400) {
            ui->messageDisplay->append("Error: HTTP " + QString::number(resp.statusCode) + " - " + resp.errorString);
        }
    }

    void ChatArea::displayTime(const qint64 &time) {
        const QString formatted = QDateTime::fromSecsSinceEpoch(time).toString();
        ui->messageDisplay->append(formatted);
    }

    void ChatArea::displayMessage(const QString &role, const QString &content) {
        const QString formatted = role + ": " + content;
        ui->messageDisplay->append(formatted);
    }

    void ChatArea::displayStreamingDelta(const QString &delta) {
        m_currentStreamingBuffer.append(delta);
        // 实时显示流式内容
        // 只显示一行，逐步更新（打字机效果）
        QTextCursor cursor = ui->messageDisplay->textCursor();
        cursor.movePosition(QTextCursor::End);

        // 获取最后一个块文本
        QTextBlock block = cursor.block();
        const QString blockText = block.text();

        if (blockText.startsWith("Bot: ")) {
            // 如果最后一行是 Bot 的流式消息，则直接追加到该行
            cursor.insertText(delta);
        } else {
            // 否则在末尾新起一行（若文档非空，先换行）
            if (!ui->messageDisplay->document()->isEmpty())
                cursor.insertText("\n");
            cursor.insertText("Bot: " + delta);
        }

        // 将光标设置回编辑器并确保可见
        ui->messageDisplay->setTextCursor(cursor);
        ui->messageDisplay->ensureCursorVisible();
    }

    void ChatArea::onNewConversation() {
        bool ok;
        const QString name = QInputDialog::getText(this, "New Conversation", "Enter conversation name:", QLineEdit::Normal, "", &ok);
        if (!ok || name.isEmpty()) return;

        auto &manager = WinGuider::Core::ConversationManager::ConversationManager::instance();
        const auto conv = manager.createConversation(m_botId, name);

        // 重新加载会话列表并选中新创建的会话
        loadConversations();
        const int index = ui->conversationComboBox->findData(conv.id);
        if (index >= 0) {
            ui->conversationComboBox->blockSignals(true);
            ui->conversationComboBox->setCurrentIndex(index);
            ui->conversationComboBox->blockSignals(false);
            // 手动设置会话上下文，因为信号被阻止了
            onConversationChanged(index);
        }

        ui->messageDisplay->clear();
        ui->messageDisplay->append("Conversation '" + conv.name + "' created. Ready to chat!");
    }

    void ChatArea::onConversationChanged(int index) {
        // 避免无数据的索引触发处理
        if (index < 0) {
            m_conversationId.clear();
            ui->inputField->setEnabled(false);
            ui->sendButton->setEnabled(false);
            return;
        }

        const QString convId = ui->conversationComboBox->itemData(index).toString();
        if (convId.isEmpty()) {
            m_conversationId.clear();
            ui->inputField->setEnabled(false);
            ui->sendButton->setEnabled(false);
            return;
        }

        auto &manager = WinGuider::Core::ConversationManager::ConversationManager::instance();
        const auto conv = manager.getConversationById(convId);

        if (!conv.id.isEmpty()) {
            m_conversationId = conv.id;
            ui->inputField->setEnabled(true);
            ui->sendButton->setEnabled(true);
            ui->messageDisplay->clear();
            ui->messageDisplay->append("Switched to conversation: " + conv.name);
            qDebug() << "Selected conversation:" << conv.name << "(" << conv.id << ")";
        }
    }

    void ChatArea::loadConversations() const {
        auto &manager = WinGuider::Core::ConversationManager::ConversationManager::instance();
        const auto conversations = manager.getConversations();

        ui->conversationComboBox->clear();

        if (conversations.isEmpty()) {
            ui->conversationComboBox->addItem("No conversations", "");
            ui->inputField->setEnabled(false);
            ui->sendButton->setEnabled(false);
        } else {
            for (const auto &conv : conversations) {
                ui->conversationComboBox->addItem(conv.name, conv.id);
            }
        }
    }

    void ChatArea::updateConversationUI() {
        if (!m_conversationId.isEmpty()) {
            auto &manager = WinGuider::Core::ConversationManager::ConversationManager::instance();
            const auto conv = manager.getConversationById(m_conversationId);
            const int index = ui->conversationComboBox->findData(conv.id);
            if (index >= 0) {
                ui->conversationComboBox->blockSignals(true);
                ui->conversationComboBox->setCurrentIndex(index);
                ui->conversationComboBox->blockSignals(false);
            }
        }
    }
    QString ChatArea::appendWaitingUserMessage(const QString &content) {
        QString uuid = QUuid::createUuid().toString(QUuid::WithoutBraces);
        while (m_waitingUserMessages.contains(uuid)) {
            uuid = QUuid::createUuid().toString(QUuid::WithoutBraces);
        }
        m_waitingUserMessages.insert(uuid, content);
        qDebug() << "Append waiting user message:" << content << '(' << uuid << ')';

        if (m_waitingUserMessages.size() > 5) {
            m_waitingUserMessages.remove(m_waitingUserMessages.firstKey());
        }
        const QJsonObject meta_data = {
            {"uuid", uuid}
        };

        // 使用弱指针防止对象销毁时的悬垂指针
        QPointer weakThis = this;

        // 异步调用 AIService::chatAsync 发起对话（开启流式）
        m_currentRequestId = WinGuider::Core::HttpService::AIService::chatAsync(
            m_conversationId,
            m_botId,
            m_userId,
            content,
            meta_data,
            true,          // 开启流式
            [weakThis](const QString &event, const QJsonObject &data) {
                if (!weakThis) return;
                weakThis->onEventReceived(event, data);
            },
            [weakThis](const QByteArray &chunk) {
                if (!weakThis) return;
                weakThis->onChunkReceived(chunk);
            },
            [weakThis](const WinGuider::Core::HttpService::HttpResponse &resp) {
                if (!weakThis) return;
                weakThis->onChatComplete(resp);
            }
        );

        return uuid;
    }
    QString ChatArea::takeWaitingUserMessage(const QString &uuid) {
        if (m_waitingUserMessages.contains(uuid)) {
            const QString content = m_waitingUserMessages.value(uuid);
            qDebug() << "Catch user message:" << content << '(' << uuid << ')';
            return content;
        }
        return {};
    }
}
