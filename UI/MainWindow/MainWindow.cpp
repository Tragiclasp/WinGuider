//
// Created by homat on 2026/1/13.
//

// You may need to build the project (run Qt uic code generator) to get "ui_MainWindow.h" resolved

#include "MainWindow.h"

#include <QComboBox>
#include <QInputDialog>
#include <QMessageBox>
#include <QStatusBar>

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
            "QMenuBar { "
            "  background-color: %2; "
            "  color: %3; "
            "  border-bottom: %4px solid %5; "
            "} "
            "QMenuBar::item { "
            "  background: transparent; "
            "  padding: %6px %7px; "
            "} "
            "QMenuBar::item:selected { "
            "  background: %8; "
            "} "
            "QMenuBar::item:pressed { "
            "  background: %9; "
            "} "
            "QStatusBar { "
            "  background-color: %2; "
            "  color: %3; "
            "  border-top: %4px solid %5; "
            "} "
            "QPushButton { "
            "  background-color: %10; "
            "  border: %4px solid %11; "
            "  border-radius: %12px; "
            "  padding: %13px %14px; "
            "  color: %3; "
            "  font-size: %15px; "
            "  font-weight: normal; "
            "} "
            "QPushButton:hover { "
            "  background-color: %16; "
            "} "
            "QPushButton:pressed { "
            "  background-color: %17; "
            "} "
            "QToolButton { "
            "  background-color: %10; "
            "  border: %4px solid %11; "
            "  border-radius: %12px; "
            "  padding: %13px; "
            "  color: %3; "
            "  font-size: %15px; "
            "} "
            "QToolButton:hover { "
            "  background-color: %16; "
            "} "
            "QToolButton:pressed { "
            "  background-color: %17; "
            "} "
            "QComboBox { "
            "  background-color: %18; "
            "  border: %4px solid %11; "
            "  border-radius: %12px; "
            "  padding: %13px %14px; "
            "  color: %3; "
            "  font-size: %15px; "
            "} "
            "QComboBox:hover { "
            "  background-color: %16; "
            "} "
            "QComboBox::drop-down { "
            "  border: none; "
            "} "
            "QComboBox::down-arrow { "
            "  image: none; "
            "} "
            "QFrame { "
            "  background: %18; "
            "  border-radius: %19px; "
            "  border: %4px solid %11; "
            "  padding: %20px; "
            "}"
        ).arg(c.background.name())          // QMainWindow background
         .arg(c.surface.name())             // Menu bar & status bar background
         .arg(c.textPrimary.name())         // Text color
         .arg(m.borderWidth)                // Border width
         .arg(c.border.name())              // Border color
         .arg(m.paddingSmall).arg(m.paddingMedium)  // Menu item padding
         .arg(c.surfaceDark.name())         // Menu item selected
         .arg(c.background.name())          // Menu item pressed
         .arg(c.surfaceLight.name())        // Button background
         .arg(c.border.name())              // Button border
         .arg(m.borderRadius)               // Border radius
         .arg(m.paddingSmall).arg(m.paddingMedium)  // Button padding
         .arg(m.fontSize)                   // Font size
         .arg(c.surfaceDark.name())         // Button hover
         .arg(c.background.name())          // Button pressed
         .arg(c.surface.name())             // Combo box background
         .arg(m.borderRadiusLarge)          // Large border radius
         .arg(m.paddingMedium);             // Frame padding
        
        setStyleSheet(mainWindowStyle);
        
        // 应用特定组件的样式
        ui->newConversationButton->setStyleSheet(themeManager.generateStyleSheet("QPushButton_Primary"));
        ui->deleteConversationButton->setStyleSheet(themeManager.generateStyleSheet("QPushButton_Secondary"));
        ui->conversationSelect->setStyleSheet(themeManager.generateStyleSheet("QComboBox"));
        
        // 为左侧按钮设置主题样式
        ui->ChatButton->setStyleSheet(themeManager.generateStyleSheet("QPushButton_Primary"));
        ui->OperButton->setStyleSheet(themeManager.generateStyleSheet("QPushButton_Primary"));
        ui->PetButton->setStyleSheet(themeManager.generateStyleSheet("QPushButton_Secondary"));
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
        connect(ui->chatArea, &ChatArea::userAttentionRequired, this, &MainWindow::showUserActionRequiredDialog);
        connect(ui->operationArea, &OperationArea::userAttentionRequired, this, &MainWindow::showUserActionRequiredDialog);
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

    
    void MainWindow::showUserActionRequiredDialog(const QString &title, const QString &message) {
        statusBar()->showMessage(message, 8000);

        const QString normalized = message.toLower();
        if (normalized.contains("token") || normalized.contains("auth") || normalized.contains("permission")
            || normalized.contains("ssl") || normalized.contains(QStringLiteral("配置")) || normalized.contains(QStringLiteral("权限"))) {
            QMessageBox::critical(this, title, message);
        } else {
            QMessageBox::warning(this, title, message);
        }
    }

    void MainWindow::onNewConversation() {
        bool ok;
        const QString name = QInputDialog::getText(this, tr("New Conversation"), tr("Enter conversation name:"), QLineEdit::Normal, "", &ok);
        if (!ok || name.isEmpty()) return;

        auto &manager = WinGuider::Core::ConversationManager::ConversationManager::instance();
        const auto result = manager.createConversation(m_botId, name);
        statusBar()->showMessage(result.message, 5000);

        if (!result.success) {
            if (result.dialogRecommended) {
                showUserActionRequiredDialog(tr("Create Conversation Failed"), result.message);
            }
            return;
        }

        const QString c_id = result.conversation.id;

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
            const auto result = manager.deleteConversation(convId);
            statusBar()->showMessage(result.message, 5000);

            if (!result.success) {
                if (result.dialogRecommended) {
                    showUserActionRequiredDialog(tr("Delete Conversation Failed"), result.message);
                }
                return;
            }

            // 重新加载会话
            updateConversations();
        }
    }

} // WinGuider