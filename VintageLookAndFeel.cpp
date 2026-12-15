#include "VintageLookAndFeel.h"
#include "BinaryData.h"

namespace spaze
{
using namespace juce;

// ===========================================================================
// Tipografies incrustades
// ===========================================================================
static Typeface::Ptr loadTypeface (const char* data, int size)
{
    return Typeface::createSystemTypefaceFor (data, (size_t) size);
}

Font Fonts::label (float h)
{
    static auto tf = loadTypeface (SpazeAssets::KronaOneRegular_ttf, SpazeAssets::KronaOneRegular_ttfSize);
    return Font (FontOptions (tf).withHeight (h * 0.6f));
}

Font Fonts::logo (float h)
{
    static auto tf = loadTypeface (SpazeAssets::MichromaRegular_ttf, SpazeAssets::MichromaRegular_ttfSize);
    return Font (FontOptions (tf).withHeight (h));
}

Font Fonts::mono (float h)
{
    static auto tf = loadTypeface (SpazeAssets::ShareTechMonoRegular_ttf, SpazeAssets::ShareTechMonoRegular_ttfSize);
    return Font (FontOptions (tf).withHeight (h));
}

Font Fonts::lcd (float h)
{
    static auto tf = loadTypeface (SpazeAssets::DSEG14ClassicItalic_ttf, SpazeAssets::DSEG14ClassicItalic_ttfSize);
    return Font (FontOptions (tf).withHeight (h));
}

// ===========================================================================
VintageLookAndFeel::VintageLookAndFeel()
{
    setColour (PopupMenu::backgroundColourId, Colours::bakelite);
    setColour (PopupMenu::textColourId, Colours::face);
    setColour (PopupMenu::highlightedBackgroundColourId, Colours::delay);
    setColour (PopupMenu::highlightedTextColourId, Colours::face);
    setColour (ComboBox::textColourId, Colours::face);
    setColour (ComboBox::arrowColourId, Colours::face);
    setColour (Label::textColourId, Colours::ink);
    setColour (TooltipWindow::backgroundColourId, Colours::bakelite);
    setColour (TooltipWindow::textColourId, Colours::face);
}

void VintageLookAndFeel::drawScrew (Graphics& g, Point<float> c, float r, float angle)
{
    ColourGradient grad (Colour (0xfff4f1ea), c.x - r * 0.6f, c.y - r * 0.6f,
                         Colour (0xff7d7466), c.x + r, c.y + r, true);
    g.setColour (Colour (0x55000000));
    g.fillEllipse (c.x - r + 0.8f, c.y - r + 1.2f, r * 2, r * 2);
    g.setGradientFill (grad);
    g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2);
    g.setColour (Colour (0xff4a4238));
    const auto d = Point<float> (std::cos (angle), std::sin (angle)) * (r * 0.75f);
    g.drawLine (c.x - d.x, c.y - d.y, c.x + d.x, c.y + d.y, r * 0.28f);
}

void VintageLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                                           float startAngle, float endAngle, Slider& slider)
{
    const auto accent = slider.findColour (Slider::rotarySliderFillColourId);
    const float r = (float) jmin (w, h) * 0.5f - 2.0f;
    const Point<float> c ((float) x + (float) w * 0.5f, (float) y + (float) h * 0.5f);
    const float angle = startAngle + pos * (endAngle - startAngle);
    const bool enabled = slider.isEnabled();

    // --- Escala impresa a la placa
    const int ticks = 11;
    for (int i = 0; i < ticks; ++i)
    {
        const float a = startAngle + (float) i / (float) (ticks - 1) * (endAngle - startAngle);
        const bool major = (i % 5 == 0);
        const float r1 = r * (major ? 0.84f : 0.88f), r2 = r * 0.99f;
        g.setColour (Colours::ink.withAlpha (major ? 0.85f : 0.55f));
        g.drawLine (c.x + r1 * std::sin (a), c.y - r1 * std::cos (a),
                    c.x + r2 * std::sin (a), c.y - r2 * std::cos (a), major ? 1.6f : 1.0f);
    }

    // Arc de valor (discret, color del mòdul)
    {
        Path arc;
        arc.addCentredArc (c.x, c.y, r * 0.78f, r * 0.78f, 0.0f, startAngle, angle, true);
        g.setColour (accent.withAlpha (enabled ? 0.9f : 0.25f));
        g.strokePath (arc, PathStrokeType (r * 0.055f, PathStrokeType::curved, PathStrokeType::rounded));
    }

    // --- Cos del knob de baquelita amb vora estriada
    const float rk = r * 0.68f;
    g.setColour (Colour (0x66000000));
    g.fillEllipse (c.x - rk + r * 0.04f, c.y - rk + r * 0.09f, rk * 2.0f, rk * 2.0f);

    ColourGradient body (Colour (0xff4a3527), c.x - rk * 0.5f, c.y - rk * 0.7f,
                         Colour (0xff120b07), c.x + rk * 0.6f, c.y + rk, true);
    g.setGradientFill (body);
    g.fillEllipse (c.x - rk, c.y - rk, rk * 2.0f, rk * 2.0f);

    const int knurls = 40;
    for (int i = 0; i < knurls; ++i)
    {
        const float a = angle + (float) i * MathConstants<float>::twoPi / (float) knurls;
        const float lit = 0.5f + 0.5f * std::cos (a + 0.8f);
        g.setColour (Colour (0xffb59a80).withAlpha (0.08f + 0.22f * lit));
        g.drawLine (c.x + rk * 0.84f * std::sin (a), c.y - rk * 0.84f * std::cos (a),
                    c.x + rk * 0.99f * std::sin (a), c.y - rk * 0.99f * std::cos (a), 1.1f);
    }

    // --- Tapa metàl·lica
    const float rc = rk * 0.74f;
    ColourGradient cap (Colour (0xfff6f2ea), c.x - rc * 0.7f, c.y - rc * 0.8f,
                        Colour (0xff8a8174), c.x + rc * 0.8f, c.y + rc * 0.9f, false);
    cap.addColour (0.55, Colour (0xffc9c2b5));
    g.setGradientFill (cap);
    g.fillEllipse (c.x - rc, c.y - rc, rc * 2.0f, rc * 2.0f);
    for (int i = 1; i < 6; ++i)
    {
        const float rr = rc * (float) i / 6.0f;
        g.setColour (Colour (0x10000000));
        g.drawEllipse (c.x - rr, c.y - rr, rr * 2.0f, rr * 2.0f, 0.6f);
    }
    g.setColour (Colour (0x40000000));
    g.drawEllipse (c.x - rc, c.y - rc, rc * 2.0f, rc * 2.0f, 1.0f);

    // --- Indicador
    const float sx = std::sin (angle), cy = -std::cos (angle);
    g.setColour (enabled ? accent.darker (0.15f) : Colours::inkSoft);
    g.drawLine (c.x + sx * rc * 0.2f, c.y + cy * rc * 0.2f, c.x + sx * rk * 0.95f, c.y + cy * rk * 0.95f, jmax (2.0f, r * 0.07f));
    g.setColour (Colours::face);
    g.fillEllipse (c.x + sx * rk * 0.86f - 1.5f, c.y + cy * rk * 0.86f - 1.5f, 3.0f, 3.0f);
}

