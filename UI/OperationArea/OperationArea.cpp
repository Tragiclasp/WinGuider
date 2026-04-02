//
// Created by homat on 2026/1/29.
//

// You may need to build the project (run Qt uic code generator) to get "ui_OperationArea.h" resolved

#include "../Header/OperationArea.h"

#include <QInputDialog>
#include <QJsonObject>
#include <QMessageBox>
#include <QPointer>
#include <QUuid>

#include "ConversationManager.h"
#include "ui_OperationArea.h"
#include "HttpService/AIService.h"
#include "WinOperation.h"
#include "../../Theme/Header/ThemeManager.h"

namespace {
    bool shouldRequestUserAction(const QString &message) {
        const QString normalized = message.toLower();
        return normalized.contains("token")
            || normalized.contains("auth")
            || normalized.contains("permission")
            || normalized.contains("forbidden")
            || normalized.contains("ssl")
            || normalized.contains("tls")
            || normalized.contains("proxy")
            || normalized.contains(QStringLiteral("配置"))
            || normalized.contains(QStringLiteral("权限"))
            || normalized.contains(QStringLiteral("证书"));
    }
}

namespace WinGuider {
    OperationArea::OperationArea(QWidget *parent) : QWidget(parent), ui(new Ui::OperationArea)
    , isConversationAvailable(false), m_botId("7599715890418352143"), m_userId("WinGuiderUser") {
        ui->setupUi(this);
        basicArg = {nullptr, nullptr, nullptr};
        connectEvent();
        applyTheme();
    }

    OperationArea::~OperationArea() {
        delete ui;
    }

    
    // private methods
    void OperationArea::connectEvent() {
        connect(this, &OperationArea::chatChunkReceived, this, &OperationArea::onChatChunkReceived);
        connect(this, &OperationArea::chatComplete, this, &OperationArea::onChatComplete);
        connect(this, &OperationArea::chatEventReceived, this, &OperationArea::onChatEventReceived);

        connect(ui->sendButton, &QPushButton::clicked, this, &OperationArea::onSendMessage);
    }

    void OperationArea::applyTheme() {
        const auto &themeManager = ThemeManager::instance();
        const auto &theme = themeManager.getCurrentTheme();
        const auto &c = theme.colors;
        const auto &m = theme.metrics;

        // 应用主题到发送按钮
        ui->sendButton->setStyleSheet(themeManager.generateStyleSheet("QPushButton_Primary"));

        // 应用主题到文本输入框
        ui->textField->setStyleSheet(themeManager.generateStyleSheet("QTextEdit"));

        // 应用主题到消息显示区域的样式
        ui->messageDisplay->setStyleSheet(QString(
            "QWidget { "
            "  background-color: %1; "
            "  border: %2px solid %3; "
            "  border-radius: %4px; "
            "  padding: %5px; "
            "}"
        ).arg(c.surface.name())
         .arg(m.borderWidth)
         .arg(c.border.name())
         .arg(m.borderRadius)
         .arg(m.paddingMedium));
    }

    void OperationArea::setTextFieldEnabled(const bool enabled) {
        isConversationAvailable = enabled;
        ui->textField->setEnabled(enabled);
        ui->sendButton->setEnabled(enabled);
    }
    void OperationArea::setConversation(const QString &name, const QString &id) {
        ui->messageDisplay->changeCurrentConversation(name);
        m_conversationId = id;
        resetRequestState(true);
    }

