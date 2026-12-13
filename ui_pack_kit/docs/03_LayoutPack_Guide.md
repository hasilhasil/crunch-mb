# 包文档 3：LayoutPack（几何槽位与主题绑定包）

- **核心契约头文件**：`include/KiloUiPack/core/LayoutContract.h`
- **内置实现头文件**：`include/KiloUiPack/packs/layouts/BuiltInLayouts.h`

---

## 1. 设计定位

`LayoutPack` 定义插件主界面的 **宏观骨架比例与中央显示区（频谱/波形视窗）的几何形态**，使各子组件无需硬编码像素偏移，而是通过统一的缩放因子 `scale` 和命名槽位矩形（Named Slots）自适应任意窗口大小。

---

## 2. `LayoutTokens` 核心字段说明

| 字段 | 类型 | Standard（标准全出血） | Sculpted（新拟物内凹槽） | 说明 |
|---|---|---|---|---|
| `topBarHeight` | `float` | `46.0f` | `46.0f` | 顶部状态/预设栏基准高度（px @ `scale=1.0`） |
| `globalBarHeight` | `float` | `54.0f` | `54.0f` | 底部全局参数栏基准高度（px @ `scale=1.0`） |
| `meterWidth` | `float` | `44.0f` | `44.0f` | 右侧 IN/OUT 电平表栏基准宽度（px @ `scale=1.0`） |
| `plotInsetX` | `float` | `0.0f` | `8.0f` | 中央频谱视窗左右呼吸内边距 |
| `plotInsetY` | `float` | `0.0f` | `6.0f` | 中央频谱视窗上下呼吸内边距 |
| `plotCornerRadius` | `float` | `0.0f` | `16.0f` | 中央频谱视窗四个角的圆角半径 |
| `sunkenPlotWell` | `bool` | `false` | `true` | 是否将中央视窗渲染为带圆角和内壁阴影的内凹屏幕槽 |

---

## 3. 主题与布局强绑定规则（v0.1.5 起）

从 Crunch MB v0.1.5 起，`UiComposition::boundLayoutForTheme(ThemeId)` 实施了 **Theme 与 Layout 自动强绑定**：

- 当选择 **`ThemeId::Classic`（经典平面主题）** 时：自动绑定 **`LayoutId::Standard`**（全出血直角视窗，最大化频谱可视面积，贴合顶栏与底栏分割线）。
- 当选择 **`ThemeId::Neumorphism`（新拟物主题）** 时：自动绑定 **`LayoutId::Sculpted`**（四周留出 `8px / 6px` 呼吸边距，并将中央视窗塑造为 `16px` 圆角的内凹屏幕槽 `sunkenPlotWell = true`）。
- **UI 简化**：右上角 `Theme（主题）` 设置菜单中已移除独立的 `Layout` 选择栏，用户切换 `Classic / Neumorphism` 时布局骨架自动同步切换，心智负担更低、界面更紧凑。

---

## 4. 在新插件中复用响应式几何计算器（`EditorLayout` 模式）

在你的新插件（如 EQ 或压缩器）中，只需传入 `getLocalBounds()` 和 `composition_.snapshot().layout` 即可计算所有控件的缩放与矩形：

```cpp
const float scale = juce::jlimit (0.90f, 2.0f,
                                  juce::jmin (width / 1040.0f, height / 780.0f));

// 中央内凹频谱/波形视窗矩形
juce::Rectangle<float> plotWellRect() const
{
    const float ix = tokens.plotInsetX * scale;
    const float iy = tokens.plotInsetY * scale;
    return { ix, topHeight() + iy,
             plotRight() - ix * 2.0f,
             (globalTop() - topHeight()) - iy * 2.0f };
}
```
