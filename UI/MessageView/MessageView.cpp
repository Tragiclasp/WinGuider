//
// Created by homat on 2026/1/25.
//

// You may need to build the project (run Qt uic code generator) to get "ui_MessageView.h" resolved

#include "../Header/MessageView.h"

#include <QDateTime>

#include "ui_MessageView.h"

namespace WinGuider {
    MessageView::MessageView(QWidget *parent) : QWidget(parent), ui(new Ui::MessageView), model(new QStringListModel(this)), isStreaming(false) {
        ui->setupUi(this);
        ui->messageListView->setModel(model);
    }

    MessageView::~MessageView() {
        delete ui;
        delete model;
    }

    void MessageView::clearCurrentConversation() {
        ui->titleLabel->setText(tr("No Conversation"));
        model->removeRows(0, model->rowCount());
    }
    void MessageView::changeCurrentConversation(const QString &name) {
        ui->titleLabel->setText(name);
        model->removeRows(0, model->rowCount());
    }

    void MessageView::displaySelfMessage(const QString &text) {
        qDebug() << "Sent: " << text;
        auto list = model->stringList();
        list.append("You:\n" + text);
        model->setStringList(list);
    }
    void MessageView::startDisplayStreamingText() {
        qDebug() << "Start receiving: ";
        isStreaming = true;
        auto list = model->stringList();
        list.append("Agent:\n");
        model->setStringList(list);
    }
    void MessageView::displayStreamingDelta(const QString &delta) {
        if (isStreaming) {
        qDebug() << "Received: " << delta;
            model->setData(model->index(model->rowCount() - 1, 0),
                model->data(model->index(model->rowCount() - 1, 0)).toString() + delta);
        }
    }
    void MessageView::displayTime(const qint64 time) {
        if (isStreaming) {
            const QString timeString = QString("\n [%1]").arg(QDateTime::fromMSecsSinceEpoch(time).toString("yyyy-MM-dd hh:mm:ss"));
            qDebug() << "Time: " << timeString;
            model->setData(model->index(model->rowCount() - 1, 0),
                model->data(model->index(model->rowCount() - 1, 0)).toString() + timeString);
        }
    }
    void MessageView::showFailedInfo(const QString &text) {
        qDebug() << "Failed: " << text;
        isStreaming = false;
        auto list = model->stringList();
        list.append("Reply failed: " + text);
        model->setStringList(list);
    }
    void MessageView::showSuccessInfo(const QString &text) {
        qDebug() << "Success: " << text;
        isStreaming = false;
        auto list = model->stringList();
        list.append("Reply succeed: " + text);
        model->setStringList(list);
    }
    void MessageView::endDisplayStreamingText() {
        qDebug() << "End received";
        isStreaming = false;
    }
} // WinGuider