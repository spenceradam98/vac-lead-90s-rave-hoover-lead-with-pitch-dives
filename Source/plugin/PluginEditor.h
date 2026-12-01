#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "Themes.h"

namespace vl
{
class VacLeadContent;

// Draws the pitch envelope (dive, hold, release fall) from the current knobs, with a marker
// for where the newest voice is right now.
class PitchView : public juce::Component
{
public:
    PitchView (VacLeadProcessor& p, VacLeadContent& o) : proc (p), owner (o) {}
    void paint (juce::Graphics&) override;
    float shownDive = 0;

private:
    VacLeadProcessor& proc;
    VacLeadContent& owner;
};

// Oscilloscope of the output.
class ScopeView : public juce::Component
{
public:
    ScopeView (VacLeadProcessor& p, VacLeadContent& o) : proc (p), owner (o) {}
    void paint (juce::Graphics&) override;

private:
    VacLeadProcessor& proc;
    VacLeadContent& owner;
};

class VacLeadContent : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 1120, H = 720;

    explicit VacLeadContent (VacLeadProcessor&);
    ~VacLeadContent() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    const Theme& theme() const { return lnf.theme(); }
    void refreshNow() { timerCallback(); }

private:
    struct Knob
    {
        juce::String label;
        juce::Slider slider;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;
    };
    struct Panel { juce::String title; juce::Rectangle<int> bounds; };

    Knob& knob (int param, const juce::String& label = {});
    void box (juce::ComboBox&, int param, std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>&);
    void row (std::initializer_list<int> params, juce::Rectangle<int> area);   // lays knobs out evenly
    void applyTheme (int index);
    void showPresetMenu();
    void savePresetDialog();
    void timerCallback() override;

    VacLeadProcessor& proc;
    VacLookAndFeel lnf;
    juce::TooltipWindow tooltips { this, 600 };
    PitchView pitchView;
    ScopeView scope;
    juce::MidiKeyboardComponent keyboard;
    std::map<int, std::unique_ptr<Knob>> knobs;
    std::vector<Panel> panels;

    juce::ComboBox octaveBox, modeBox, themeBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> octaveAtt, modeAtt;
    juce::TextButton presetButton, prevButton { "<" }, nextButton { ">" }, saveButton { "SAVE" };
    juce::Label voicesLabel;

    juce::Image background;
    juce::String shownPreset;
    std::unique_ptr<juce::AlertWindow> saveWindow;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VacLeadContent)
};

class VacLeadEditor : public juce::AudioProcessorEditor
{
public:
    explicit VacLeadEditor (VacLeadProcessor&);
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colours::black); }
    VacLeadContent& getContent() { return content; }

private:
    VacLeadProcessor& proc;
    VacLeadContent content;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VacLeadEditor)
};
} // namespace vl
