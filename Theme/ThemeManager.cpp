#include "ThemeManager.h"
#include <QFile>
#include <QJsonObject>
#include <QJsonArray>
#include <QApplication>
#include <QDebug>

namespace WinGuider {

    ThemeManager &ThemeManager::instance() {
        static ThemeManager manager;
        return manager;
    }

    ThemeManager::ThemeManager() {
        loadBuiltInThemes();
        currentTheme = createLightTheme();
    }

    bool ThemeManager::loadThemeFromJson(const QString &jsonPath) {
        QFile file(jsonPath);
        if (!file.open(QIODevice::ReadOnly)) {
            qWarning() << "Failed to open theme file:" << jsonPath;
            return false;
        }

        const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
        file.close();

        if (!doc.isObject()) {
            qWarning() << "Invalid theme JSON format";
            return false;
        }

        const QJsonObject obj = doc.object();
        
        Theme theme;
        theme.name = obj.value("name").toString("Custom Theme");
        theme.id = obj.value("id").toString("custom");
        theme.isDarkTheme = obj.value("isDarkTheme").toBool(false);

        // 加载颜色
        const QJsonObject colorsObj = obj.value("colors").toObject();
        theme.colors.primary = QColor(colorsObj.value("primary").toString("#4a90e2"));
        theme.colors.primaryHover = QColor(colorsObj.value("primaryHover").toString("#357abd"));
        theme.colors.primaryPressed = QColor(colorsObj.value("primaryPressed").toString("#2c5aa0"));
        
        theme.colors.secondary = QColor(colorsObj.value("secondary").toString("#888888"));
        theme.colors.secondaryHover = QColor(colorsObj.value("secondaryHover").toString("#666666"));
        theme.colors.secondaryPressed = QColor(colorsObj.value("secondaryPressed").toString("#555555"));
        
        theme.colors.background = QColor(colorsObj.value("background").toString("#f5f7fb"));
        theme.colors.surfaceLight = QColor(colorsObj.value("surfaceLight").toString("#fafbfc"));
        theme.colors.surface = QColor(colorsObj.value("surface").toString("#ffffff"));
        theme.colors.surfaceDark = QColor(colorsObj.value("surfaceDark").toString("#f0f2f5"));
        
        theme.colors.textPrimary = QColor(colorsObj.value("textPrimary").toString("#1a1a1a"));
        theme.colors.textSecondary = QColor(colorsObj.value("textSecondary").toString("#666666"));
        theme.colors.textTertiary = QColor(colorsObj.value("textTertiary").toString("#999999"));
        
        theme.colors.border = QColor(colorsObj.value("border").toString("#e1e6ee"));
        theme.colors.borderLight = QColor(colorsObj.value("borderLight").toString("#f0f2f5"));
        theme.colors.divider = QColor(colorsObj.value("divider").toString("#e6edf5"));
        
        theme.colors.success = QColor(colorsObj.value("success").toString("#52c41a"));
        theme.colors.warning = QColor(colorsObj.value("warning").toString("#faad14"));
        theme.colors.error = QColor(colorsObj.value("error").toString("#f5222d"));
        theme.colors.info = QColor(colorsObj.value("info").toString("#1890ff"));

        // 加载尺寸
        const QJsonObject metricsObj = obj.value("metrics").toObject();
        theme.metrics.borderRadius = metricsObj.value("borderRadius").toInt(6);
        theme.metrics.borderRadiusSmall = metricsObj.value("borderRadiusSmall").toInt(4);
        theme.metrics.borderRadiusLarge = metricsObj.value("borderRadiusLarge").toInt(8);
        
        theme.metrics.borderWidth = metricsObj.value("borderWidth").toInt(1);
        theme.metrics.borderWidthLight = metricsObj.value("borderWidthLight").toInt(1);
        
        theme.metrics.paddingSmall = metricsObj.value("paddingSmall").toInt(6);
        theme.metrics.paddingMedium = metricsObj.value("paddingMedium").toInt(12);
        theme.metrics.paddingLarge = metricsObj.value("paddingLarge").toInt(16);
        
        theme.metrics.marginSmall = metricsObj.value("marginSmall").toInt(4);
        theme.metrics.marginMedium = metricsObj.value("marginMedium").toInt(8);
        theme.metrics.marginLarge = metricsObj.value("marginLarge").toInt(16);
        
        theme.metrics.buttonMinHeight = metricsObj.value("buttonMinHeight").toInt(36);
        theme.metrics.buttonIconSize = metricsObj.value("buttonIconSize").toInt(24);
        theme.metrics.fontSize = metricsObj.value("fontSize").toInt(12);
        theme.metrics.fontSizeSmall = metricsObj.value("fontSizeSmall").toInt(10);
        theme.metrics.fontSizeLarge = metricsObj.value("fontSizeLarge").toInt(16);

        currentTheme = theme;
        return true;
    }

