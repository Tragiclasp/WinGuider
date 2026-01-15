//
// Created by homat on 2026/1/15.
//

#include "Preference.h"
#include "ui_Preference.h"
#include "../../Theme/Header/ThemeManager.h"

namespace WinGuider {
    Preference::Preference(QWidget *parent) : QWidget(parent), ui(new Ui::Preference) {
        ui->setupUi(this);
        applyTheme();

        connect(ui->applyButton, &QPushButton::clicked, this, &Preference::onApplySettings);
        connect(ui->resetButton, &QPushButton::clicked, this, &Preference::onResetSettings);
        connect(ui->themeComboBox, QOverload<const QString &>::of(&QComboBox::currentTextChanged),
                this, &Preference::onThemeChanged);
    }

    Preference::~Preference() {
        delete ui;
    }

    void Preference::applyTheme() const {
        const auto &themeManager = ThemeManager::instance();
        const auto &theme = themeManager.getCurrentTheme();
        const auto &c = theme.colors;
        const auto &m = theme.metrics;
        
        // Apply title label styles
        ui->titleLabel->setStyleSheet(themeManager.generateStyleSheet("QLabel_Title"));

        // Apply checkbox styles
        const QString checkBoxStyle = QString(
            "QCheckBox { "
            "  spacing: %1px; "
            "  font-size: %2px; "
            "  color: %3; "
            "}"
        ).arg(m.marginSmall)
         .arg(m.fontSize)
         .arg(c.textPrimary.name());
         
        ui->darkModeCheckBox->setStyleSheet(checkBoxStyle);
        ui->soundCheckBox->setStyleSheet(checkBoxStyle);
        ui->notificationCheckBox->setStyleSheet(checkBoxStyle);

        // Apply theme combo box styles
        ui->themeComboBox->setStyleSheet(themeManager.generateStyleSheet("QComboBox"));

        // Apply slider styles
        QString sliderStyle = QString(
            "QSlider { "
            "  padding: %1px 0px; "
            "}"
        ).arg(m.paddingSmall);
        ui->volumeSlider->setStyleSheet(sliderStyle);

        // Apply version label styles
        const QString versionStyle = QString(
            "QLabel { "
            "  font-size: %1px; "
            "  color: %2; "
            "}"
        ).arg(m.fontSizeSmall)
         .arg(c.textTertiary.name());
        ui->versionLabel->setStyleSheet(versionStyle);

        // Apply apply button (primary) styles
        ui->applyButton->setStyleSheet(themeManager.generateStyleSheet("QPushButton_Primary"));

        // Apply reset button (secondary) styles
        const QString resetButtonStyle = QString(
            "QPushButton { "
            "  background-color: %1; "
            "  color: %2; "
            "  border: none; "
            "  border-radius: %3px; "
            "  padding: %4px %5px; "
            "  font-weight: bold; "
            "  font-size: %6px; "
            "} "
            "QPushButton:hover { "
            "  background-color: %7; "
            "} "
            "QPushButton:pressed { "
            "  background-color: %8; "
            "}"
        ).arg(c.secondary.name(), "white")
         .arg(m.borderRadiusSmall)
         .arg(m.paddingSmall)
         .arg(m.paddingMedium)
         .arg(m.fontSize)
         .arg(c.secondaryHover.name(), c.secondaryPressed.name());
        
        ui->resetButton->setStyleSheet(resetButtonStyle);
    }

    void Preference::onApplySettings() {
        // TODO: Implement save settings logic
    }

    void Preference::onResetSettings() const {
        ui->darkModeCheckBox->setChecked(false);
        ui->themeComboBox->setCurrentIndex(0);
        ui->soundCheckBox->setChecked(true);
        ui->volumeSlider->setValue(70);
        ui->notificationCheckBox->setChecked(true);
    }

    void Preference::onThemeChanged(const QString &theme) {
        // TODO: Implement theme switching logic (theme is the selected theme name)
    }
} // WinGuider
