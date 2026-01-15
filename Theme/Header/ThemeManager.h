#ifndef WINGUIDERM_THEMEMANAGER_H
#define WINGUIDERM_THEMEMANAGER_H

#include <QString>
#include <QMap>
#include <QColor>
#include <memory>

namespace WinGuider {

    /**
     * @class ThemeColor
     * @brief 主题颜色结构体
     */
    struct ThemeColor {
        // 基础颜色
        QColor primary;           // 主要颜色
        QColor primaryHover;      // 主要颜色悬停
        QColor primaryPressed;    // 主要颜色按下
        
        QColor secondary;         // 次要颜色
        QColor secondaryHover;    // 次要颜色悬停
        QColor secondaryPressed;  // 次要颜色按下
        
        // 背景颜色
        QColor background;        // 主背景色
        QColor surfaceLight;      // 浅表面色
        QColor surface;           // 表面色
        QColor surfaceDark;       // 深表面色
        
        // 文本颜色
        QColor textPrimary;       // 主要文本颜色
        QColor textSecondary;     // 次要文本颜色
        QColor textTertiary;      // 第三级文本颜色
        
        // 边框和分割线
        QColor border;            // 边框颜色
        QColor borderLight;       // 浅边框
        QColor divider;           // 分割线
        
        // 状态颜色
        QColor success;           // 成功色
        QColor warning;           // 警告色
        QColor error;             // 错误色
        QColor info;              // 信息色
    };

    /**
     * @class ThemeMetrics
     * @brief 主题尺寸指标
     */
    struct ThemeMetrics {
        int borderRadius;         // 边框圆角
        int borderRadiusSmall;    // 小边框圆角
        int borderRadiusLarge;    // 大边框圆角
        
        int borderWidth;          // 边框宽度
        int borderWidthLight;     // 浅边框宽度
        
        int paddingSmall;         // 小内边距
        int paddingMedium;        // 中内边距
        int paddingLarge;         // 大内边距
        
        int marginSmall;          // 小外边距
        int marginMedium;         // 中外边距
        int marginLarge;          // 大外边距
        
        int buttonMinHeight;      // 按钮最小高度
        int buttonIconSize;       // 按钮图标大小
        int fontSize;             // 标准字体大小
        int fontSizeSmall;        // 小字体大小
        int fontSizeLarge;        // 大字体大小
    };

    /**
     * @class Theme
     * @brief 完整的主题定义
     */
    struct Theme {
        QString name;             // 主题名称
        QString id;               // 主题标识符
        bool isDarkTheme;         // 是否为深色主题
        
        ThemeColor colors;        // 颜色方案
        ThemeMetrics metrics;     // 尺寸指标
    };

    /**
     * @class ThemeManager
     * @brief 主题管理器，负责加载和应用主题
     */
    class ThemeManager {
    public:
        static ThemeManager &instance();
        
        // 加载主题
        bool loadTheme(const QString &themePath);
        bool loadThemeFromJson(const QString &jsonPath);
        
        // 获取当前主题
        [[nodiscard]] const Theme &getCurrentTheme() const { return currentTheme; }
        [[nodiscard]] QColor getColor(const QString &colorName) const;
        
        // 注册自定义主题
        void registerTheme(const Theme &theme);
        
        // 获取可用主题列表
        [[nodiscard]] QStringList getAvailableThemes() const;
        
        // 设置当前主题
        bool setCurrentTheme(const QString &themeId);
        
        // 生成样式表
        [[nodiscard]] QString generateStyleSheet(const QString &widgetType) const;
        
    private:
        ThemeManager();
        
        Theme currentTheme;
        QMap<QString, Theme> themes;
        
        // 加载内置主题
        void loadBuiltInThemes();
        static Theme createLightTheme();
        static Theme createDarkTheme();
    };

} // namespace WinGuider

#endif //WINGUIDERM_THEMEMANAGER_H
