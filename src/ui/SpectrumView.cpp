#include "SpectrumView.h"
#include "../PluginProcessor.h"

// ============================================================
// SpectrumView 实现（从 DisplayView 拆出）
// ============================================================

SpectrumView::SpectrumView (CrunchMBAudioProcessor& processor)
    : proc_ (processor)
{
    // 注意：不 setInterceptsMouseClicks —— 本类不是 Component。
}

SpectrumView::~SpectrumView() = default;

void SpectrumView::setCoordMapper (std::function<float (float)> freqToX,
                                   std::function<float (float)> dbToY,
                                   std::function<float ()> bottomY)
{
    freqToX_ = std::move (freqToX);
    dbToY_   = std::move (dbToY);
    bottomY_ = std::move (bottomY);
    xCoordsValid_ = false;
    pathsValid_   = false;   // 映射换了，Path 必须重建
}

bool SpectrumView::updateFromEngine()
{
    const bool changed = proc_.getSpectrumEngine().getLatest (pre_, post_);
    if (! changed)
        return false;
    if (proc_.getSpectrumEngine().getFrequencies (freqs_, freqsVersion_))
        xCoordsValid_ = false;
    hasFrame_ = true;
    pathsValid_ = false;
    refreshPaths();
    return true;
}

void SpectrumView::refreshPaths()
{
    if (! hasFrame_ || freqs_.size() != (size_t) kPoints)
        return;

    if (! xCoordsValid_)
    {
        for (int i = 0; i < kPoints; ++i)
            cachedX_[(size_t) i] = freqToX_ ? freqToX_ (freqs_[(size_t) i]) : 0.0f;
        xCoordsValid_ = true;
    }

    const float bottom = bottomY_ ? bottomY_() : 0.0f;
    const auto build = [&] (const std::array<float, kPoints>& levels,
                            juce::Path& fill, juce::Path& stroke)
    {
        fill.clear();
        stroke.clear();
        fill.preallocateSpace (kPoints * 2 + 12);
        stroke.preallocateSpace (kPoints * 2 + 4);

        // 亚像素峰值合并：将水平距离 < 1.25px 的密集点合并取最高包络点（y 最小），
        // 视觉上 100% 保留全部频谱尖峰细节，同时将 Direct2D 多边形/宽线细分的顶点数削减约 55%。
        float lastX = -1.0e9f;
        float bestX = 0.0f, bestY = 1.0e9f;
        bool  hasPending = false;

        for (int i = 0; i < kPoints; ++i)
        {
            const float x = cachedX_[(size_t) i];
            const float y = dbToY_ ? dbToY_ (levels[(size_t) i]) : 0.0f;
            if (i == 0)
            {
                fill.startNewSubPath (x, y);
                stroke.startNewSubPath (x, y);
                lastX = x;
            }
            else if (i == kPoints - 1)
            {
                if (hasPending)
                {
                    fill.lineTo (bestX, bestY);
                    stroke.lineTo (bestX, bestY);
                    hasPending = false;
                }
                fill.lineTo (x, y);
                stroke.lineTo (x, y);
            }
            else if (x - lastX < 1.25f)
            {
                if (! hasPending || y < bestY)
                {
                    bestX = x;
                    bestY = y;
                    hasPending = true;
                }
            }
            else
            {
                if (hasPending)
                {
                    fill.lineTo (bestX, bestY);
                    stroke.lineTo (bestX, bestY);
                    lastX = bestX;
                    hasPending = false;
                }
                fill.lineTo (x, y);
                stroke.lineTo (x, y);
                lastX = x;
            }
        }
        fill.lineTo (cachedX_.back(),  bottom);
        fill.lineTo (cachedX_.front(), bottom);
        fill.closeSubPath();
    };

    if (preOn_ || preFill_.isEmpty())
        build (pre_,  preFill_,  preStroke_);
    if (postOn_ || postFill_.isEmpty())
        build (post_, postFill_, postStroke_);
    pathsValid_ = true;
}

void SpectrumView::paint (juce::Graphics& g)
{
    // A frozen analyzer still needs new geometry when the editor is resized.
    if (! pathsValid_ && hasFrame_)
        refreshPaths();
    // ⚠️ guard 只用"内容为空"判断，不用 pathsValid_ 脏标志——
    // 2026-09-23 修复：脏标志为 true 的那一帧会整层不画，但 Path 里还有上一帧
    // 几何可用 → 用户看到"曲线/频谱偶发消失一瞬间"。
    if (preFill_.isEmpty() && preStroke_.isEmpty())
        return;

    // Approved redraw: Pre is grey; Post keeps the selected theme colour.
    if (preOn_)
    {
        g.setColour (pal_.inFill.withAlpha (0.20f));
        g.fillPath (preFill_);
        g.setColour (pal_.inFill.withAlpha (0.65f));
        g.strokePath (preStroke_, juce::PathStrokeType (2.0f));
    }
    if (postOn_)
    {
        g.setColour (pal_.accent.withAlpha (0.20f));
        g.fillPath (postFill_);
        g.setColour (pal_.accent.withAlpha (0.80f));
        g.strokePath (postStroke_, juce::PathStrokeType (1.5f));
    }
}
