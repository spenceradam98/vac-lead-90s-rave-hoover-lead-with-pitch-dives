#include "Themes.h"

using namespace juce;

namespace vl
{
const std::vector<Theme>& themes()
{
    static const std::vector<Theme> list = []
    {
        std::vector<Theme> v;
        Theme t;

        // Warehouse: black concrete, green laser beams, LED-ring knobs
        t = {};
        t.name = "Warehouse";
        t.bgTop = Colour (0xff0c0f10); t.bgBottom = Colour (0xff050607);
        t.panel = Colour (0xe0131a1b); t.panelEdge = Colour (0xff1f3a30);
        t.text = Colour (0xffd8f5e6); t.textDim = Colour (0xff6f8f80);
        t.accent = Colour (0xff35ff8a); t.accent2 = Colour (0xff2ec7ff);
        t.knobFace = Colour (0xff1a2224); t.knobRim = Colour (0xff2b3a3c); t.track = Colour (0xff22302f);
        t.screenBg = Colour (0xff040807); t.screenLine = Colour (0xff35ff8a); t.screenGrid = Colour (0xff12261d);
        t.knobStyle = 0; t.texture = 0; t.corner = 4.0f;
        v.push_back (t);

        // Acid: yellow and black checker, smiley-disc knobs
        t = {};
        t.name = "Acid";
        t.bgTop = Colour (0xff1b1b1b); t.bgBottom = Colour (0xff101010);
        t.panel = Colour (0xfff7d417); t.panelEdge = Colour (0xff111111);
        t.text = Colour (0xff111111); t.textDim = Colour (0xff5c4f05);
        t.accent = Colour (0xff111111); t.accent2 = Colour (0xffe8341c);
        t.knobFace = Colour (0xffffe24a); t.knobRim = Colour (0xff111111); t.track = Colour (0x40000000);
        t.screenBg = Colour (0xff111111); t.screenLine = Colour (0xfff7d417); t.screenGrid = Colour (0xff3a3410);
        t.knobStyle = 1; t.texture = 1; t.corner = 10.0f;
        v.push_back (t);

        // Chrome Rig: brushed 1U rack metal, chrome caps, amber display
        t = {};
        t.name = "Chrome Rig";
        t.bgTop = Colour (0xffb7bcc2); t.bgBottom = Colour (0xff8d939a);
        t.panel = Colour (0xffd3d7dc); t.panelEdge = Colour (0xff5d636a);
        t.text = Colour (0xff1b1e22); t.textDim = Colour (0xff4f565e);
        t.accent = Colour (0xffff8a1c); t.accent2 = Colour (0xff2259c9);
        t.knobFace = Colour (0xffe9ecef); t.knobRim = Colour (0xff6d737a); t.track = Colour (0x35000000);
        t.screenBg = Colour (0xff1c1206); t.screenLine = Colour (0xffffa53a); t.screenGrid = Colour (0xff3a2610);
        t.knobStyle = 2; t.texture = 2; t.corner = 3.0f;
        v.push_back (t);

        // Flyer: day-glo rave flyer, purple to pink, halftone dots, bold arcs
        t = {};
        t.name = "Flyer";
        t.bgTop = Colour (0xff3a0f6b); t.bgBottom = Colour (0xffc2186b);
        t.panel = Colour (0xd8170a2e); t.panelEdge = Colour (0xff00f0ff).withAlpha (0.6f);
        t.text = Colour (0xfffff4ff); t.textDim = Colour (0xffd5a6e8);
        t.accent = Colour (0xff00f0ff); t.accent2 = Colour (0xffffee00);
        t.knobFace = Colour (0xff250f45); t.knobRim = Colour (0xff4b2a7a); t.track = Colour (0xff3a1f63);
        t.screenBg = Colour (0xff12052a); t.screenLine = Colour (0xffffee00); t.screenGrid = Colour (0xff2d1652);
        t.knobStyle = 3; t.texture = 3; t.corner = 14.0f;
        v.push_back (t);
        return v;
    }();
    return list;
}

VacLookAndFeel::VacLookAndFeel() { setTheme (themes()[0]); }

Font VacLookAndFeel::font (float height, bool bold)
{
    return Font (FontOptions (Font::getDefaultSansSerifFontName(), height, bold ? Font::bold : Font::plain));
}

void VacLookAndFeel::setTheme (const Theme& th)
{
    t = th;
    setColour (Slider::textBoxTextColourId, t.text);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    setColour (Slider::textBoxHighlightColourId, t.accent.withAlpha (0.4f));
    setColour (Label::textColourId, t.text);
    setColour (TextButton::textColourOffId, t.text);
    setColour (TextButton::textColourOnId, t.text);
    setColour (TextButton::buttonColourId, t.knobFace);
    setColour (ComboBox::textColourId, t.text);
    setColour (ComboBox::arrowColourId, t.accent);
    setColour (ComboBox::backgroundColourId, t.knobFace);
    setColour (ComboBox::outlineColourId, t.panelEdge);
    setColour (PopupMenu::backgroundColourId, t.bgTop.interpolatedWith (t.panel, 0.3f).withAlpha (1.0f));
    setColour (PopupMenu::textColourId, t.bgTop.getPerceivedBrightness() > 0.5f ? Colours::black : Colours::white);
    setColour (PopupMenu::highlightedBackgroundColourId, t.accent2);
    setColour (PopupMenu::highlightedTextColourId, Colours::white);
    setColour (PopupMenu::headerTextColourId, t.accent2);
    setColour (TextEditor::backgroundColourId, t.knobFace);
    setColour (TextEditor::textColourId, t.text);
    setColour (TextEditor::outlineColourId, t.panelEdge);
    setColour (AlertWindow::backgroundColourId, t.bgTop.withAlpha (1.0f));
    setColour (AlertWindow::textColourId, t.bgTop.getPerceivedBrightness() > 0.5f ? Colours::black : Colours::white);
    setColour (TooltipWindow::backgroundColourId, Colour (0xf0101010));
    setColour (TooltipWindow::textColourId, Colours::white);
    setColour (MidiKeyboardComponent::keyDownOverlayColourId, t.accent.withAlpha (0.7f));
    setColour (MidiKeyboardComponent::mouseOverKeyOverlayColourId, t.accent.withAlpha (0.3f));
    setColour (MidiKeyboardComponent::shadowColourId, Colours::black.withAlpha (0.25f));
    setColour (MidiKeyboardComponent::upDownButtonBackgroundColourId, t.knobFace);
    setColour (MidiKeyboardComponent::upDownButtonArrowColourId, t.accent);
}

Label* VacLookAndFeel::createSliderTextBox (Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (font (11.5f));
    l->setColour (Label::outlineColourId, Colours::transparentBlack);
    l->setColour (Label::backgroundColourId, Colours::transparentBlack);
    l->setColour (Label::textColourId, t.textDim);
    return l;
}

void VacLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float start, float end, Slider& s)
{
    const float size = (float) jmin (w, h) - 4.0f;
    const auto c = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).getCentre();
    const float r = size * 0.5f;
    const float ang = start + pos * (end - start);
    const bool bip = s.getMinimum() < 0 && s.getMaximum() > 0;
    const float zeroAng = bip ? start + (float) s.valueToProportionOfLength (0.0) * (end - start) : start;
    auto arc = [&] (float radius, float a0, float a1, float thick, Colour col)
    {
        Path p; p.addCentredArc (c.x, c.y, radius, radius, 0, a0, a1, true);
        g.setColour (col); g.strokePath (p, PathStrokeType (thick, PathStrokeType::curved, PathStrokeType::rounded));
    };
    auto pointer = [&] (float r0, float r1, float thick, Colour col)
    {
        const Point<float> a (c.x + r0 * std::sin (ang), c.y - r0 * std::cos (ang)), b (c.x + r1 * std::sin (ang), c.y - r1 * std::cos (ang));
        g.setColour (col); g.drawLine ({ a, b }, thick);
    };

    switch (t.knobStyle)
    {
        case 0:   // LED ring: dots around a dark knob
        {
            const int dots = 21;
            for (int i = 0; i < dots; ++i)
            {
                const float p = (float) i / (float) (dots - 1);
                const float a = start + p * (end - start);
                const bool lit = bip ? (a >= jmin (zeroAng, ang) - 0.01f && a <= jmax (zeroAng, ang) + 0.01f) : p <= pos + 0.001f;
                const Point<float> d (c.x + (r - 2) * std::sin (a), c.y - (r - 2) * std::cos (a));
                g.setColour (lit ? t.accent : t.track);
                g.fillEllipse (Rectangle<float> (3.6f, 3.6f).withCentre (d));
                if (lit) { g.setColour (t.accent.withAlpha (0.25f)); g.fillEllipse (Rectangle<float> (8.0f, 8.0f).withCentre (d)); }
            }
            const float kr = r * 0.66f;
            g.setGradientFill (ColourGradient (t.knobRim, c.x, c.y - kr, t.knobFace, c.x, c.y + kr, false));
            g.fillEllipse (Rectangle<float> (kr * 2, kr * 2).withCentre (c));
            pointer (kr * 0.3f, kr * 0.9f, 2.2f, t.text);
            break;
        }
        case 1:   // smiley disc: yellow face, the pointer is the mouth's corner
        {
            arc (r - 1.5f, start, end, 3.0f, t.track);
            arc (r - 1.5f, zeroAng, ang, 3.0f, t.accent2);
            const float kr = r * 0.74f;
            g.setColour (Colours::black.withAlpha (0.35f)); g.fillEllipse (Rectangle<float> (kr * 2, kr * 2).withCentre (c.translated (1.5f, 2.0f)));
            g.setColour (t.knobFace); g.fillEllipse (Rectangle<float> (kr * 2, kr * 2).withCentre (c));
            g.setColour (t.knobRim); g.drawEllipse (Rectangle<float> (kr * 2, kr * 2).withCentre (c), 1.8f);
            // the face turns with the value
            auto rot = AffineTransform::rotation (ang, c.x, c.y);
            g.fillEllipse (Rectangle<float> (kr * 0.2f, kr * 0.3f).withCentre (c.translated (-kr * 0.3f, -kr * 0.25f)).transformedBy (rot));
            g.fillEllipse (Rectangle<float> (kr * 0.2f, kr * 0.3f).withCentre (c.translated (kr * 0.3f, -kr * 0.25f)).transformedBy (rot));
            Path smile; smile.addCentredArc (c.x, c.y, kr * 0.52f, kr * 0.52f, 0, MathConstants<float>::pi * 0.62f, MathConstants<float>::pi * 1.38f, true);
            g.strokePath (smile, PathStrokeType (2.0f, PathStrokeType::curved, PathStrokeType::rounded), rot);
            break;
        }
        case 2:   // chrome cap with a knurled rim and an amber notch
        {
            arc (r - 1.0f, start, end, 2.0f, t.track);
            arc (r - 1.0f, zeroAng, ang, 2.0f, t.accent);
            const float kr = r * 0.8f;
            g.setColour (Colours::black.withAlpha (0.3f)); g.fillEllipse (Rectangle<float> (kr * 2, kr * 2).withCentre (c.translated (0, 2)));
            ColourGradient cg (Colours::white, c.x - kr, c.y - kr, t.knobRim, c.x + kr, c.y + kr, false);
            cg.addColour (0.45, t.knobFace); cg.addColour (0.55, t.knobRim.brighter (0.5f));
            g.setGradientFill (cg); g.fillEllipse (Rectangle<float> (kr * 2, kr * 2).withCentre (c));
            g.setColour (t.knobRim.darker (0.4f));
            for (int i = 0; i < 36; ++i)
            {
                const float a = ang + (float) i * MathConstants<float>::twoPi / 36.0f;
                g.drawLine (c.x + kr * 0.86f * std::sin (a), c.y - kr * 0.86f * std::cos (a), c.x + kr * std::sin (a), c.y - kr * std::cos (a), 0.8f);
            }
            const float ir = kr * 0.72f;
            g.setGradientFill (ColourGradient (t.knobFace, c.x, c.y - ir, t.knobRim.brighter (0.3f), c.x, c.y + ir, false));
            g.fillEllipse (Rectangle<float> (ir * 2, ir * 2).withCentre (c));
            pointer (ir * 0.35f, ir * 0.95f, 2.6f, t.accent);
            break;
        }
        case 3:   // flyer: a fat arc, a dot pointer
        default:
        {
            arc (r - 3.0f, start, end, 6.0f, t.track);
            arc (r - 3.0f, zeroAng, ang, 6.0f, t.accent);
            const float kr = r * 0.58f;
            g.setColour (t.knobFace); g.fillEllipse (Rectangle<float> (kr * 2, kr * 2).withCentre (c));
            const Point<float> d (c.x + kr * 0.62f * std::sin (ang), c.y - kr * 0.62f * std::cos (ang));
            g.setColour (t.accent2); g.fillEllipse (Rectangle<float> (5.5f, 5.5f).withCentre (d));
            break;
        }
    }
}

void VacLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = b.getToggleState();
    auto fill = on ? t.accent2 : t.knobFace;
    if (down) fill = fill.darker (0.2f); else if (highlighted) fill = fill.brighter (0.12f);
    g.setColour (fill); g.fillRoundedRectangle (r, jmin (t.corner, r.getHeight() * 0.5f));
    g.setColour (t.panelEdge); g.drawRoundedRectangle (r, jmin (t.corner, r.getHeight() * 0.5f), 1.0f);
}

void VacLookAndFeel::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox&)
{
    auto r = Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (t.knobFace); g.fillRoundedRectangle (r, jmin (t.corner, r.getHeight() * 0.5f));
    g.setColour (t.panelEdge); g.drawRoundedRectangle (r, jmin (t.corner, r.getHeight() * 0.5f), 1.0f);
    Path arrow;
    const float ax = (float) w - 14.0f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3);
    g.setColour (t.accent); g.fillPath (arrow);
}

Font VacLookAndFeel::getComboBoxFont (ComboBox&) { return font (13.0f, true); }
Font VacLookAndFeel::getTextButtonFont (TextButton&, int h) { return font (jmin (14.0f, (float) h * 0.55f), true); }
Font VacLookAndFeel::getPopupMenuFont() { return font (14.0f); }
Font VacLookAndFeel::getLabelFont (Label& l) { return l.getFont(); }

