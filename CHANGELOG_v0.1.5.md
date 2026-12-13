# Crunch MB v0.1.5 版本更新日志（2026-10-28）

本文件汇总了 **Crunch MB v0.1.5** 相对早期测试版（v0.1.1～v0.1.4）完成的全部 **DSP 跨线程与音频算法审计修复、宿主兼容性修复、UI 渲染帧率与窗口标题栏同步优化、思源黑体中文排版重塑、交互快捷键增强以及跨插件通用 UI 四包套件提炼**。

---

## 一、 中文排版重塑与 SIL OFL 开源思源黑体内嵌

1. **零版权风险内嵌 `Noto Sans SC`（思源黑体 Regular / Medium / Bold）**：
   - 采用与 `Google Sans Flex` 同源配套、基于 **SIL Open Font License 1.1（永久免费商用、允许嵌入软件二进制自由分发）** 的 `Noto Sans SC` 三级字重，彻底避开商业闭源字体的分发侵权风险。
2. **修复中文字体偏小、发虚与中西混排基线割裂**：
   - 取消原中文模式下的 `0.92x` 字号缩水惩罚，改为 **`1.05x` 饱满字号放大（最小清晰度下限提升至 `12.6px`）**；
   - 完整保留 `Regular / Medium / Bold` 三级字重层次，使旋钮标题、分段按钮、顶栏与底栏标签字重扎实、主次分明。
3. **二级菜单右侧 `专家` 按钮正立竖排**：
   - 修复中文模式下将“专家”二字旋转 `-90°` 导致汉字横躺的问题，改为汉字正立、自上而下逐字竖排（`专 / 家 / ◀|▶`）。

---

## 二、 电平表、量程刻度、滚轮组合键与胶囊平移动画

1. **IN / OUT 峰值暂留条过载变红告警**：
   - 当右侧输入（IN）或输出（OUT）音量条顶部的峰值暂留条（Peak Hold）超过 `0 dB`（顶到最上方）时，暂留条立即变为**纯红色（`#ff0000`）**；当其回落至 `<= 0 dB` 时自动恢复为原有的 `pal_.outLevel` 颜色。
2. **修复 IN 峰值暂留条回落到底部 30% 处卡顿跳格**：
   - 定位并修复了 `DisplayView::timerCallback` 空闲降频判定未纳入 `meterInDb_ / peakInDb_` 回落状态的缺陷——此前当频谱先衰减休眠后，UI 定时器从 `60Hz` 降频至 `4Hz`，导致正在下落的 IN 暂留条在底部约 30%（`-42～-60 dB`）处变成每秒 4 帧的跳格。现保持满帧 `60Hz` 直至电平柱与暂留条完全平滑落底。
3. **切换 ±6 / ±12 / ±30 dB 量程时右侧刻度平滑淡入淡出**：
   - 将刻度步长锁定至目标量程 `curveRangeDb_`，并为上下边界滑入/滑出的刻度数字加入线性 Alpha 过渡，彻底消除量程切换最后一帧边界数字“闪现”。
4. **Linked Control 的 `Range` 上下限校准为 `±30 dB`**：
   - 将四段联动抽屉（`LinkedDrawer`）中 `Range` 旋钮的偏移范围从 `±60 dB` 修正为 `−30.0～+30.0 dB`。
5. **移除单击旋钮按空格弹出输入框**：
   - 删除旋钮聚焦时按空格键（`Space`）弹出数值输入框的行为（避免在 DAW 中抢占空格播放/暂停快捷键），统一保留**双击旋钮**或**双击 Ratio / Knee 滑杆**打开精确数值输入框。
6. **频谱图界面 Band 滚轮组合键（Ctrl / Shift / Alt + 滚轮）**：
   - 在频谱图各频段操控空间内：
     - **普通滚轮**：6% 步进扩宽/收窄该 Band 左右宽度；
     - **`Shift + 滚轮`**：细微带阻尼控制该 Band 左右宽度（约 1.2% 基础步进 + 接近八度边界时柔性阻尼衰减）；
     - **`Ctrl + 滚轮`**：直接调节鼠标所在 Band 的 **Makeup（补偿增益，−36～+36 dB）**；
     - **`Alt + 滚轮`**：直接调节鼠标所在 Band 的 **Range（动态范围，−30～+30 dB）**。
