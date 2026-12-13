# 包文档 2：PalettePack（语义色彩槽位包）

- **核心契约头文件**：`include/KiloUiPack/core/PaletteContract.h`
- **内置实现头文件**：`include/KiloUiPack/packs/palettes/BuiltInPalettes.h`

---

## 1. 设计定位与等集契约

`PalettePack` 是整个插件唯一允许出现具体颜色值（ARGB / RGBA）的地方。它遵循 **“语义槽位等集契约”**：
- 每一套配色包都必须完整填满 `PaletteTokens` 中的全部 **22 个语义颜色槽位**；
- 无论是传统的暗色/浅色平面配色，还是新拟物软塑配色，都同时具备平面槽位与双阴影槽位（`shadowDark` / `shadowLight` / `insetDark` / `insetLight`），因此**全部 6 套配色包都可以在 `Classic` 和 `Neumorphism` 两种主题下无缝切换**。

---

## 2. `PaletteTokens` 22 个语义槽位速查表

### 2.1 画布与容器表面（8 槽位）
| 槽位名 | 用途说明 |
|---|---|
| `bg` | 主画布/机身底色（新拟物模式下必须与按钮本体同色，且严禁纯黑 `#000000` 或纯白 `#ffffff`，否则无法同时呈现高光与暗影） |
| `bgLight` | 次级浅亮表面（用于 135° 微光泽渐变起点及旋钮内圈提亮） |
| `panel` | 侧边电平表栏、表头区域底板色 |
| `surface` | 实心面板/输入框底色 |
| `surfaceA` | 顶栏（Top Strip）与底栏（Global Bar）半透明表面色 |
| `popA` | 浮动二级菜单（BandPopover / LinkedDrawer / Analyzer / Output）半透明底色（Alpha 约 `0.62 ~ 0.68`） |
| `track` | 滑轨底槽、内凹槽混色基底（`bg.interpolatedWith(track, 0.28f)`） |
| `knob` | 旋钮帽与滑块拇指（Thumb）本体颜色 |

### 2.2 文本与网格刻度（4 槽位）
| 槽位名 | 用途说明 |
|---|---|
| `text` | 主文本、当前激活数值、高亮标题颜色（与 `bg` 必须保持充足对比度） |
| `dim` | 次要标签、未选中按钮、频谱轴刻度文字颜色 |
| `grid` | 频谱区内部常规网格细线颜色 |
| `gridZ` | `0 dB` 基准横线、分频分割线及经典模式下的面板细描边颜色 |

### 2.3 频谱与电平表（3 槽位）
| 槽位名 | 用途说明 |
|---|---|
| `meterBg` | 经典模式下右侧 IN/OUT 电平表背景槽颜色 |
| `inFill` | Pre 频谱填充及 IN 输入电平柱颜色 |
| `outLevel` | OUT 输出电平柱亮部及未过载（`<= 0 dB`）时的峰值暂留条颜色 |

### 2.4 强调色与新拟物双阴影（7 槽位）
| 槽位名 | 用途说明 |
|---|---|
| `accent` | 主强调色（动态响应主曲线、选中频段、激活按钮、旋钮值弧） |
| `accent2` | 副强调色/告警色（珊瑚红） |
| `accent3` | 第三强调色（青绿辅助状态） |
| `accent4` | 第四强调色（暖金旋转反馈光） |
| `onAccent` | 铺在 `accent` 实心背景上的反白/高对比文字颜色 |
| `halo` | 浮层面板外围环境阴影/光晕 |
| `shadowDark` / `shadowLight` | 外凸组件右下暗影色 / 左上高光色 |
| `insetDark` / `insetLight` | 内凹槽左上暗影色 / 右下高光色 |

---

## 3. 内置 6 套配色包一览

1. **`PaletteId::Blue` (Classic Blue)**：深邃蓝灰底板 (`#101214`) + 天青蓝强调色 (`#5b9be0`)，默认经典暗色。
2. **`PaletteId::Red` (Classic Red)**：炭黑底板 (`#101214`) + 珊瑚红强调色 (`#e05b5b`)。
3. **`PaletteId::Cream` (Classic Cream)**：温暖羊皮纸米白底板 (`#f6f0e7`) + 陶土橙强调色 (`#e07856`)。
4. **`PaletteId::NeuLight` (Neumorphism Light)**：标准新拟物冷灰软塑底板 (`#e0e5ec`) + 电光紫强调色 (`#6d5dfc`)。
5. **`PaletteId::NeuTeal` (Neumorphism Teal)**：新拟物冷灰底板 (`#e0e5ec`) + 薄荷青绿强调色 (`#10b981` / `#4ecdc4`)。
6. **`PaletteId::NeuDark` (Neumorphism Dark)**：暗色新拟物深石板灰 (`#242933`) + 霓虹紫强调色 (`#7c6dff`)。

---

## 4. 如何为其它插件新增配色包？

只需在 `PaletteContract.h` 的 `PaletteId` 枚举中添加新 ID，并在 `BuiltInPalettes.h` 的 `buildPalettePack()` 中复制一段现有 case 修改色值即可。注意：若用于新拟物主题，`p.bg` 请勿使用 `#000000` 或 `#ffffff`（建议明度在 `12% ~ 92%` 之间，以便高光和暗影双向可见）。
