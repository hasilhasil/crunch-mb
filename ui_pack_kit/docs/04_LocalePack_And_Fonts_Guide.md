# 包文档 4：LocalePack（多语言与思源黑体排版包）

- **核心契约头文件**：`include/KiloUiPack/core/LocaleRuntime.h`
- **内置实现头文件**：`include/KiloUiPack/packs/locales/BuiltInLocales.h`
- **开源字体目录**：`fonts/`（`Google Sans Flex` + `Noto Sans SC` 思源黑体 + `OFL.txt`）

---

## 1. 多语言键值对齐契约

`LocalePack` 采用轻量级键值表 `std::unordered_map<juce::String, juce::String> entries`：
1. **100% 键集对齐**：所有内置语言包（`LocaleId::EnUS` 与 `LocaleId::ZhCN`）必须包含完全相同的键名集合（由单元测试自动扫描校验，杜绝漏翻或空字符串）。
2. **安全回退链**：调用 `snap.t("key")` 时，若当前语言包缺失某键，会自动回退到 `en-US` 字典，再回退到键名本身，绝不崩溃或显示空白。
3. **`isCjk` 排版标志**：当切换到中文（`LocaleId::ZhCN`）时，`snap.isCjkLocale()` 返回 `true`，自动触发字体层的思源黑体挂载与竖排文字正立排版。

---

## 2. 为什么必须内嵌 `Noto Sans SC`（思源黑体）而非调用微软雅黑？

### 2.1 开源与免费分发的版权合规性（零侵权风险）
- **微软雅黑（Microsoft YaHei）** 版权归北大方正所有，将 `.ttf/.ttc` 打包进开源仓库或 VST3 二进制属于未授权重分发，存在商业字体侵权风险。
- **Google Sans Flex**（西文）与 **Noto Sans SC / Source Han Sans SC（思源黑体，Adobe & Google 联合开发）** 均采用 **SIL Open Font License 1.1 (OFL)** 授权：
  - **永久免费商用**、允许修改与子集化（Subsetting）；
  - **允许直接编译嵌入 VST3 / Standalone 二进制并随 GitHub 开源仓库或商业软件自由分发**；
  - 随附 `fonts/OFL.txt` 即可 100% 满足全部许可证要求。

### 2.2 解决“中文字体发小、发虚、中西混排割裂”的排版法则
1. **中西文同源设计**：`Noto Sans SC` 与 `Google Sans Flex` 同属 Google 现代无衬线字体体系，汉字的胸线、灰度重心与西文数字高度一致。
2. **三级字重完整映射**：
   - `Regular (400)` → `NotoSansSC-Regular.ttf`
   - `Medium / SemiBold (500)` → `NotoSansSC-Medium.ttf`
   - `Bold (700)` → `NotoSansSC-Bold.ttf`
3. **字号视觉饱满度校准**：
   - 中文模式下字号乘以 **`1.05x`**，并将最小字号下限提升至 **`12.6px`**，彻底解决中文标签在旋钮和胶囊按钮中显得头轻脚重、偏小发虚的问题。
4. **竖排中文正立法则**：
   - 对于侧边竖条按钮（如 `EXPERT` / `专家`），英文使用 `-90°` 旋转排布，而中文模式（`MBTheme::isCjkMode() == true`）下必须**保持汉字正立、自上而下逐字排列**，杜绝汉字横躺 90° 的排版错误。

---

## 3. 字体子集化（Subsetting）说明

完整版思源黑体单字重超过 8MB～17MB。`KiloUiPackKit/fonts/` 中提供的 `NotoSansSC-Regular/Medium/Bold.ttf` 已经过 `fonttools` 无损精简：
- 完整保留 **ASCII 全字符集 + 音频工程特殊符号（`±`、`Δ`、`✓`、箭头等）+ GB2312 一级常用汉字（3755 字）+ 插件全部 UI 词条**（共 3906 个字形）；
- 每个字重体积仅 **1.16 MB**，兼顾极速加载、跨平台像素级一致与任意新插件中文 UI 词汇开箱即用。
