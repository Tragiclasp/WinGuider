# 主题系统快速入门

## 5分钟快速开始

### 1. 理解架构
```
代码层                           配置层
┌─────────────────┐         ┌──────────────────┐
│  UI Components  │         │ theme-light.json │
│ (ChatArea, etc) │────────→│ theme-dark.json  │
└─────────────────┘         └──────────────────┘
        ↓
┌──────────────────┐
│  ThemeManager    │
│  (单例)          │
└──────────────────┘
```

### 2. 改变应用的颜色 - 3个步骤

**步骤1：** 编辑 `Theme/theme-light.json`
```json
{
  "colors": {
    "primary": "#FF5722",  ← 改成你喜欢的颜色，例如橙色
    ...
  }
}
```

**步骤2：** 重新编译应用
```bash
cd cmake-build-debug---qt
cmake ..
make
```

**步骤3：** 运行应用 - 完成！🎉

### 3. 在代码中使用主题

**最简单的方式：**
```cpp
#include "ThemeManager.h"

// 在 UI 初始化时调用一次
void ChatArea::applyTheme() {
    auto &themeManager = ThemeManager::instance();
    ui->button->setStyleSheet(
        themeManager.generateStyleSheet("QPushButton_Primary")
    );
}
```

### 4. 预定义的样式类型

| 代码 | 效果 |
|------|------|
| `"QPushButton_Primary"` | 蓝色按钮（立即执行） |
| `"QPushButton_Secondary"` | 白色按钮（取消/返回） |
| `"QLineEdit"` | 单行输入框 |
| `"QTextEdit"` | 多行文本框 |
| `"QLabel_Title"` | 标题文字 |
| `"QComboBox"` | 下拉菜单 |

### 5. 切换主题（深色模式）

**在 Preference 面板中：**
```cpp
void Preference::onThemeChanged(const QString &theme) {
    if (theme == "Dark") {
        ThemeManager::instance().setCurrentTheme("dark");
    } else {
        ThemeManager::instance().setCurrentTheme("light");
    }
    // 重新应用所有UI样式
    applyTheme();
}
```

### 6. 访问当前主题的值

```cpp
auto &theme = ThemeManager::instance().getCurrentTheme();

// 获取颜色
QColor primaryColor = theme.colors.primary;
QColor textColor = theme.colors.textPrimary;

// 获取尺寸
int borderRadius = theme.metrics.borderRadius;
int padding = theme.metrics.paddingMedium;

// 在样式表中使用
QString style = QString(
    "QPushButton { background-color: %1; border-radius: %2px; }"
).arg(primaryColor.name())
 .arg(borderRadius);
```

## 常见场景

### 场景1：我想让按钮看起来不同

**修改 theme-light.json：**
```json
"primary": "#FF5722",      // 改成橙色
"primaryHover": "#E64A19", // 悬停时更深
"primaryPressed": "#BF360C" // 按下时最深
```

### 场景2：我想增大文字

**修改 theme-light.json：**
```json
"fontSize": 14,        // 从 12 改成 14
"fontSizeSmall": 11,
"fontSizeLarge": 18
```

### 场景3：我想要圆角更大的按钮

**修改 theme-light.json：**
```json
"borderRadius": 12,      // 从 6 改成 12
"borderRadiusSmall": 8,
"borderRadiusLarge": 16
```

### 场景4：我想创建企业蓝主题

**创建 `Theme/theme-corporate.json`：**
```json
{
  "name": "Corporate Blue",
  "id": "corporate",
  "isDarkTheme": false,
  "colors": {
    "primary": "#003366",
    "primaryHover": "#004080",
    "primaryPressed": "#001a33",
    "secondary": "#666666",
    "secondaryHover": "#4d4d4d",
    "secondaryPressed": "#333333",
    "background": "#f9f9f9",
    "surfaceLight": "#ffffff",
    "surface": "#ffffff",
    "surfaceDark": "#f0f0f0",
    "textPrimary": "#003366",
    "textSecondary": "#666666",
    "textTertiary": "#999999",
    "border": "#cccccc",
    "borderLight": "#e6e6e6",
    "divider": "#dddddd",
    "success": "#2d7a3a",
    "warning": "#b8860b",
    "error": "#8b0000",
    "info": "#003399"
  },
  "metrics": {
    "borderRadius": 4,
    "borderRadiusSmall": 2,
    "borderRadiusLarge": 6,
    "borderWidth": 1,
    "borderWidthLight": 1,
    "paddingSmall": 5,
    "paddingMedium": 10,
    "paddingLarge": 15,
    "marginSmall": 3,
    "marginMedium": 6,
    "marginLarge": 12,
    "buttonMinHeight": 32,
    "buttonIconSize": 20,
    "fontSize": 11,
    "fontSizeSmall": 9,
    "fontSizeLarge": 14
  }
}
```

**在代码中加载：**
```cpp
ThemeManager::instance().loadThemeFromJson("Theme/theme-corporate.json");
ThemeManager::instance().setCurrentTheme("corporate");
```

## 调试提示

### 样式没有应用？
```cpp
// 确保在 setupUi() 之后调用 applyTheme()
ui->setupUi(this);
applyTheme();  // ← 这个顺序很重要
```

### 看不到变化？
```cpp
// 可能需要强制刷新
ui->widget->repaint();
ui->widget->update();
```

### 想看所有可用主题？
```cpp
auto themes = ThemeManager::instance().getAvailableThemes();
for (const auto &name : themes) {
    qDebug() << "Available theme:" << name;
}
```

## 对比：修改前后

### 修改前（硬编码样式）
```cpp
// ChatArea.cpp - 样式硬编码在代码中
ui->sendButton->setStyleSheet(
    "QPushButton { "
    "  background-color: #4a90e2; "
    "  color: white; "
    "  border: none; "
    "  border-radius: 6px; "
    "  padding: 8px 20px; "
    "  font-weight: bold; "
    "} "
    "QPushButton:hover { background-color: #357abd; } "
    "QPushButton:pressed { background-color: #2c5aa0; }"
);
```
❌ 改色需要修改代码，容易出错，难以维护

### 修改后（主题管理）
```cpp
// ChatArea.cpp - 样式从主题文件读取
ui->sendButton->setStyleSheet(
    ThemeManager::instance().generateStyleSheet("QPushButton_Primary")
);
```
✅ 改色只需修改JSON文件，一次改动全局生效

## 下一步

1. 查看 [README.md](./README.md) 了解完整API
2. 查看 [COLOR_REFERENCE.md](./COLOR_REFERENCE.md) 了解配色方案
3. 打开 `theme-light.json` 和 `theme-dark.json` 尝试修改
4. 在自己的UI组件中使用 `applyTheme()` 方法

祝你使用愉快！🚀