void VacLookAndFeel::paintBackdrop (Graphics& g, int w, int h) const
{
    g.setGradientFill (ColourGradient (t.bgTop, 0, 0, t.bgBottom, 0, (float) h, false));
    g.fillAll();
    Random rng (7);
    switch (t.texture)
    {
        case 0:   // laser beams fanning out from the top corner, plus haze
            for (int i = 0; i < 18; ++i)
            {
                const float a = 0.25f + 1.1f * (float) i / 18.0f;
                g.setColour ((i % 3 == 0 ? t.accent2 : t.accent).withAlpha (0.05f + 0.04f * rng.nextFloat()));
                g.drawLine ((float) w * 0.92f, -10.0f, (float) w * 0.92f - std::cos (a) * (float) w * 1.4f, std::sin (a) * (float) w * 1.4f, 1.3f);
            }
            for (int i = 0; i < 400; ++i)
            {
                g.setColour (Colours::white.withAlpha (0.015f + 0.02f * rng.nextFloat()));
                g.fillEllipse (rng.nextFloat() * (float) w, rng.nextFloat() * (float) h, 1.5f, 1.5f);
            }
            break;
        case 1:   // checker strip along the top and bottom
        {
            const int sq = 14;
            for (int row : { 0, 1 })
                for (int x = 0; x < w; x += sq)
                    for (int yy : { row * sq, h - (2 - row) * sq })
                        if (((x / sq) + row) % 2 == 0) { g.setColour (Colour (0xfff7d417)); g.fillRect (x, yy, sq, sq); }
            break;
        }
        case 2:   // brushed metal grain and rack screws
            for (int y = 0; y < h; y += 2)
            {
                g.setColour ((rng.nextBool() ? Colours::white : Colours::black).withAlpha (0.025f + 0.03f * rng.nextFloat()));
                g.drawHorizontalLine (y, 0, (float) w);
            }
            for (auto p : { Point<float> (14, 14), Point<float> ((float) w - 14, 14), Point<float> (14, (float) h - 14), Point<float> ((float) w - 14, (float) h - 14) })
            {
                g.setColour (Colour (0xff6d737a)); g.fillEllipse (Rectangle<float> (12, 12).withCentre (p));
                g.setColour (Colour (0xff2e3236)); g.drawLine (p.x - 4, p.y, p.x + 4, p.y, 1.6f);
            }
            break;
        case 3:   // halftone dots, bigger towards the bottom right
        default:
            for (int y = 0; y < h; y += 12)
                for (int x = 0; x < w; x += 12)
                {
                    const float s = 1.0f + 4.5f * ((float) x / (float) w * 0.5f + (float) y / (float) h * 0.5f);
                    g.setColour (Colours::white.withAlpha (0.05f));
                    g.fillEllipse ((float) x + (y / 12 % 2) * 6.0f, (float) y, s, s);
                }
            break;
    }
}
} // namespace vl
