//
// Created by homat on 2026/1/13.
//

// You may need to build the project (run Qt uic code generator) to get "ui_MainWindow.h" resolved

#include "MainWindow.h"

#include <QComboBox>
#include <QInputDialog>
#include <QMessageBox>

#include "ConversationManager.h"
#include "ui_MainWindow.h"
#include "../../Theme/Header/ThemeManager.h"

namespace WinGuider {
    MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent), ui(new Ui::MainWindow) {
        ui->setupUi(this);
        connectEvent();
        updateConversations();
        applyTheme();
    }

    MainWindow::~MainWindow() {
        delete ui;
    }
    
    void MainWindow::applyTheme() {
        const auto &themeManager = ThemeManager::instance();
        const auto &theme = themeManager.getCurrentTheme();
        const auto &c = theme.colors;
        const auto &m = theme.metrics;
        
        // Apply main window style
        const QString mainWindowStyle = QString(
            "QMainWindow { "
            "  background-color: %1; "
            "} "
            "QTabWidget::pane { "
            "  border: 0; "
            "  background: transparent; "
            "} "
            "QTabBar::tab { "
            "  background: %2; "
            "  border: %3px solid %4; "
            "  color: %17; "
            "  padding: %5px %6px; "
            "  border-top-left-radius: %7px; "
            "  border-top-right-radius: %8px; "
            "  margin-right: %9px; "
            "} "
            "QTabBar::tab:selected { "
            "  background: %10; "
            "  border-color: %11; "
            "  color: %17; "
            "} "
            "QFrame { "
            "  background: %12; "
            "  border-radius: %13px; "
            "  border: %14px solid %15; "
            "  padding: %16px; "
            "}"
        ).arg(c.background.name(), c.surface.name())          // QMainWindow & QTabBar tab background
         .arg(m.borderWidth)             // border width
         .arg(c.border.name())           // border color
         .arg(m.paddingSmall)            // tab padding top/bottom
         .arg(m.paddingMedium)           // tab padding left/right
         .arg(m.borderRadius)            // border-radius top-left
         .arg(m.borderRadius)            // border-radius top-right
         .arg(m.marginSmall)             // tab margin-right
         .arg(c.surfaceLight.name(), c.primary.name(), c.surface.name())          // QFrame background & selected tab
         .arg(m.borderRadiusLarge)       // QFrame border-radius
         .arg(m.borderWidth)             // QFrame border width
         .arg(c.border.name())           // QFrame border color
         .arg(m.paddingMedium)           // QFrame padding
         .arg(c.textPrimary.name());     // Tab text color
        
        setStyleSheet(mainWindowStyle);
    }

    void MainWindow::connectEvent() {
        connect(this, &MainWindow::conversationChanged, this, &MainWindow::onConversationChanged);

        connect(ui->newConversationButton, &QPushButton::clicked, this, &MainWindow::onNewConversation);
        connect(ui->deleteConversationButton, &QPushButton::clicked, this, &MainWindow::onDeleteConversation);
        connect(ui->conversationSelect, &QComboBox::currentIndexChanged, this, &MainWindow::onConversationChanged);
        
        connect(ui->ChatButton, &QPushButton::clicked, this, [&]{
            qDebug() << "ChatButton clicked";
            ui->stackedWidget->setCurrentIndex(0);
            ui->ChatButton->setText(tr("Chat") + '(' + tr("Current") + ')');
            ui->OperButton->setText(tr("Operation") );
        });
        connect(ui->OperButton, &QPushButton::clicked, this, [&]{
            qDebug() << "OperButton clicked";
            ui->stackedWidget->setCurrentIndex(1);
            ui->ChatButton->setText(tr("Chat"));
            ui->OperButton->setText(tr("Operation") + '(' + tr("Current") + ')');
        });

        connect(this, &MainWindow::textFieldAvailableChanged, ui->chatArea, &ChatArea::setTextFieldEnabled);
        connect(this, &MainWindow::textFieldAvailableChanged, ui->operationArea, &OperationArea::setTextFieldEnabled);
        connect(this, &MainWindow::currentConversationChanged, ui->chatArea, &ChatArea::setConversation);
        connect(this, &MainWindow::currentConversationChanged, ui->operationArea, &OperationArea::setConversation);
    }

    void MainWindow::updateConversations() {
        const auto &manager = WinGuider::Core::ConversationManager::ConversationManager::instance();
        const auto conversations = manager.getConversations();

        ui->conversationSelect->clear();

        if (conversations.isEmpty()) {
            emit textFieldAvailableChanged(false);
            ui->conversationSelect->addItem(tr("No Conversation"), "");
            ui->conversationSelect->setCurrentIndex(0);
        } else {
            emit textFieldAvailableChanged(true);
            for (const auto &[id, name] : conversations) {
                ui->conversationSelect->addItem(name, id);
            }
        }
    }

    
    void MainWindow::onNewConversation() {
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
    void MainWindow::onConversationChanged(const int index) {
        const QString convId = ui->conversationSelect->itemData(index).toString();
        // 避免无数据的索引触发处理
        if (index < 0 || convId.isEmpty()) {
            m_conversationId.clear();
            emit textFieldAvailableChanged(false);
            return;
        }

        const auto &manager = WinGuider::Core::ConversationManager::ConversationManager::instance();

        if (const auto [id, name] = manager.getConversationById(convId); !id.isEmpty()) {
            m_conversationId = id;
            emit textFieldAvailableChanged(true);
            emit currentConversationChanged(name, m_conversationId);
            qDebug() << "Selected conversation:" << name << "(" << id << ")";
        }
    }
    void MainWindow::onDeleteConversation() {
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