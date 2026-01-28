
#include "../Header/ChatArea.h"

#include <QInputDialog>
#include <ConversationManager.h>
#include <QMessageBox>
#include <QPointer>

#include "ui_ChatArea.h"

namespace WinGuider {
    ChatArea::ChatArea(QWidget *parent) : QWidget(parent), ui(new Ui::ChatArea), m_botId("7599715890418352143"), m_userId("WinGuiderUser"), isConversationAvailable(false) {
        ui->setupUi(this);
        connectEvent();
        updateConversations();
    }

    ChatArea::~ChatArea() {
        delete ui;
    }

    // private methods
    void ChatArea::connectEvent() {
        connect(this, &ChatArea::conversationChanged, this, &ChatArea::onConversationChanged);

        connect(ui->newConversationButton, &QPushButton::clicked, this, &ChatArea::onNewConversation);
        connect(ui->deleteConversationButton, &QPushButton::clicked, this, &ChatArea::onDeleteConversation);
        connect(ui->conversationSelect, &QComboBox::currentIndexChanged, this, &ChatArea::onConversationChanged);

        connect(this, &ChatArea::chatChunkReceived, this, &ChatArea::onChatChunkReceived);
        connect(this, &ChatArea::chatComplete, this, &ChatArea::onChatComplete);
        connect(this, &ChatArea::chatEventReceived, this, &ChatArea::onChatEventReceived);

        connect(ui->sendButton, &QPushButton::clicked, this, &ChatArea::onSendMessage);
    }

    void ChatArea::updateConversations() {
        const auto &manager = WinGuider::Core::ConversationManager::ConversationManager::instance();
        const auto conversations = manager.getConversations();

        ui->conversationSelect->clear();

        if (conversations.isEmpty()) {
            setTextFieldEnabled(false);
            ui->conversationSelect->addItem(tr("No Conversation"), "");
            ui->conversationSelect->setCurrentIndex(0);
        } else {
            setTextFieldEnabled(true);
            for (const auto &[id, name] : conversations) {
                ui->conversationSelect->addItem(name, id);
            }
        }
    }

    void ChatArea::setTextFieldEnabled(const bool enabled) {
        isConversationAvailable = enabled;
        ui->textField->setEnabled(enabled);
        ui->clearButton->setEnabled(enabled);
        ui->sendButton->setEnabled(enabled);
    }

    // slots
    void ChatArea::onNewConversation() {
        bool ok;
        const QString name = QInputDialog::getText(this, tr("New Conversation"), tr("Enter conversation name:"), QLineEdit::Normal, "", &ok);
        if (!ok || name.isEmpty()) return;

        auto &manager = WinGuider::Core::ConversationManager::ConversationManager::instance();
        const auto [c_id, c_name] = manager.createConversation(m_botId, name);

        // 重新加载会话列表并选中新创建的会话
        updateConversations();
        if (const int index = ui->conversationSelect->findData(c_id); index >= 0) {
            ui->conversationSelect->blockSignals(true);
            ui->conversationSelect->setCurrentIndex(index);
            ui->conversationSelect->blockSignals(false);
        }
    }
    void ChatArea::onConversationChanged(const int index) {
        // 避免无数据的索引触发处理
        if (index < 0) {
            m_conversationId.clear();
            setTextFieldEnabled(false);
            ui->messageDisplay->clearCurrentConversation();
            return;
        }

        const QString convId = ui->conversationSelect->itemData(index).toString();
        if (convId.isEmpty()) {
            m_conversationId.clear();
            setTextFieldEnabled(false);
            return;
        }

        const auto &manager = WinGuider::Core::ConversationManager::ConversationManager::instance();

        if (const auto [id, name] = manager.getConversationById(convId); !id.isEmpty() && isConversationAvailable) {
            m_conversationId = id;
            setTextFieldEnabled(true);
            ui->textField->clear();
            qDebug() << "Selected conversation:" << name << "(" << id << ")";
            ui->messageDisplay->changeCurrentConversation(name);
        }
    }
    void ChatArea::onDeleteConversation() {
        const int currentIndex = ui->conversationSelect->currentIndex();
        if (currentIndex < 0) {
            QMessageBox::information(this, tr("Delete Conversation"), tr("No conversation selected to delete."));
            return;
        }

        const QString convId = ui->conversationSelect->itemData(currentIndex).toString();
        const QString convName = ui->conversationSelect->itemText(currentIndex);

        const int ret = QMessageBox::question(
            this,
            tr("Delete Conversation"),
            QString(tr("Are you sure you want to delete the conversation") + " '%1'?").arg(convName),
            QMessageBox::Yes | QMessageBox::No
        );

        if (ret == QMessageBox::Yes) {
            auto &manager = WinGuider::Core::ConversationManager::ConversationManager::instance();
            manager.deleteConversation(convId);

            // 重新加载会话
            updateConversations();
        }
    }

