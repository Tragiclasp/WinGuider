//
// Created by homat on 2026/1/25.
//

// You may need to build the project (run Qt uic code generator) to get "ui_MessageView.h" resolved

#include "ChatArea/MessageView.h"
#include "ui_MessageView.h"

namespace WinGuider {
    MessageView::MessageView(QWidget *parent) : QWidget(parent), ui(new Ui::MessageView) {
        ui->setupUi(this);
    }

    MessageView::~MessageView() {
        delete ui;
    }

    void MessageView::clearCurrentConversation() {

    }
    void MessageView::changeCurrentConversation(const QString &name) {

    }
} // WinGuider