//
// Created by homat on 2026/1/13.
//

// You may need to build the project (run Qt uic code generator) to get "ui_MainWindow.h" resolved

#include "MainWindow.h"
#include "ui_MainWindow.h"

namespace WinGuider {
    MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent), ui(new Ui::MainWindow) {
        ui->setupUi(this);
        QString title = tr("WinGuider");
    }

    MainWindow::~MainWindow() {
        delete ui;
    }
} // WinGuider