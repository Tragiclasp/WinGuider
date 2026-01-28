//
// Created by homat on 2026/1/29.
//

#ifndef WINGUIDER_OPERATIONAREA_H
#define WINGUIDER_OPERATIONAREA_H

#include <QWidget>

namespace WinGuider {
    QT_BEGIN_NAMESPACE

    namespace Ui {
        class OperationArea;
    }

    QT_END_NAMESPACE

    class OperationArea : public QWidget {
        Q_OBJECT

    public:
        explicit OperationArea(QWidget *parent = nullptr);

        ~OperationArea() override;

    private:
        Ui::OperationArea *ui;
    };
} // WinGuider

#endif //WINGUIDER_OPERATIONAREA_H