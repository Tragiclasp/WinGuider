#include <QApplication>
#include <QSslSocket>
#include <QDebug>
#include <QMessageBox>

#include "MainWindow.h"
#include "Theme/Header/ThemeManager.h"

namespace WinGuider {
    int exec(int& argc, char *argv[]) {
        QApplication application(argc, argv);
        
        // 检查 SSL/TLS 支持
        if (!QSslSocket::supportsSsl()) {
            qWarning() << "WARNING: SSL/TLS is not supported in this Qt build!";
            qWarning() << "Some features may not work correctly.";
            qWarning() << "Please refer to TLS_SETUP_GUIDE.md for setup instructions.";
            QMessageBox::warning(
                nullptr,
                QObject::tr("TLS Setup Required"),
                QObject::tr("SSL/TLS is not available in the current runtime. Please check the OpenSSL/TLS setup before using online Agent features.")
            );
        } else {
            qInfo() << "SSL/TLS supported. Library version:" << QSslSocket::sslLibraryVersionString();
        }
        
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