//
// Created by homat on 2026/1/13.
//

// You may need to build the project (run Qt uic code generator) to get "ui_MainWindow.h" resolved

#include "MainWindow.h"
#include "ui_MainWindow.h"
#include "../../Theme/Header/ThemeManager.h"

namespace WinGuider {
    MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent), ui(new Ui::MainWindow) {
        ui->setupUi(this);
        applyTheme();
    }

    MainWindow::~MainWindow() {
        delete ui;
    }
    
    void MainWindow::applyTheme() {
        const auto &themeManager = ThemeManager::instance();
        const auto &theme = themeManager.getCurrentTheme();
        const auto &c = theme.colors;
        const auto &m = theme.metrics;
        
        // Apply main window style
        const QString mainWindowStyle = QString(
            "QMainWindow { "
            "  background-color: %1; "
            "} "
            "QTabWidget::pane { "
            "  border: 0; "
            "  background: transparent; "
            "} "
            "QTabBar::tab { "
            "  background: %2; "
            "  border: %3px solid %4; "
            "  color: %17; "
            "  padding: %5px %6px; "
            "  border-top-left-radius: %7px; "
            "  border-top-right-radius: %8px; "
            "  margin-right: %9px; "
            "} "
            "QTabBar::tab:selected { "
            "  background: %10; "
            "  border-color: %11; "
            "  color: %17; "
            "} "
            "QFrame { "
            "  background: %12; "
            "  border-radius: %13px; "
            "  border: %14px solid %15; "
            "  padding: %16px; "
            "}"
        ).arg(c.background.name(), c.surface.name())          // QMainWindow & QTabBar tab background
         .arg(m.borderWidth)             // border width
         .arg(c.border.name())           // border color
         .arg(m.paddingSmall)            // tab padding top/bottom
         .arg(m.paddingMedium)           // tab padding left/right
         .arg(m.borderRadius)            // border-radius top-left
         .arg(m.borderRadius)            // border-radius top-right
         .arg(m.marginSmall)             // tab margin-right
         .arg(c.surfaceLight.name(), c.primary.name(), c.surface.name())          // QFrame background & selected tab
         .arg(m.borderRadiusLarge)       // QFrame border-radius
         .arg(m.borderWidth)             // QFrame border width
         .arg(c.border.name())           // QFrame border color
         .arg(m.paddingMedium)           // QFrame padding
         .arg(c.textPrimary.name());     // Tab text color
        
        setStyleSheet(mainWindowStyle);
    }
} // WinGuider