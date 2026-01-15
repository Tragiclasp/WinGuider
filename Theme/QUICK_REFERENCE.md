# WinGuider 主题系统 - 快速参考卡

## 🎯 30秒快速入门

### 改变应用颜色的最快方法
```bash
# 1. 编辑配置文件
open Theme/theme-light.json

# 2. 修改这一行
"primary": "#4a90e2" → "primary": "#您的颜色"

# 3. 保存并重启应用
# 完成！颜色已改变 ✓
```

## 💡 常用代码片段

### 在 UI 组件中应用主题
```cpp
#include "ThemeManager.h"

// 在你的 applyTheme() 方法中
auto &themeManager = ThemeManager::instance();
ui->myButton->setStyleSheet(
    themeManager.generateStyleSheet("QPushButton_Primary")
);
```

### 获取当前主题的颜色
```cpp
auto &theme = ThemeManager::instance().getCurrentTheme();
QColor primaryColor = theme.colors.primary;
```

### 切换主题
```cpp
ThemeManager::instance().setCurrentTheme("dark");
```

### 加载自定义主题
```cpp
ThemeManager::instance().loadThemeFromJson("Theme/theme-custom.json");
```

## 🎨 样式表生成器

| 代码 | 生成效果 |
|------|---------|
| `"QPushButton_Primary"` | 蓝色按钮 |
| `"QPushButton_Secondary"` | 白色按钮边框 |
| `"QLineEdit"` | 输入框 |
| `"QTextEdit"` | 文本框 |
| `"QLabel_Title"` | 标题 |
| `"QComboBox"` | 下拉菜单 |

## 📁 主题文件位置

```
Theme/
├── theme-light.json      ← 浅色主题配置
├── theme-dark.json       ← 深色主题配置
└── 🌟 这里放你的自定义主题.json
```

## 🔧 主题 JSON 结构

```json
{
  "name": "主题名称",
  "id": "唯一标识",
  "isDarkTheme": false,
  "colors": { ... },
  "metrics": { ... }
}
```

## 📚 文档导航

| 想要... | 查看文件 |
|--------|--------|
| 快速开始 | QUICKSTART.md |
| 完整 API | README.md |
| 改颜色 | COLOR_REFERENCE.md |
| 理解设计 | ARCHITECTURE.md |
| 高级用法 | ADVANCED.md |
| 项目总结 | SUMMARY.md |

## ⚡ 编译和运行

```bash
# 进入构建目录
cd cmake-build-debug---qt

# 清除旧构建
rm -rf *

# 重新配置和编译
cmake ..
make

# 运行
./WinGuider
```

## 🎨 颜色值快速参考

### 浅色主题核心色
- 主色（蓝）: `#4a90e2`
- 背景: `#f5f7fb`
- 文本: `#1a1a1a`
- 边框: `#e1e6ee`

### 深色主题核心色
- 主色（亮蓝）: `#5b8cff`
- 背景: `#1a1a1a`
- 文本: `#f5f5f5`
- 边框: `#404040`

### 状态色（通用）
- 成功: `#52c41a` (绿)
- 警告: `#faad14` (黄)
- 错误: `#f5222d` (红)
- 信息: `#1890ff` (蓝)

## 📊 尺寸指标

```
圆角: borderRadius = 6px
间距: padding = 12px (中等)
字体: fontSize = 12px
按钮高: buttonMinHeight = 36px
```

## 🐛 调试提示

### 样式没有生效？
```cpp
// 确保顺序正确
ui->setupUi(this);      // 1. 先建立 UI
applyTheme();           // 2. 再应用主题
```

### 想看到实时效果？
```cpp
// 添加强制刷新
ui->widget->repaint();
ui->widget->update();
```

### 检查当前主题
```cpp
auto &theme = ThemeManager::instance().getCurrentTheme();
qDebug() << "Current theme:" << theme.name;
```

## 🚀 快速创建新主题

1. 复制 `theme-light.json`
2. 修改 `name` 和 `id`
3. 改变 `colors` 中的十六进制值
4. 保存为 `theme-xxx.json`
5. 代码中加载：
   ```cpp
   ThemeManager::instance().loadThemeFromJson("Theme/theme-xxx.json");
   ```

## 📝 代码模板

### 新 UI 组件中的主题集成
```cpp
// Header 文件
private:
    void applyTheme();

// 实现文件
MyComponent::MyComponent(QWidget *parent) 
    : QWidget(parent), ui(new Ui::MyComponent) {
    ui->setupUi(this);
    applyTheme();
}

void MyComponent::applyTheme() {
    auto &themeManager = ThemeManager::instance();
    ui->button->setStyleSheet(
        themeManager.generateStyleSheet("QPushButton_Primary")
    );
    // ... 其他组件
}
```

## ✅ 集成检查清单

新增 UI 组件时：
- [ ] 包含 `#include "../Theme/ThemeManager.h"`
- [ ] 添加 `void applyTheme()` 私有方法
- [ ] 在构造函数中调用 `applyTheme()`
- [ ] 使用 `generateStyleSheet()` 应用样式
- [ ] 更新 CMakeLists.txt
- [ ] 测试浅色和深色主题

## 🎯 主要类和方法

```cpp
// 获取主题管理器（单例）
ThemeManager &tm = ThemeManager::instance();

// 设置当前主题
tm.setCurrentTheme("dark");

// 获取当前主题
const Theme &theme = tm.getCurrentTheme();

// 生成样式表
QString qss = tm.generateStyleSheet("QPushButton_Primary");

// 获取颜色
QColor color = tm.getColor("primary");
```

## 🌟 最佳实践

1. ✅ 在 JSON 中定义所有颜色
2. ✅ 使用预定义的样式类型
3. ✅ 为每个主题保持一致的指标
4. ✅ 在构造函数中应用主题
5. ✅ 使用单例访问主题管理器
6. ✅ 为新样式类型编写文档

## ❌ 常见错误

```cpp
// ❌ 错误：硬编码颜色值
ui->button->setStyleSheet("background-color: #4a90e2");

// ✅ 正确：使用主题管理器
ui->button->setStyleSheet(
    ThemeManager::instance().generateStyleSheet("QPushButton_Primary")
);
```

## 📞 快速帮助

| 问题 | 解决方案 |
|------|--------|
| 找不到颜色定义 | 查看 COLOR_REFERENCE.md |
| 样式没生效 | 查看 QUICKSTART.md 调试部分 |
| 想添加新颜色 | 查看 ADVANCED.md 扩展部分 |
| 需要完整 API | 查看 README.md |
| 理解系统设计 | 查看 ARCHITECTURE.md |

## 🔗 关键文件链接

| 文件 | 用途 |
|------|------|
| `Theme/ThemeManager.h` | 核心 API |
| `Theme/ThemeManager.cpp` | 实现细节 |
| `Theme/theme-light.json` | 浅色配置 |
| `Theme/theme-dark.json` | 深色配置 |
| `UI/*/Header/*.h` | UI 组件头文件 |
| `Application.cpp` | 主程序入口 |

## 🎉 你已准备好！

现在可以：
- 🎨 修改应用颜色
- 🌙 创建和切换主题
- 📝 自定义尺寸指标
- 🚀 扩展主题功能

祝你使用愉快！🌟

---

**最后更新：2026年1月15日**

**如需帮助，查看 Theme 目录中的文档文件。**
