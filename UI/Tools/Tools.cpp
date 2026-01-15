//
// Created by homat on 2026/1/15.
//

#include "Tools.h"
#include "ui_Tools.h"
#include "../../Theme/Header/ThemeManager.h"

namespace WinGuider {
    Tools::Tools(QWidget *parent) : QWidget(parent), ui(new Ui::Tools) {
        ui->setupUi(this);
        applyTheme();
        
        connect(ui->screenshotButton, &QPushButton::clicked, this, &Tools::onScreenshotClicked);
        connect(ui->recordButton, &QPushButton::clicked, this, &Tools::onRecordClicked);
        connect(ui->searchButton, &QPushButton::clicked, this, &Tools::onSearchClicked);
        connect(ui->analyzeButton, &QPushButton::clicked, this, &Tools::onAnalyzeClicked);
        connect(ui->exportButton, &QPushButton::clicked, this, &Tools::onExportClicked);
        connect(ui->settingsButton, &QPushButton::clicked, this, &Tools::onSettingsClicked);
    }

    Tools::~Tools() {
        delete ui;
    }

    void Tools::applyTheme() const {
        const auto &themeManager = ThemeManager::instance();
        const auto &theme = themeManager.getCurrentTheme();
        const auto &c = theme.colors;
        const auto &m = theme.metrics;
        
        // Apply title label styles
        ui->titleLabel->setStyleSheet(themeManager.generateStyleSheet("QLabel_Title"));

        // Apply button styles - secondary style for tools
        const QString buttonStyle = QString(
            "QPushButton { "
            "  background-color: %1; "
            "  border: %2px solid %3; "
            "  border-radius: %4px; "
            "  padding: %5px; "
            "  font-weight: bold; "
            "  color: %6; "
            "  font-size: %7px; "
            "  min-height: %8px; "
            "} "
            "QPushButton:hover { "
            "  background-color: %9; "
            "  border-color: %10; "
            "} "
            "QPushButton:pressed { "
            "  background-color: %11; "
            "}"
        ).arg(c.surface.name())
         .arg(m.borderWidth)
         .arg(c.border.name())
         .arg(m.borderRadius)
         .arg(m.paddingMedium)
         .arg(c.textPrimary.name())
         .arg(m.fontSize)
         .arg(m.buttonMinHeight)
         .arg(c.background.name(), c.primary.name(), c.surfaceDark.name());

        ui->screenshotButton->setStyleSheet(buttonStyle);
        ui->recordButton->setStyleSheet(buttonStyle);
        ui->searchButton->setStyleSheet(buttonStyle);
        ui->analyzeButton->setStyleSheet(buttonStyle);
        ui->exportButton->setStyleSheet(buttonStyle);
        ui->settingsButton->setStyleSheet(buttonStyle);

        // Apply status label styles
        const QString statusStyle = QString(
            "QLabel { "
            "  font-size: %1px; "
            "  color: %2; "
            "  padding: %3px; "
            "  background-color: %4; "
            "  border-radius: %5px; "
            "}"
        ).arg(m.fontSizeSmall)
         .arg(c.textSecondary.name())
         .arg(m.paddingSmall)
         .arg(c.background.name())
         .arg(m.borderRadiusSmall);
         
        ui->statusLabel->setStyleSheet(statusStyle);
    }

    void Tools::onScreenshotClicked() const {
        ui->statusLabel->setText("Tool 'Screenshot' activated");
    }

    void Tools::onRecordClicked() const {
        ui->statusLabel->setText("Tool 'Record' activated");
    }

    void Tools::onSearchClicked() const {
        ui->statusLabel->setText("Tool 'Search' activated");
    }

    void Tools::onAnalyzeClicked() const {
        ui->statusLabel->setText("Tool 'Analyze' activated");
    }

    void Tools::onExportClicked() const {
        ui->statusLabel->setText("Tool 'Export' activated");
    }

    void Tools::onSettingsClicked() const {
        ui->statusLabel->setText("Tool 'Settings' activated");
    }
} // WinGuider
