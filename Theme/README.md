# WinGuider 主题系统使用指南

## 概述
本项目已将UI配色方案与代码分离，形成了一套完整的主题管理系统。所有的配色、尺寸指标都可以通过主题文件进行配置，无需修改代码。

## 文件结构

```
Theme/
├── ThemeManager.h           # 主题管理器头文件
├── ThemeManager.cpp         # 主题管理器实现
├── theme-light.json         # 浅色主题配置文件
└── theme-dark.json          # 深色主题配置文件
```

## 主题系统的核心组件

### 1. ThemeColor 结构体
定义了应用的所有颜色：

- **主颜色**：primary, primaryHover, primaryPressed
- **次颜色**：secondary, secondaryHover, secondaryPressed
- **背景色**：background, surfaceLight, surface, surfaceDark
- **文本色**：textPrimary, textSecondary, textTertiary（符合 WCAG AA/AAA 对比度标准）
- **边框色**：border, borderLight, divider（优化对比度保证可见性）
- **状态色**：success, warning, error, info

### 2. ThemeMetrics 结构体
定义了应用的尺寸指标：

- **圆角**：borderRadius, borderRadiusSmall, borderRadiusLarge
- **边框**：borderWidth, borderWidthLight
- **间距**：paddingSmall, paddingMedium, paddingLarge
- **外边距**：marginSmall, marginMedium, marginLarge
- **字体大小**：fontSize, fontSizeSmall, fontSizeLarge
- **控件尺寸**：buttonMinHeight, buttonIconSize

### 3. Theme 结构体
完整的主题定义，包含名称、ID、深浅标记、颜色方案和尺寸指标。

### 4. ThemeManager 单例
负责管理所有主题的加载、应用和切换。

## 使用方法

### 方法一：使用默认主题
应用启动时自动加载浅色主题。在任何UI组件中调用：

```cpp
#include "ThemeManager.h"

// 在UI初始化时调用
auto &themeManager = ThemeManager::instance();
ui->button->setStyleSheet(themeManager.generateStyleSheet("QPushButton_Primary"));
ui->input->setStyleSheet(themeManager.generateStyleSheet("QLineEdit"));
```

### 方法二：加载自定义主题
```cpp
ThemeManager::instance().loadThemeFromJson("path/to/custom-theme.json");
```

### 方法三：切换主题
```cpp
ThemeManager::instance().setCurrentTheme("dark");  // 切换到深色主题
ThemeManager::instance().setCurrentTheme("light"); // 切换到浅色主题
```

### 方法四：获取当前主题的颜色
```cpp
auto &theme = ThemeManager::instance().getCurrentTheme();
QColor primaryColor = theme.colors.primary;
int borderRadius = theme.metrics.borderRadius;
```

## 预定义的样式表生成器

ThemeManager 提供了以下预定义的样式表生成器：

| 类型 | 描述 |
|------|------|
| `"QPushButton_Primary"` | 主要按钮（蓝色背景） |
| `"QPushButton_Secondary"` | 次要按钮（白色背景，带边框） |
| `"QLineEdit"` | 单行输入框 |
| `"QTextEdit"` | 多行文本编辑器 |
| `"QLabel_Title"` | 标题标签 |
| `"QComboBox"` | 下拉菜单 |

## 创建自定义主题

### 步骤 1：创建主题JSON文件
在 `Theme` 目录下创建新的JSON文件，例如 `theme-custom.json`：

```json
{
  "name": "Custom Theme",
  "id": "custom",
  "isDarkTheme": false,
  "colors": {
    "primary": "#4a90e2",
    "primaryHover": "#357abd",
    "primaryPressed": "#2c5aa0",
    ...
  },
  "metrics": {
    "borderRadius": 6,
    "borderRadiusSmall": 4,
    ...
  }
}
```

### 步骤 2：在代码中加载主题
```cpp
ThemeManager::instance().loadThemeFromJson("Theme/theme-custom.json");
```

## 主题文件格式说明

### colors 部分
所有颜色值使用十六进制格式（例如：`#4a90e2`）

### metrics 部分
所有尺寸值都以像素（px）为单位

## 更新UI样式的步骤

当需要更新UI样式时：

1. **修改主题JSON文件** - 改变相应的颜色或尺寸值
2. **无需修改C++代码** - 样式会自动应用
3. **重新加载应用** - 新的主题将被加载

## 示例：美化一个按钮

在 `theme-light.json` 中修改按钮颜色：

```json
"colors": {
  "primary": "#007bff",      // 从 #4a90e2 改为 #007bff
  "primaryHover": "#0056b3",
  "primaryPressed": "#004085"
}
```

对应的C++代码保持不变：
```cpp
ui->myButton->setStyleSheet(ThemeManager::instance().generateStyleSheet("QPushButton_Primary"));
```

## 集成到新的UI组件

假设你在 `CustomWidget` 中需要应用主题：

```cpp
// CustomWidget.cpp
#include "CustomWidget.h"
#include "../Theme/ThemeManager.h"

void CustomWidget::applyTheme() {
    auto &themeManager = ThemeManager::instance();
    
    // 应用预定义样式
    ui->titleLabel->setStyleSheet(themeManager.generateStyleSheet("QLabel_Title"));
    ui->submitBtn->setStyleSheet(themeManager.generateStyleSheet("QPushButton_Primary"));
    ui->cancelBtn->setStyleSheet(themeManager.generateStyleSheet("QPushButton_Secondary"));
    ui->inputField->setStyleSheet(themeManager.generateStyleSheet("QLineEdit"));
    
    // 或者直接使用颜色和指标
    const auto &theme = themeManager.getCurrentTheme();
    ui->customWidget->setStyleSheet(QString(
        "QWidget { background-color: %1; border-radius: %2px; }"
    ).arg(theme.colors.background.name())
     .arg(theme.metrics.borderRadius));
}
```

## 维护和扩展

### 添加新的颜色
在 `ThemeColor` 结构体中添加新属性，然后在JSON文件中定义对应值。

### 添加新的尺寸指标
在 `ThemeMetrics` 结构体中添加新属性，然后在JSON文件中定义对应值。

### 添加新的样式表类型
在 `ThemeManager::generateStyleSheet()` 中添加新的条件分支。

## 注意事项

1. **单例模式**：ThemeManager 使用单例模式，确保整个应用只有一个主题实例
2. **线程安全**：当前实现不是线程安全的，如需多线程使用，请添加适当的同步机制
3. **性能**：主题加载发生在应用启动时，切换主题时需要重新生成所有样式表
4. **渲染**：样式表的变更可能需要调用 `repaint()` 或 `update()` 来立即看到效果

## 已更新的UI组件

- ✅ ChatArea - 聊天区域
- ✅ MainWindow - 主窗口
- ✅ Tools - 工具面板
- ✅ Preference - 偏好设置

所有这些组件现在都使用 ThemeManager 来应用样式。
