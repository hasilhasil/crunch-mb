# KiloUiPackKit — 跨插件通用四包正交 UI 架构套件

`KiloUiPackKit` 是从 **Crunch MB (v0.1.5)** 提炼而成的 **零业务耦合、纯头文件（Header-Only）** JUCE 8 插件 UI 主题引擎，可直接复用于 **Crunch EQ**、**Crunch Compressor** 以及未来的任何新音频插件。

---

## 一、 目录结构

```text
KiloUiPackKit/
├── include/
│   └── KiloUiPack/
│       ├── KiloUiPack.h                     # 单头文件总入口
│       ├── core/
│       │   ├── ThemeContract.h              # 1. 主题物理契约（零颜色字面量）
│       │   ├── PaletteContract.h            # 2. 语义配色槽位契约（22 个等集槽位）
│       │   ├── LayoutContract.h             # 3. 响应式几何与内凹视窗契约
│       │   ├── LocaleRuntime.h              # 4. 多语言字典契约与回退运行时
│       │   ├── NeuPainter.h                 # 新拟物/经典平面双模渲染器（含四角反向遮罩）
│       │   └── UiComposition.h              # 四包原子组合中心（门禁校验 + 主题/布局绑定 + 一键回滚）
│       └── packs/
│           ├── themes/BuiltInThemes.h       # 内置 Classic 与 Neumorphism 两套主题包
│           ├── palettes/BuiltInPalettes.h   # 内置 Blue / Red / Cream / NeuLight / NeuTeal / NeuDark 六套配色
│           ├── layouts/BuiltInLayouts.h     # 内置 Standard 与 Sculpted 两套布局几何
│           └── locales/BuiltInLocales.h     # 内置 en-US 与 zh-CN 双语词典
├── fonts/                                   # 100% 免版权风险 SIL OFL 1.1 开源字体包
│   ├── GoogleSansFlex-Regular/Medium/SemiBold/Bold.ttf
│   ├── NotoSansSC-Regular/Medium/Bold.ttf   # 思源黑体精简子集（每个字重仅 ~1.2MB，覆盖 GB2312 一级字库）
│   └── OFL.txt                              # SIL Open Font License 1.1 官方授权文件
└── docs/                                    # 四大分布包、核心引擎与 Hasil 通用 UI Skill 文档
    ├── 01_ThemePack_Guide.md                # 【包文档 1】ThemePack（表面物理与光影包）详解
    ├── 02_PalettePack_Guide.md              # 【包文档 2】PalettePack（语义色彩槽位包）详解
    ├── 03_LayoutPack_Guide.md               # 【包文档 3】LayoutPack（几何槽位与主题绑定包）详解
    ├── 04_LocalePack_And_Fonts_Guide.md     # 【包文档 4】LocalePack（多语言与思源黑体排版包）详解
    ├── 05_Composition_And_NeuPainter.md     # 【核心引擎】UiComposition 门禁合成与 NeuPainter 渲染指南
    └── 06_Hasil_Plugin_UI_Skill.md          # 【AI 复用 Skill】Hasil 插件 UI 视觉特征、布局配色与高帧率规范（含厂商 Hasil 绑定）
```

---

## 二、 5 分钟接入你的其它插件（如 Crunch EQ / Crunch Compressor）

### 第 1 步：在 `CMakeLists.txt` 中引入头文件与开源字体

```cmake
# 1. 添加头文件搜索路径
target_include_directories(YourPlugin PRIVATE "../KiloUiPackKit/include")

# 2. 嵌入 SIL OFL 开源字体（Google Sans Flex + 思源黑体 Noto Sans SC）
set(FONT_SOURCES
    "../KiloUiPackKit/fonts/GoogleSansFlex-Regular.ttf"
    "../KiloUiPackKit/fonts/GoogleSansFlex-Medium.ttf"
    "../KiloUiPackKit/fonts/GoogleSansFlex-SemiBold.ttf"
    "../KiloUiPackKit/fonts/GoogleSansFlex-Bold.ttf"
    "../KiloUiPackKit/fonts/NotoSansSC-Regular.ttf"
    "../KiloUiPackKit/fonts/NotoSansSC-Medium.ttf"
    "../KiloUiPackKit/fonts/NotoSansSC-Bold.ttf")
juce_add_binary_data(YourPluginFontData SOURCES ${FONT_SOURCES})
target_link_libraries(YourPlugin PRIVATE YourPluginFontData)
```

### 第 2 步：在主视图组件中持有 `UiPack::UiComposition`

```cpp
#include <KiloUiPack/KiloUiPack.h>

class MyPluginView : public juce::Component
{
    UiPack::UiComposition composition_;

    void switchToNeumorphismTealZh()
    {
        // 自动通过候选门禁校验，并将 Neumorphism 自动绑定到 Sculpted 内凹视窗布局
        auto verdict = composition_.applyPacks (
            UiPack::ThemeId::Neumorphism,
            UiPack::PaletteId::NeuTeal,
            UiPack::LayoutId::Sculpted,
            UiPack::LocaleId::ZhCN);

        if (verdict.ok)
            repaint();
    }

    void paint (juce::Graphics& g) override
    {
        const auto& snap = composition_.snapshot();
        g.fillAll (snap.palette.bg);

        // 一行代码绘制自适应 Classic / Neumorphism 的按钮
        UiPack::NeuPainter::drawButton (g, myBtnRect, snap.palette, snap.theme,
                                        isActive, isHovered, scale);
    }
};
```

---

## 三、 四大分布包文档索引

1. **[01_ThemePack_Guide.md](docs/01_ThemePack_Guide.md)**：解释 `ThemeContract.h` 与 `BuiltInThemes.h` 的零颜色物理法则、圆角/间距梯度以及新拟物 8 级双阴影规格。
2. **[02_PalettePack_Guide.md](docs/02_PalettePack_Guide.md)**：解释 `PaletteContract.h` 与 `BuiltInPalettes.h` 的 22 个语义色彩槽位、明暗对比度门禁与如何新增自定义配色。
3. **[03_LayoutPack_Guide.md](docs/03_LayoutPack_Guide.md)**：解释 `LayoutContract.h` 与 `BuiltInLayouts.h` 的响应式缩放公式、中央内凹视窗（`sunkenPlotWell`）以及 `Classic ↔ Standard`、`Neumorphism ↔ Sculpted` 自动绑定机制。
4. **[04_LocalePack_And_Fonts_Guide.md](docs/04_LocalePack_And_Fonts_Guide.md)**：解释 `LocaleRuntime.h`、`BuiltInLocales.h` 双语键值对齐规范，以及 `Google Sans Flex + Noto Sans SC（思源黑体）` 零版权风险混排方案。
5. **[05_Composition_And_NeuPainter.md](docs/05_Composition_And_NeuPainter.md)**：解释 `UiComposition` 的原子切换/回滚状态机与 `NeuPainter` 高帧率绘制 API。
6. **[06_Hasil_Plugin_UI_Skill.md](docs/06_Hasil_Plugin_UI_Skill.md)**：供 AI 模型在开发或迁移其它 **Hasil** 插件 UI 时直接读取的完整 Skill 规范文档（涵盖厂商 Hasil 标识、五区骨架、双字体分离法则、0.22s 阻尼动画与宿主同步纪律）。
