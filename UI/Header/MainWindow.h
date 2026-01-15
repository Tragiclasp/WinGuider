//
// Created by homat on 2026/1/13.
//

#ifndef WINGUIDER_MAIN_WINDOW_H
#define WINGUIDER_MAIN_WINDOW_H

#include <QMainWindow>

namespace WinGuider {
    QT_BEGIN_NAMESPACE

    namespace Ui {
        class MainWindow;
    }

    QT_END_NAMESPACE

    class MainWindow final : public QMainWindow {
        Q_OBJECT

    public:
        explicit MainWindow(QWidget *parent = nullptr);

        ~MainWindow() override;

    private:
        void applyTheme();
        Ui::MainWindow *ui;
    };
} // WinGuider

#endif //WINGUIDER_MAIN_WINDOW_H