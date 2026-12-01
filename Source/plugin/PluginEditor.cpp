#include "PluginEditor.h"

using namespace juce;

namespace vl
{
namespace
{
const char* tipFor (int p)
{
    switch (p)
    {
        case Voices:    return "How many detuned oscillators each note stacks (1 to 7).";
        case Detune:    return "Spreads the stack's pitches apart. Higher is a wider, more seasick sound.";
        case Spread:    return "Pans the stack's oscillators across the stereo field.";
        case PwmMix:    return "Blends each plain saw into a pulse-width saw: the hollow, buzzy hoover tone.";
        case Width:     return "Pulse width of the PWM saw. 50% is a square, narrow widths get nasal.";
        case PwmDepth:  return "How far the pulse width sweeps. Each oscillator in the stack sweeps at its own phase.";
        case PwmRate:   return "Speed of the pulse-width sweep.";
        case Sub:       return "Square wave an octave under the stack.";
        case Dive:      return "Where each note starts, in semitones from the played note. Negative swoops up into the note, positive dives down onto it.";
        case DiveTime:  return "How long the swoop takes to land on the note.";
        case DiveCurve: return "Shape of the swoop: low is a straight bend, high moves fast at first and settles slowly.";
        case Fall:      return "How far the pitch drops after you let go of the note.";
        case FallTime:  return "How long the release fall takes.";
        case Glide:     return "Portamento time between notes. In Legato mode it only glides between overlapping notes.";
        case BendRange: return "Pitch-bend range in semitones.";
        case Vibrato:   return "Vibrato depth. The mod wheel adds vibrato too.";
        case VibRate:   return "Vibrato speed.";
        case Noise:     return "Level of the noise sweep layer: the hiss and bite on the front of every note.";
        case SweepFrom: return "Where the noise band starts.";
        case SweepTo:   return "Where the noise band ends.";
        case SweepTime: return "How long the noise band takes to sweep.";
        case NoiseQ:    return "Resonance of the noise band. Higher is more whistly.";
        case Cutoff:    return "Low-pass filter cutoff.";
        case Reso:      return "Filter resonance.";
        case FEnvAmt:   return "How far the filter envelope moves the cutoff (up to 7 octaves, either way).";
        case KeyTrack:  return "How much the cutoff follows the keyboard.";
        case VelAmt:    return "How much velocity changes the level.";
        case Drive:     return "Soft saturation before the chorus.";
        case ChorusMix: return "Built-in stereo chorus.";
        case Output:    return "Output level.";
        default:        return "";
    }
}
} // namespace

// ---------------------------------------------------------------- pitch view
void PitchView::paint (Graphics& g)
{
    const auto& t = owner.theme();
    auto r = getLocalBounds().toFloat();
    g.setColour (t.screenBg); g.fillRoundedRectangle (r, t.corner);
    const auto s = makeSettings (proc.currentValues().data());

    const float range = jmax (12.0f, std::ceil (jmax (std::abs (s.dive), std::abs (s.fall)) / 12.0f) * 12.0f);
    const auto plot = r.reduced (8, 10);
    const float zeroY = plot.getCentreY();
    auto yOf = [&] (float st) { return zeroY - st / range * plot.getHeight() * 0.5f; };

    g.setColour (t.screenGrid);
    for (float st = -range; st <= range + 0.1f; st += 12.0f) g.drawHorizontalLine ((int) yOf (st), plot.getX(), plot.getRight());
    g.setFont (VacLookAndFeel::font (10.0f));
    g.setColour (t.screenLine.withAlpha (0.45f));
    g.drawText ("+" + String ((int) range), plot.withHeight (12), Justification::topLeft);
    g.drawText ("-" + String ((int) range), plot.withTrimmedTop (plot.getHeight() - 12), Justification::bottomLeft);

    // timeline: dive (with a little hold after it), then the release fall, scaled to fit
    const float hold = 0.25f * jmax (0.2f, s.diveTime);
    const float total = s.diveTime + hold + s.fallTime;
    const float wOn = plot.getWidth() * (s.diveTime + hold) / total;
    Path p;
    const int steps = 120;
    for (int i = 0; i <= steps; ++i)
    {
        const float tt = (s.diveTime + hold) * (float) i / (float) steps;
        const Point<float> pt (plot.getX() + wOn * (float) i / (float) steps, yOf (diveOffset (s, tt)));
        if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
    }
    for (int i = 1; i <= steps; ++i)
    {
        const float tt = s.fallTime * (float) i / (float) steps;
        p.lineTo (plot.getX() + wOn + (plot.getWidth() - wOn) * (float) i / (float) steps, yOf (fallOffset (s, tt)));
    }
    g.setColour (t.screenLine.withAlpha (0.25f)); g.strokePath (p, PathStrokeType (5.0f));
    g.setColour (t.screenLine); g.strokePath (p, PathStrokeType (1.8f));

    g.setColour (t.screenLine.withAlpha (0.3f));
    g.drawVerticalLine ((int) (plot.getX() + wOn), plot.getY(), plot.getBottom());
    g.setColour (t.screenLine.withAlpha (0.6f));
    g.drawText ("NOTE ON", plot.withHeight (12).withTrimmedLeft (34), Justification::topLeft);
    g.drawText ("NOTE OFF", plot.withHeight (12).withTrimmedLeft (wOn + 4), Justification::topLeft);

    if (proc.getEngine().activeVoices() > 0)
    {   // where the newest voice is now
        const float y = yOf (jlimit (-range, range, shownDive));
        g.setColour (t.accent2.withAlpha (0.8f));
        g.fillEllipse (Rectangle<float> (9, 9).withCentre ({ plot.getRight() - 6, y }));
        g.drawHorizontalLine ((int) y, plot.getRight() - 30, plot.getRight() - 10);
    }
}

// ---------------------------------------------------------------- scope
void ScopeView::paint (Graphics& g)
{
    const auto& t = owner.theme();
    auto r = getLocalBounds().toFloat();
    g.setColour (t.screenBg); g.fillRoundedRectangle (r, t.corner);
    g.setColour (t.screenGrid); g.drawHorizontalLine ((int) r.getCentreY(), r.getX() + 4, r.getRight() - 4);
    std::array<float, 1024> buf {};
    proc.getEngine().copyScope (buf.data(), (int) buf.size());
    // trigger on a rising zero crossing so the wave stands still
    int start = 0;
    for (int i = 1; i < 512; ++i) if (buf[(size_t) i - 1] < 0 && buf[(size_t) i] >= 0) { start = i; break; }
    const int n = 512;
    Path p;
    const auto plot = r.reduced (4, 6);
    for (int i = 0; i < n; ++i)
    {
        const float v = jlimit (-1.0f, 1.0f, buf[(size_t) (start + i)]);
        const Point<float> pt (plot.getX() + plot.getWidth() * (float) i / (float) (n - 1), plot.getCentreY() - v * plot.getHeight() * 0.5f);
        if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
    }
    g.setColour (t.screenLine.withAlpha (0.25f)); g.strokePath (p, PathStrokeType (3.5f));
    g.setColour (t.screenLine); g.strokePath (p, PathStrokeType (1.2f));
}

// ---------------------------------------------------------------- content
VacLeadContent::VacLeadContent (VacLeadProcessor& p)
    : proc (p), pitchView (p, *this), scope (p, *this),
      keyboard (p.keyboardState, MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (pitchView);
    addAndMakeVisible (scope);
    addAndMakeVisible (keyboard);
    keyboard.setAvailableRange (24, 108);
    keyboard.setLowestVisibleKey (36);
    keyboard.setKeyWidth (22.0f);
    keyboard.setWantsKeyboardFocus (false);

    for (int i = 0; i < NumParams; ++i)
        if (paramDefs()[i].kind == Kind::Float || paramDefs()[i].kind == Kind::Int) knob (i);
    knobs[FAttack]->label = "Attack"; knobs[FDecay]->label = "Decay"; knobs[FSustain]->label = "Sustain"; knobs[FRelease]->label = "Release";
    knobs[ChorusRate]->label = "Rate"; knobs[ChorusDepth]->label = "Depth"; knobs[VibRate]->label = "Vib Rate";
    knobs[FEnvAmt]->label = "Env Amt"; knobs[NoiseQ]->label = "Reso"; knobs[Reso]->label = "Reso";
    knobs[SweepFrom]->label = "From"; knobs[SweepTo]->label = "To"; knobs[SweepTime]->label = "Time";
    knobs[DiveTime]->label = "Time"; knobs[DiveCurve]->label = "Curve"; knobs[FallTime]->label = "Fall Time";
    knobs[BendRange]->label = "Bend"; knobs[Noise]->label = "Level"; knobs[ChorusMix]->label = "Chorus";

    box (octaveBox, Octave, octaveAtt);
    box (modeBox, Mode, modeAtt);
    octaveBox.setTooltip ("Octave of the whole stack.");
    modeBox.setTooltip ("Poly: 8 voices. Mono: one voice, every note retriggers the envelopes and the dive. Legato: overlapping notes glide without retriggering.");

    for (int i = 0; i < (int) themes().size(); ++i) themeBox.addItem (themes()[(size_t) i].name, i + 1);
    themeBox.onChange = [this] { applyTheme (themeBox.getSelectedId() - 1); };
    themeBox.setTooltip ("UI theme");
    addAndMakeVisible (themeBox);

    for (auto* b : { &presetButton, &prevButton, &nextButton, &saveButton }) addAndMakeVisible (*b);
    presetButton.onClick = [this] { showPresetMenu(); };
    prevButton.onClick = [this] { proc.stepPreset (-1); refreshNow(); };
    nextButton.onClick = [this] { proc.stepPreset (1); refreshNow(); };
    saveButton.onClick = [this] { savePresetDialog(); };
    presetButton.setTooltip ("Factory and user presets");
    saveButton.setTooltip ("Save the current sound as a user preset");

    voicesLabel.setJustificationType (Justification::centredRight);
    addAndMakeVisible (voicesLabel);

    themeBox.setSelectedId (jlimit (0, (int) themes().size() - 1, proc.themeIndex) + 1, dontSendNotification);
    applyTheme (themeBox.getSelectedId() - 1);
    setSize (W, H);
    startTimerHz (30);
}

VacLeadContent::~VacLeadContent()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

VacLeadContent::Knob& VacLeadContent::knob (int param, const String& label)
{
    auto k = std::make_unique<Knob>();
    const auto& d = paramDefs()[param];
    k->label = label.isNotEmpty() ? label : String (d.name);
    k->slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    k->slider.setTextBoxStyle (Slider::TextBoxBelow, false, 80, 16);
    k->slider.setTooltip (tipFor (param));
    k->slider.setScrollWheelEnabled (true);
    addAndMakeVisible (k->slider);
    k->attach = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, d.id, k->slider);
    if (d.kind == Kind::Float) k->slider.setDoubleClickReturnValue (true, d.def);
    auto& ref = *k;
    knobs[param] = std::move (k);
    return ref;
}

