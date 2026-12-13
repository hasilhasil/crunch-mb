# 包文档 1：ThemePack（表面物理与光影包）

- **核心契约头文件**：`include/KiloUiPack/core/ThemeContract.h`
- **内置实现头文件**：`include/KiloUiPack/packs/themes/BuiltInThemes.h`

---

## 1. 设计定位与铁律

`ThemePack` 只负责定义 **“物体的表面物理材质、圆角弧度、间距梯度与光影几何”**，回答的是 **“这个按钮是平面的还是立体凹凸的？圆角多大？光源从哪里照过来？”**。

### 架构铁律：零颜色字面量（Zero Color Literals）
- 在 `ThemeContract.h` 和 `BuiltInThemes.h` 中，**严禁出现任何颜色值**（不能写 `0xff...`、`#hex`、`rgb()` 或 `juce::Colours::`）。
- 所有的阴影、高光、底面颜色全部通过权重系数（`darkAlpha` / `lightAlpha`）在渲染时乘到当前激活的 `PalettePack` 语义槽位上。
- 正因为 `ThemePack` 不含颜色，它才能与任意一套 `PalettePack`（无论是深蓝、暗红、奶油色还是浅灰、青绿）自由正交组合！

---

## 2. 数据结构详解

### 2.1 `DualShadowSpec`（双向阴影几何规格）
模拟固定在界面 **左上角（135°）** 的平行漫反射光源：

| 字段 | 类型 | 物理含义 |
|---|---|---|
| `offset` | `float` | 阴影偏移距离（px @ `scale=1.0`）。外凸时向左上偏移 `(-d, -d)` 画亮高光，向右下偏移 `(+d, +d)` 画暗阴影 |
| `blur` | `float` | 柔和扩散半径（px @ `scale=1.0`） |
| `darkAlpha` | `float` | 暗影不透明度权重（乘到 `PaletteTokens::shadowDark` 或 `insetDark`） |
| `lightAlpha` | `float` | 高光不透明度权重（乘到 `PaletteTokens::shadowLight` 或 `insetLight`） |
| `inset` | `bool` | `false` = 外凸（Extruded 浮起），`true` = 内凹（Intruded 压入底板） |

### 2.2 `ThemeTokens`（主题令牌表）
- **圆角阶梯**：`radiusSm`、`radiusMd`、`radiusLg`、`radiusXl`、`radiusPill (999px)`
- **间距阶梯**：`space1 (4px)`、`space2 (8px)`、`space3 (12px)`、`space4 (16px)`、`space6 (24px)`
- **表面特征**：
  - `isNeumorphic`：是否启用新拟物双阴影凹凸渲染管线
  - `borderWidth`：经典平面主题为 `1.0f`，新拟物主题强制为 `0.0f`（靠双阴影塑形，禁止粗边框）
  - `surfaceSheen`：表面 135° 微光泽渐变强度
- **8 级物理光影状态机**：
  1. `shadowBadge`：小胶囊/徽章/分段滑块的微凸阴影
  2. `shadowButton`：常规按钮常态外凸阴影
  3. `shadowHover`：**Hover Shadowing（悬停遮光）**——当鼠标靠近按钮时，外阴影偏移与扩散收缩（`shadowHover.offset <= shadowButton.offset`），模拟手指靠近表面的物理遮光感
  4. `shadowCard`：二级弹出面板（Popover / Drawer / 旋钮帽）的高浮起阴影
  5. `insetButton`：**Extrude-to-Intrude（按下内凹）**——按钮处于激活/按下状态时，从外凸转为内凹槽，零像素位移
  6. `insetInput`：数值输入框常态内凹槽
  7. `insetFocus`：数值输入框聚焦态浅内凹槽（聚焦松弛）
  8. `insetWell`：中央频谱大视窗与右侧电平表凹槽的深内凹阴影

---

## 3. 内置主题包一览

| 枚举值 | ID | 风格特点 | 自动绑定的 LayoutPack |
|---|---|---|---|
| `ThemeId::Classic` | `"classic"` | FabFilter Pro-MB 对标的现代深色/浅色半透明毛玻璃平面风格，1px 锐利描边 | `LayoutId::Standard` |
| `ThemeId::Neumorphism` | `"neumorphism"` | 软塑挤压新拟物风格，无描边（`borderWidth = 0`），固定左上高光 + 右下暗影，带 135° 微光泽 | `LayoutId::Sculpted` |

---

## 4. 如何在新插件中扩展自定义 ThemePack？

1. 在 `ThemeContract.h` 的 `enum class ThemeId` 中新增枚举项（如 `Glassmorphism = 2`），并将 `kNumThemes` 加 1；
2. 在 `BuiltInThemes.h` 的 `buildThemePack(ThemeId id)` `switch` 分支中填入圆角、描边宽度和 `DualShadowSpec` 参数；
3. `UiComposition::verifySnapshot()` 会自动检查你的新主题是否满足物理门禁（例如 `isNeumorphic == true` 时禁止 `borderWidth >= 2.0f`、强制 `radiusMd >= 8.0f` 且强制 `shadowHover.offset <= shadowButton.offset`）。