    void OperationArea::startChatRequest(const QString &message, const QString &uuid) {
        m_pendingMessage = message;
        m_pendingUuid = uuid;
        m_waitingForChatCreated = true;
        m_errorReportedForCurrentRequest = false;

        const QJsonObject meta_data = {
            {"uuid", uuid}
        };

        QPointer weakThis = this;

        qDebug() << "About to call AIService::chatAsync with params:"
                 << "conversationId:" << m_conversationId
                 << "botId:" << m_botId
                 << "userId:" << m_userId
                 << "content:" << message
                 << "retryCount:" << m_retryCount;

        const Core::HttpService::AIService::RequestId m_currentRequestId = WinGuider::Core::HttpService::AIService::chatAsync(
            m_conversationId,
            m_botId,
            m_userId,
            QString("操作执行：") + message,
            meta_data,
            true,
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

    void OperationArea::resetRequestState(const bool clearPendingMessage) {
        m_waitingForChatCreated = false;
        m_errorReportedForCurrentRequest = false;
        m_retryCount = 0;

        if (!m_pendingUuid.isEmpty()) {
            m_waitingUserMessages.remove(m_pendingUuid);
        }

        if (clearPendingMessage) {
            m_pendingMessage.clear();
            m_pendingUuid.clear();
        }
    }

    void OperationArea::startExecute(const QJsonObject &commandObject) {
        const auto commands = commandObject.value("commands").toArray();
        for (const auto &c : commands) {
            if (c.isString()) {
                const QString command = c.toString();
                qDebug() << "Prepare command: " << command;
                std::vector<std::wstring> commandArray;
                for (const auto &commandArg : command.split(" ")) {
                    commandArray.push_back(std::wstring(commandArg.toStdWString()));
                }
                try {
                    basicArg = Core::WinOperation::ExecuteCommand(basicArg, commandArray);
                }
                catch (const WinOperationException &e) {
                    QMessageBox::critical(this, tr("Error"), tr("Error when executing \"%1\": ").arg(command) + QString(e.detail));
                }
            }
        }
    }

    // slots
    void OperationArea::onSendMessage() {
        // 获取输入框的内容，去除首尾空白
        QString message = ui->textField->toPlainText().trimmed();
        if (message.isEmpty()) return;

        // 检查是否已选择会话
        if (m_conversationId.isEmpty()) {
            QMessageBox::warning(this, "No Conversation", "Please create or select a conversation first.");
            return;
        }

        const QString uuid = appendWaitingUserMessage(message);
        m_retryCount = 0;
        startChatRequest(message, uuid);
    }

    void OperationArea::onChatEventReceived(const QString &event, const QJsonObject &data) {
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
        else if (event == "conversation.message.completed") {
            if (data.contains("content")) {
                if (const QString content = data.value("content").toString(); !content.isEmpty()) {
                    QString text = content.trimmed();
                    if (text.startsWith("```") && text.endsWith("```")) {
                        // 提取中间部分
                        text = text.mid(3, text.length() - 6).trimmed();
                        // 创建一个QJsonParseError对象来接收解析错误信息
                        QJsonParseError parseError;
                        // 将QString转换为QByteArray，然后解析为QJsonDocument
                        QJsonDocument jsonDoc = QJsonDocument::fromJson(text.toUtf8(), &parseError);

                        // 检查解析是否成功
                        if (parseError.error == QJsonParseError::NoError && jsonDoc.isObject()) {
                            QJsonObject jsonObject = jsonDoc.object();
                            startExecute(jsonObject);
                        } else {
                            // 解析失败，可以查看错误信息
                            qDebug() << "JSON解析错误:" << parseError.errorString();
                            ui->messageDisplay->showFailedInfo(tr("The agent returned an invalid command format."));
                        }
                    }
                }
            }
        }
        else if (event == "conversation.chat.created") {
            if (data.contains("meta_data")) {
                const QJsonObject msgObj = data.value("meta_data").toObject();
                // 获取完整内容
                if (const QString uuid = msgObj.value("uuid").toString(); !uuid.isEmpty()) {
                    const auto content = takeWaitingUserMessage(uuid);

                    m_waitingForChatCreated = false;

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
            resetRequestState(true);
        }
        else if (event == "conversation.chat.failed") {
            // 对话失败
            QString errMsg;
            if (data.contains("last_error") && data.value("last_error").isObject()) {
                const QJsonObject errObj = data.value("last_error").toObject();
                errMsg = errObj.value("msg").toString().trimmed();
            }
            if (errMsg.isEmpty()) {
                errMsg = tr("The agent could not complete the current request.");
            }

            m_waitingForChatCreated = false;
            m_errorReportedForCurrentRequest = true;
            ui->messageDisplay->showFailedInfo(errMsg);
            ui->messageDisplay->endDisplayStreamingText();

            if (shouldRequestUserAction(errMsg)) {
                emit userAttentionRequired(tr("Agent Request Failed"), errMsg);
            }
        }
        else if (event == "done") {
            // 流式传输正常结束
            qDebug() << "Stream done";
            ui->messageDisplay->endDisplayStreamingText();
        }
    }

    void OperationArea::onChatChunkReceived(const QByteArray &chunk) {
        // 可选：用于低级数据处理
        qDebug() << "Raw chunk received, size:" << chunk.size();
        // 显示前 10 个字符用于调试
        if (!chunk.isEmpty()) {
            qDebug() << "Chunk preview:" << chunk.left(10);
        }
    }

    void OperationArea::onChatComplete(const WinGuider::Core::HttpService::HttpResponse &resp) {
        qDebug() << "Chat request complete. Status:" << resp.statusCode;

        if (!resp.hasError()) {
            qDebug() << "Chat request successful. Response:" << resp.data;
            return;
        }

        const QString message = resp.userMessage.isEmpty() ? resp.errorString : resp.userMessage;
        if (resp.retryable && m_retryCount < 1 && m_waitingForChatCreated && !m_pendingMessage.isEmpty()) {
            ++m_retryCount;
            ui->messageDisplay->showFailedInfo(tr("Temporary connection issue detected. Retrying once..."));
            startChatRequest(m_pendingMessage, m_pendingUuid);
            return;
        }

        m_waitingForChatCreated = false;
        if (!m_errorReportedForCurrentRequest) {
            ui->messageDisplay->showFailedInfo(message);
            m_errorReportedForCurrentRequest = true;
        }
        ui->messageDisplay->endDisplayStreamingText();

        if (resp.handlingAction == Core::HttpService::ErrorHandlingAction::DialogRequired) {
            emit userAttentionRequired(tr("Operation Error"), message);
        }

        resetRequestState(true);
    }

    QString OperationArea::appendWaitingUserMessage(const QString &content) {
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
    QString OperationArea::takeWaitingUserMessage(const QString &uuid) {
        if (m_waitingUserMessages.contains(uuid)) {
            const QString content = m_waitingUserMessages.take(uuid);
            qDebug() << "Catch user message:" << content << '(' << uuid << ')';
            return content;
        }
        return {};
    }
} // WinGuider