void VacLeadContent::box (ComboBox& b, int param, std::unique_ptr<AudioProcessorValueTreeState::ComboBoxAttachment>& att)
{
    b.addItemList (StringArray::fromTokens (paramDefs()[param].choices, "|", ""), 1);
    addAndMakeVisible (b);
    att = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, paramDefs()[param].id, b);
}

void VacLeadContent::row (std::initializer_list<int> params, Rectangle<int> area)
{
    const int n = (int) params.size();
    int i = 0;
    for (int p : params)
    {
        auto cell = area.withWidth (area.getWidth() / n).withX (area.getX() + area.getWidth() * i / n);
        knobs[p]->slider.setBounds (cell.withTrimmedTop (15));
        ++i;
    }
}

void VacLeadContent::resized()
{
    panels.clear();
    auto panel = [this] (const String& title, Rectangle<int> b) { panels.push_back ({ title, b }); return b.reduced (8).withTrimmedTop (20); };

    // header
    prevButton.setBounds (300, 15, 28, 28);
    presetButton.setBounds (332, 15, 250, 28);
    nextButton.setBounds (586, 15, 28, 28);
    saveButton.setBounds (622, 15, 62, 28);
    scope.setBounds (700, 9, 230, 40);
    voicesLabel.setBounds (700, 9, 225, 16);
    themeBox.setBounds (946, 15, 160, 28);

    // row A
    {
        auto a = panel ("OSCILLATOR STACK", { 12, 66, 548, 200 });
        row ({ Voices, Detune, Spread, PwmMix, Width }, a.removeFromTop (a.getHeight() / 2));
        auto b = a;
        row ({ PwmDepth, PwmRate, Sub }, b.removeFromLeft (b.getWidth() * 3 / 5));
        octaveBox.setBounds (b.getX() + 20, b.getY() + 28, b.getWidth() - 40, 26);
    }
    {
        auto a = panel ("PITCH DIVE + FALL", { 570, 66, 538, 200 });
        pitchView.setBounds (a.removeFromLeft (232).withTrimmedBottom (2));
        a.removeFromLeft (6);
        row ({ Dive, DiveTime, DiveCurve }, a.removeFromTop (a.getHeight() / 2));
        row ({ Fall, FallTime }, a.withTrimmedRight (a.getWidth() / 3));
    }
    // row B
    row ({ Noise, SweepFrom, SweepTo, SweepTime, NoiseQ }, panel ("NOISE SWEEP", { 12, 276, 440, 136 }));
    row ({ Cutoff, Reso, FEnvAmt, KeyTrack, FAttack, FDecay, FSustain, FRelease }, panel ("FILTER", { 462, 276, 646, 136 }));
    // row C
    row ({ Attack, Decay, Sustain, Release, VelAmt }, panel ("AMP", { 12, 422, 380, 136 }));
    {
        auto a = panel ("VOICING", { 402, 422, 330, 136 });
        modeBox.setBounds (402 + 330 - 118, 427, 108, 22);
        row ({ Glide, BendRange, Vibrato, VibRate }, a);
    }
    row ({ Drive, ChorusMix, ChorusRate, ChorusDepth, Output }, panel ("OUTPUT", { 742, 422, 366, 136 }));

    keyboard.setBounds (12, 570, W - 24, 138);
    background = {};
}

