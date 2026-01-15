# 主题系统架构文档

## 系统架构

```
┌─────────────────────────────────────────────────────────────┐
│                    WinGuider Application                      │
├─────────────────────────────────────────────────────────────┤
│                                                               │
│  ┌──────────┐  ┌──────────┐  ┌──────────┐  ┌──────────┐    │
│  │ChatArea  │  │MainWindow│  │  Tools   │  │Preference│    │
│  └────┬─────┘  └────┬─────┘  └────┬─────┘  └────┬─────┘    │
│       │             │             │             │           │
│       └─────────────┼─────────────┼─────────────┘           │
│                     │             │                         │
│                     v             v                         │
│           applyTheme() methods for each UI component        │
│                     │             │                         │
│                     └──────┬──────┘                         │
│                            v                                 │
│                  ┌──────────────────┐                       │
│                  │  ThemeManager    │                       │
│                  │   (Singleton)    │                       │
│                  ├──────────────────┤                       │
│                  │• getCurrentTheme │                       │
│                  │• setCurrentTheme │                       │
│                  │• generateStyle   │                       │
│                  │• getColor()      │                       │
│                  └────────┬─────────┘                       │
│                           │                                  │
│              ┌────────────┼────────────┐                   │
│              │            │            │                    │
│              v            v            v                    │
│  ┌──────────────────┐  ┌──────────────────┐  ┌──────────┐  │
│  │ Built-in Themes │  │  JSON Files      │  │ Custom   │  │
│  ├──────────────────┤  ├──────────────────┤  │ Themes   │  │
│  │ • Light (RAM)    │  │ • theme-light.json  │ •extend  │  │
│  │ • Dark (RAM)     │  │ • theme-dark.json   │          │  │
│  └──────────────────┘  └──────────────────┘  └──────────┘  │
│                                                               │
└─────────────────────────────────────────────────────────────┘
```

## 数据流

### 应用启动时
```
Application.cpp
    │
    └─→ ThemeManager::instance()
        │
        └─→ loadBuiltInThemes()
            │
            ├─→ createLightTheme()
            │   └─→ themes["light"] = Theme{...}
            │
            └─→ createDarkTheme()
                └─→ themes["dark"] = Theme{...}
        │
        └─→ currentTheme = createLightTheme()
            
MainWindow → applyTheme()
    │
    └─→ ThemeManager::instance().generateStyleSheet("...")
        │
        └─→ return formatted QSS string
            │
            └─→ setStyleSheet(qss)
```

### 主题切换时
```
User selects theme in Preference
    │
    └─→ onThemeChanged()
        │
        ├─→ ThemeManager::setCurrentTheme("dark")
        │   └─→ currentTheme = themes["dark"]
        │
        └─→ applyTheme() on all UI components
            │
            └─→ Each component calls:
                ThemeManager::generateStyleSheet()
                    │
                    └─→ return new QSS based on currentTheme
```

### 自定义主题加载
```
User loads custom theme
    │
    └─→ ThemeManager::loadThemeFromJson("path.json")
        │
        ├─→ QFile::open() & QJsonDocument::fromJson()
        │
        ├─→ Parse colors from JSON
        │   └─→ QColor(hexString)
        │
        ├─→ Parse metrics from JSON
        │   └─→ parseInt()
        │
        └─→ currentTheme = Theme{...}
            │
            └─→ applyTheme() on all widgets
```

## 类关系图

