//
// Created by homat on 2026/1/29.
//

// You may need to build the project (run Qt uic code generator) to get "ui_OperationArea.h" resolved

#include "../Header/OperationArea.h"
#include "ui_OperationArea.h"

namespace WinGuider {
    OperationArea::OperationArea(QWidget *parent) : QWidget(parent), ui(new Ui::OperationArea) {
        ui->setupUi(this);
    }

    OperationArea::~OperationArea() {
        delete ui;
    }
} // WinGuider