void VacLeadContent::paint (Graphics& g)
{
    const auto& t = theme();
    if (background.isNull() || background.getWidth() != getWidth())
    {
        background = Image (Image::ARGB, jmax (1, getWidth()), jmax (1, getHeight()), true);
        Graphics bg (background);
        lnf.paintBackdrop (bg, getWidth(), getHeight());
    }
    g.drawImageAt (background, 0, 0);

    // logo
    g.setColour (t.accent);
    g.setFont (VacLookAndFeel::font (30.0f, true).withExtraKerningFactor (0.08f));
    g.drawText ("VAC LEAD", 20, 8, 260, 34, Justification::centredLeft);
    g.setColour (t.textDim.brighter (t.texture == 1 ? 1.5f : 0.0f));
    g.setFont (VacLookAndFeel::font (11.0f, true).withExtraKerningFactor (0.15f));
    g.drawText ("90s RAVE LEAD SYNTH", 22, 40, 260, 14, Justification::centredLeft);

    for (const auto& p : panels)
    {
        auto r = p.bounds.toFloat();
        g.setColour (Colours::black.withAlpha (0.25f)); g.fillRoundedRectangle (r.translated (0, 2), t.corner);
        g.setColour (t.panel); g.fillRoundedRectangle (r, t.corner);
        g.setColour (t.panelEdge); g.drawRoundedRectangle (r.reduced (0.5f), t.corner, 1.0f);
        g.setColour (t.accent);
        g.setFont (VacLookAndFeel::font (12.0f, true).withExtraKerningFactor (0.12f));
        g.drawText (p.title, r.reduced (10, 6).withHeight (16).toNearestInt(), Justification::centredLeft);
    }

    g.setFont (VacLookAndFeel::font (11.5f, true));
    g.setColour (t.text);
    for (const auto& [p, k] : knobs)
    {
        const auto b = k->slider.getBounds();
        g.drawText (k->label.toUpperCase(), b.getX(), b.getY() - 15, b.getWidth(), 14, Justification::centred);
    }
    g.setColour (t.textDim);
    g.drawText ("OCTAVE", octaveBox.getBounds().translated (0, -17).withHeight (14), Justification::centred);
}

