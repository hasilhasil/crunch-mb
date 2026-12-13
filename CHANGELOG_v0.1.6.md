# Crunch MB v0.1.6 版本更新日志（2026-10-28）

本文件汇总了 **Crunch MB v0.1.6**（含 v0.1.5 周期内多轮迭代）完成的全部功能演进、交互打磨、高帧率渲染优化、DSP 实时算力提速以及 **Hasil** 厂商身份与通用 UI 套件标准化。

---

## 一、 v0.1.6 核心新增与修复（本轮更新）

### 1. 频谱仪 4096 / 8192 高分辨率档位 60fps 满帧率修复
- **连续环形滚动历史窗（零 `memmove`、零断流）**：
  - 修复了此前在 `4096` 与 `8192` 档位下 `fifoAvail_ < fftSize_` 分支一次性抽干环形缓冲导致下一帧饥饿跳帧的根因；
  - 引入 `ringWrite_` 环形写指针，每次严格按 `hop_ + surplus/3` 平滑步进推进窗口，无论分辨率处于 `1024`、`2048`、`4096` 还是 `8192`，均保持稳态 **60fps** 出帧且不改变任何 FFT 归一化或起落衰落时间常数。
- **消除高频对数区间重复指数与对数运算**：
  - 将 `tiltDb_` 预计算为查表（仅在 Tilt 或 FFT 尺寸改变时更新）；
  - 在 `SpectrumAnalyzer::getLevels()` 入口对每个 FFT bin 仅计算一次线性功率 `binPower_[k] = 10^(dB/10)`，彻底消除 8192 档下相邻对数采样点区间重叠造成的每帧逾 20,000 次双精度 `std::pow` 调用。

### 2. 全仓 5 项零损 DSP 与 UI 算力优化（0 声音改动、0 像素改动）
1. **Linear Phase 四段 FIR 共享单次输入正向 FFT（`LinearPhaseCrossover`）**：
   - 将输入环形缓冲 `inFifo` 与正向 FFT 提取为每档质量共用 1 套：每声道每块仅做 **1 次正向 FFT**，4 个频段的 `FirFilter` 直接共享该输入频谱执行复数乘法与逆向 IFFT，将每块每声道 FFT 次数从 `8 次` 降至 `5 次`（削减 **37.5%** FFT 算力与 3 份重复 FIFO 搬运），输出逐样本 100% 一致。
2. **BandCompressor 立体声链接单次计算与 0 dB 快路径（`BandCompressor::processGain`）**：
   - 当 `stereoLink = 100%`（默认最常用状态）时，左右声道共享同一次 `gainToDecibels`、`computeTargetGainDb` 与 `fastDbToGain` 计算，单段动态包络 CPU 直接减半；
   - 当 `Range = 0 dB` 或增益包络处于 `0 dB` 静止态时直接返回线性增益 `1.0f`，并用 `std::exp(db * ln(10)/20)` 替代 `std::pow(10, db/20)`。
3. **侧链滤波与 Lookahead=Off 循环外快路径（`MultibandDSP::processChain`）**：
   - 在进入每段样本循环前提取 `scf.isFree()` 与 `laSamples_ <= 0`，在默认 `SCFilter = Band` 且 `Lookahead = Off` 时省去内层循环的全部条件分支与延迟环读写。
4. **四段求和与全局 Mix 稳态 SIMD 向量化（`MultibandDSP::processChain`）**：
   - 当 4 段的 `Mix / Solo / Mute / Delta` 平滑器收敛到目标值时，直接使用 `juce::FloatVectorOperations`（SSE/AVX）按整块合成干湿信号。
5. **UI Range 闭合多边形按需构建与稳态背景/网格缓存（`DisplayView`）**：
   - `refreshCurvePaths()` 仅对当前选中的 1 个频段构建 482 顶点的闭合 `rangeFillPath_`（立省 75% 顶点构建，同时完整保留 4 段 `rangeEdgePath_`）；
   - 在窗口尺寸稳定且量程收敛时，复用单张 RGB 离屏缓存图直接贴出背景与双轴网格，省去每帧数十次网格线光栅化（缩放窗口期间零内存分配）。

