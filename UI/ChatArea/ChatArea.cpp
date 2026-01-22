#include "ChatArea.h"
#include "ui_ChatArea.h"
#include "ThemeManager.h"
#include <QDebug>
#include <QInputDialog>
#include <QMessageBox>
#include <QPointer>
#include <QTextBlock>
#include <QScrollBar>
#include <QDateTime>
#include <QTextCharFormat>

namespace WinGuider {
    ChatArea::ChatArea(QWidget *parent) : QWidget(parent), ui(new Ui::ChatArea), m_botId("7594006942637490227"), m_userId("WinGuiderUser") {
        ui->setupUi(this);
        applyTheme();

        // 设置输入框的最大高度
        ui->inputField->setMaximumHeight(150);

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
        ui->inputField->setStyleSheet(themeManager.generateStyleSheet("QTextEdit"));
        
        // Apply send button styles
        ui->sendButton->setStyleSheet(themeManager.generateStyleSheet("QPushButton_Primary"));
        
        // Apply other buttons styles
        ui->newConversationButton->setStyleSheet(themeManager.generateStyleSheet("QPushButton_Primary"));
        ui->deleteConversationButton->setStyleSheet(themeManager.generateStyleSheet("QPushButton_Secondary"));
        ui->clearButton->setStyleSheet(themeManager.generateStyleSheet("QPushButton_Secondary"));
        
        // Apply combo box styles
        ui->conversationComboBox->setStyleSheet(themeManager.generateStyleSheet("QComboBox"));
        
        // Apply label styles
        ui->conversationLabel->setStyleSheet(themeManager.generateStyleSheet("QLabel_Title"));
    }

    ChatArea::~ChatArea() {
        delete ui;
    }

    void ChatArea::onSendMessage() {
        // 获取输入框的内容，去除首尾空白
        QString message = ui->inputField->toPlainText().trimmed();
        if (message.isEmpty()) return;

        // 检查是否已选择会话
        if (m_conversationId.isEmpty()) {
            QMessageBox::warning(this, "No Conversation", "Please create or select a conversation first.");
            return;
        }

        // 显示用户消息
        displayMessage("You", message);
        
        // 清空输入框
        ui->inputField->clear();
        ui->inputField->setFocus();

        appendWaitingUserMessage(message);
    }

    void ChatArea::onClearMessages() {
        ui->messageDisplay->clear();
    }