7. **顶栏 `A | B` 与二级菜单 `Compress / Expand` 0.26s 柔和阻尼平移动画**：
   - 为顶栏 `A / B` 对比切换与频段二级菜单 `Compress / Expand`（`压缩 / 扩展`）切换引入 **`260ms`（0.26 秒）+ Cubic Ease-Out 柔和阻尼曲线** 的胶囊滑块平移动画与文字色彩平滑插值。

---

## 三、 频谱 60fps 满帧率、UI 渲染提速与宿主窗口标题栏同步

1. **FL Studio / Studio One 拖动与缩放窗口时宿主标题栏 100% 同步跟手**：
   - 在 `CrunchMBAudioProcessorEditor` 中挂载同步 GDI `Software Renderer` 并实现 `moved()` / `resized()` 模态拖拽期避让机制（与 Crunch EQ / Crunch Compressor 同款），消除 JUCE 8 Direct2D 异步 SwapChain 与宿主顶部 GDI 标题栏外框在缩放窗口时的滞后脱节。
2. **频谱图自身帧率提升至稳态 60fps（零读取误差、零起落衰落公式改动）**：
   - 修复 `SpectrumEngine::analyseTick()` 在 `processPendingFrame()` 返回 `false` 时仍提前更新 `lastFrameMs_` 锁死后续 16ms 的掉帧缺陷；
   - 在音频线程 `pushSamples()` 末尾加入无锁 `notify()` 即时唤醒分析线程；
   - 在 `SpectrumAnalyzer` 中支持块边界增量样本滑入连续历史窗，彻底消除高分辨率（4096/8192）或宿主块交错下的跳帧，同时 100% 保持原汉宁窗 FFT 归一化、Tilt 倾斜度与 `100 / 200 / 400 ms` 单级指数衰落公式不变。
3. **全局 UI 渲染管线减负与新拟物圆角完美还原**：
   - 修复 `timerCallback()` 每帧重复调用 `startTimerHz(60)` 重置计时器周期的隐患；
   - 常态播放仅局部标脏中央频谱与右侧电平表区；`mouseMove` 仅在悬停按钮改变时局部重绘；浮层面板关闭后自动 `setVisible(false)`；`Knob` 背景位图缓存直径按整数像素量化；
   - 为中央新拟物内凹频谱大视窗设计 `drawRoundedWellCornerMaskAndRim` 奇偶四角反向遮罩，并在 `NeuPainter::drawInsetRect` 恢复圆角几何裁剪，使频谱凹槽、A/B 槽与左上角电源键凹槽的四个圆角丝滑呈现且不损帧率。

---

## 四、 主题与布局自动绑定 & 跨插件通用 UI 套件（`KiloUiPackKit`）

1. **主题与布局强绑定**：
   - `Classic` 主题自动绑定标准全出血视窗， `Neumorphism` 主题自动绑定圆角内凹视窗；右上角 `Theme（主题）` 菜单卡片移除冗余的独立布局行，界面更加紧凑直观。
2. **提炼通用可复用四包套件 `KiloUiPackKit`（同步内置于 `ui_pack_kit/`）**：
   - 将四大分布包（`ThemePack`、`PalettePack`、`LayoutPack`、`LocalePack`）与 `UiComposition` / `NeuPainter` 封装为纯头文件（Header-Only）通用库，并附带 5 份完整中文架构与接入文档，可直接复用于其它插件。

---

## 五、 全量代码审计（P0–P3）底层 DSP 与宿主稳定性修复

- **无锁实时音频线程**：移除 `processBlock` 与 `applyStructure` 中的阻塞自旋锁，Biquad 分频器、侧链滤波器与线性相位 FIR 频域核全面采用无锁双缓冲原子切换，解决播放时快速拧动旋钮的爆音与 UI 卡顿。
- **FL Studio 变长缓冲与旧版 `.fst` 兼容**：修复 2x/4x 过采样上采样未截断子块、外部侧链偏移漏加 `done` 越界崩溃、变长块 FIR 延迟漂移；通过 `VST3ClientExtensions::getCompatibleClasses()` 兼容旧版 `CRMB` CID。
- **PDC 延迟、并行干湿比相位对齐与动态极性**：修正过采样下 Lookahead/FIR 的 1× 宿主采样率延迟申报，插件旁通时延迟归零；干声支路取自分频与 Lookahead 延迟后的四段未压缩信号之和；修复向上压缩与扩展模式下 Attack/Release 系数选反问题。