### 3. UI 细节与交互打磨
- **`0.22s` 满帧率分段滑块平移动画**：顶栏 `A | B` 与二级菜单 `Compress / Expand`（`压缩 / 扩展`）滑块平移动画时长设为 **`220ms`（0.22 秒）+ `Ease::outCubic` 柔和阻尼曲线**；为 `BandPopover::paint` 增加 `g.getClipBounds()` 分区裁剪，并在背景频谱无变化时跳过父视图重绘，使滑块切换全程锁满 60fps。
- **中西文字体精准分离（`font` vs `latinFont`）**：中文界面下**仅对需要翻译的中文词条替换使用 SIL OFL 思源黑体（`Noto Sans SC`）**；所有不需要翻译的英文、频谱背景刻度（`0..-100`、`+30..-30`、`50..20k`）、旋钮与滑杆数值读数、底栏英文参数值、`A / B` 与 `S / M / B / Δ` 均 100% 保留原版 `Google Sans Flex` 样式与字号。
- **Classic 主题左上角电源按钮颜色修正**：默认开启状态（`enabled = true`）显示为主题色 `pal.accent`，跳过插件处理（旁通关闭）时变为灰色 `pal.dim`。
- **右上角 `SCALE: 当前状态` 显示**：量程按钮英文显示为 **`SCALE: AUTO` / `SCALE: ±6 dB`**，中文显示为 **`量程：自动` / `量程：±6 dB`**。
- **清理 Linked Control 底部冗余描述**：删除了 `Linked Control` 抽屉底部的 `THRESHOLD / ATTACK / RELEASE / MAKEUP / RANGE | RELATIVE OFFSET` 与 `MIX | ALL BANDS` 文字描述。
- **插件厂商名称更新为 `Hasil` & 通用 UI Skill 文档**：
  - 插件厂商（`COMPANY_NAME` / VST3 `Vendor`）统一改为 **`Hasil`**，保持 VST3 组件 CID `ABCDEF019182FAEB4B696C6F4B376D42` 兼容已有工程，全局配置路径设为 `%APPDATA%\Hasil\CrunchMB\ui_preferences.xml`（兼容自动读取旧 `Kilo` 配置）；
  - 新增跨插件通用 AI 规范文档 [`KiloUiPackKit/docs/06_Hasil_Plugin_UI_Skill.md`](../KiloUiPackKit/docs/06_Hasil_Plugin_UI_Skill.md)（同步镜像于 `ui_pack_kit/docs/06_Hasil_Plugin_UI_Skill.md`），与四大主题分布包完整关联。

---

## 二、 v0.1.5 基础特性与审计修复回顾

- **电平表过载纯红告警与底部回落防卡顿**：IN / OUT 顶部暂留条超 `0 dB` 时变为纯红色（`#ff0000`），回落后恢复原色；保持定时器满帧 `60Hz` 直至电平柱与暂留条完全落底（`-60 dB`），消除底部 30% 处跳格。
- **切换量程刻度平滑过渡、双击输入与频谱滚轮组合键**：切换 `±6 / ±12 / ±30 dB` 时右侧边界刻度 Alpha 淡入淡出；移除单击旋钮按空格弹输入框，统一保留双击旋钮/滑杆输入；频谱图支持 `Ctrl+滚轮`（Makeup）、`Shift+滚轮`（带阻尼微调宽度）、`Alt+滚轮`（Range）。
- **宿主窗口标题栏 GDI 同步与新拟物圆角遮罩**：挂载同步 `Software Renderer` + 窗口拖拽/缩放模态避让，使 FL Studio / Studio One 顶部宿主标题栏 100% 同步跟手；采用 `drawRoundedWellCornerMaskAndRim` 奇偶四角反向遮罩还原新拟物频谱凹槽圆角。
- **全量代码审计（P0–P3）DSP 修复**：无锁双缓冲分频/FIR 核切换、FL Studio 变长块与旧 `.fst` 兼容、过采样 PDC 1× 采样率延迟对齐、并行干湿比相位对齐、向上压缩/扩展极性修正。