void VintageLookAndFeel::drawToggleButton (Graphics& g, ToggleButton& b, bool highlighted, bool)
{
    const auto accent = b.findColour (ToggleButton::tickColourId);
    if ((bool) b.getProperties()["chain"])
    {
        // Botó rodó amb una cadena: unida = enllaçat, trencada = independent
        const bool on = b.getToggleState();
        auto r = b.getLocalBounds().toFloat().reduced (1.5f);
        const float d = jmin (r.getWidth(), r.getHeight());
        auto circle = Rectangle<float> (d, d).withCentre (r.getCentre());
        if (on)
        {
            g.setColour (accent);
            g.fillEllipse (circle);
        }
        else
        {
            g.setColour (Colours::ink.withAlpha (highlighted ? 0.08f : 0.0f));
            g.fillEllipse (circle);
            g.setColour (Colours::ink.withAlpha (0.45f));
            g.drawEllipse (circle.reduced (0.6f), 1.2f);
        }

        const auto c = circle.getCentre();
        const float lw = d * 0.34f, lh = d * 0.2f, gap = on ? 0.0f : d * 0.07f;
        Path chain;
        chain.addRoundedRectangle (c.x - lw + d * 0.06f - gap, c.y - lh * 0.5f, lw, lh, lh * 0.5f);
        chain.addRoundedRectangle (c.x - d * 0.06f + gap, c.y - lh * 0.5f, lw, lh, lh * 0.5f);
        chain.applyTransform (AffineTransform::rotation (-MathConstants<float>::pi * 0.25f, c.x, c.y));
        g.setColour (on ? Colours::face : Colours::ink.withAlpha (0.7f));
        g.strokePath (chain, PathStrokeType (jmax (1.4f, d * 0.065f)));
        return;
    }

    if ((bool) b.getProperties()["flat"])
    {
        // Mateix estil que els selectors (ROOM/HALL/PLATE): caixa fosca plana, ple de color quan està actiu
        const bool on = b.getToggleState();
        auto r = b.getLocalBounds().toFloat().reduced (1.0f);
        g.setColour (Colours::bakelite);
        g.fillRoundedRectangle (r, 4.0f);
        if (on)
        {
            g.setColour (accent);
            g.fillRoundedRectangle (r.reduced (2.0f), 3.0f);
        }
        else if (highlighted)
        {
            g.setColour (Colours::face.withAlpha (0.06f));
            g.fillRoundedRectangle (r.reduced (2.0f), 3.0f);
        }
        g.setColour (on ? Colours::face : Colours::face.withAlpha (0.5f));
        g.setFont (Fonts::label (jmin (r.getHeight() * 0.62f, 18.0f)));
        g.drawText (b.getButtonText().toUpperCase(), r, Justification::centred, false);
        return;
    }

    if ((bool) b.getProperties()["pill"])
    {
        // Botó píndola pla: contorn quan està apagat, ple del color del mòdul quan està encès
        const bool on = b.getToggleState();
        auto r = b.getLocalBounds().toFloat().reduced (1.0f);
        const float rad = r.getHeight() * 0.5f;
        if (on)
        {
            g.setColour (accent);
            g.fillRoundedRectangle (r, rad);
        }
        else
        {
            g.setColour (Colours::ink.withAlpha (highlighted ? 0.08f : 0.0f));
            g.fillRoundedRectangle (r, rad);
            g.setColour (Colours::ink.withAlpha (0.45f));
            g.drawRoundedRectangle (r.reduced (0.5f), rad, 1.2f);
        }
        // Indicador
        const float d = r.getHeight() * 0.3f;
        auto dot = Rectangle<float> (d, d).withCentre ({ r.getX() + rad + 2.0f, r.getCentreY() });
        if (on)
        {
            g.setColour (Colours::face.withAlpha (0.35f));
            g.fillEllipse (dot.expanded (2.5f));
            g.setColour (Colours::face);
            g.fillEllipse (dot);
        }
        else
        {
            g.setColour (Colours::ink.withAlpha (0.5f));
            g.drawEllipse (dot, 1.2f);
        }
        g.setColour (on ? Colours::face : Colours::ink.withAlpha (0.8f));
        g.setFont (Fonts::label (r.getHeight() * 0.62f));
        g.drawText (b.getButtonText().toUpperCase(), r.withTrimmedLeft (rad + d + 2.0f).withTrimmedRight (rad * 0.6f),
                    Justification::centred, false);
        return;
    }
    auto bounds = b.getLocalBounds().toFloat();
    const float lampD = jmin (bounds.getHeight() - 4.0f, 18.0f);
    const auto lamp = Rectangle<float> (lampD, lampD).withCentre ({ bounds.getX() + lampD * 0.5f + 2.0f, bounds.getCentreY() });
    const bool on = b.getToggleState();

    // Bisell cromat
    ColourGradient bezel (Colour (0xfff2eee6), lamp.getX(), lamp.getY(), Colour (0xff6e665a), lamp.getRight(), lamp.getBottom(), false);
    g.setGradientFill (bezel);
    g.fillEllipse (lamp.expanded (2.5f));

    // Vidre
    if (on)
    {
        g.setColour (accent.withAlpha (0.35f));
        g.fillEllipse (lamp.expanded (6.0f));
        ColourGradient glass (accent.brighter (0.9f), lamp.getCentreX() - lampD * 0.2f, lamp.getCentreY() - lampD * 0.25f,
                              accent.darker (0.2f), lamp.getRight(), lamp.getBottom(), true);
        g.setGradientFill (glass);
    }
    else
    {
        ColourGradient glass (accent.darker (1.2f).withSaturation (0.4f), lamp.getCentreX(), lamp.getCentreY(),
                              Colour (0xff1a120c), lamp.getRight(), lamp.getBottom(), true);
        g.setGradientFill (glass);
    }
    g.fillEllipse (lamp);
    g.setColour (Colours::face.withAlpha (on ? 0.8f : 0.25f));
    g.fillEllipse (lamp.getX() + lampD * 0.25f, lamp.getY() + lampD * 0.18f, lampD * 0.28f, lampD * 0.2f);

    // Rètol
    g.setColour (Colours::ink.withAlpha (highlighted ? 1.0f : 0.85f));
    g.setFont (Fonts::label (jmin (20.0f, bounds.getHeight() * 0.9f)));
    g.drawText (b.getButtonText().toUpperCase(), bounds.withTrimmedLeft (lampD + 10.0f), Justification::centredLeft, false);
}

void VintageLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    ColourGradient grad (Colour (0xff3d2b1f), r.getX(), r.getY(), Colour (0xff160e09), r.getX(), r.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (r, 4.0f);
    if (highlighted || down)
    {
        g.setColour (Colours::face.withAlpha (down ? 0.2f : 0.1f));
        g.fillRoundedRectangle (r, 4.0f);
    }
    g.setColour (Colour (0xff000000).withAlpha (0.6f));
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
}

void VintageLookAndFeel::drawButtonText (Graphics& g, TextButton& b, bool, bool)
{
    g.setColour (Colours::face);
    g.setFont (Fonts::label ((float) b.getHeight() * 0.7f));
    g.drawText (b.getButtonText().toUpperCase(), b.getLocalBounds(), Justification::centred, false);
}

void VintageLookAndFeel::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& box)
{
    auto r = Rectangle<float> (0, 0, (float) w, (float) h).reduced (1.0f);
    ColourGradient grad (Colour (0xff3d2b1f), 0, 0, Colour (0xff160e09), 0, (float) h, false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (Colour (0x99000000));
    g.drawRoundedRectangle (r, 4.0f, 1.0f);

    // Fletxa
    Path arrow;
    const float ax = (float) w - 16.0f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 5, ay - 2.5f, ax + 5, ay - 2.5f, ax, ay + 3.5f);
    g.setColour (box.findColour (ComboBox::arrowColourId).withAlpha (0.8f));
    g.fillPath (arrow);
}

Font VintageLookAndFeel::getComboBoxFont (ComboBox& box)    { return Fonts::label ((float) box.getHeight() * 0.68f); }
Font VintageLookAndFeel::getPopupMenuFont()                  { return Fonts::label (20.0f); }
Font VintageLookAndFeel::getLabelFont (Label& l)             { return Fonts::label ((float) l.getHeight() * 0.8f); }