    Theme ThemeManager::createLightTheme() {
        Theme theme;
        theme.name = "Light Theme";
        theme.id = "light";
        theme.isDarkTheme = false;

        // 浅色主题色彩
        theme.colors.primary = QColor(0x4a90e2);
        theme.colors.primaryHover = QColor(0x357abd);
        theme.colors.primaryPressed = QColor(0x2c5aa0);
        
        theme.colors.secondary = QColor(0x888888);
        theme.colors.secondaryHover = QColor(0x666666);
        theme.colors.secondaryPressed = QColor(0x555555);
        
        theme.colors.background = QColor(0xf5f7fb);
        theme.colors.surfaceLight = QColor(0xfafbfc);
        theme.colors.surface = QColor(0xffffff);
        theme.colors.surfaceDark = QColor(0xf0f2f5);
        
        theme.colors.textPrimary = QColor(0x1a1a1a);
        theme.colors.textSecondary = QColor(0x666666);
        theme.colors.textTertiary = QColor(0x999999);
        
        theme.colors.border = QColor(0xe1e6ee);
        theme.colors.borderLight = QColor(0xf0f2f5);
        theme.colors.divider = QColor(0xe6edf5);
        
        theme.colors.success = QColor(0x52c41a);
        theme.colors.warning = QColor(0xfaad14);
        theme.colors.error = QColor(0xf5222d);
        theme.colors.info = QColor(0x1890ff);

        // 尺寸指标
        theme.metrics.borderRadius = 6;
        theme.metrics.borderRadiusSmall = 4;
        theme.metrics.borderRadiusLarge = 8;
        theme.metrics.borderWidth = 1;
        theme.metrics.borderWidthLight = 1;
        theme.metrics.paddingSmall = 6;
        theme.metrics.paddingMedium = 12;
        theme.metrics.paddingLarge = 16;
        theme.metrics.marginSmall = 4;
        theme.metrics.marginMedium = 8;
        theme.metrics.marginLarge = 16;
        theme.metrics.buttonMinHeight = 36;
        theme.metrics.buttonIconSize = 24;
        theme.metrics.fontSize = 12;
        theme.metrics.fontSizeSmall = 10;
        theme.metrics.fontSizeLarge = 16;

        return theme;
    }

