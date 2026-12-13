#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "ui/DisplayView.h"
#include "ui/EditorLayout.h"

// ============================================================
// CrunchMBAudioProcessorEditor — 外壳（Phase 4.2）
//   · 托管 DisplayView（UI_SPEC v1.8 Layer 1 显示区）
//   · 加载 Poppins 四字重
//   · 编辑器开关 → 频谱引擎懒启动
// ============================================================

CrunchMBAudioProcessorEditor::CrunchMBAudioProcessorEditor (CrunchMBAudioProcessor& p)
    : juce::AudioProcessorEditor (p), proc (p)
{
    // 使用编辑器私有 LookAndFeel 实例设置默认字体，避免污染宿主同进程其它 JUCE 插件
    if (auto face = MBTheme::regular())
        editorLookAndFeel_.setDefaultSansSerifTypeface (face);
    setLookAndFeel (&editorLookAndFeel_);

    MBTheme::setTextScale (MBTheme::kUiTextScale);

    display = std::make_unique<DisplayView> (proc);
    addAndMakeVisible (*display);

    // ⚠️ 顺序必须与 Crunch EQ / Crunch Compressor 一致：
    //   先 setSize，再 setResizable(true, true) + setResizeLimits，
    //   确保 ResizableCornerComponent 始终位于最顶层 z-order 并与宿主 IPlugFrame 尺寸同步。
    const int savedW = proc.getEditorWidth();
    const int savedH = proc.getEditorHeight();
    const int initW  = (savedW >= EditorLayout::minWidth  && savedW <= 2080) ? savedW : EditorLayout::defaultWidth;
    const int initH  = (savedH >= EditorLayout::minHeight && savedH <= 1560) ? savedH : EditorLayout::defaultHeight;
    setSize (initW, initH);
    setResizable (true, true);
    setResizeLimits (EditorLayout::minWidth, EditorLayout::minHeight, 2080, 1560);

    display->setBounds (getLocalBounds());
    display->setActive (true);

    // 挂载原生窗口句柄时切换为同步 GDI Software Renderer（消除 Direct2D SwapChain 与宿主 GDI 标题栏外框在缩放/移动时的滞后脱节）
    forceSoftwareRenderer();
}

CrunchMBAudioProcessorEditor::~CrunchMBAudioProcessorEditor()
{
    stopTimer();
    proc.setWindowDragging (false);
    setLookAndFeel (nullptr);
    proc.setEditorActive (false);     // 停频谱分析线程（懒启动配对）
}

void CrunchMBAudioProcessorEditor::resized()
{
    proc.setEditorSize (getWidth(), getHeight());
    noteWindowMove();

    if (display)
        display->setBounds (getLocalBounds());
}

void CrunchMBAudioProcessorEditor::moved()
{
    noteWindowMove();
}

void CrunchMBAudioProcessorEditor::noteWindowMove()
{
    proc.setWindowDragging (true);
    lastMoveMs_ = juce::Time::getMillisecondCounter();
    startTimer (50);
}

void CrunchMBAudioProcessorEditor::timerCallback()
{
    if (juce::Time::getMillisecondCounter() - lastMoveMs_ >= 150)
    {
        proc.setWindowDragging (false);
        stopTimer();
        if (display)
            display->repaint();
    }
}

void CrunchMBAudioProcessorEditor::parentHierarchyChanged()
{
    forceSoftwareRenderer();
}

void CrunchMBAudioProcessorEditor::forceSoftwareRenderer()
{
    auto* peer = getPeer();
    if (peer == nullptr)
        return;

    const auto engines  = peer->getAvailableRenderingEngines();
    const int  software = engines.indexOf (juce::String ("Software Renderer"));

    if (software < 0 || peer->getCurrentRenderingEngine() == software)
        return;

    peer->setCurrentRenderingEngine (software);
    repaint();
}

void CrunchMBAudioProcessorEditor::paint (juce::Graphics& g)
{
    // 显示区由 DisplayView 全权绘制；此处从当前激活配色包读取背景槽位（零硬编码颜色）
    g.fillAll (MBTheme::palette ((MBTheme::Theme) proc.getUiPackSettings().paletteId).bg);
}
