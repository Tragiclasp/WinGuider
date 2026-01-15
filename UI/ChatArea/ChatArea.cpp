
#include "ChatArea.h"
#include "ui_ChatArea.h"
#include "../../Theme/Header/ThemeManager.h"

namespace WinGuider {
    ChatArea::ChatArea(QWidget *parent) : QWidget(parent), ui(new Ui::ChatArea) {
        ui->setupUi(this);
        applyTheme();
        
        connect(ui->sendButton, &QPushButton::clicked, this, &ChatArea::onSendMessage);
        connect(ui->inputField, &QLineEdit::returnPressed, this, &ChatArea::onSendMessage);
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

    void ChatArea::onSendMessage() const {
        if (const QString message = ui->inputField->text(); !message.isEmpty()) {
            ui->messageDisplay->append("You: " + message);
            ui->inputField->clear();
            ui->inputField->setFocus();
        }
    }
} // WinGuider
