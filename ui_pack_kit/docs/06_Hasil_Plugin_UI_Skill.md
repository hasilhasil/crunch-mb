---
name: hasil-plugin-ui-skill
description: Hasil 音频插件通用 UI 架构与视觉设计规范（基于 Crunch MB v0.1.5 提炼）。当为 Hasil 厂商旗下的任何音频插件（EQ、Compressor、Multiband、Limiter、Saturator 等）设计、重构或迁移 JUCE 8 UI 时，必须阅读并严格遵循本 Skill 文档及配套的四大主题分布包（ThemePack / PalettePack / LayoutPack / LocalePack）。
---

# Hasil Audio Plugin UI Skill — 跨插件通用视觉与架构规范

本 Skill 定义了 **Hasil** 厂商旗下音频插件的统一 UI 视觉特征、宏观骨架布局、配色与新拟物（Neumorphism）物理光影契约、中西文混合排版法则、动效曲线与高帧率宿主同步纪律。本规范与独立头文件套件 `KiloUiPackKit/`（及插件内 `ui_pack_kit/`）中的 **四个正交 UI 主题分布包** 紧密绑定，供大模型在后续开发或迁移其它 Hasil 插件时直接参照执行。

---

## 一、 厂商身份与全局品牌规范（Manufacturer & Brand Identity）

1. **统一厂商名称（Manufacturer / Vendor）**：
   - 所有插件的 `COMPANY_NAME` 与 VST3 `Vendor` 元数据统一设定为 **`"Hasil"`**（`BUNDLE_ID` 格式为 `com.hasil.<pluginname>`）。
   - 用户级全局 UI 偏好持久化路径统一存放在系统应用数据目录的 `Hasil/<PluginName>/ui_preferences.xml`（例如 Windows 下为 `%APPDATA%\Hasil\CrunchMB\ui_preferences.xml`），使玩家在宿主中新建任意实例时自动继承上次选择的主题、配色与语言。
2. **左上角品牌标识区（Brand Header）**：
   - 顶栏左侧固定绘制一颗 `6×6 px`（`@scale=1.0`）的当前主题强调色（`pal.accent`）圆点；
   - 紧接品牌主名（如 `CRUNCH`，使用 `pal.text` 主文本色）+ 插件型号后缀（如 `MB` / `EQ` / `COMP`，使用 `pal.accent` 强调色）；
   - 品牌字型使用独立的 `MBTheme::brandTitleFont(18.0f * scale)`（固定 `Google Sans Flex Medium`，**不受语言包切换或 CJK 缩放影响**，始终保持利落几何感）。

---

## 二、 与四大 UI 主题分布包（Four-Pack Architecture）的映射关系

整套 UI 严禁在业务组件中散落硬编码色值、硬编码像素偏移或中英文字符串，必须通过 `UiPack::UiComposition` 聚合成不可变快照 `UiSnapshot`：

| 分布包名称 | 契约与实现头文件 | 详细包文档路径 | 职责边界与核心铁律 |
|---|---|---|---|
| **1. ThemePack**<br>（表面物理与光影包） | `core/ThemeContract.h`<br>`packs/themes/BuiltInThemes.h` | `docs/01_ThemePack_Guide.md` | **严禁包含任何颜色字面量**。定义 `Classic`（1px 描边半透明毛玻璃平面）与 `Neumorphism`（0 描边、135° 左上高光 + 右下暗影软塑挤压）的圆角梯度与 8 级 `DualShadowSpec` 几何参数。 |
| **2. PalettePack**<br>（语义色彩槽位包） | `core/PaletteContract.h`<br>`packs/palettes/BuiltInPalettes.h` | `docs/02_PalettePack_Guide.md` | **唯一允许定义颜色的地方**。内置 6 套等集配色（`Blue / Red / Cream / NeuLight / NeuTeal / NeuDark`），每套完整实现 22 个语义槽位（含双阴影槽位与纯红过载告警色 `accent2 = #ff0000`）。 |
| **3. LayoutPack**<br>（几何槽位与视窗包） | `core/LayoutContract.h`<br>`packs/layouts/BuiltInLayouts.h` | `docs/03_LayoutPack_Guide.md` | 定义顶栏、底栏、右侧电平表栏与中央主视窗比例。**与 Theme 自动强绑定**：`Classic ↔ Standard`（全出血直角视窗），`Neumorphism ↔ Sculpted`（带呼吸边距的 `16px` 圆角内凹屏幕槽 `sunkenPlotWell = true`）；主题设置菜单中不单独暴露 Layout 选项。 |
| **4. LocalePack**<br>（双语词典与字体包） | `core/LocaleRuntime.h`<br>`packs/locales/BuiltInLocales.h` | `docs/04_LocalePack_And_Fonts_Guide.md` | `en-US` 与 `zh-CN` 键集 100% 对齐。中文模式仅对翻译后的中文词条启用内嵌 SIL OFL 开源 **思源黑体（`Noto Sans SC`）**，所有数字、单位、刻度与不翻译英文保留原版 **`Google Sans Flex`**。 |