void VintageLookAndFeel::positionComboBoxText (ComboBox& box, Label& label)
{
    label.setBounds (8, 1, box.getWidth() - 30, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
    label.setJustificationType (Justification::centredLeft);
}

void VintageLookAndFeel::drawPopupMenuBackground (Graphics& g, int w, int h)
{
    g.fillAll (Colours::bakelite);
    g.setColour (Colours::face.withAlpha (0.2f));
    g.drawRect (0, 0, w, h);
}

// ===========================================================================
// Knob
// ===========================================================================
Knob::Knob (AudioProcessorValueTreeState& s, const String& paramID, const String& n, Colour accent, bool isBig)
    : name (n), big (isBig), attachment (s, paramID, slider)
{
    slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    slider.setColour (Slider::rotarySliderFillColourId, accent);
    slider.setMouseDragSensitivity (big ? 260 : 220);
    slider.setVelocityBasedMode (false);
    if (auto* param = s.getParameter (paramID))
        slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
    slider.onValueChange = [this] { repaint(); };
    slider.onDragStart = [this] { repaint(); };
    slider.onDragEnd = [this] { repaint(); };
    slider.addMouseListener (this, false);
    addAndMakeVisible (slider);
}

void Knob::resized()
{
    auto r = getLocalBounds();
    const int labelH = big ? 22 : 18;
    slider.setBounds (r.withTrimmedBottom (labelH));
}

void Knob::paint (Graphics& g)
{
    auto r = getLocalBounds();
    const int labelH = big ? 22 : 18;
    auto labelArea = r.removeFromBottom (labelH);
    const bool showValue = slider.isMouseOverOrDragging() && slider.isEnabled();
    const auto text = showValue ? slider.getTextFromValue (slider.getValue()) : name;

    if (showValue)
    {
        auto pill = labelArea.toFloat().withSizeKeepingCentre (jmin ((float) labelArea.getWidth(), 76.0f), (float) labelH - 2.0f);
        g.setColour (Colours::screen);
        g.fillRoundedRectangle (pill, 3.0f);
        g.setColour (Colours::amber);
        g.setFont (Fonts::mono ((float) labelH * 0.72f));
    }
    else
    {
        g.setColour (Colours::ink.withAlpha (slider.isEnabled() ? 1.0f : 0.35f));
        g.setFont (Fonts::label ((float) labelH * 0.95f));
    }
    g.drawText (text, labelArea, Justification::centred, false);
}

// ===========================================================================
LampButton::LampButton (AudioProcessorValueTreeState& s, const String& paramID, const String& n, Colour accent, bool pillStyle)
    : attachment (s, paramID, button)
{
    button.getProperties().set ("pill", pillStyle);
    button.setTooltip (n);
    button.setButtonText (n);
    button.setColour (ToggleButton::tickColourId, accent);
    addAndMakeVisible (button);
}

// ===========================================================================
ToggleSwitch::ToggleSwitch (AudioProcessorValueTreeState& s, const String& paramID, Colour accent)
    : attachment (s, paramID, knob)
{
    knob.owner = this;
    knob.accent = accent;
    knob.setMouseCursor (MouseCursor::PointingHandCursor);
    knob.onStateChange = [this] { if (! isTimerRunning()) startTimerHz (60); };
    pos = knob.getToggleState() ? 1.0f : 0.0f;
    addAndMakeVisible (knob);
}

void ToggleSwitch::timerCallback()
{
    const float target = knob.getToggleState() ? 1.0f : 0.0f;
    pos += (target - pos) * 0.35f;
    if (std::abs (target - pos) < 0.01f) { pos = target; stopTimer(); }
    knob.repaint();
}

void ToggleSwitch::Track::paintButton (Graphics& g, bool highlighted, bool)
{
    // Interruptor horitzontal tipus iOS
    const float p = owner->pos;
    auto r = getLocalBounds().toFloat().reduced (1.5f);
    const float h = jmin (r.getHeight(), r.getWidth() * 0.6f);
    auto track = Rectangle<float> (h * 1.7f, h).withCentre (r.getCentre());
    const float rad = h * 0.5f;

    g.setColour (Colours::ink.withAlpha (0.22f).interpolatedWith (accent, p));
    g.fillRoundedRectangle (track, rad);
    if (highlighted)
    {
        g.setColour (Colour (0x14000000));
        g.fillRoundedRectangle (track, rad);
    }

    const float kd = h - 4.0f;
    const float kx = track.getX() + 2.0f + p * (track.getWidth() - kd - 4.0f);
    auto k = Rectangle<float> (kx, track.getY() + 2.0f, kd, kd);
    g.setColour (Colour (0x30000000));
    g.fillEllipse (k.translated (0.0f, 1.2f).expanded (0.6f));
    g.setColour (Colour (0xfffdfbf7));
    g.fillEllipse (k);
}

// ===========================================================================
SegmentSelector::SegmentSelector (AudioProcessorValueTreeState& s, const String& paramID, StringArray l, Colour a)
    : labels (std::move (l)), accent (a),
      attachment (*s.getParameter (paramID), [this] (float v) { index = (int) std::round (v); repaint(); }, nullptr)
{
    attachment.sendInitialUpdate();
}

void SegmentSelector::paint (Graphics& g)
{
    // Pla: sense degradats ni reflexos
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (Colours::bakelite);
    g.fillRoundedRectangle (r, 4.0f);

    // Horitzontal o vertical
    const float n = (float) labels.size();
    for (int i = 0; i < labels.size(); ++i)
    {
        auto seg = vertical ? Rectangle<float> (r.getX(), r.getY() + r.getHeight() / n * (float) i, r.getWidth(), r.getHeight() / n)
                            : Rectangle<float> (r.getX() + r.getWidth() / n * (float) i, r.getY(), r.getWidth() / n, r.getHeight());
        const bool sel = (i == index);
        if (sel)
        {
            g.setColour (accent);
            g.fillRoundedRectangle (seg.reduced (2.0f), 3.0f);
        }
        else if (i > 0 && i - 1 != index)
        {
            g.setColour (Colours::face.withAlpha (0.15f));
            if (vertical) g.drawHorizontalLine ((int) seg.getY(), seg.getX() + 6, seg.getRight() - 6);
            else          g.drawVerticalLine ((int) seg.getX(), seg.getY() + 6, seg.getBottom() - 6);
        }
        g.setColour (sel ? Colours::face : Colours::face.withAlpha (0.5f));
        g.setFont (Fonts::label (jmin (seg.getHeight() * 0.62f, 18.0f)));
        g.drawText (labels[i].toUpperCase(), seg, Justification::centred, false);
    }
}

void SegmentSelector::mouseDown (const MouseEvent& e)
{
    const float t = vertical ? (float) e.y / (float) getHeight() : (float) e.x / (float) getWidth();
    const int i = jlimit (0, labels.size() - 1, (int) (t * (float) labels.size()));
    attachment.setValueAsCompleteGesture ((float) i);
}

// ===========================================================================
// Pantalla LCD de presets
// ===========================================================================
static String toLcdText (const String& in, int numChars)
{
    // DSEG: "!" és un espai d'amplada completa; només majúscules, xifres i alguns signes
    String out;
    for (auto ch : in.toUpperCase())
    {
        if (ch == ' ') out << '!';
        else if (CharacterFunctions::isLetterOrDigit (ch) || String ("-/.:'").containsChar (ch)) out << String::charToString (ch);
        else out << '!';
    }
    while (out.length() < numChars) out << '!';
    return out.substring (0, numChars);
}

Rectangle<float> drawLcdGlass (Graphics& g, Rectangle<float> r)
{
    // Marc de plàstic negre
    g.setColour (Colour (0xff120d0a));
    g.fillRoundedRectangle (r, 5.0f);
    auto glass = r.reduced (4.0f, 3.5f);

    // Vidre LCD verd-gris
    g.setGradientFill (ColourGradient (Colour (0xffb4bf9f), glass.getX(), glass.getY(),
                                       Colour (0xff98a585), glass.getX(), glass.getBottom(), false));
    g.fillRoundedRectangle (glass, 2.5f);
    g.setGradientFill (ColourGradient (Colour (0x40000000), glass.getX(), glass.getY(),
                                       Colour (0x00000000), glass.getX(), glass.getY() + 6.0f, false));
    g.fillRoundedRectangle (glass.withHeight (6.0f), 2.5f);
    return glass;
}

void PresetDisplay::paint (Graphics& g)
{
    auto glass = drawLcdGlass (g, getLocalBounds().toFloat());

    constexpr int numChars = 16;
    const String text = toLcdText (String (index + 1).paddedLeft ('0', 2) + " " + names[index], numChars);
    const String ghost = String::repeatedString ("~", numChars);

    // Ajusta la mida perquè hi càpiguen tots els caràcters
    auto area = glass.reduced (8.0f, 4.0f).withTrimmedRight (8.0f);
    float h = area.getHeight();
    auto font = Fonts::lcd (h);
    const float w = GlyphArrangement::getStringWidth (font, ghost);
    if (w > area.getWidth()) { h *= area.getWidth() / w; font = Fonts::lcd (h); }

    g.setFont (font);
    // Segments apagats (es veuen lleugerament, com en una pantalla real)
    g.setColour (Colour (0xff1d2416).withAlpha (0.07f));
    g.drawText (ghost, area, Justification::centredLeft, false);
    // Ombra dels segments sobre el fons
    g.setColour (Colour (0x22000000));
    g.drawText (text, area.translated (1.0f, 1.0f), Justification::centredLeft, false);
    g.setColour (Colour (0xff1d2416));
    g.drawText (text, area, Justification::centredLeft, false);

    // Petita fletxa de menú
    Path arrow;
    const float ax = glass.getRight() - 9.0f, ay = glass.getBottom() - 6.0f;
    arrow.addTriangle (ax - 3.5f, ay - 2.5f, ax + 3.5f, ay - 2.5f, ax, ay + 1.5f);
    g.setColour (Colour (0xff1d2416).withAlpha (0.6f));
    g.fillPath (arrow);
}

void PresetDisplay::mouseDown (const MouseEvent&)
{
    PopupMenu menu;
    for (int i = 0; i < names.size(); ++i)
        menu.addItem (i + 1, String (i + 1).paddedLeft ('0', 2) + "  " + names[i].toUpperCase(), true, i == index);
    SafePointer<PresetDisplay> safe (this);
    menu.showMenuAsync (PopupMenu::Options().withTargetComponent (this).withMinimumWidth (getWidth()),
                        [safe] (int result)
                        {
                            if (safe != nullptr && result > 0 && safe->onSelect)
                                safe->onSelect (result - 1);
                        });
}

} // namespace spaze
