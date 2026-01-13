#include <QApplication>

#include "UI/MainWindow/MainWindow.h"

namespace WinGuider {
    int exec(int& argc, char *argv[]) {
        QApplication application(argc, argv);
        MainWindow main_window;
        main_window.show();
        return QApplication::exec();
    }
}

int main(int argc, char *argv[]) {
    return WinGuider::exec(argc, argv);
}