> **合成与渲染器文档**：详见 `docs/05_Composition_And_NeuPainter.md`（说明 `UiComposition` 候选门禁、原子切换/回滚，以及 `NeuPainter` 双模绘图 API）。

---

## 三、 宏观五区骨架布局规范（Macro 5-Zone Layout）

窗口默认尺寸为 **`1200 × 780`**，最小 **`920 × 560`**，最大 **`2080 × 1560`**，支持宽高独立自由拉伸。全局统一缩放系数为：
```cpp
scale = juce::jlimit (0.90f, 2.0f, juce::jmin (width / 1040.0f, height / 780.0f));
```

界面划分为以下 5 个正交区域（由 `EditorLayout` 计算命名槽位矩形）：

1. **顶栏（Top Strip，高度 `46 * scale`）**：
   - 左起：品牌 Logo（圆点 + `CRUNCH` + 型号） → **电源总开关按钮**（`30×30`，`Classic` 主题下默认开启为 `pal.accent` 主题色、旁通关闭为 `pal.dim` 灰色；`Neumorphism` 主题下开启为外凸、关闭为内凹槽）；
   - 居中偏左：**二级分类预设选择器**（`228×30`，点击弹出「左侧分类列表 + 右侧预设项 + 底部 Save As...」双栏卡片） + **`A | B` 状态对比胶囊**（`66×30`，点击以 `0.22s` 阻尼平移动画切换 A/B 参数槽）；
   - 右侧功能组：插件核心联动入口按钮（如 `LINKED CONTROL`，`160×30`） + **量程切换按钮**（`112×30`，显示格式为 `SCALE: AUTO` / `SCALE: ±6 dB`，中文为 `量程：自动` / `量程：±6 dB`） + 最右侧 **三道错落滑杆主题设置按钮**（`30×30`，打开 `Theme / 主题` 卡片）。
2. **中央主视窗（Central Display / Plot Well）**：
   - 占据顶栏与底栏之间、除右侧电平表外的全部区域；
   - 在 `Classic (Standard)` 下为全出血画布；在 `Neumorphism (Sculpted)` 下内缩 `8px / 6px`，绘制为 `16px` 圆角内凹槽（使用 `NeuPainter::drawRoundedWellCornerMaskAndRim` 奇偶四角反向遮罩切出丝滑圆角，内部高频频谱/曲线使用快速整数矩形裁剪）；
   - 绘制造序（由底向上）：底色 → 双轴网格线 → 选中区微亮底色 → Pre/Post 双层实时频谱 → 动态范围填充层（Range Bell） → 动态总响应粗曲线（`2.2px`） → 四角圆角遮罩与内凹边框（新拟物） → 左右/底部刻度数字 → 分频线与手柄 → 频段头部标题与一体化 `S / M / B / Δ` 内凹底座槽。
3. **右侧电平表栏（Right Meter Strip，宽度 `44 * scale`）**：
   - 并排放置 **IN**（输入，`pal.inFill`）与 **OUT**（输出，`pal.outLevel -> pal.accent` 渐变）两根垂直电平柱（量程 `-60..0 dB`，起音 `35ms`、释放 `220ms`）；
   - 顶部带 `2s` 峰值保持暂留条（Peak Hold）：**当峰值超过 `0 dB` 顶到最上方时，暂留条立即变为纯红色 `pal.accent2 (#ff0000)` 告警；回落至 `<= 0 dB` 时恢复为 `pal.outLevel`**；
   - 底部显示 `250ms` 节流刷新的实时 dB 读数。
4. **底栏（Global Bar，高度 `54 * scale`）**：
   - 单行 8 个自适应权重胶囊槽位：左侧 5 个为全局枚举选择器（如 `Phase`、`Slope`、`Quality`、`Lookahead`、`Oversampling`，左侧灰字显示翻译标签、右侧亮字用原英文字体显示当前选项名）；右侧 3 个为面板/开关按钮（`Analyzer`、`OUT 0.0 dB`、`Bypass`）。
5. **二级浮动面板层（Overlay Panels）**：
   - 包含频段参数面板（`BandPopover`）、联动抽屉（`LinkedDrawer`，仅保留顶部标题与 6 颗旋钮，底部不堆砌冗长说明文字）、分析器面板（`AnalyzerPanel`）、输出面板（`OutputPanel`）与内嵌频率输入框（`FreqInputEditor`）。
   - **鼠标穿透与生命周期铁律**：全屏容器子组件必须设置 `setInterceptsMouseClicks(false, false)`（由主视图统一分发命中，内部 `Knob` 子组件单独接收点击）；**面板关闭且淡出动画结束（`!open_ && anim_ <= kSnapEps`）时必须调用 `setVisible(false)`**，杜绝隐藏面板参与每帧遍历。

---

## 四、 字体与中西文混合排版铁律（Typography & CJK Rules）

1. **双字体内嵌（100% SIL OFL 1.1 开源免版权风险）**：
   - 西文与数字字体：**`Google Sans Flex`**（Regular / Medium / SemiBold / Bold）；
   - 中文翻译字体：**`Noto Sans SC`（思源黑体简体）**（Regular / Medium / Bold 子集化内嵌）。
