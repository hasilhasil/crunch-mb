# Crunch MB

Crunch MB 是四频段动态处理插件，提供每段独立的压缩/扩展、内外侧链、并行混合和联动控制。界面以大面积频谱为中心，底部为单行 Global 栏，支持宽高独立调整，内置 **Classic（经典平面）** 与 **Neumorphism（新拟物）** 两套主题包、`Blue / Red / Cream / NeuLight / NeuTeal / NeuDark` 六套配色包以及中英双语切换。

当前版本：**v0.1.6**（测试版），2026-10-28。交付格式为 Windows x64 **VST3** 和 **Standalone**。

**从 v0.1.3 或更早版本升级：本版更换了插件身份，必须进行验证扫描。** 针对 FL Studio 扫描后打开到其他插件的反馈，详见随包的 [FL Studio 更新与重新扫描说明](FL_STUDIO_RESCAN.md)。旧工程及旧收藏条目不保证自动迁移；升级前保留工程副本与旧安装包。

本文按当前源码说明实际行为；历史设计和研究文档用于记录设计过程，不代表每项功能均已实现或与其他产品完全一致。

## 安装与启动

1. 安装包中 `VST3/Crunch MB.vst3` 是完整目录包。复制整个目录，保留 `Contents` 内的文件结构。
2. Windows 标准 VST3 目录为 `C:\Program Files\Common Files\VST3\`。也可放入宿主支持的自定义 VST3 扫描目录。
3. 更新前完全退出占用插件的宿主，再覆盖文件。重新启动宿主；若列表仍是旧版本，再重新扫描插件。
4. 在音轨、总线或主输出的效果器插槽中加载 **Crunch MB**。

独立版位于安装包的 `Standalone/Crunch MB.exe`。其音频输入/输出取决于设备设置与接线，不会自动接收 DAW 音轨。

默认窗口 **1200×780**；最小 **920×560**；最大 **2080×1560**。拖动窗口右下角调整大小。宽高可独立变化，额外空间主要分配给频谱；控件保持统一缩放和可读的下限。

## 快速开始

1. 保持 Monitor 为 **Output**、全局 Mix 为 **100%**，先关闭 Auto Gain，便于判断原始处理效果。
2. 点击主频谱中的对应频段区域或段名（LOW / LOW MID / HIGH MID / HIGH），打开该段参数面板；也可在顶栏预设选择窗口从二级分类菜单中加载预设，并用右侧 **A | B** 按钮一键对比两套参数状态。
3. 拖动三个分频边界，确定各段处理范围。默认分频点为 **200 Hz / 1 kHz / 6 kHz**。在频谱图各频段内还可使用滚轮快捷键：**滚轮**调整频段宽度、**Shift + 滚轮**带阻尼细微调整频段宽度、**Ctrl + 滚轮**调整该段 Makeup 增益、**Alt + 滚轮**调整该段 Range。
4. 在 Compress 模式下，把 Range 设为负值，降低 Threshold，并设置 Ratio、Attack、Release。
5. 按需要使用 Makeup 调整该段电平，使用单段 Mix 做并行混合。
6. 用 S 单独试听频段，用 B 对比处理前后；结束试听后检查 S、M、Δ 和 Monitor 的状态。

## 频段控制

点击频段打开面板；点击面板外关闭。六个主旋钮（均支持拖动、滚轮、Shift 细调、Ctrl+单击复位及双击直接输入数值）为：

| 参数 | 范围 | 用途 |
|---|---|---|
| Threshold | −60～0 dB | 动态处理的触发阈值 |
| Range | −30～+30 dB | 限制增益变化幅度，并参与选择阈值上方/下方的处理方向 |
| Attack | 0.1～200 ms | 增益变化的起动时间 |
| Release | 10～1000 ms | 增益恢复时间 |
| Makeup | −36～+36 dB | 单段补偿增益 |
| Mix | 0～100% | 该频段干声与处理声的比例 |

下方提供 **Compress / Expand**、**Ratio**、**Knee** 和 **INT / EXT**。

- **Ratio：1:1～20:1**。左右拖动滑杆调整压缩/扩展曲线的比率，或**双击数值区域直接输入精确比率**（如 `4.5`、`8:1`），Enter 确认、Esc 取消。
- **Knee：0～48 dB**。0 为硬拐点，增大后阈值附近的过渡更平滑；支持左右拖动滑杆或**双击直接输入精确 dB 值**（如 `12`、`18.5`）。
- **INT / EXT**：使用内部输入或宿主送入的外部侧链。外部侧链必须在宿主中路由；未获得有效外部输入时会回退到内部检测。
- **Compress / Expand**：Expand 反转 Compress 的目标增益方向。

Range 的实际方向如下，增益变化均受 `|Range|` 限制：

| 模式 | Range 为负 | Range 为正 |
|---|---|---|
| Compress | 阈值以上衰减，向下压缩 | 阈值以下抬升，向上压缩 |
| Expand | 阈值以上抬升，向上扩展 | 阈值以下衰减，向下扩展 |

Range 为 0 时不产生动态增益变化；Makeup 等其他控制仍可改变输出。

### S / M / B / Δ

- **S（Solo）**：单独试听选中的频段。
- **M（Mute）**：静音该频段。
- **B（Bypass）**：把该段 Mix 设为 0；取消时恢复先前 Mix。它是 Mix 宏，不是卸载分频器。
- **Δ（Delta）**：试听该段处理声相对干声的差值，包含该段 Mix 和 Makeup 的影响。

### EXPERT

| 控制 | 选项/范围 | 说明 |
|---|---|---|
| Detector | Peak / RMS | 峰值检测或均方根检测 |
| Lookahead | Off / 1 ms / 3 ms | **全局参数**，在任何频段修改都会作用于整个插件 |
| SC Filtering | Band / Free | Band 使用该频段检测范围；Free 使用以下高通/低通设置 |
| High-pass | 20～2000 Hz | 自由侧链检测的高通截止频率 |
| Low-pass | 500～20000 Hz | 自由侧链检测的低通截止频率 |

高通、低通字段支持拖动、滚轮和双击输入，例如 `173 Hz`、`7.3k`。Enter 确认，Esc 取消；非法文本不改变当前值，输入会限制在有效范围内。Detector、Lookahead 等离散选项使用分段按钮选择。

## Linked Control

顶栏 **LINKED CONTROL** 打开全四段联动面板，排列为：

**Threshold / Range / Attack / Release / Makeup / Mix**（其中 Linked Range 的相对偏移范围为 **−30～+30 dB**）。

前五项是相对偏移，**Mix 是四段统一的绝对值**。例如四段 Attack 为 10 / 20 / 30 / 40 ms，将 Linked Attack 调到 +50 ms，结果为 60 / 70 / 80 / 90 ms。

联动时，每段 S/M/B/Δ 下方暂显实际结果，停止操作后约 2.2 秒淡出。每段仍遵守参数上下限，到达边界时会限幅。面板没有“锁定”功能。

## Global 栏

| 控制 | 作用 |
|---|---|
| Phase | Natural Phase / Minimal Phase / Linear Phase，选择分频方式 |
| Slope | 12 / 24 / 36 / 48 dB/oct，选择分频斜率 |
| Quality | Low / Medium / High，设置 Linear Phase 的处理质量 |
| Lookahead | Off / 1 ms / 3 ms，前瞻时间 |
| Oversampling | Off / 2x / 4x，过采样倍数 |
| Analyzer | 打开频谱分析设置 |
| OUT | 打开全局输入/输出与监听设置 |
| Bypass | 四段 Mix 统一设为 0，取消时恢复各段先前 Mix |

Linear Phase、Lookahead 和 Oversampling 会影响延迟；插件向宿主报告延迟，由宿主进行补偿。Quality 用于 Linear Phase；提高质量或过采样倍数通常会增加资源开销。

顶栏电源开关对应处理器 Enabled，与底部通过四段 Mix 实现的 Bypass 宏不同。

## Analyzer 与电平表

- **Pre / Post**：分别显示处理前和处理后的频谱。
- **Resolution**：Low / Medium / High / Maximum，对应 1024 / 2048 / 4096 / 8192 点 FFT。
- **Speed**：Fast / Medium / Slow（单级指数衰减时间常数 $\tau = 100 / 200 / 400\text{ ms}$，配合 3 点空间核平滑），设置频谱显示的回落速度。
- **Tilt**：0 / 1.5 / 3 / 4.5 dB/oct，改变频谱显示倾斜度。
- **Freeze**：冻结频谱显示。

这些设置改变分析显示，不直接改变声音。右侧为输入、输出电平表（当输入或输出峰值暂留条达到或超过 `0 dB` 顶到最上方时自动变为纯红色告警，回落后恢复原色）。顶栏提供二级分类预设选择窗口、**A | B** 状态对比按钮（默认 **A** 状态，点击以 0.22s 柔和阻尼平移动画切换至 **B** 状态并独立保存两套参数快照）以及动态曲线量程选择按钮（显示为 `SCALE: AUTO` / `SCALE: ±6 dB`，中文显示为 `量程：自动` / `量程：±6 dB`；Auto 自动选择显示范围，不是 Auto Gain）。右上角三滑杆设置图标打开 **Theme（主题）** 菜单卡片，支持实时切换主题包（`Classic` 与 `Neumorphism`）、6 套配色包、中英语言包、一键回滚与 **MIDI Learn**，且用户手动更改的 UI 主题配置会自动持久化保存，下次打开插件时自动保持上次选择的主题与配色。

## OUTPUT 与全局 MIX

OUTPUT 包含 Input Gain、Output Gain、Mix、Global Bypass、Auto Gain 和 Monitor。

- **Input Gain / Output Gain**：均为 −36～+36 dB。
- **Mix**：0～200%，精度 0.1%。
- **Auto Gain**：根据输入与处理后的响度差进行自动电平补偿，默认关闭。
- 连续参数单击选中并高亮，拖动或滚轮调整；Shift 用于微调，双击输入，Enter 确认、Esc 取消。Ctrl+单击旋钮恢复其默认值。

### MIX 为什么能到 200%？

当前实现先从干声过渡到处理声，再保持处理声并逐渐叠加干声。设干声为 D、处理声为 W、旋钮百分比除以 100 为 m：

```text
0%～100%：输出 = (1 − m) × D + m × W
100%～200%：输出 = W + (m − 1) × D
```

| MIX | 混合结果 |
|---:|---|
| 0% | 只有干声 |
| 50% | 0.5 × 干声 + 0.5 × 处理声 |
| 100% | 只有处理声 |
| 150% | 处理声 + 0.5 × 干声 |
| 200% | 处理声 + 完整干声 |

**200% 不表示压缩强度翻倍**，而是并行叠加。若干声与处理声完全一致且同相，200% 的幅度可比 100% 高约 6 dB；相位、延迟和动态处理会影响实际结果。

干声参考取自分频后、Lookahead 延迟后的四段未压缩信号之和，处理声取自四段求和之后；混合发生在 Auto Gain 和 Output Gain 之前。干声支路与处理声具备相同的分频相位和 Lookahead/Linear Phase 延迟，并行混合时不会产生延迟回声或梳状滤波抵消。

### Monitor 监听哪里？

Monitor 会用所选信号替换正常输出。常规使用及导出前应检查其为 **Output**。

| 选项 | 当前实际来源 |
|---|---|
| Output | 正常处理输出 |
| Input | 与处理声相位/延迟对齐的未压缩干声 |
| Band 1～4 | 对应频段分频后的信号，再应用 Output Gain；不是该段最终动态处理输出 |

## 状态保存与兼容性

处理参数、预设索引、A/B 槽位、Analyzer 设置与 UI 主题组合状态（Theme / Palette / Language）均通过宿主工程状态保存；同时用户手动修改的 UI 主题、配色与语言偏好会自动写入本地用户配置文件（`%APPDATA%\Hasil\CrunchMB\ui_preferences.xml`），下次在宿主中新建或重新打开插件时将自动保持上次选择的主题与配色。窗口尺寸采用默认尺寸或宿主保存尺寸。

本版沿用既有参数 ID 和状态数据格式，**更换 VST3 类标识**，不再声明替代旧 VST2/VST3 身份。旧工程、FL 收藏 `.fst` 和包含旧身份的预设不保证自动识别，需要重新扫描并从新条目加载。参数数据格式保持兼容不等于宿主会自动把旧实例迁移到新身份。

从 v0.1.4 起固定的产品代码为 `K7mB`；Windows VST3 音频组件 CID 为 `ABCDEF019182FAEB4B696C6F4B376D42`。后续版本保持这一身份不变。构建末尾检查实际二进制工厂生成的元数据，身份发生意外变化时构建失败。

## 版本记录

### v0.1.6 — 2026-10-28（测试版：4096/8192 高分辨率频谱满帧率、DSP 与 UI 深度算力优化、Hasil 厂商切换与通用 UI Skill 体系）

本版本在 v0.1.5 基础上完成了高分辨率频谱满帧率修复、5 项零损 DSP/UI 深度性能优化、UI 交互细节校准，并将插件厂商统一为 **Hasil**（详见独立更新说明 [`CHANGELOG_v0.1.6.md`](CHANGELOG_v0.1.6.md) 与通用 UI Skill 规范 [`ui_pack_kit/docs/06_Hasil_Plugin_UI_Skill.md`](ui_pack_kit/docs/06_Hasil_Plugin_UI_Skill.md)）：

- **4096 / 8192 高分辨率频谱仪稳锁 60fps 满帧率**：将 `SpectrumAnalyzer` 窗口缓冲升级为 `ringWrite_` 连续环形滚动窗（零 `memmove`），每次严格按 `hop_ + surplus/3` 平滑步进消费而不再抽干 FIFO；预计算 `tiltDb_` 倾斜表并在 `getLevels()` 入口单次计算 `binPower_[k]`，消除 8192 档下每帧数万次重复 `std::pow` 与 `std::log2`，实现全部 4 档 FFT 分辨率下均稳锁 60fps 丝滑帧率。
- **全仓 5 项零损 DSP 与 UI 算力优化（声音 100% Bit-Identical、UI 零像素差异）**：
  1. **Linear Phase 四段共享单次正向 FFT**：每声道每块仅做 1 次正向 FFT 供 4 个频段共享（从 8 次 FFT 降至 5 次），直接削减 37.5% 线性相位分频 CPU 开销与 3 份重复 `inFifo_` 搬运；
  2. **BandCompressor 双声道链接与 0 dB 快路径**：`stereoLink = 100%` 时左右声道共享单次 `log10`、膝部传输曲线与 `exp`，单段动态计算 CPU 减半；`0 dB` 静态态跳过指数运算；
  3. **侧链滤波与 Lookahead=Off 内层循环快路径**：将 `SideChainFilter::isFree()` 与 `laSamples_ <= 0` 提取至样本循环外，默认 `Band` + `Lookahead Off` 模式下内层循环零分支零拷贝；
  4. **四段求和与全局干湿比 SIMD 向量化**：当 `Mix / Solo / Mute / Delta` 平滑器收敛稳态时，自动走 `FloatVectorOperations`（SSE/AVX）整块向量合成；
  5. **Range 钟型闭合路径按需构建与稳态背景/网格位图缓存**：仅对当前选中频段构建 482 顶点闭合 `rangeFillPath_`（立省 75% 顶点构建），并在窗口尺寸与量程稳态下复用单张背景+网格缓存图。
- **UI 交互与细节打磨**：
  - 将顶栏 `A | B` 与二级菜单 `Compress / Expand` 滑块平移动画时长优化至 **0.22 秒（`220ms`）**，并通过 `BandPopover::paint` 局部裁剪与父视图静默避让使切换动画稳锁 60fps；
  - 中文界面**仅对需要翻译的中文词条使用思源黑体（`Noto Sans SC`）**，所有不需要翻译的英文、频谱背景刻度与旋钮/滑杆数值读数 100% 保留原版 `Google Sans Flex` 样式与字号；
  - 修复 `Classic` 主题下左上角电源按钮颜色极性：默认开启状态为主题色（`pal.accent`），跳过插件处理（旁通）时变为灰色（`pal.dim`）；
  - 右上角量程按钮显示为 **`SCALE: AUTO`** / **`SCALE: ±6 dB`**（中文为 **`量程：自动`** / **`量程：±6 dB`**）；
  - 删除 `Linked Control` 抽屉底部的说明文字；
  - 将插件厂商名称统一改为 **`Hasil`**（保持 VST3 组件 CID 兼容，全局偏好路径更新为 `%APPDATA%\Hasil\CrunchMB\ui_preferences.xml` 并自动兼容旧配置），并编写供 AI 模型跨插件复用的 `06_Hasil_Plugin_UI_Skill.md`。

### v0.1.5 — 2026-10-28（测试版：声音/交互重构、渲染帧率与窗口同步优化、思源黑体中文重塑与全量代码审计修复汇总）

本版本汇总了全量代码静态审计（`audit/BUG_AND_LOGIC_AUDIT.md` & `audit/AUDIT_FIX_CHANGELOG.md`）以及多轮实测交互、渲染帧率、宿主兼容性与视觉打磨的全部修复与功能更新（详见独立版本说明 [`CHANGELOG_v0.1.5.md`](CHANGELOG_v0.1.5.md) 与跨插件通用 UI 套件 [`ui_pack_kit/README.md`](ui_pack_kit/README.md)）：

#### 1. 频谱 60fps 满帧率、电平表过载变红与平滑回落、动态曲线跟手性修复
- **频谱图 60fps 满帧率与平滑重构**：修复 `SpectrumEngine::analyseTick()` 在未产出新帧时提前锁定 `lastFrameMs_` 导致掉帧、音频侧 `pushSamples()` 缺少 `notify()` 即时唤醒以及块边界样本不足整窗时跳帧的三大瓶颈，实现稳态 60fps 丝滑刷新；保持单级一阶指数衰减模型（Fast / Medium / Slow 对应 $\tau = 100 / 200 / 400\text{ ms}$）配合 3 点空间核平滑（`0.25 / 0.50 / 0.25`）及零读取误差。
- **右侧 IN / OUT 电平表过载纯红告警与底部回落卡顿修复**：当 IN 或 OUT 顶部的峰值暂留条超过 `0 dB`（顶到最上方）时自动变为纯红色，回落后恢复原色；修复 `DisplayView` 在频谱先休眠后将定时器降到 `4 Hz` 导致 IN 暂留条在底部 30%（`-42～-60 dB`）卡顿跳格的问题，确保电平柱与暂留条全程以 60fps 平滑回落到底。
- **切换量程（±6 / ±12 / ±30 dB）右侧刻度边界平滑过渡**：将刻度步长锁定至目标量程 `curveRangeDb_`，并为上下边缘滑入/滑出的边界刻度数字加入 Alpha 淡入淡出过渡，消除最后一帧数字“闪现”。
- **Band 二级菜单及浮层面板关闭淡出动画同步**：修复 `BandPopover` 等浮层面板关闭时背景与旋钮透明度同步淡出；在面板完全关闭后设为 `setVisible(false)` 免除无效合成遍历。
- **EQ 动态曲线与 Range 上边界完全同步 & 拖拽零滞后跟手**：统一 `bandRawDb_` 与 `bandDisplayDb_` 为单阶同源平滑，Range 填充区上缘直接绑定当前 EQ 曲线 `curveDb_`；新增 `syncCurveImmediate()` 与 60Hz 拖拽重绘节流，拖动分频线、中心频点、Makeup 与 Range 丝滑跟手。
- **频谱图 Band 滚轮组合键**：在各频段操控空间内，除普通滚轮调节频段宽度外，新增 **`Ctrl + 滚轮`** 调节该 Band 的 `Makeup`、**`Shift + 滚轮`** 带阻尼细微调节该 Band 左右宽度、**`Alt + 滚轮`** 调节该 Band 的 `Range`。

#### 2. 宿主窗口缩放同步、FL Studio 兼容性与全局 UI 帧率优化
- **FL Studio / Studio One 缩放与移动窗口时宿主标题栏 100% 同步跟手**：在 `PluginEditor` 中挂载同步 GDI `Software Renderer` 并实现 `moved()` / `resized()` 模态拖拽窗口期避让机制（与 Crunch EQ / Crunch Compressor 同款），彻底解决 Direct2D 异步 SwapChain 与宿主顶部 GDI 标题栏外框在拖拽缩放时不同步脱节的问题。
- **FL Studio 效果器槽位兼容性与实时播放旋钮无锁化**：通过 `VST3ClientExtensions::getCompatibleClasses()` 声明旧版 `CRMB` 兼容 CID，修复旧版 `.fst` 收藏条目加载报错；移除 `processBlock` 与 `applyStructure` 中的阻塞自旋锁，改为无锁双缓冲系数/脉冲响应切换，彻底解决播放时拖动旋钮卡顿。
- **常态播放局部脏矩形重绘与鼠标移动零重绘风暴**：修复 `timerCallback` 每帧重置 `startTimerHz(60)` 陷阱；常态播放仅标脏中央频谱与右侧电平表区；`mouseMove` 仅在跨越按钮边界时局部重绘新旧按钮；`Knob` 背景缓存直径按整数像素量化。

#### 3. 顶栏预设系统、A/B 与压缩/扩展 0.26s 滑块动画、二级菜单与主题体系升级
- **顶栏二级分类预设选择器与 `Save As...` 按钮**：提供 4 大分类 × 3 项预设 = 12 项多段动态预设，二级菜单底部带 `Save As...`（`另存为...`）按钮。
- **顶栏 `A | B` 对比与 Band 二级菜单 `Compress / Expand` 0.26s 阻尼平移动画**：点击切换 `A ↔ B` 或 `Compress ↔ Expand`（`压缩 ↔ 扩展`）时，高亮胶囊滑块以 **0.26 秒（`260ms`）+ Cubic Ease-Out 柔和阻尼曲线** 平滑横移过渡。
- **旋钮与滑杆统一为双击精确输入 & Linked Range `±30 dB`**：移除单击旋钮后按空格弹出输入框的功能（避免拦截宿主播放快捷键），统一保留双击旋钮或双击 `Ratio / Knee` 滑杆打开精确数值输入框；将 `Linked Control` 中 `Range` 的偏移上下限校准为 `−30～+30 dB`。
- **右上角 `Theme（主题）` 菜单简化与跨插件通用 UI 套件**：`Classic` 与 `Neumorphism` 自动绑定对应视窗结构并从菜单中移除冗余的独立项；提炼出独立可复用的通用 UI 主题包套件 `KiloUiPackKit`（及 `ui_pack_kit/`），为全部四个分布包配备完整技术文档。

#### 4. SIL OFL 开源思源黑体（`Noto Sans SC`）内嵌与新拟物圆角细节重塑
- **零版权风险内嵌 `Noto Sans SC`（思源黑体）与中文排版重塑**：内嵌 SIL Open Font License 1.1 开源授权的 **思源黑体（`Noto Sans SC` Regular / Medium / Bold）** 搭配西文 `Google Sans Flex`，彻底解决西文字体回退系统细体造成的“中文字体偏小发虚、中西混排基线跳变、粗细层级缺失”问题；中文字号提升至 `1.05x`（下限 `12.6px`），并将二级菜单右侧竖条 **`专家 ◀/▶`** 改为汉字正立自上而下竖排。
- **新拟物内凹频谱视窗、A/B 槽与电源键圆角完美还原**：在 `NeuPainter` 中恢复内凹圆角几何裁剪，并为中央内凹频谱大视窗引入 Even-Odd 奇偶四角反向遮罩 `drawRoundedWellCornerMaskAndRim`，在不损失任何帧率的前提下完美呈现四个圆角与内壁立体阴影。

#### 4. 源码审计（Audit P0–P3）核心底层修复汇总
- **跨线程安全与变长缓冲防护（P0）**：在 `MultibandDSP::prepare()` 中按最大 4x 过采样预分配全部缓冲与双过采样器实例；为 `LinearPhaseCrossover` 的 `FirFilter` 引入独立 `designFft_` 与双缓冲频域核原子切换；修复 FL Studio 变长块下过采样上采样未截断子块、外部侧链越界读取（`0xC0000005`）及超大块回退问题；修复 `SpectrumEngine` 频率轴并发读写、停止播放后 200Hz 无限发布风暴及 `Freeze` 状态丢失；修复单声道主总线 + 立体声侧链通道映射。
- **PDC 延迟补偿、相位对齐与动态算法（P1）**：统一 2x/4x 过采样下分频器与 Lookahead 的 1× 宿主采样率延迟换算，且在插件总开关 `enabled = false` 时将上报延迟归零；`FirFilter` 改为 `outFifo_` 预填零样本架构，彻底消除变长块下的延迟漂移与欠载；全局 `Mix` 与 `Monitor = Input` 干声参考取自分频与 Lookahead 延迟后的四段未压缩信号之和，消除并行混合梳状滤波；修复向上压缩（`Range > 0`）与扩展模式（`Expand`）下 Attack / Release 系数选反问题；`LoudnessMeter` 改为双声道独立 K 加权滤波并按真实 400ms 时间窗回溯积分，关闭 Auto-Gain 时按 25ms 平滑释放增益。
- **宿主自动化手势、状态同步与 API 健壮性（P2/P3）**：为全部旋钮、滑杆及画布拖拽补齐 `beginChangeGesture` / `endChangeGesture`；统一单段 Bypass 判定阈值（`Mix <= 0.5%`）消除 `Mix < 50%` 时的按钮死锁；修复同帧多参数变更时 `BandPopover` 漏同步、横向拖动中频段中心频点撞墙挤压带宽、`Param::clampCrossovers` 极端逆序入参断言失败及 `ValueField` 非法输入失焦残留等问题。详见 [`audit/AUDIT_FIX_CHANGELOG.md`](audit/AUDIT_FIX_CHANGELOG.md)。

### v0.1.4 — 2026-10-22（测试版）

- 针对 FL Studio 25.1.6 中 Crunch MB 被关联到 imagiro piano 的报告，重置并固定独立 VST3 产品身份。
- 关闭未发布的 VST2 替代兼容模式，不再暴露旧组件的兼容替代关系。
- 新增构建身份检查和 FL 重新验证扫描说明；旧工程需要留存备份并检查实例迁移。
- 本机没有报告者的 imagiro piano 文件及扫描数据库，完整 CID 重复、FL 内部标识碰撞或缓存误关联的具体原因尚未取得直接证据。需要报告者按更新说明复测。

### v0.1.3 — 2026-10-22（测试版）

- 修复 RATIO 拖动立即跳到 20:1 且无法调回的问题。
- RATIO 与 KNEE 拖动跨度统一采用实际可见滑轨宽度。
- 主题图标以按钮中心定位，三个圆点均匀分布。
- 补充使用说明、全局 MIX 算法和 Monitor 实际信号来源。

### v0.1.2 — 2026-10-22（测试版）

- 默认窗口加宽为 1200×780。
- 重排并增大 Analyzer / OUTPUT 菜单文字，完善 OUTPUT / EXPERT 精确输入。
- 修复 Auto 乱码；Linked Control 加入 Range 和各段实际值暂显。

### v0.1.1 — 2026-10-22（测试版）

- 修复 VST3 插件身份与既有安装不一致导致的宿主加载问题。
- 接入确认后的原生界面：大频谱、顶栏 Linked Control、单行 Global、半透明菜单和 Barlow UI 字体。

## 从源码构建

依赖 CMake 3.24+、支持 C++20 的编译器和 JUCE 8.0.4。默认共享兄弟目录 `../260916 Crunch Compressor/JUCE-8.0.4` 和其中的 Poppins 字体；Barlow 位于本仓库 `src/ui/Fonts`。单独复制仓库时需补齐这些依赖。

```powershell
cmake -S . -B build
cmake --build build --config Release --target CrunchMB_VST3 CrunchMB_Standalone --parallel 4
```

JUCE 位于其他位置时，配置时传入 `-DJUCE_DIR="实际 JUCE 路径"`。Poppins 共享路径由 `CMakeLists.txt` 中的 `FONT_DIR` 指定。

```text
build/CrunchMB_artefacts/Release/VST3/Crunch MB.vst3/
build/CrunchMB_artefacts/Release/Standalone/Crunch MB.exe
```

构建不会自动覆盖系统 VST3 目录。更新时退出宿主，再复制完整插件包。

RATIO 修复的定向检查：

```powershell
cmake --build build --config Release --target CrunchMBTests --parallel 4
$ratioSnapshots = Join-Path (Get-Location) '_review\ratio_drag_20261022'
& '.\build\CrunchMBTests_artefacts\Release\CrunchMBTests.exe' --ratio-drag-check $ratioSnapshots
```

v0.1.3 的 RATIO 修复检查结果为 **84 项通过、0 项失败**，覆盖四段、默认/最小窗口、原位拖动、正反方向、20:1 回退、上下限和拖动释放，并输出三种主题截图。v0.1.4 身份修复不重复运行这套界面检查。历史测试和设计记录位于 `tests/` 与 `_review/`。

字体许可证见 `src/ui/Fonts/OFL.txt` 及字体随附的许可文件；JUCE 的使用和分发须遵守其适用许可证。