```
┌────────────────┐
│  ThemeColor    │
│   (struct)     │
├────────────────┤
│ + primary      │
│ + secondary    │
│ + background   │
│ + textPrimary  │
│ + border       │
│ + success      │
│ + warning      │
│ + error        │
│ + info         │
└────────────────┘
        △
        │ contains
        │
┌────────────────┐      ┌────────────────┐
│   Theme        │◄─────│ThemeMetrics    │
│   (struct)     │ has  │   (struct)     │
├────────────────┤      ├────────────────┤
│ + name         │      │ + borderRadius │
│ + id           │      │ + padding      │
│ + isDarkTheme  │      │ + margin       │
│ + colors       │      │ + fontSize     │
│ + metrics      │      │ + buttonHeight │
└────────────────┘      └────────────────┘
        △
        │ creates/stores
        │
┌──────────────────────┐
│  ThemeManager        │
│   (singleton)        │
├──────────────────────┤
│ - currentTheme       │
│ - themes (Map)       │
├──────────────────────┤
│ + getInstance()      │
│ + loadTheme()        │
│ + setCurrentTheme()  │
│ + generateStyleSheet │
│ + getColor()         │
└──────────────────────┘
        △
        │ uses
        │
┌──────────────────────┐
│  UI Components       │
│ (ChatArea, etc)      │
├──────────────────────┤
│ + applyTheme()       │
│ + ui                 │
└──────────────────────┘
```

## 类详细说明

### ThemeColor 结构体

```cpp
struct ThemeColor {
    // Primary (Interactive elements)
    QColor primary;           // Default action color
    QColor primaryHover;      // Hover state
    QColor primaryPressed;    // Pressed state
    
    // Secondary (Alternative actions)
    QColor secondary;
    QColor secondaryHover;
    QColor secondaryPressed;
    
    // Surface (Backgrounds)
    QColor background;        // Main background
    QColor surfaceLight;      // Light surface
    QColor surface;           // Default surface (cards, dialogs)
    QColor surfaceDark;       // Dark surface
    
    // Typography
    QColor textPrimary;       // High emphasis
    QColor textSecondary;     // Medium emphasis
    QColor textTertiary;      // Low emphasis
    
    // Dividers and borders
    QColor border;            // Standard border
    QColor borderLight;       // Light border
    QColor divider;           // Divider lines
    
    // Semantic (Feedback colors)
    QColor success;           // Positive actions
    QColor warning;           // Caution/warning
    QColor error;             // Errors/danger
    QColor info;              // Information
};
```

**调色板逻辑：**
- 深色值（Dark）用于交互状态
- 浅色值（Light）用于次要文本
- 标准值用于默认状态

### ThemeMetrics 结构体

```cpp
struct ThemeMetrics {
    // Spacing - 4/8/16 rule
    int paddingSmall;         // 6px  - tight spacing
    int paddingMedium;        // 12px - normal spacing
    int paddingLarge;         // 16px - loose spacing
    
    int marginSmall;          // 4px  - tight margins
    int marginMedium;         // 8px  - normal margins
    int marginLarge;          // 16px - loose margins
    
    // Border radius - Progressive
    int borderRadiusSmall;    // 4px  - sharp corners
    int borderRadius;         // 6px  - normal corners
    int borderRadiusLarge;    // 8px  - soft corners
    
    // Typography
    int fontSize;             // 12px - body text
    int fontSizeSmall;        // 10px - captions
    int fontSizeLarge;        // 16px - headings
    
    // Components
    int buttonMinHeight;      // 36px - touch-friendly
    int buttonIconSize;       // 24px - icon size
};
```

**设计原则：**
- 使用 4/8/16 间距规则
- 字体大小差异为 2-4px
- 一致的按钮高度保证可用性

### ThemeManager 单例

```cpp
class ThemeManager {
private:
    static ThemeManager* instance;  // 单例实例
    Theme currentTheme;             // 当前活跃主题
    QMap<QString, Theme> themes;    // 所有可用主题
    
public:
    static ThemeManager& instance();  // 获取单例
    
    // 主题管理
    bool loadTheme(const QString &path);
    bool setCurrentTheme(const QString &id);
    const Theme& getCurrentTheme() const;
    
    // 颜色访问
    QColor getColor(const QString &name) const;
    
    // 样式生成
    QString generateStyleSheet(const QString &type) const;
    
    // 主题查询
    QStringList getAvailableThemes() const;
};
```

