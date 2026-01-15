# 主题系统高级定制指南

## 扩展主题系统

### 1. 添加新的颜色类别

假设你想为警告和错误界面添加更多细粒度的控制。

**步骤1：修改 ThemeColor 结构体**

在 `Theme/ThemeManager.h` 中添加：

```cpp
struct ThemeColor {
    // ... 现有颜色 ...
    
    // 新增：强调色梯度
    QColor accentLight;       // 强调色浅版
    QColor accentDark;        // 强调色深版
    
    // 新增：状态色梯度
    QColor successLight;      // 成功色浅版
    QColor successDark;       // 成功色深版
    QColor warningLight;      // 警告色浅版
    QColor warningDark;       // 警告色深版
    QColor errorLight;        // 错误色浅版
    QColor errorDark;         // 错误色深版
};
```

**步骤2：更新主题文件**

在 `Theme/theme-light.json` 中添加：

```json
"colors": {
    // ... 现有颜色 ...
    "accentLight": "#a5d6ff",
    "accentDark": "#1a5fa0",
    "successLight": "#b7eb8f",
    "successDark": "#274d00",
    "warningLight": "#ffe58f",
    "warningDark": "#7f5900",
    "errorLight": "#ff7a7a",
    "errorDark": "#5f0000"
}
```

**步骤3：更新 ThemeManager 加载逻辑**

在 `Theme/ThemeManager.cpp` 中的 `loadThemeFromJson()` 方法中添加：

```cpp
// 在加载颜色部分添加
theme.colors.accentLight = QColor(colorsObj.value("accentLight").toString("#a5d6ff"));
theme.colors.accentDark = QColor(colorsObj.value("accentDark").toString("#1a5fa0"));
// ... 其他新颜色 ...
```

### 2. 添加新的 UI 组件样式

假设你需要为自定义滑块添加样式。

**在 ThemeManager.cpp 的 generateStyleSheet() 方法中添加：**

```cpp
else if (widgetType == "QSlider_Custom") {
    style = QString(
        "QSlider::groove:horizontal { "
        "  background: %1; "
        "  height: %2px; "
        "  border-radius: %3px; "
        "} "
        "QSlider::handle:horizontal { "
        "  background: %4; "
        "  width: %5px; "
        "  margin: -%6px 0; "
        "  border-radius: %7px; "
        "  border: %8px solid %9; "
        "} "
        "QSlider::handle:horizontal:hover { "
        "  background: %10; "
        "} "
        "QSlider::sub-page:horizontal { "
        "  background: %11; "
        "  border-radius: %12px; "
        "}"
    ).arg(c.border.name())           // groove background
     .arg(m.borderRadius / 2)        // groove height
     .arg(m.borderRadiusSmall)       // groove border-radius
     .arg(c.surface.name())          // handle background
     .arg(m.buttonIconSize)          // handle width
     .arg(m.buttonIconSize / 2)      // margin
     .arg(m.borderRadius)            // handle border-radius
     .arg(m.borderWidth)             // border width
     .arg(c.primary.name())          // border color
     .arg(c.primaryHover.name())     // hover background
     .arg(c.primary.name())          // sub-page background
     .arg(m.borderRadius);           // sub-page border-radius
}
```

### 3. 创建主题预设库

为不同的应用场景创建多个预设主题。

**创建 theme-high-contrast.json（高对比度主题）：**

```json
{
  "name": "High Contrast",
  "id": "high-contrast",
  "isDarkTheme": false,
  "colors": {
    "primary": "#0000FF",
    "primaryHover": "#000088",
    "primaryPressed": "#000044",
    "secondary": "#333333",
    "secondaryHover": "#000000",
    "secondaryPressed": "#000000",
    "background": "#FFFFFF",
    "surfaceLight": "#FFFFFF",
    "surface": "#FFFFFF",
    "surfaceDark": "#E6E6E6",
    "textPrimary": "#000000",
    "textSecondary": "#333333",
    "textTertiary": "#666666",
    "border": "#000000",
    "borderLight": "#333333",
    "divider": "#000000",
    "success": "#008000",
    "warning": "#FF8000",
    "error": "#FF0000",
    "info": "#0000FF"
  },
  "metrics": {
    "borderRadius": 2,
    "borderRadiusSmall": 2,
    "borderRadiusLarge": 4,
    "borderWidth": 2,
    "borderWidthLight": 2,
    "paddingSmall": 8,
    "paddingMedium": 16,
    "paddingLarge": 20,
    "marginSmall": 4,
    "marginMedium": 8,
    "marginLarge": 16,
    "buttonMinHeight": 40,
    "buttonIconSize": 28,
    "fontSize": 14,
    "fontSizeSmall": 12,
    "fontSizeLarge": 18
  }
}
```

### 4. 动态主题切换

实现在运行时无需重启即可切换主题。

**创建一个主题管理UI：**

```cpp
// ThemeDialog.h
#include <QDialog>

class ThemeDialog : public QDialog {
    Q_OBJECT

public:
    explicit ThemeDialog(QWidget *parent = nullptr);

private slots:
    void onThemeSelected(const QString &themeName);
    void applyThemeToAllWidgets();

private:
    // 保存所有启用主题的组件指针
    QList<QWidget*> themedWidgets;
    
    void registerThemedWidget(QWidget *widget);
    void reloadAllStyles();
};
```

**在 ThemeDialog.cpp 中实现：**