    void ChatArea::onSendMessage() {
        // 获取输入框的内容，去除首尾空白
        QString message = ui->textField->toPlainText().trimmed();
        if (message.isEmpty()) return;

        // 检查是否已选择会话
        if (m_conversationId.isEmpty()) {
            QMessageBox::warning(this, "No Conversation", "Please create or select a conversation first.");
            return;
        }

        const QString uuid = appendWaitingUserMessage(message);

        // 生成元数据
        const QJsonObject meta_data = {
            {"uuid", uuid}
        };

        // 使用弱指针防止对象销毁时的悬垂指针
        QPointer weakThis = this;

        qDebug() << "About to call AIService::chatAsync with params:"
                 << "conversationId:" << m_conversationId
                 << "botId:" << m_botId
                 << "userId:" << m_userId
                 << "content:" << message;

        // 异步调用 AIService::chatAsync 发起对话（开启流式）
        const Core::HttpService::AIService::RequestId m_currentRequestId = WinGuider::Core::HttpService::AIService::chatAsync(
            m_conversationId,
            m_botId,
            m_userId,
            QString("知识问答：") + message,
            meta_data,
            true,          // 开启流式
            [weakThis](const QString &event, const QJsonObject &data) {
                if (!weakThis) {
                    qDebug() << "Weak pointer expired in event callback";
                    return;
                }
                emit weakThis->chatEventReceived(event, data);
            },
            [weakThis](const QByteArray &chunk) {
                if (!weakThis) {
                    qDebug() << "Weak pointer expired in chunk callback";
                    return;
                }
                emit weakThis->chatChunkReceived(chunk);
            },
            [weakThis](const WinGuider::Core::HttpService::HttpResponse &resp) {
                if (!weakThis) {
                    qDebug() << "Weak pointer expired in completion callback";
                    return;
                }
                emit weakThis->chatComplete(resp);
            }
        );

        qDebug() << "Called AIService::chatAsync, request ID:" << m_currentRequestId;
    }

    void ChatArea::onChatEventReceived(const QString &event, const QJsonObject &data) {
        qDebug() << "Event:" << event;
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
                    ui->messageDisplay->displayStreamingDelta(deltaText);
                } else {
                    qDebug() << "Delta present but could not parse text; raw delta:" << dv;
                }
            }
        }
        else if (event == "conversation.chat.created") {
            if (data.contains("meta_data")) {
                const QJsonObject msgObj = data.value("meta_data").toObject();
                // 获取完整内容
                if (const QString uuid = msgObj.value("uuid").toString(); !uuid.isEmpty()) {
                    const auto content = takeWaitingUserMessage(uuid);

                    // 显示用户消息
                    ui->messageDisplay->displaySelfMessage(content);

                    // 清空输入框
                    ui->textField->clear();
                    ui->textField->setFocus();

                    ui->messageDisplay->startDisplayStreamingText();
                }
            }
        }
        else if (event == "conversation.chat.completed") {
            // 对话完成（业务层面）
            qDebug() << "Chat completed";
            if (data.contains("completed_at")) {
                ui->messageDisplay->displayTime(data.value("completed_at").toInteger());
            }
            ui->messageDisplay->endDisplayStreamingText();
        }
        else if (event == "conversation.chat.failed") {
            // 对话失败
            if (data.contains("last_error")) {
                const QJsonObject errObj = data.value("last_error").toObject();
                const QString errMsg = errObj.value("msg").toString();
                ui->messageDisplay->showFailedInfo(errMsg);
            }
        }
        else if (event == "done") {
            // 流式传输正常结束
            qDebug() << "Stream done";
            ui->messageDisplay->showSuccessInfo(QString("Success")); // TODO: 显示成功信息
        }
    }

    void ChatArea::onChatChunkReceived(const QByteArray &chunk) {
        // 可选：用于低级数据处理
        qDebug() << "Raw chunk received, size:" << chunk.size();
        // 显示前 10 个字符用于调试
        if (!chunk.isEmpty()) {
            qDebug() << "Chunk preview:" << chunk.left(10);
        }
    }

    void ChatArea::onChatComplete(const WinGuider::Core::HttpService::HttpResponse &resp) {
        qDebug() << "Chat request complete. Status:" << resp.statusCode;
        if (resp.statusCode >= 400) {
            ui->messageDisplay->showFailedInfo("[ERROR] HTTP " + QString::number(resp.statusCode) + " - " + resp.errorString);
        } else if (resp.statusCode == 0) {
            // 状态码为0通常表示网络错误
            ui->messageDisplay->showFailedInfo("[NETWORK ERROR] Failed to connect to server. Please check your network connection and API configuration. Error: " + resp.errorString);
        } else {
            qDebug() << "Chat request successful. Response:" << resp.data;
        }
    }

    QString ChatArea::appendWaitingUserMessage(const QString &content) {
        // 生成随机不重复 UUID
        QString uuid = QUuid::createUuid().toString(QUuid::WithoutBraces);
        while (m_waitingUserMessages.contains(uuid)) {
            uuid = QUuid::createUuid().toString(QUuid::WithoutBraces);
        }
        m_waitingUserMessages.insert(uuid, content);
        qDebug() << "Append waiting user message:" << content << '(' << uuid << ')';

        // 删除多余的等待消息
        if (m_waitingUserMessages.size() > 5) {
            m_waitingUserMessages.remove(m_waitingUserMessages.firstKey());
        }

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
} // WinGuider