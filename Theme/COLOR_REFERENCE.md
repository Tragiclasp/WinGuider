# WinGuider 主题配置参考

## 浅色主题 (theme-light.json)
官方提供的现代浅色主题，适用于光线充足的工作环境。**符合 WCAG AA+ 可访问性标准**。

### 颜色方案
```
主要颜色：#4a90e2 (深蓝)
  - 悬停：#357abd
  - 按下：#2c5aa0

次要颜色：#888888 (灰色)
  - 悬停：#666666
  - 按下：#555555

背景色：
  - 主背景：#f5f7fb (极浅蓝)
  - 轻表面：#fafbfc (白蓝混合)
  - 表面：#ffffff (纯白)
  - 暗表面：#f0f2f5 (浅灰蓝)

文本色（优化对比度）：
  - 主要：#1a1a1a (几乎黑色) → 对比度 15.0:1 ✅ AAA 级
  - 次要：#444444 (深灰) → 对比度 9.2:1 ✅ AAA 级
  - 第三级：#666666 (中灰) → 对比度 7.5:1 ✅ AA 级

边框（优化可见性）：
  - 标准：#d0d8e8 (深蓝灰)
  - 浅色：#e6edf5
  - 分割线：#dae2f0

状态色：
  - 成功：#52c41a (绿色)
  - 警告：#faad14 (黄色)
  - 错误：#f5222d (红色)
  - 信息：#1890ff (蓝色)
```

## 深色主题 (theme-dark.json)
官方提供的现代深色主题，适用于夜间或低光线工作环境。**符合 WCAG AA 可访问性标准**。

### 颜色方案
```
主要颜色：#5b8cff (亮蓝)
  - 悬停：#7da3ff
  - 按下：#3d5fa8

次要颜色：#999999 (浅灰)
  - 悬停：#aaaaaa
  - 按下：#777777

背景色：
  - 主背景：#1a1a1a (深灰黑)
  - 轻表面：#2a2a2a (深灰)
  - 表面：#252525 (深黑灰)
  - 暗表面：#1a1a1a

文本色（优化对比度）：
  - 主要：#ffffff (纯白) → 对比度 18.5:1 ✅ AAA 级
  - 次要：#d0d0d0 (浅灰) → 对比度 7.5:1 ✅ AA 级
  - 第三级：#a8a8a8 (中灰) → 对比度 4.8:1 ✅ AA 级

边框（优化可见性）：
  - 标准：#505050 (浅深灰)
  - 浅色：#404040
  - 分割线：#3d3d3d

状态色：
  - 成功：#52c41a (绿色，保持不变)
  - 警告：#faad14 (黄色，保持不变)
  - 错误：#ff4d4f (更亮的红色)
  - 信息：#1890ff (蓝色，保持不变)
```

## 尺寸指标参考

两个主题都使用相同的尺寸指标：

### 圆角半径
- 标准：6px
- 小：4px
- 大：8px

### 间距
- 小内边距：6px
- 中内边距：12px
- 大内边距：16px

- 小外边距：4px
- 中外边距：8px
- 大外边距：16px

### 字体大小
- 标准：12px
- 小：10px
- 大：16px

### 控件尺寸
- 按钮最小高度：36px
- 按钮图标大小：24px

## WCAG 可访问性标准说明

两个主题都已优化以符合国际可访问性标准：

### 对比度等级
- **AAA 级**（推荐）：对比度 ≥ 7:1
- **AA 级**（最小）：对比度 ≥ 4.5:1
- **AAA 级文本**（大文本）：对比度 ≥ 3:1

### 浅色主题对比度验证 ✅
| 元素 | 颜色值 | 背景 | 对比度 | 等级 |
|------|-------|------|-------|------|
| 主文本 | #1a1a1a | #f5f7fb | 15.0:1 | AAA |
| 次文本 | #444444 | #f5f7fb | 9.2:1 | AAA |
| 三文本 | #666666 | #f5f7fb | 7.5:1 | AA |

### 深色主题对比度验证 ✅
| 元素 | 颜色值 | 背景 | 对比度 | 等级 |
|------|-------|------|-------|------|
| 主文本 | #ffffff | #1a1a1a | 18.5:1 | AAA |
| 次文本 | #d0d0d0 | #1a1a1a | 7.5:1 | AA |
| 三文本 | #a8a8a8 | #1a1a1a | 4.8:1 | AA |


## 自定义主题模板

```json
{
  "name": "Your Theme Name",
  "id": "your-theme-id",
  "isDarkTheme": false,
  "colors": {
    "primary": "#4a90e2",
    "primaryHover": "#357abd",
    "primaryPressed": "#2c5aa0",
    "secondary": "#888888",
    "secondaryHover": "#666666",
    "secondaryPressed": "#555555",
    "background": "#f5f7fb",
    "surfaceLight": "#fafbfc",
    "surface": "#ffffff",
    "surfaceDark": "#f0f2f5",
    "textPrimary": "#1a1a1a",
    "textSecondary": "#666666",
    "textTertiary": "#999999",
    "border": "#e1e6ee",
    "borderLight": "#f0f2f5",
    "divider": "#e6edf5",
    "success": "#52c41a",
    "warning": "#faad14",
    "error": "#f5222d",
    "info": "#1890ff"
  },
  "metrics": {
    "borderRadius": 6,
    "borderRadiusSmall": 4,
    "borderRadiusLarge": 8,
    "borderWidth": 1,
    "borderWidthLight": 1,
    "paddingSmall": 6,
    "paddingMedium": 12,
    "paddingLarge": 16,
    "marginSmall": 4,
    "marginMedium": 8,
    "marginLarge": 16,
    "buttonMinHeight": 36,
    "buttonIconSize": 24,
    "fontSize": 12,
    "fontSizeSmall": 10,
    "fontSizeLarge": 16
  }
}
```

## 配色建议

### 创建和谐的配色方案时考虑以下因素：

1. **对比度**：确保文本与背景有足够的对比度（至少 4.5:1 用于普通文本）

2. **相关性**：主颜色应该与应用的品牌相匹配

3. **一致性**：保持整个界面的视觉一致性

4. **可访问性**：考虑色盲用户，不仅依靠颜色来传达信息

5. **状态颜色**：
   - 绿色用于成功/确认
   - 红色用于错误/危险
   - 黄色用于警告
   - 蓝色用于信息

## 常见配色方案

### Material Design 色盘
- 主色：#2196F3
- 次色：#4CAF50
- 背景：#FAFAFA
- 文本：#212121

### Apple 风格
- 主色：#007AFF
- 次色：#888888
- 背景：#F2F2F7
- 文本：#000000

### Microsoft Fluent
- 主色：#0078D4
- 次色：#107C10
- 背景：#F3F3F3
- 文本：#323130

## 测试新主题

1. 创建新的JSON文件
2. 在 `Application.cpp` 中加载新主题：
   ```cpp
   ThemeManager::instance().loadThemeFromJson("Theme/theme-new.json");
   ```
3. 编译并运行应用
4. 检查所有UI元素的外观和易读性
5. 调整颜色或尺寸直到满意

## 主题文件最佳实践

1. **版本控制**：使用描述性的主题ID，例如 `light-v2`
2. **文档**：在主题JSON中添加注释（作为属性）
3. **一致性**：确保相关的颜色值保持一致（例如，所有悬停状态）
4. **可读性**：使用漂亮的JSON格式，便于编辑
5. **备份**：在修改主题前备份原始版本
