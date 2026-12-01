// UI themes. Each one changes the backdrop texture and the knob drawing, not only the colours.
#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

namespace vl
{
struct Theme
{
    juce::String name;
    juce::Colour bgTop, bgBottom, panel, panelEdge, text, textDim, accent, accent2, knobFace, knobRim, track;
    juce::Colour screenBg, screenLine, screenGrid;
    int knobStyle = 0;    // 0 LED ring, 1 smiley disc, 2 chrome cap, 3 flyer arc
    int texture = 0;      // 0 laser beams, 1 acid checker, 2 brushed metal, 3 halftone flyer
    float corner = 6.0f;
};

const std::vector<Theme>& themes();

class VacLookAndFeel : public juce::LookAndFeel_V4
{
public:
    VacLookAndFeel();
    void setTheme (const Theme&);
    const Theme& theme() const { return t; }

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int h) override;
    juce::Font getPopupMenuFont() override;
    juce::Font getLabelFont (juce::Label&) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;

    void paintBackdrop (juce::Graphics&, int w, int h) const;
    static juce::Font font (float height, bool bold = false);

private:
    Theme t;
};
} // namespace vl
