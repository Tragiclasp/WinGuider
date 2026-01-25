
#include "../Header/ChatArea.h"

#include <QInputDialog>
#include <ConversationManager.h>
#include <QMessageBox>

#include "ui_ChatArea.h"

namespace WinGuider {
    ChatArea::ChatArea(QWidget *parent) : QWidget(parent), ui(new Ui::ChatArea), m_botId("7594006942637490227"), m_userId("WinGuiderUser") {
        ui->setupUi(this);
        connectEvent();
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
    }
    void ChatArea::updateConversations() {
        const auto &manager = WinGuider::Core::ConversationManager::ConversationManager::instance();
        const auto conversations = manager.getConversations();

        ui->conversationSelect->clear();

        if (conversations.isEmpty()) {
            ui->conversationSelect->addItem(tr("No Conversation"), "");
            ui->conversationSelect->setCurrentIndex(0);
            ui->conversationSelect->setEditable(false);
            setTextFieldEnabled(false);
        } else {
            ui->conversationSelect->setEditable(true);
            for (const auto &[id, name] : conversations) {
                ui->conversationSelect->addItem(name, id);
            }
        }
    }

    void ChatArea::setTextFieldEnabled(bool enabled) {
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
    void ChatArea::onConversationChanged(int index) {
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

        if (const auto [id, name] = manager.getConversationById(convId); !id.isEmpty()) {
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
} // WinGuider