    Theme ThemeManager::createDarkTheme() {
        Theme theme;
        theme.name = "Dark Theme";
        theme.id = "dark";
        theme.isDarkTheme = true;

        // 深色主题色彩
        theme.colors.primary = QColor(0x5b8cff);
        theme.colors.primaryHover = QColor(0x7da3ff);
        theme.colors.primaryPressed = QColor(0x3d5fa8);
        
        theme.colors.secondary = QColor(0x999999);
        theme.colors.secondaryHover = QColor(0xaaaaaa);
        theme.colors.secondaryPressed = QColor(0x777777);
        
        theme.colors.background = QColor(0x1a1a1a);
        theme.colors.surfaceLight = QColor(0x2a2a2a);
        theme.colors.surface = QColor(0x252525);
        theme.colors.surfaceDark = QColor(0x1a1a1a);
        
        theme.colors.textPrimary = QColor(0xf5f5f5);
        theme.colors.textSecondary = QColor(0xb3b3b3);
        theme.colors.textTertiary = QColor(0x808080);
        
        theme.colors.border = QColor(0x404040);
        theme.colors.borderLight = QColor(0x3a3a3a);
        theme.colors.divider = QColor(0x333333);
        
        theme.colors.success = QColor(0x52c41a);
        theme.colors.warning = QColor(0xfaad14);
        theme.colors.error = QColor(0xff4d4f);
        theme.colors.info = QColor(0x1890ff);

        // 尺寸指标与浅色主题相同
        theme.metrics.borderRadius = 6;
        theme.metrics.borderRadiusSmall = 4;
        theme.metrics.borderRadiusLarge = 8;
        theme.metrics.borderWidth = 1;
        theme.metrics.borderWidthLight = 1;
        theme.metrics.paddingSmall = 6;
        theme.metrics.paddingMedium = 12;
        theme.metrics.paddingLarge = 16;
        theme.metrics.marginSmall = 4;
        theme.metrics.marginMedium = 8;
        theme.metrics.marginLarge = 16;
        theme.metrics.buttonMinHeight = 36;
        theme.metrics.buttonIconSize = 24;
        theme.metrics.fontSize = 12;
        theme.metrics.fontSizeSmall = 10;
        theme.metrics.fontSizeLarge = 16;

        return theme;
    }

    void ThemeManager::loadBuiltInThemes() {
        themes[createLightTheme().id] = createLightTheme();
        themes[createDarkTheme().id] = createDarkTheme();
    }

    QColor ThemeManager::getColor(const QString &colorName) const {
        if (colorName == "primary") return currentTheme.colors.primary;
        if (colorName == "primaryHover") return currentTheme.colors.primaryHover;
        if (colorName == "primaryPressed") return currentTheme.colors.primaryPressed;
        
        if (colorName == "secondary") return currentTheme.colors.secondary;
        if (colorName == "secondaryHover") return currentTheme.colors.secondaryHover;
        if (colorName == "secondaryPressed") return currentTheme.colors.secondaryPressed;
        
        if (colorName == "background") return currentTheme.colors.background;
        if (colorName == "surface") return currentTheme.colors.surface;
        if (colorName == "surfaceLight") return currentTheme.colors.surfaceLight;
        if (colorName == "surfaceDark") return currentTheme.colors.surfaceDark;
        
        if (colorName == "textPrimary") return currentTheme.colors.textPrimary;
        if (colorName == "textSecondary") return currentTheme.colors.textSecondary;
        if (colorName == "textTertiary") return currentTheme.colors.textTertiary;
        
        if (colorName == "border") return currentTheme.colors.border;
        if (colorName == "borderLight") return currentTheme.colors.borderLight;
        if (colorName == "divider") return currentTheme.colors.divider;
        
        if (colorName == "success") return currentTheme.colors.success;
        if (colorName == "warning") return currentTheme.colors.warning;
        if (colorName == "error") return currentTheme.colors.error;
        if (colorName == "info") return currentTheme.colors.info;
        
        return {};
    }