2. **严格区分 `MBTheme::font(...)` 与 `MBTheme::latinFont(...)`**：
   - **`MBTheme::font(...)`**：**仅用于需要随语言包翻译的文本**（如旋钮上方中文标题、按钮中文名、分类菜单中文名）。在 `zh-CN` 下自动切换为思源黑体并应用 `1.05x` 字号补偿（下限 `12.6px`）；
   - **`MBTheme::latinFont(...)`**：**用于所有不需要翻译的英文、频谱背景刻度（`0..-100 dB`、`+30..-30 dB`、`50..20k`）、旋钮与滑杆数值读数（`-19.6 dB`、`2.5 : 1`、`100 %`）、底栏英文参数值（`Natural Phase`、`24 dB/oct`）、`A / B` 与 `S / M / B / Δ` 符号**。无论当前处于英文还是中文界面，均 100% 保持原版 `Google Sans Flex` 字体样式与原始字号！
   - 对于同一行内的“中文标题 + 英文数字”（如二级菜单顶栏 `中高频 492 - 5.5k`、频点浮窗 `补偿增益: +2.0 dB`、底栏 `输出 0.0 dB`、顶栏 `量程：±6 dB`），必须**拆分为左右两段分别用 `font()` 和 `latinFont()` 绘制**。
3. **竖排文字正立法则**：
   - 侧边竖向标签（如二级菜单右缘的 `EXPERT / 专家`）在英文下逆时针旋转 `-90°`；在中文模式下**严禁旋转汉字**，必须保持汉字正立、自上而下逐字竖排（`专` / `家` / `◀|▶`）。

---

## 五、 控件交互与动效体验规范（Interaction & Motion）

1. **分段开关平移动画（`Anim::kSegSlideMs = 220.0`，即 `0.22s`）**：
   - 顶栏 `A | B` 切换与二级菜单 `Compress / Expand`（`压缩 / 扩展`）切换均采用 **`0.22秒` + `Ease::outCubic` 柔和阻尼曲线** 的滑块平移动画，文字颜色随滑块位置 `slideT` 平滑插值。
   - 动画期间仅标脏该分段胶囊自身的局部矩形（`repaint(segRect)`），主视图与父面板按 `g.getClipBounds()` 裁剪跳过无关区域，确保满帧 60fps。
2. **数值输入统一为“双击触发”**：
   - 所有连续旋钮（`Knob`）、二级菜单滑杆（`Ratio` / `Knee`）、分频线与频点均通过 **鼠标双击** 打开内嵌精确数值输入框；**严禁在单击旋钮后按空格键（Space）弹出输入框**，以免抢占 DAW 宿主的播放/暂停快捷键。
3. **主画布频段滚轮组合键**：
   - **普通滚轮**：6% 步进扩宽/收窄频段宽度；
   - **`Shift + 滚轮`**：带边界柔性阻尼细微调节频段宽度（约 1.2% 步进）；
   - **`Ctrl + 滚轮`**：直接调节鼠标所在频段的 `Makeup` 补偿增益；
   - **`Alt + 滚轮`**：直接调节鼠标所在频段的 `Range` 动态范围。
4. **量程切换刻度边缘过渡**：
   - 切换显示量程（`±3 / ±6 / ±12 / ±30 dB`）时，网格与右侧刻度步长直接锁定目标量程 `curveRangeDb_`，上下边缘滑入/滑出的刻度数字按边距做线性 Alpha 淡入淡出，杜绝动画最后一帧数字“闪现”。

---

## 六、 宿主窗口同步与高帧率渲染铁律（Host Sync & 60fps Discipline）

1. **宿主标题栏同步跟手（FL Studio / Studio One 必配）**：
   - 在 `AudioProcessorEditor` 挂载原生窗口时（构造与 `parentHierarchyChanged`），必须调用 `forceSoftwareRenderer()` 切换为与宿主标题栏同源的同步 GDI `Software Renderer`，并在 `moved()` / `resized()` 中设置 `windowDragging_ = true` 暂停内部 60Hz 动画定时器 150ms，使插件子窗口与宿主外框标题栏在缩放/移动时 100% 同步提交。
2. **定时器与脏矩形纪律**：
   - `timerCallback()` 中切换 60Hz 必须先判断 `if (getTimerInterval() > 20)`，严禁每帧重复调用 `startTimerHz(60)` 重置 Windows 定时器倒计时；
   - 空闲降频（60Hz → 4Hz）前必须确认频谱、动画 Tween、旋钮四态以及 **右侧 IN/OUT 电平柱与峰值暂留条（`peakInDb_ / peakOutDb_ > -59.8f`）均已完全静止落底**，防止暂留条回落到底部 30% 时因提前降频而卡顿；
   - `mouseMove` 必须维护 `lastHoveredChromeId_` 守卫，鼠标在窗口内移动未跨越按钮边界时零 `repaint()` 调用。
