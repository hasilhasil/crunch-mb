# 核心引擎文档：UiComposition 门禁合成与 NeuPainter 渲染指南

- **组合中心头文件**：`include/KiloUiPack/core/UiComposition.h`
- **双模绘制器头文件**：`include/KiloUiPack/core/NeuPainter.h`

---

## 1. `UiComposition`：候选门禁 + 原子切换 + 一键回滚

`UiComposition` 负责把 `ThemePack`、`PalettePack`、`LayoutPack`、`LocalePack` 聚合成一份不可变快照 `UiSnapshot`：

### 1.1 候选门禁（`verifySnapshot`）
每次调用 `applyPacks`、`setThemePack`、`setPalettePack` 或 `setLocalePack` 时，都会先在内存中构造候选快照 `cand` 并执行门禁检查：
- 校验 `bg` 与 `text` 是否有足够对比度；
- 校验语言包字典非空；
- 当 `cand.theme.isNeumorphic == true` 时，自动强制检查新拟物物理铁律：
  1. 背景色 `bg` 严禁为纯黑 `#000000` 或纯白 `#ffffff`；
  2. 严禁粗描边（`borderWidth < 2.0f`）；
  3. 圆角 `radiusMd >= 8.0f`；
  4. 悬停阴影必须小于等于常态阴影（`shadowHover.offset <= shadowButton.offset`）。
- **原子性保证**：只有门禁全部通过，才会更新 `current_`、将旧状态存入 `previous_` 并递增 `revision`；若不通过，原界面状态零改动。

### 1.2 主题与布局自动绑定（`boundLayoutForTheme`）
- `ThemeId::Classic` 自动绑定 `LayoutId::Standard`
- `ThemeId::Neumorphism` 自动绑定 `LayoutId::Sculpted`

### 1.3 一键无条件回滚（`rollback`）
- 调用 `composition_.rollback()` 可在无需门禁的情况下立即恢复到上一次的 `UiSnapshot` 并递增 `revision`。

---

## 2. `NeuPainter`：高帧率双模绘制器 API

`NeuPainter` 提供了一套与主题无关的高层绘图原语——组件只需调用同一个函数，`NeuPainter` 会根据 `theme.isNeumorphic` 自动选择绘制新拟物双阴影或经典平面样式：

| 函数名 | 用途 | 性能与视觉特性 |
|---|---|---|
| `drawRaisedRect(...)` | 绘制外凸圆角矩形（面板、卡片、外凸按钮） | 采用 3 层平方衰减高斯近似核 + 135° 微光泽渐变 |
| `drawInsetRect(...)` | 绘制内凹圆角槽（激活按钮、滑轨槽、A/B 底座、输入框） | 使用圆角 `juce::Path` 精确裁剪内壁左上暗影与右下高光，四周圆角丝滑无毛刺 |
| `drawRoundedWellCornerMaskAndRim(...)` | 绘制大面积动态频谱/波形视窗的圆角遮罩与内凹边框 | **高帧率核心优化**：内部高频动态曲线/频谱只需用快速整数矩形裁剪绘制，最后调用本函数用 Even-Odd 奇偶缠绕遮罩切出四个圆角并叠上内凹阴影，零 `ID2D1Layer` 开销！ |
| `drawButton(...)` | 绘制通用交互按钮/胶囊 | 自动处理 `Normal (Raised)` → `Hover (Shadow Shrink)` → `Active/Pressed (Inset)` 三态切换 |
| `drawCompactCap(...)` | 绘制紧凑内凹底座中的小键帽（如 `S/M/B/Δ`、A/B 滑块） | 低扩散半径，杜绝密集排列按钮之间的白影粘连 |
| `drawRaisedCircle(...)` | 绘制新拟物圆形旋钮帽或滑块拇指 | 双向圆弧阴影 + 135° 球面柔和光泽 |
