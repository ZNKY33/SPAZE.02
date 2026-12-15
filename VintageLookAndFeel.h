#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>

namespace spaze
{
namespace Colours
{
    const juce::Colour face       { 0xffe9dfc7 };   // placa crema
    const juce::Colour faceDark   { 0xffd6c9aa };
    const juce::Colour ink        { 0xff2b2118 };   // tinta marró fosca
    const juce::Colour inkSoft    { 0xff6b5a47 };
    const juce::Colour delay      { 0xffc4562a };   // taronja cremat
    const juce::Colour reverb     { 0xff2e6b67 };   // verd blavós
    const juce::Colour woodDark   { 0xff3a2314 };
    const juce::Colour woodLight  { 0xff6b4327 };
    const juce::Colour screen     { 0xff15120e };
    const juce::Colour amber      { 0xffffb347 };
    const juce::Colour phosphor   { 0xff92e6c4 };
    const juce::Colour bakelite   { 0xff2a1d15 };

    // Treu la saturació d'un color (amount = 1: color original, 0: gris equivalent)
    inline juce::Colour desaturate (juce::Colour c, float amount)
    {
        const auto grey = juce::Colour::greyLevel (juce::jmin (1.0f, c.getPerceivedBrightness() * 0.9f + 0.05f)).withAlpha (c.getFloatAlpha());
        return grey.interpolatedWith (c, juce::jlimit (0.0f, 1.0f, amount));
    }
}

struct Fonts
{
    static juce::Font label (float h);    // Krona One: rètols (extended, sempre majúscules)
    static juce::Font logo (float h);     // Michroma: logotip
    static juce::Font mono (float h);     // Share Tech Mono: pantalles
    static juce::Font lcd (float h);      // DSEG14: pantalla LCD de 14 segments
};

class VintageLookAndFeel : public juce::LookAndFeel_V4
{
public:
    VintageLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool highlighted, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getPopupMenuFont() override;
    void drawPopupMenuBackground (juce::Graphics&, int w, int h) override;
    juce::Font getLabelFont (juce::Label&) override;

    static void drawScrew (juce::Graphics&, juce::Point<float> c, float r, float angle);
};

// ---------------------------------------------------------------------------
// Knob amb rètol: mostra el nom i, en passar-hi per sobre o arrossegar, el valor
// ---------------------------------------------------------------------------
class Knob : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState& s, const juce::String& paramID, const juce::String& name,
          juce::Colour accent, bool big);

    void resized() override;
    void paint (juce::Graphics&) override;

    juce::Slider slider;

private:
    juce::String name;
    bool big;
    juce::AudioProcessorValueTreeState::SliderAttachment attachment;
};

// ---------------------------------------------------------------------------
// Interruptor amb pilot lluminós (estil equip antic) o botó píndola
// ---------------------------------------------------------------------------
class LampButton : public juce::Component
{
public:
    LampButton (juce::AudioProcessorValueTreeState& s, const juce::String& paramID, const juce::String& name,
                juce::Colour accent, bool pillStyle = false);
    void resized() override { button.setBounds (getLocalBounds()); }

    juce::ToggleButton button;

private:
    juce::AudioProcessorValueTreeState::ButtonAttachment attachment;
};

// ---------------------------------------------------------------------------
// Interruptor de palanca ON/OFF (amunt = ON, avall = OFF) per al bypass de cada mòdul
// ---------------------------------------------------------------------------
class ToggleSwitch : public juce::Component, private juce::Timer
{
public:
    ToggleSwitch (juce::AudioProcessorValueTreeState& s, const juce::String& paramID, juce::Colour accent);
    void setAccent (juce::Colour c) { if (c != knob.accent) { knob.accent = c; knob.repaint(); } }
    void resized() override { knob.setBounds (getLocalBounds()); }

private:
    void timerCallback() override;

    struct Track : public juce::Button
    {
        Track() : juce::Button ("switch") { setClickingTogglesState (true); }
        void paintButton (juce::Graphics&, bool highlighted, bool down) override;
        juce::Colour accent;
        ToggleSwitch* owner = nullptr;
    };
    Track knob;
    float pos = 0.0f;   // 0 = OFF, 1 = ON (animat)
    juce::AudioProcessorValueTreeState::ButtonAttachment attachment;
};

// ---------------------------------------------------------------------------
// Selector de segments (p. ex. ROOM / HALL / PLATE) lligat a un paràmetre d'opcions
// ---------------------------------------------------------------------------
class SegmentSelector : public juce::Component
{
public:
    SegmentSelector (juce::AudioProcessorValueTreeState& s, const juce::String& paramID,
                     juce::StringArray labels, juce::Colour accent);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void setAccent (juce::Colour c) { if (c != accent) { accent = c; repaint(); } }
    void setVertical (bool v) { vertical = v; repaint(); }

private:
    bool vertical = false;
    juce::StringArray labels;
    juce::Colour accent;
    int index = 0;
    juce::ParameterAttachment attachment;
};

// ---------------------------------------------------------------------------
// Pantalla de presets tipus LCD de ràdio digital (14 segments)
// ---------------------------------------------------------------------------
// Vidre LCD verd-gris amb marc negre (compartit per la pantalla de presets i els mesuradors)
juce::Rectangle<float> drawLcdGlass (juce::Graphics&, juce::Rectangle<float> bounds);
namespace Colours
{
    const juce::Colour lcdInk    { 0xff1d2416 };
    const juce::Colour lcdYellow { 0xffe0640a };   // groc ataronjat, ben diferenciat del vidre
    const juce::Colour lcdRed    { 0xffc8231a };
}

class PresetDisplay : public juce::Component
{
public:
    juce::StringArray names;
    int index = 0;
    std::function<void (int)> onSelect;

    void setIndex (int i) { if (i != index) { index = i; repaint(); } }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
};

} // namespace spaze