void VacLeadContent::applyTheme (int index)
{
    index = jlimit (0, (int) themes().size() - 1, index);
    proc.themeIndex = index;
    lnf.setTheme (themes()[(size_t) index]);
    voicesLabel.setColour (Label::textColourId, theme().screenLine.withAlpha (0.7f));
    voicesLabel.setFont (VacLookAndFeel::font (10.0f, true));
    for (auto& [p, k] : knobs)
    {   // text boxes already exist, so recolour them
        k->slider.setColour (Slider::textBoxTextColourId, theme().textDim);
        k->slider.lookAndFeelChanged();
    }
    background = {};
    keyboard.setColour (MidiKeyboardComponent::whiteNoteColourId, Colour (0xfff4f1ea));
    keyboard.setColour (MidiKeyboardComponent::blackNoteColourId, Colour (0xff141414));
    keyboard.setColour (MidiKeyboardComponent::keySeparatorLineColourId, Colour (0x40000000));
    sendLookAndFeelChange();
    repaint();
}

void VacLeadContent::showPresetMenu()
{
    PopupMenu menu;
    const auto& list = factoryPresets();
    std::map<std::string, PopupMenu> cats;
    std::vector<std::string> order;
    for (int i = 0; i < (int) list.size(); ++i)
    {
        const auto& c = list[(size_t) i].category;
        if (cats.find (c) == cats.end()) order.push_back (c);
        cats[c].addItem (i + 1, list[(size_t) i].name, true, proc.getCurrentProgram() == i && proc.getPresetName() == String (list[(size_t) i].name));
    }
    for (const auto& c : order) menu.addSubMenu (c, cats[c]);
    const auto users = proc.userPresets();
    if (! users.isEmpty())
    {
        menu.addSectionHeader ("User");
        for (int i = 0; i < users.size(); ++i) menu.addItem (1000 + i, users[i].getFileNameWithoutExtension());
    }
    menu.addSeparator();
    menu.addItem (999, "Open preset folder");
    menu.showMenuAsync (PopupMenu::Options().withTargetComponent (presetButton), [this, users] (int r)
    {
        if (r <= 0) return;
        if (r == 999) { VacLeadProcessor::userPresetFolder().createDirectory(); VacLeadProcessor::userPresetFolder().startAsProcess(); return; }
        if (r >= 1000) proc.loadUserPreset (users[r - 1000]);
        else proc.loadFactoryPreset (r - 1);
        refreshNow();
    });
}