```cpp
void ThemeDialog::onThemeSelected(const QString &themeName) {
    auto &themeManager = ThemeManager::instance();
    
    // 根据名称找到主题ID
    auto themes = themeManager.getAvailableThemes();
    for (const auto &theme : themes) {
        if (theme == themeName) {
            themeManager.setCurrentTheme(themeName.toLower());
            reloadAllStyles();
            break;
        }
    }
}

void ThemeDialog::reloadAllStyles() {
    for (auto widget : themedWidgets) {
        if (auto chatArea = dynamic_cast<ChatArea*>(widget)) {
            chatArea->applyTheme();
        } else if (auto tools = dynamic_cast<Tools*>(widget)) {
            tools->applyTheme();
        }
        // ... 其他类型 ...
    }
}
```

### 5. 条件主题应用

根据系统设置或用户偏好自动应用主题。

```cpp
#include <QPalette>

// 在 Application.cpp 中
void initializeTheme() {
    auto &themeManager = ThemeManager::instance();
    
    // 检查系统是否使用深色主题
    QPalette systemPalette;
    QColor windowColor = systemPalette.color(QPalette::Window);
    bool isDarkMode = windowColor.lightness() < 128;
    
    if (isDarkMode) {
        themeManager.setCurrentTheme("dark");
    } else {
        themeManager.setCurrentTheme("light");
    }
}
```

### 6. 主题动画过渡

为主题切换添加平滑的过渡效果。

```cpp
#include <QPropertyAnimation>
#include <QGraphicsOpacityEffect>

void MainWindow::applyThemeWithAnimation() {
    // 创建淡出效果
    QGraphicsOpacityEffect *effect = new QGraphicsOpacityEffect;
    ui->centralwidget->setGraphicsEffect(effect);
    
    QPropertyAnimation *fadeOut = new QPropertyAnimation(effect, "opacity");
    fadeOut->setDuration(150);
    fadeOut->setStartValue(1.0);
    fadeOut->setEndValue(0.0);
    
    // 应用主题
    applyTheme();
    
    // 淡入效果
    QPropertyAnimation *fadeIn = new QPropertyAnimation(effect, "opacity");
    fadeIn->setDuration(150);
    fadeIn->setStartValue(0.0);
    fadeIn->setEndValue(1.0);
    
    // 连接信号以序列执行
    connect(fadeOut, &QPropertyAnimation::finished, this, [fadeIn]() {
        fadeIn->start();
    });
    
    fadeOut->start();
}
```

### 7. 保存和加载用户主题偏好

```cpp
#include <QSettings>

class ThemePreference {
public:
    static void savePreference(const QString &themeId) {
        QSettings settings("WinGuider", "WinGuider");
        settings.setValue("theme", themeId);
    }
    
    static QString loadPreference() {
        QSettings settings("WinGuider", "WinGuider");
        return settings.value("theme", "light").toString();
    }
};

// 在应用启动时使用
int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    
    auto &themeManager = ThemeManager::instance();
    QString savedTheme = ThemePreference::loadPreference();
    themeManager.setCurrentTheme(savedTheme);
    
    MainWindow window;
    window.show();
    
    return app.exec();
}
```

### 8. 导出和导入主题

允许用户分享或备份他们的自定义主题。

```cpp
#include <QJsonDocument>
#include <QJsonArray>
#include <QFile>

class ThemeExporter {
public:
    static bool exportTheme(const Theme &theme, const QString &filePath) {
        QJsonObject colors;
        colors["primary"] = theme.colors.primary.name();
        colors["primaryHover"] = theme.colors.primaryHover.name();
        // ... 其他颜色 ...
        
        QJsonObject metrics;
        metrics["borderRadius"] = theme.metrics.borderRadius;
        // ... 其他指标 ...
        
        QJsonObject themeObj;
        themeObj["name"] = theme.name;
        themeObj["id"] = theme.id;
        themeObj["isDarkTheme"] = theme.isDarkTheme;
        themeObj["colors"] = colors;
        themeObj["metrics"] = metrics;
        
        QJsonDocument doc(themeObj);
        QFile file(filePath);
        if (!file.open(QIODevice::WriteOnly)) {
            return false;
        }
        
        file.write(doc.toJson());
        file.close();
        return true;
    }
};
```

## 性能优化

### 1. 缓存样式表

```cpp
// 在 ThemeManager 中缓存生成的样式表
class ThemeManager {
private:
    QMap<QString, QString> styleSheetCache;
    
public:
    QString generateStyleSheet(const QString &widgetType) const {
        // 检查缓存
        if (styleSheetCache.contains(widgetType)) {
            return styleSheetCache.value(widgetType);
        }
        
        // 生成样式表
        QString style = generateStyleSheetImpl(widgetType);
        
        // 缓存结果
        const_cast<ThemeManager*>(this)->styleSheetCache[widgetType] = style;
        return style;
    }
};
```

### 2. 延迟主题加载

```cpp
// 仅在需要时加载主题
void LazyThemeManager::loadThemeIfNeeded(const QString &themeId) {
    if (!themes.contains(themeId)) {
        loadThemeFromJson(QString("Theme/theme-%1.json").arg(themeId));
    }
}
```

## 最佳实践总结

1. **保持一致性** - 确保相关颜色值之间的一致性
2. **可访问性** - 遵守 WCAG 对比度标准
3. **文档化** - 为自定义主题添加详细注释
4. **测试** - 在多种屏幕和照明条件下测试
5. **版本控制** - 为主题使用版本号，便于迭代
6. **性能** - 缓存生成的样式表以提高性能
7. **用户反馈** - 收集用户对主题的反馈并持续改进
