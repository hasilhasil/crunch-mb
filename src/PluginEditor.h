#pragma once

#include <JuceHeader.h>

#include <memory>

class CrunchMBAudioProcessor;
class DisplayView;

// ============================================================
// CrunchMBAudioProcessorEditor — 外壳（Phase 4.2 起）
// 托管 DisplayView（UI_SPEC v1.8 Layer 1 显示区）；
// Phase 5 追加 Layer 2/3（全局条控件 / Popover / LINKED 抽屉）。
// ============================================================

class CrunchMBAudioProcessorEditor : public juce::AudioProcessorEditor,
                                     private juce::Timer
{
public:
    explicit CrunchMBAudioProcessorEditor (CrunchMBAudioProcessor&);
    ~CrunchMBAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void moved() override;
    void parentHierarchyChanged() override;

private:
    void timerCallback() override;
    void noteWindowMove();
    void forceSoftwareRenderer();

    CrunchMBAudioProcessor& proc;
    juce::LookAndFeel_V4 editorLookAndFeel_;
    std::unique_ptr<DisplayView> display;
    juce::uint32 lastMoveMs_ = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CrunchMBAudioProcessorEditor)
};
