#include <QApplication>

#include "MainWindow.h"
#include "Theme/Header/ThemeManager.h"

namespace WinGuider {
    int exec(int& argc, char *argv[]) {
        QApplication application(argc, argv);
        
        // Initialize theme system with light theme
        auto &themeManager = ThemeManager::instance();
        // You can optionally load a custom theme:
        // themeManager.loadThemeFromJson("Theme/theme-light.json");
        // Or switch to dark theme:
        // themeManager.setCurrentTheme("dark");
        
        MainWindow main_window;
        main_window.show();
        return QApplication::exec();
    }
}

int main(int argc, char *argv[]) {
    return WinGuider::exec(argc, argv);
}