#pragma once

#include <JuceHeader.h>
#include <BinaryData.h>
#include "core/UiComposition.h"

// ============================================================
// MBTheme — 桥接门面（委托给 src/ui/core/ 四包正交架构）
//   · Palette 统一复用 UiPack::PaletteTokens（零重复定义）
//   · Theme 枚举覆盖 6 套内置配色包（Blue/Red/Cream/NeuLight/NeuTeal/NeuDark）
//   · 字体出口支持 CJK 语言包自动回退（zh-CN 下自动挂载系统微软雅黑等无衬线字体，杜绝方框乱码）
// ============================================================
namespace MBTheme
{
    enum class Theme : int
    {
        Blue     = (int) UiPack::PaletteId::Blue,
        Red      = (int) UiPack::PaletteId::Red,
        Cream    = (int) UiPack::PaletteId::Cream,
        NeuLight = (int) UiPack::PaletteId::NeuLight,
        NeuTeal  = (int) UiPack::PaletteId::NeuTeal,
        NeuDark  = (int) UiPack::PaletteId::NeuDark
    };

    using Palette = UiPack::PaletteTokens;

    inline Palette palette (Theme t)
    {
        return UiPack::buildPalettePack ((UiPack::PaletteId) t);
    }

    // 西文主字体：Google Sans Flex（Regular / Medium / SemiBold / Bold）
    inline juce::Typeface::Ptr regular()
    {
        static const juce::Typeface::Ptr face =
            juce::Typeface::createSystemTypefaceFor (BinaryData::GoogleSansFlexRegular_ttf,
                                                     BinaryData::GoogleSansFlexRegular_ttfSize);
        return face;
    }
    inline juce::Typeface::Ptr medium()
    {
        static const juce::Typeface::Ptr face =
            juce::Typeface::createSystemTypefaceFor (BinaryData::GoogleSansFlexMedium_ttf,
                                                     BinaryData::GoogleSansFlexMedium_ttfSize);
        return face;
    }
    inline juce::Typeface::Ptr semiBold()
    {
        static const juce::Typeface::Ptr face =
            juce::Typeface::createSystemTypefaceFor (BinaryData::GoogleSansFlexSemiBold_ttf,
                                                     BinaryData::GoogleSansFlexSemiBold_ttfSize);
        return face;
    }
    inline juce::Typeface::Ptr bold()
    {
        static const juce::Typeface::Ptr face =
            juce::Typeface::createSystemTypefaceFor (BinaryData::GoogleSansFlexBold_ttf,
                                                     BinaryData::GoogleSansFlexBold_ttfSize);
        return face;
    }

    // 中文开源字体：SIL OFL 1.1 思源黑体（Noto Sans SC Regular / Medium / Bold，零版权风险，中西文同源对齐）
    inline juce::Typeface::Ptr cjkRegular()
    {
        static const juce::Typeface::Ptr face =
            juce::Typeface::createSystemTypefaceFor (BinaryData::NotoSansSCRegular_ttf,
                                                     BinaryData::NotoSansSCRegular_ttfSize);
        return face;
    }
    inline juce::Typeface::Ptr cjkMedium()
    {
        static const juce::Typeface::Ptr face =
            juce::Typeface::createSystemTypefaceFor (BinaryData::NotoSansSCMedium_ttf,
                                                     BinaryData::NotoSansSCMedium_ttfSize);
        return face;
    }
    inline juce::Typeface::Ptr cjkBold()
    {
        static const juce::Typeface::Ptr face =
            juce::Typeface::createSystemTypefaceFor (BinaryData::NotoSansSCBold_ttf,
                                                     BinaryData::NotoSansSCBold_ttfSize);
        return face;
    }

    inline juce::Typeface::Ptr uiRegular()
    {
        return regular();
    }
    inline juce::Typeface::Ptr uiMedium()
    {
        return medium();
    }

    inline bool& cjkModeRef() noexcept { static bool cjk = false; return cjk; }
    inline void  setCjkMode (bool on) noexcept { cjkModeRef() = on; }
    inline bool  isCjkMode() noexcept { return cjkModeRef(); }

    inline constexpr float kUiTextScale = 1.0f;
    inline float& textScaleRef() { static float s = 1.0f; return s; }
    inline void  setTextScale (float s) { textScaleRef() = juce::jlimit (0.5f, 3.0f, s); }
    inline float textScale() { return textScaleRef(); }

    inline juce::Font font (juce::Typeface::Ptr face, float height, int style = juce::Font::plain)
    {
        float h = height * textScaleRef();
        juce::Typeface::Ptr primary = (face != nullptr) ? face : regular();

        if (cjkModeRef())
        {
            // 中文模式（zh-CN）：仅对需要翻译成中文的文本使用内嵌 SIL OFL 思源黑体（Noto Sans SC）并做 1.05x 字号校准
            h = juce::jmax (12.6f, h * 1.05f);
            juce::Typeface::Ptr cjkFace = cjkRegular();
            if (primary == bold() || (style & juce::Font::bold) != 0)
                cjkFace = cjkBold();
            else if (primary == semiBold() || primary == medium())
                cjkFace = cjkMedium();

            if (cjkFace != nullptr)
                return juce::Font (juce::FontOptions (h, juce::Font::plain).withTypeface (cjkFace).withFallbackEnabled (true));
        }
        else
        {
            h = juce::jmax (6.0f, h);
        }

        if (primary != nullptr)
            return juce::Font (juce::FontOptions (h, style).withTypeface (primary));
        return juce::Font (juce::FontOptions (h, style));
    }

    /** 专用于不需要翻译的纯英文标签、背景频谱/增益刻度、旋钮与滑杆数值读数：始终保持原汁原味的 Google Sans Flex 西文字体样式与字号 */
    inline juce::Font latinFont (juce::Typeface::Ptr face, float height, int style = juce::Font::plain)
    {
        const float h = juce::jmax (6.0f, height * textScaleRef());
        const juce::Typeface::Ptr primary = (face != nullptr) ? face : regular();
        if (primary != nullptr)
            return juce::Font (juce::FontOptions (h, style).withTypeface (primary));
        return juce::Font (juce::FontOptions (h, style));
    }

    /** 左上角 CRUNCH MB 品牌标题专用字体：不受语言包缩放或字重校准影响，始终保持原样 */
    inline juce::Font brandTitleFont (float height)
    {
        const float h = juce::jmax (6.0f, height * textScaleRef());
        const auto primary = uiMedium();
        if (primary != nullptr)
            return juce::Font (juce::FontOptions (h, juce::Font::plain).withTypeface (primary));
        return juce::Font (juce::FontOptions (h, juce::Font::plain));
    }
} // namespace MBTheme