    QString ThemeManager::generateStyleSheet(const QString &widgetType) const {
        QString style;
        const auto &c = currentTheme.colors;
        const auto &m = currentTheme.metrics;

        if (widgetType == "QPushButton_Primary") {
            style = QString(
                "QPushButton { "
                "  background-color: %1; "
                "  color: white; "
                "  border: none; "
                "  border-radius: %2px; "
                "  padding: %3px %4px; "
                "  font-weight: bold; "
                "  font-size: %5px; "
                "} "
                "QPushButton:hover { "
                "  background-color: %6; "
                "} "
                "QPushButton:pressed { "
                "  background-color: %7; "
                "}"
            ).arg(c.primary.name())
             .arg(m.borderRadius)
             .arg(m.paddingSmall)
             .arg(m.paddingMedium)
             .arg(m.fontSize)
             .arg(c.primaryHover.name(), c.primaryPressed.name());
        }
        else if (widgetType == "QPushButton_Secondary") {
            style = QString(
                "QPushButton { "
                "  background-color: %1; "
                "  border: %2px solid %3; "
                "  border-radius: %4px; "
                "  padding: %5px %6px; "
                "  font-weight: bold; "
                "  color: %7; "
                "  font-size: %8px; "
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
             .arg(m.paddingSmall)
             .arg(m.paddingMedium)
             .arg(c.textPrimary.name())
             .arg(m.fontSize)
             .arg(c.surfaceDark.name(), QColor(100, 150, 255).name(), c.background.name());
        }
        else if (widgetType == "QLineEdit") {
            style = QString(
                "QLineEdit { "
                "  background-color: %1; "
                "  border: %2px solid %3; "
                "  border-radius: %4px; "
                "  padding: %5px; "
                "  color: %6; "
                "  font-size: %7px; "
                "} "
                "QLineEdit:focus { "
                "  border: %8px solid %9; "
                "}"
            ).arg(c.surface.name())
             .arg(m.borderWidth)
             .arg(c.border.name())
             .arg(m.borderRadiusSmall)
             .arg(m.paddingSmall)
             .arg(c.textPrimary.name())
             .arg(m.fontSize)
             .arg(m.borderWidth)
             .arg(c.primary.name());
        }
        else if (widgetType == "QTextEdit") {
            style = QString(
                "QTextEdit { "
                "  background-color: %1; "
                "  border: %2px solid %3; "
                "  border-radius: %4px; "
                "  padding: %5px; "
                "  color: %6; "
                "  font-size: %7px; "
                "} "
                "QTextEdit:focus { "
                "  border: %8px solid %9; "
                "}"
            ).arg(c.surfaceLight.name())
             .arg(m.borderWidth)
             .arg(c.border.name())
             .arg(m.borderRadius)
             .arg(m.paddingSmall)
             .arg(c.textPrimary.name())
             .arg(m.fontSize)
             .arg(m.borderWidth)
             .arg(c.primary.name());
        }
        else if (widgetType == "QLabel_Title") {
            style = QString(
                "QLabel { "
                "  font-size: %1px; "
                "  font-weight: bold; "
                "  color: %2; "
                "  padding: %3px 0px; "
                "}"
            ).arg(m.fontSizeLarge)
             .arg(c.textPrimary.name())
             .arg(m.paddingSmall);
        }
        else if (widgetType == "QComboBox") {
            style = QString(
                "QComboBox { "
                "  background-color: %1; "
                "  border: %2px solid %3; "
                "  border-radius: %4px; "
                "  padding: %5px; "
                "  color: %6; "
                "  font-size: %7px; "
                "} "
                "QComboBox:focus { "
                "  border: %8px solid %9; "
                "} "
                "QComboBox::drop-down { "
                "  border: none; "
                "}"
            ).arg(c.surface.name())
             .arg(m.borderWidth)
             .arg(c.border.name())
             .arg(m.borderRadiusSmall)
             .arg(m.paddingSmall)
             .arg(c.textPrimary.name())
             .arg(m.fontSize)
             .arg(m.borderWidth)
             .arg(c.primary.name());
        }

        return style;
    }

    void ThemeManager::registerTheme(const Theme &theme) {
        themes[theme.id] = theme;
    }

    QStringList ThemeManager::getAvailableThemes() const {
        QStringList themeList;
        for (const auto &theme : themes) {
            themeList.append(theme.name);
        }
        return themeList;
    }

    bool ThemeManager::setCurrentTheme(const QString &themeId) {
        if (themes.contains(themeId)) {
            currentTheme = themes[themeId];
            return true;
        }
        return false;
    }

    bool ThemeManager::loadTheme(const QString &themePath) {
        return loadThemeFromJson(themePath);
    }

} // namespace WinGuider