    void ChatArea::onDeleteConversation() {
        const int currentIndex = ui->conversationComboBox->currentIndex();
        if (currentIndex < 0) {
            QMessageBox::information(this, "Delete Conversation", "No conversation selected to delete.");
            return;
        }

        const QString convId = ui->conversationComboBox->itemData(currentIndex).toString();
        const QString convName = ui->conversationComboBox->itemText(currentIndex);
        
        const int ret = QMessageBox::question(
            this,
            "Delete Conversation",
            QString("Are you sure you want to delete the conversation '%1'?").arg(convName),
            QMessageBox::Yes | QMessageBox::No
        );
        
        if (ret == QMessageBox::Yes) {
            auto &manager = WinGuider::Core::ConversationManager::ConversationManager::instance();
            manager.deleteConversation(convId);
            
            // 重新加载会话
            loadConversations();
            
            // 如果还有会话，选中第一个
            if (ui->conversationComboBox->count() > 0) {
                ui->conversationComboBox->setCurrentIndex(0);
                onConversationChanged(0);
            } else {
                // 没有会话时清空聊天区
                ui->messageDisplay->clear();
                m_conversationId.clear();
                ui->inputField->setEnabled(false);
                ui->sendButton->setEnabled(false);
            }
        }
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
                    // 实时更新UI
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

                    // 显示用户消息（已在onSendMessage中完成）
                    // ui->inputField->clear(); 已在onSendMessage中完成
                    // ui->inputField->setFocus(); 已在onSendMessage中完成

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
                ui->messageDisplay->append("<span style='color: red;'>[ERROR] " + errMsg + "</span>");
            }
        }
        else if (event == "conversation.chat.requires_action") {
            // 需要工具调用（此处可扩展）
            qDebug() << "Requires action:" << data;
        }
        else if (event == "done") {
            // 流式传输正常结束
            qDebug() << "Stream done";
            m_currentStreamingStarted = false; // 重置流式传输状态
        }
    }

    void ChatArea::displayTime(const qint64 &time) {
        const QString formatted = QDateTime::fromSecsSinceEpoch(time).toString("yyyy-MM-dd hh:mm:ss");
        ui->messageDisplay->append("<div style='text-align: center; color: gray; font-style: italic; margin: 10px 0;'>-- " + formatted + " --</div>");
    }

    void ChatArea::displayMessage(const QString &role, const QString &content) {
        // 根据角色使用不同的样式
        QString formatted;
        if (role == "You") {
            formatted = QString("<div style='margin: 8px 0; padding: 10px; background-color: %1; border-radius: 8px; border-left: 4px solid %2;'>"
                               "<strong style='color: %3;'>%4:</strong><br>%5</div>")
                       .arg("#e3f2fd")  // light blue background
                       .arg("#2196f3")  // blue left border
                       .arg("#1976d2")  // dark blue text
                       .arg(role)
                       .arg(content);
        } else {
            formatted = QString("<div style='margin: 8px 0; padding: 10px; background-color: %1; border-radius: 8px; border-left: 4px solid %2;'>"
                               "<strong style='color: %3;'>%4:</strong><br>%5</div>")
                       .arg("#f5f5f5")  // light gray background
                       .arg("#4caf50")  // green left border
                       .arg("#388e3c")  // dark green text
                       .arg(role)
                       .arg(content);
        }
        
        ui->messageDisplay->append(formatted);
        
        // 自动滚动到底部
        ui->messageDisplay->verticalScrollBar()->setValue(ui->messageDisplay->verticalScrollBar()->maximum());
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
            ui->messageDisplay->append("<span style='color: red;'>[ERROR] HTTP " + QString::number(resp.statusCode) + " - " + resp.errorString + "</span>");
        } else if (resp.statusCode == 0) {
            // 状态码为0通常表示网络错误
            ui->messageDisplay->append("<span style='color: red;'>[NETWORK ERROR] Failed to connect to server. Please check your network connection and API configuration. Error: " + resp.errorString + "</span>");
            // 重置流式传输状态
            m_currentStreamingStarted = false;
        } else {
            qDebug() << "Chat request successful. Response:" << resp.data;
        }
    }

    void ChatArea::displayStreamingDelta(const QString &delta) {
        m_currentStreamingBuffer.append(delta);
        
        if (!m_currentStreamingStarted) {
            // 如果还没有开始流式助手消息，则开始一个新的
            QString assistantStart = QString("<div class='streaming-assistant' style='margin: 8px 0; padding: 10px; background-color: %1; border-radius: 8px; border-left: 4px solid %2;'><strong style='color: %3;'>Assistant:</strong><br>%4</div>")
                                   .arg("#f5f5f5")  // light gray background
                                   .arg("#4caf50")  // green left border
                                   .arg("#388e3c")  // dark green text
                                   .arg(m_currentStreamingBuffer);
                                    
            ui->messageDisplay->append(assistantStart);
            m_currentStreamingStarted = true;
            
            // 记录当前助手消息的位置
            QTextDocument *doc = ui->messageDisplay->document();
            m_lastAssistantBlock = doc->lastBlock();
        } else {
            // 在流式传输过程中更新最后一个助手消息，而不是删除重建
            QTextDocument *doc = ui->messageDisplay->document();
            
            // 检查是否有有效的助手消息块可以更新
            if (m_lastAssistantBlock.isValid() && m_lastAssistantBlock.position() < doc->characterCount()) {
                // 如果块仍然有效，直接更新该块的内容
                QTextCursor cursor(m_lastAssistantBlock);
                
                // 选择整个块并替换内容
                cursor.select(QTextCursor::BlockUnderCursor);
                
                QString newAssistantMessage = QString("<div class='streaming-assistant' style='margin: 8px 0; padding: 10px; background-color: %1; border-radius: 8px; border-left: 4px solid %2;'><strong style='color: %3;'>Assistant:</strong><br>%4</div>")
                                           .arg("#f5f5f5")  // light gray background
                                           .arg("#4caf50")  // green left border
                                           .arg("#388e3c")  // dark green text
                                           .arg(m_currentStreamingBuffer);
                
                cursor.insertHtml(newAssistantMessage);
            } else {
                // 如果无法定位到最后的助手块，则尝试查找包含'streaming-assistant'类的块
                QTextBlock block = doc->findBlockByLineNumber(doc->lineCount() - 1);
                bool updatedExistingBlock = false;
                
                // 从文档末尾向开头搜索包含'streaming-assistant'类的块
                while (block.isValid() && block.blockNumber() >= 0) {
                    if (block.text().contains("Assistant:")) {
                        QTextCursor cursor(block);
                        cursor.select(QTextCursor::BlockUnderCursor);
                        
                        QString newAssistantMessage = QString("<div class='streaming-assistant' style='margin: 8px 0; padding: 10px; background-color: %1; border-radius: 8px; border-left: 4px solid %2;'><strong style='color: %3;'>Assistant:</strong><br>%4</div>")
                                                       .arg("#f5f5f5")  // light gray background
                                                       .arg("#4caf50")  // green left border
                                                       .arg("#388e3c")  // dark green text
                                                       .arg(m_currentStreamingBuffer);
                        
                        cursor.insertHtml(newAssistantMessage);
                        m_lastAssistantBlock = block;
                        updatedExistingBlock = true;
                        break;
                    }
                    
                    if (block.blockNumber() == 0) break;
                    block = block.previous();
                }
                
                // 如果没有找到现有的助手消息块，则追加新消息
                if (!updatedExistingBlock) {
                    QString newAssistantMessage = QString("<div class='streaming-assistant' style='margin: 8px 0; padding: 10px; background-color: %1; border-radius: 8px; border-left: 4px solid %2;'><strong style='color: %3;'>Assistant:</strong><br>%4</div>")
                                           .arg("#f5f5f5")  // light gray background
                                           .arg("#4caf50")  // green left border
                                           .arg("#388e3c")  // dark green text
                                           .arg(m_currentStreamingBuffer);
                    
                    ui->messageDisplay->append(newAssistantMessage);
                    
                    // 更新最后的助手块引用
                    m_lastAssistantBlock = doc->lastBlock();
                }
            }
        }
        
        // 确保滚动到底部
        ui->messageDisplay->moveCursor(QTextCursor::End);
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
        ui->messageDisplay->append("<div style='color: green; font-weight: bold; margin: 10px 0;'>-- Conversation '" + conv.name + "' created. Ready to chat! --</div>");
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
            ui->messageDisplay->append("<div style='color: blue; font-weight: bold; margin: 10px 0;'>-- Switched to conversation: " + conv.name + " --</div>");
            qDebug() << "Selected conversation:" << conv.name << "(" << conv.id << ")";
        }
    }

    void ChatArea::loadConversations() {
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
        QPointer<ChatArea> weakThis = this;

        qDebug() << "About to call AIService::chatAsync with params:" 
                 << "conversationId:" << m_conversationId 
                 << "botId:" << m_botId 
                 << "userId:" << m_userId 
                 << "content:" << content;

        // 异步调用 AIService::chatAsync 发起对话（开启流式）
        m_currentRequestId = WinGuider::Core::HttpService::AIService::chatAsync(
            m_conversationId,
            m_botId,
            m_userId,
            content,
            meta_data,
            true,          // 开启流式
            [weakThis](const QString &event, const QJsonObject &data) {
                if (!weakThis) {
                    qDebug() << "Weak pointer expired in event callback";
                    return;
                }
                // 直接调用，而不是通过QMetaObject::invokeMethod，因为QPointer已经处理了对象生命周期
                weakThis->onEventReceived(event, data);
            },
            [weakThis](const QByteArray &chunk) {
                if (!weakThis) {
                    qDebug() << "Weak pointer expired in chunk callback";
                    return;
                }
                // 直接调用，而不是通过QMetaObject::invokeMethod
                weakThis->onChunkReceived(chunk);
            },
            [weakThis](const WinGuider::Core::HttpService::HttpResponse &resp) {
                if (!weakThis) {
                    qDebug() << "Weak pointer expired in completion callback";
                    return;
                }
                // 直接调用，而不是通过QMetaObject::invokeMethod
                weakThis->onChatComplete(resp);
            }
        );

        qDebug() << "Called AIService::chatAsync, request ID:" << m_currentRequestId;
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