void VacLeadContent::savePresetDialog()
{
    saveWindow = std::make_unique<AlertWindow> ("Save preset", "Name your sound:", MessageBoxIconType::NoIcon);
    saveWindow->addTextEditor ("name", proc.getPresetName());
    saveWindow->addButton ("Save", 1, KeyPress (KeyPress::returnKey));
    saveWindow->addButton ("Cancel", 0, KeyPress (KeyPress::escapeKey));
    saveWindow->enterModalState (true, ModalCallbackFunction::create ([this] (int r)
    {
        if (r == 1 && saveWindow != nullptr) proc.saveUserPreset (saveWindow->getTextEditorContents ("name"));
        saveWindow.reset();
        refreshNow();
    }));
}

void VacLeadContent::timerCallback()
{
    if (proc.getPresetName() != shownPreset)
    {
        shownPreset = proc.getPresetName();
        presetButton.setButtonText (shownPreset);
    }
    const auto& e = proc.getEngine();
    voicesLabel.setText (String (e.activeVoices()) + (e.activeVoices() == 1 ? " VOICE" : " VOICES"), dontSendNotification);
    pitchView.shownDive = e.lastDive();
    pitchView.repaint();
    scope.repaint();
}

// ---------------------------------------------------------------- editor
VacLeadEditor::VacLeadEditor (VacLeadProcessor& p)
    : AudioProcessorEditor (p), proc (p), content (p)
{
    addAndMakeVisible (content);
    setResizable (true, true);
    setResizeLimits (VacLeadContent::W / 2, VacLeadContent::H / 2, VacLeadContent::W * 2, VacLeadContent::H * 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) VacLeadContent::W / VacLeadContent::H);
    const float s = jlimit (0.5f, 2.0f, proc.uiScale);
    setSize (roundToInt (VacLeadContent::W * s), roundToInt (VacLeadContent::H * s));
}

void VacLeadEditor::resized()
{
    const float s = (float) getWidth() / (float) VacLeadContent::W;
    proc.uiScale = s;
    content.setTransform (AffineTransform::scale (s));
    content.setBounds (0, 0, VacLeadContent::W, VacLeadContent::H);
}
} // namespace vl