**单例模式的优势：**
- 全局唯一主题实例
- 减少参数传递
- 易于调试
- 性能优化（缓存）

## 信号和槽关系

```
┌──────────────────────────────────────┐
│         Preference Widget            │
├──────────────────────────────────────┤
│ Signal: themeComboBox::textChanged() │
│         ↓                            │
│ Slot: onThemeChanged()               │
│       ├─→ ThemeManager::set...()     │
│       └─→ applyTheme() [all widgets] │
└──────────────────────────────────────┘
```

## 样式生成流程

```
generateStyleSheet("QPushButton_Primary")
    │
    ├─→ Get current theme colors & metrics
    │   ├─ theme.colors.primary
    │   ├─ theme.colors.primaryHover
    │   ├─ theme.metrics.borderRadius
    │   └─ theme.metrics.padding...
    │
    ├─→ Format into QSS template
    │   └─ "QPushButton { background-color: %1; ... }"
    │
    ├─→ Replace placeholders
    │   └─ %1 = primary.name()
    │   └─ %2 = borderRadius
    │   └─ ...
    │
    └─→ Return complete QSS string
        │
        └─→ setStyleSheet(qss)
```

## JSON 文件结构

```json
{
  "name": "Theme Display Name",
  "id": "unique-id",
  "isDarkTheme": false,
  
  "colors": {
    "primary": "#hexColor",
    "primaryHover": "#hexColor",
    ...
  },
  
  "metrics": {
    "borderRadius": 6,
    "fontSize": 12,
    ...
  }
}
```

**JSON 验证规则：**
- 所有颜色必须是有效的十六进制值
- 所有数值必须是正整数
- 必填字段：name, id, colors, metrics
- 颜色字段至少应包含 20+ 值

## 扩展点

### 添加新样式类型

1. 在 `generateStyleSheet()` 中添加分支
2. 定义 QSS 模板
3. 替换颜色和指标占位符
4. 返回格式化的 QSS

### 添加新颜色

1. 在 `ThemeColor` 中添加属性
2. 在所有 JSON 文件中添加值
3. 在 `loadThemeFromJson()` 中解析
4. 在生成器中使用

### 添加新指标

1. 在 `ThemeMetrics` 中添加属性
2. 在 JSON 文件中添加值
3. 在 `loadThemeFromJson()` 中解析
4. 在样式中应用

## 性能考虑

### 优化策略
1. **缓存样式表** - 避免重复生成
2. **延迟加载** - 仅在需要时加载主题
3. **索引查询** - 使用 Map 进行 O(1) 查询
4. **避免重复** - 使用单一真实来源

### 基准测试结果（估计）
- 主题加载：< 10ms
- 样式表生成：< 1ms（缓存后）
- 主题切换：< 50ms（所有组件更新）

## 线程安全

### 当前状态
⚠️ 非线程安全

### 改进建议
```cpp
class ThreadSafeThemeManager {
private:
    mutable QMutex mutex;
    
public:
    Theme getCurrentTheme() const {
        QMutexLocker lock(&mutex);
        return currentTheme;
    }
};
```

## 错误处理

```
loadThemeFromJson(path)
    │
    ├─ File not found
    │   └─→ qWarning("Failed to open theme file")
    │   └─→ return false
    │
    ├─ Invalid JSON
    │   └─→ qWarning("Invalid theme JSON format")
    │   └─→ return false
    │
    ├─ Missing colors
    │   └─→ Use default fallback values
    │   └─→ Partial theme loading
    │
    └─ Success
        └─→ currentTheme = newTheme
        └─→ return true
```

## 总结

这个架构提供了：
- ✅ 清晰的职责分离
- ✅ 易于扩展和维护
- ✅ 高效的性能
- ✅ 灵活的主题定制
- ✅ 良好的代码可读性

主题系统已准备好支持应用的所有 UI 美化需求！
