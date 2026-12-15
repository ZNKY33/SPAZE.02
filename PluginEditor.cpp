#include "PluginEditor.h"
#include "Presets.h"

using namespace juce;
using namespace spaze;

namespace
{
constexpr int cheek = 26;
constexpr int headerH = 104;                                   // capçalera (logotip, VU, presets)
const Rectangle<int> kDivider     { 547, headerH + 1, 26, 1000 }; // fusta central entre mòduls
const Rectangle<int> kDelayPanel  { 42, headerH + 8, 489, 492 };
const Rectangle<int> kReverbPanel { 589, headerH + 8, 489, 492 };   // part superior del panell de la reverb
const Rectangle<int> kDuckPanel   { 42, headerH + 512, 489, 122 };
const Rectangle<int> kMasterPanel { 878, headerH + 512, 200, 122 };  // MASTER estret, al racó inferior dret
// La reverb té forma d'L: per l'esquerra baixa fins a sota de tot, al costat del MASTER
const int kReverbBottom = headerH + 634;
const int kReverbNotchX = 866;

Path reverbOutline()
{
    Path p;
    const float x0 = (float) kReverbPanel.getX(), y0 = (float) kReverbPanel.getY();
    const float x1 = (float) kReverbPanel.getRight(), yMid = (float) kReverbPanel.getBottom();
    const float xn = (float) kReverbNotchX, y2 = (float) kReverbBottom;
    p.startNewSubPath (x0, y0);
    p.lineTo (x1, y0);
    p.lineTo (x1, yMid);
    p.lineTo (xn, yMid);
    p.lineTo (xn, y2);
    p.lineTo (x0, y2);
    p.closeSubPath();
    return p.createPathWithRoundedCorners (8.0f);
}
const Rectangle<int> kVuArea      { 300, 18, 320, 72 };

void engravedRect (Graphics& g, Rectangle<float> r, float corner)
{
    g.setColour (Colour (0x66ffffff));
    g.drawRoundedRectangle (r.translated (1.0f, 1.0f), corner, 1.2f);
    g.setColour (spaze::Colours::ink.withAlpha (0.35f));
    g.drawRoundedRectangle (r, corner, 1.2f);
}

void caption (Graphics& g, const String& text, Rectangle<float> r, Justification j, float h = 18.0f, Colour c = spaze::Colours::inkSoft)
{
    g.setColour (c);
    g.setFont (Fonts::label (h));
    g.drawFittedText (text.toUpperCase(), r.toNearestInt(), j, 3, 1.0f);
}
}

// ===========================================================================
SpazeAudioProcessorEditor::SpazeAudioProcessorEditor (SpazeAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);
    auto& s = proc.apvts;
    const auto dc = spaze::Colours::delay, rc = spaze::Colours::reverb, ic = spaze::Colours::ink;

    auto add = [this] (Component& c) { content.addAndMakeVisible (c); };
    auto knob = [&] (std::unique_ptr<Knob>& k, const char* id, const char* name, Colour col, bool big)
    {
        k = std::make_unique<Knob> (s, id, name, col, big);
        add (*k);
    };
    auto lamp = [&] (std::unique_ptr<Lamp>& l, const char* id, const char* name, Colour col, bool pill = false)
    {
        l = std::make_unique<Lamp> (s, id, name, col, pill);
        add (*l);
    };

    // ---- Delay
    dlyOn = std::make_unique<ToggleSwitch> (s, ID::dlyOn, dc);
    add (*dlyOn);
    lamp (dlySync, ID::dlySync, "SYNC", dc, true);
    dlySync->button.getProperties().set ("flat", true);
    lamp (dlyLink, ID::dlyLink, "LINK L/R", dc, true);
    dlyLink->button.getProperties().set ("chain", true);
    dlyLink->button.setTooltip ("LINK L/R: TIME R follows TIME L");
    lamp (dlyPingPong, ID::dlyPingPong, "PING-PONG", dc, true);
    dlyPingPong->button.getProperties().set ("flat", true);
    knob (dlyTimeL, ID::dlyTimeL, "TIME L", dc, true);
    knob (dlyTimeR, ID::dlyTimeR, "TIME R", dc, true);
    knob (dlyDivL, ID::dlyDivL, "TIME L", dc, true);
    knob (dlyDivR, ID::dlyDivR, "TIME R", dc, true);
    knob (dlyFeedback, ID::dlyFeedback, "FEEDBACK", dc, true);
    knob (dlyLowCut, ID::dlyLowCut, "LOW CUT", dc, false);
    knob (dlyHighCut, ID::dlyHighCut, "HIGH CUT", dc, false);
    knob (dlyDrive, ID::dlyDrive, "DRIVE", dc, false);
    knob (dlyModRate, ID::dlyModRate, "MOD RATE", dc, false);
    knob (dlyModDepth, ID::dlyModDepth, "MOD DEPTH", dc, false);
    knob (dlyDuck, ID::dlyDuck, "DUCK", dc, false);
    knob (dlyDiffusion, ID::dlyDiffusion, "DIFFUSION", dc, false);
    add (delayScreen);

    // ---- Reverb
    revOn = std::make_unique<ToggleSwitch> (s, ID::revOn, rc);
    add (*revOn);
    revType = std::make_unique<SegmentSelector> (s, ID::revType, StringArray { "ROOM", "HALL", "PLATE" }, rc);
    add (*revType);
    tremShape = std::make_unique<SegmentSelector> (s, ID::revTremShape, StringArray { "SIN", "TRI", "SQR" }, rc);
    add (*tremShape);
    knob (revSize, ID::revSize, "SIZE", rc, true);
    knob (revDecay, ID::revDecay, "DECAY", rc, true);
    knob (revPreDelay, ID::revPreDelay, "PRE-DELAY", rc, true);
    knob (revDamp, ID::revDamp, "DAMPING", rc, false);
    knob (revLowCut, ID::revLowCut, "LOW CUT", rc, false);
    knob (revHighCut, ID::revHighCut, "HIGH CUT", rc, false);
    knob (revWidth, ID::revWidth, "WIDTH", rc, false);
    knob (revShimmer, ID::revShimmer, "SHIMMER", rc, false);
    knob (revDuck, ID::revDuck, "DUCK", rc, false);
    knob (tremDepth, ID::revTremDepth, "DEPTH", rc, false);
    knob (tremDiv, ID::revTremDiv, "RATE", rc, false);
    add (reverbScreen);

    // Faders de MIX, per sobre de les pantalles
    dlyMixAtt = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (s, ID::dlyMix, dlyMix);
    revMixAtt = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (s, ID::revMix, revMix);
    for (auto* sl : { &dlyMix, &revMix })
    {
        sl->setDoubleClickReturnValue (true, sl == &dlyMix ? 30.0 : 25.0);
        sl->setTooltip (sl == &dlyMix ? "DELAY MIX" : "REVERB MIX");
        add (*sl);
    }
    dlyMix.setAccent (spaze::Colours::amber);
    revMix.setAccent (spaze::Colours::phosphor);
    add (tremScreen);

    // ---- Global
    knob (duckThresh, ID::duckThresh, "THRESHOLD", ic, false);
    knob (duckRelease, ID::duckRelease, "RELEASE", ic, false);
    knob (mix, ID::mix, "MIX", ic, false);
    knob (output, ID::output, "OUTPUT", ic, false);
    add (vuIn);
    add (duckScreen);
    add (vuOut);

    // ---- Presets
    const auto& presets = factoryPresets();
    for (const auto& pr : presets)
        presetBox.names.add (pr.name);
    presetBox.setIndex (proc.getCurrentProgram());
    presetBox.onSelect = [this] (int idx)
    {
        proc.setCurrentProgram (idx);
        proc.updateHostDisplay (AudioProcessorListener::ChangeDetails().withProgramChanged (true));
        presetBox.setIndex (idx);
    };
    auto step = [this] (int d)
    {
        const int n = presetBox.names.size();
        presetBox.onSelect ((proc.getCurrentProgram() + d + n) % n);
    };
    prevPreset.onClick = [step] { step (-1); };
    nextPreset.onClick = [step] { step (1); };
    add (presetBox); add (prevPreset); add (nextPreset);

    addAndMakeVisible (content);

    setResizable (true, true);
    setResizeLimits (baseW * 6 / 10, baseH * 6 / 10, baseW * 2, baseH * 2);
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio ((double) baseW / (double) baseH);
    setSize (baseW, baseH);

    lastTime = Time::getMillisecondCounterHiRes();
    tick (0.0f);
    startTimerHz (60);
}

SpazeAudioProcessorEditor::~SpazeAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void SpazeAudioProcessorEditor::resized()
{
    const float scale = (float) getWidth() / (float) baseW;
    content.setBounds (0, 0, baseW, baseH);
    content.setTransform (AffineTransform::scale (scale));
}

// ===========================================================================
// Disposició (coordenades base)
// ===========================================================================
void SpazeAudioProcessorEditor::Content::resized()
{
    auto& e = editor;

    auto placeModule = [] (Rectangle<int> p, Component& screen, std::array<Component*, 3> big,
                           std::array<Component*, 6> small, Component& onLamp)
    {
        onLamp.setBounds (p.getRight() - 66, p.getY() + 9, 52, 26);
        screen.setBounds (p.getX() + 12, p.getY() + 44, p.getWidth() - 24, 156);
        const float bw = (float) (p.getWidth() - 28) / 3.0f;
        for (int i = 0; i < 3; ++i)
            if (big[(size_t) i] != nullptr)
                big[(size_t) i]->setBounds (Rectangle<int> ((int) ((float) p.getX() + 14 + bw * (float) i), p.getY() + 210, (int) bw, 100).withSizeKeepingCentre (104, 100));
        const float sw = (float) (p.getWidth() - 28) / 6.0f;
        for (int i = 0; i < 6; ++i)
            small[(size_t) i]->setBounds (Rectangle<int> ((int) ((float) p.getX() + 14 + sw * (float) i), p.getY() + 318, (int) sw, 76).withSizeKeepingCentre (76, 76));
    };

    // ---- Delay
    auto dp = kDelayPanel;
    placeModule (dp, e.delayScreen, { nullptr, nullptr, e.dlyFeedback.get() },
                 { e.dlyLowCut.get(), e.dlyHighCut.get(), e.dlyDrive.get(), e.dlyModRate.get(), e.dlyModDepth.get(), e.dlyDuck.get() },
                 *e.dlyOn);
    {
        const float bw = (float) (dp.getWidth() - 28) / 3.0f;
        auto slot = [&] (int i) { return Rectangle<int> ((int) ((float) dp.getX() + 14 + bw * (float) i), dp.getY() + 210, (int) bw, 100).withSizeKeepingCentre (104, 100); };
        e.dlyTimeL->setBounds (slot (0)); e.dlyDivL->setBounds (slot (0));
        e.dlyTimeR->setBounds (slot (1)); e.dlyDivR->setBounds (slot (1));
        // Enllaç L/R entre els dos knobs de temps, a l'altura dels seus centres
        const int midX = (slot (0).getCentreX() + slot (1).getCentreX()) / 2;
        e.dlyLink->setBounds (Rectangle<int> (30, 30).withCentre ({ midX, slot (0).getY() + 39 }));
    }
    // Requadre MODE més estret; DIFFUSION queda fora, a la dreta
    e.dlySwitchPanel = { dp.getX() + 14, dp.getY() + 402, dp.getWidth() - 28 - 112, 80 };
    {
        e.dlyDiffusion->setBounds (Rectangle<int> (e.dlySwitchPanel.getRight() + 12, dp.getY() + 402,
                                                   dp.getRight() - 14 - (e.dlySwitchPanel.getRight() + 12), 80).reduced (0, 4));
        auto r = e.dlySwitchPanel.reduced (12, 0).withTrimmedTop (18);
        const int w = r.getWidth() / 2;
        e.dlySync->setBounds (r.removeFromLeft (w).withSizeKeepingCentre (140, 34));
        e.dlyPingPong->setBounds (r.withSizeKeepingCentre (140, 34));
    }

    // ---- Reverb
    auto rp = kReverbPanel;
    placeModule (rp, e.reverbScreen, { e.revSize.get(), e.revDecay.get(), e.revPreDelay.get() },
                 { e.revDamp.get(), e.revLowCut.get(), e.revHighCut.get(), e.revWidth.get(), e.revShimmer.get(), e.revDuck.get() },
                 *e.revOn);
    {
        // Fila inferior: TREMOLO a l'esquerra i tipus d'espai a la dreta
        const int y = rp.getY() + 402;
        // El bloc del tremolo baixa per la part esquerra de l'L fins a sota de tot
        e.tremPanel = { rp.getX() + 14, y, kReverbNotchX - 14 - (rp.getX() + 14), kReverbBottom - 12 - y };
        auto t = e.tremPanel.reduced (8, 6).withTrimmedTop (18);
        // Controls a dalt, pantalla a sota de tot
        auto controls = t.removeFromTop (66);
        e.tremDepth->setBounds (controls.removeFromLeft (66).withSizeKeepingCentre (66, 66));
        e.tremDiv->setBounds (controls.removeFromLeft (66).withSizeKeepingCentre (66, 66));
        controls.removeFromLeft (8);
        e.tremShape->setBounds (controls.reduced (0, 2));
        e.tremScreen.setBounds (t.withTrimmedTop (4));
        // Requadre MODE amb el selector ROOM / HALL / PLATE (mateix estil que el MODE del delay)
        e.typePanel = { kReverbNotchX + 12, y, rp.getRight() - 14 - (kReverbNotchX + 12), 80 };
        e.revType->setBounds (e.typePanel.reduced (10, 0).withTrimmedTop (18).withSizeKeepingCentre (e.typePanel.getWidth() - 20, 34));
    }

    // ---- Peu
    {
        // Knobs a l'esquerra, pantalla del ducking a la dreta
        e.duckScreen.setBounds (kDuckPanel.getRight() - 14 - 270, kDuckPanel.getY() + 8, 270, kDuckPanel.getHeight() - 16);
        auto r = kDuckPanel.withTrimmedTop (32).withTrimmedRight (290).reduced (10, 0);
        e.duckThresh->setBounds (r.removeFromLeft (r.getWidth() / 2).withSizeKeepingCentre (90, 90));
        e.duckRelease->setBounds (r.withSizeKeepingCentre (90, 90));
    }
    {
        // Faders de MIX a l'extrem dret de cada pantalla
        auto mixStrip = [] (Rectangle<int> screen)
        {
            return screen.reduced (6).removeFromRight (mixStripWidth).reduced (4, 10);
        };
        e.dlyMix.setBounds (mixStrip (e.delayScreen.getBounds()));
        e.revMix.setBounds (mixStrip (e.reverbScreen.getBounds()));
    }
    {
        // Dos mesuradors LCD horitzontals, un sobre l'altre
        auto r = kVuArea;
        e.vuIn.setBounds (r.removeFromTop (r.getHeight() / 2).reduced (0, 2));
        e.vuOut.setBounds (r.reduced (0, 2));
    }
    {
        auto r = kMasterPanel.withTrimmedTop (26).reduced (12, 0);
        e.mix->setBounds (r.removeFromLeft (r.getWidth() / 2).withSizeKeepingCentre (80, 90));
        e.output->setBounds (r.withSizeKeepingCentre (80, 90));
    }

    // ---- Capçalera
    e.prevPreset.setBounds (712, 36, 30, 32);
    e.presetBox.setBounds (748, 36, 294, 32);
    e.nextPreset.setBounds (1048, 36, 30, 32);

    renderBackground();
}

// ===========================================================================
// Fons (es pinta una sola vegada a doble resolució)
// ===========================================================================
void SpazeAudioProcessorEditor::Content::renderBackground()
{
    const int W = baseW, H = baseH;
    const float k = 2.0f;
    background = Image (Image::RGB, (int) ((float) W * k), (int) ((float) H * k), true);
    Graphics g (background);
    g.addTransform (AffineTransform::scale (k));
    Random rng (2024);

    // Placa crema
    g.setGradientFill (ColourGradient (spaze::Colours::face.brighter (0.04f), 0, 0, spaze::Colours::face.darker (0.06f), 0, (float) H, false));
    g.fillAll();
    for (int i = 0; i < 26000; ++i)
    {
        g.setColour ((rng.nextBool() ? Colour (0xff000000) : Colour (0xffffffff)).withAlpha (0.025f + 0.03f * rng.nextFloat()));
        g.fillRect ((float) rng.nextInt (W), (float) rng.nextInt (H), 0.6f, 0.6f);
    }

    // Laterals de fusta
    auto wood = [&] (Rectangle<float> r)
    {
        g.setGradientFill (ColourGradient (spaze::Colours::woodLight, r.getX(), 0, spaze::Colours::woodDark, r.getRight(), 0, false));
        g.fillRect (r);
        for (int i = 0; i < 22; ++i)
        {
            Path grain;
            const float x0 = r.getX() + rng.nextFloat() * r.getWidth();
            const float amp = 0.6f + rng.nextFloat() * 2.2f, fr = 0.01f + rng.nextFloat() * 0.03f, ph = rng.nextFloat() * 6.0f;
            grain.startNewSubPath (x0, r.getY());
            for (float y = r.getY(); y <= r.getBottom(); y += 6)
                grain.lineTo (jlimit (r.getX(), r.getRight(), x0 + amp * std::sin (y * fr + ph)), y);
            g.setColour (Colour (0xff1c0f07).withAlpha (0.15f + 0.25f * rng.nextFloat()));
            g.strokePath (grain, PathStrokeType (0.5f + rng.nextFloat() * 1.2f));
        }
        g.setColour (Colour (0x55000000));
        if (r.getX() > 10.0f) g.drawVerticalLine ((int) r.getX(), r.getY(), r.getBottom());
        if (r.getRight() < (float) W - 10.0f) g.drawVerticalLine ((int) r.getRight() - 1, r.getY(), r.getBottom());
    };
    wood ({ 0, 0, (float) cheek, (float) H });
    wood ({ (float) (W - cheek), 0, (float) cheek, (float) H });
    wood (kDivider.toFloat().withBottom ((float) H));
    {
        // Ombra que fa la fusta central sobre la placa
        auto d = kDivider.toFloat().withBottom ((float) H);
        g.setGradientFill (ColourGradient (Colour (0x30000000), d.getX(), 0, Colour (0x00000000), d.getX() - 6, 0, false));
        g.fillRect (d.getX() - 6, d.getY(), 6.0f, d.getHeight());
        g.setGradientFill (ColourGradient (Colour (0x30000000), d.getRight(), 0, Colour (0x00000000), d.getRight() + 6, 0, false));
        g.fillRect (d.getRight(), d.getY(), 6.0f, d.getHeight());
    }

    // Capçalera
    float logoRight = 200.0f;
    {
        // Logotip: lletra ampla i inclinada, amb doble filet
        GlyphArrangement ga;
        ga.addLineOfText (Fonts::label (40.0f / 0.6f).withExtraKerningFactor (0.02f), "SPAZE", 52.0f, 60.0f);
        Path logo;
        ga.createPath (logo);
        const float tw = ga.getBoundingBox (0, -1, true).getWidth() + 2.0f;
        g.setColour (spaze::Colours::ink);
        g.fillPath (logo);
        g.strokePath (logo, PathStrokeType (1.6f, PathStrokeType::mitered));   // una mica més gruixut
        g.fillRect (51.0f, 68.0f, tw, 2.4f);
        g.setColour (spaze::Colours::delay);
        g.fillRect (51.0f, 72.5f, tw * 0.5f - 2.0f, 2.0f);
        g.setColour (spaze::Colours::reverb);
        g.fillRect (51.0f + tw * 0.5f + 2.0f, 72.5f, tw * 0.5f - 2.0f, 2.0f);
        logoRight = 52.0f + tw;
    }
    caption (g, "BY ZNKY", { logoRight + 12.0f, 46.0f, 140.0f, 16.0f }, Justification::centredLeft, 17.0f, spaze::Colours::ink);
    caption (g, "DELAY  +  REVERB", { 50, 77, 300, 16 }, Justification::centredLeft, 17.0f);

    caption (g, "PRESET", { 630, 37, 74, 30 }, Justification::centredRight);

    g.setColour (spaze::Colours::ink.withAlpha (0.3f));
    g.drawHorizontalLine (headerH, (float) cheek, (float) (W - cheek));
    g.setColour (Colour (0x88ffffff));
    g.drawHorizontalLine (headerH + 1, (float) cheek, (float) (W - cheek));

    // Panells dels mòduls
    auto panel = [&] (Rectangle<int> pi, const String& title, Colour accent)
    {
        auto p = pi.toFloat();
        g.setColour (spaze::Colours::faceDark.withAlpha (0.45f));
        g.fillRoundedRectangle (p, 8.0f);
        engravedRect (g, p, 8.0f);
        ignoreUnused (title, accent);   // el títol es pinta a paint() perquè canvia de color
    };
    panel (kDelayPanel, "DELAY", spaze::Colours::delay);
    {
        // Panell de la reverb en forma d'L
        auto outline = reverbOutline();
        g.setColour (spaze::Colours::faceDark.withAlpha (0.45f));
        g.fillPath (outline);
        g.setColour (Colour (0x66ffffff));
        g.strokePath (outline, PathStrokeType (1.2f), AffineTransform::translation (1.0f, 1.0f));
        g.setColour (spaze::Colours::ink.withAlpha (0.35f));
        g.strokePath (outline, PathStrokeType (1.2f));
    }

    auto group = [&] (Rectangle<int> r, const String& title)
    {
        engravedRect (g, r.toFloat(), 6.0f);
        if (title.isNotEmpty())
            caption (g, title, r.toFloat().reduced (12.0f, 2.0f).removeFromTop (18.0f), Justification::centredLeft, 16.0f);
    };
    group (editor.dlySwitchPanel, "MODE");
    group (editor.typePanel, "MODE");
    group (editor.tremPanel, "TREMOLO");

    // Panells inferiors
    auto footer = [&] (Rectangle<int> r, const String& title)
    {
        auto p = r.toFloat();
        g.setColour (spaze::Colours::faceDark.withAlpha (0.45f));
        g.fillRoundedRectangle (p, 8.0f);
        engravedRect (g, p, 8.0f);
        if (title.isNotEmpty())
        {
            g.setColour (spaze::Colours::ink);
            g.setFont (Fonts::label (20.0f));
            g.drawText (title, p.reduced (16.0f, 6.0f).removeFromTop (20.0f), Justification::centredLeft, false);
        }
    };
    footer (kDuckPanel, "DUCKING");
    footer (kMasterPanel, "MASTER");

}

void SpazeAudioProcessorEditor::Content::paint (Graphics& g)
{
    if (background.isValid())
        g.drawImage (background, getLocalBounds().toFloat());

    // Títols dels mòduls (es dessaturen quan el mòdul està apagat)
    auto title = [&g] (Rectangle<int> pi, const String& text, Colour accent)
    {
        auto p = pi.toFloat();
        g.setColour (accent);
        g.fillRoundedRectangle (p.getX() + 16, p.getY() + 12, 6, 18, 2.0f);
        g.setFont (Fonts::label (34.0f));
        g.drawText (text, Rectangle<float> (p.getX() + 32, p.getY() + 6, 260, 30), Justification::centredLeft, false);
    };
    title (kDelayPanel, "DELAY", spaze::Colours::desaturate (spaze::Colours::delay, editor.dlyAct));
    title (kReverbPanel, "REVERB", spaze::Colours::desaturate (spaze::Colours::reverb, editor.revAct));
}

void SpazeAudioProcessorEditor::applyModuleColours()
{
    const bool dChanged = std::abs (dlyAct - dlyApplied) > 0.001f;
    const bool rChanged = std::abs (revAct - revApplied) > 0.001f;
    const bool tChanged = std::abs (tremAct - tremApplied) > 0.001f;
    if (! dChanged && ! rChanged && ! tChanged) return;

    auto knobCol = [] (Knob* k, Colour c)
    {
        k->slider.setColour (Slider::rotarySliderFillColourId, c);
        k->repaint();
    };
    auto lampCol = [] (Lamp* l, Colour c)
    {
        l->button.setColour (ToggleButton::tickColourId, c);
        l->repaint();
    };

    if (dChanged)
    {
        dlyApplied = dlyAct;
        const auto c = spaze::Colours::desaturate (spaze::Colours::delay, dlyAct);
        for (auto* k : { dlyTimeL.get(), dlyTimeR.get(), dlyDivL.get(), dlyDivR.get(), dlyFeedback.get(),
                         dlyLowCut.get(), dlyHighCut.get(), dlyDrive.get(), dlyModRate.get(), dlyModDepth.get(), dlyDuck.get(), dlyDiffusion.get() })
            knobCol (k, c);
        for (auto* l : { dlySync.get(), dlyLink.get(), dlyPingPong.get() })
            lampCol (l, c);
        dlyOn->setAccent (spaze::Colours::delay);
        dlyMix.setAccent (spaze::Colours::desaturate (spaze::Colours::amber, dlyAct));
    }
    if (rChanged)
    {
        revApplied = revAct;
        const auto c = spaze::Colours::desaturate (spaze::Colours::reverb, revAct);
        for (auto* k : { revSize.get(), revDecay.get(), revPreDelay.get(), revDamp.get(), revLowCut.get(),
                         revHighCut.get(), revWidth.get(), revShimmer.get(), revDuck.get() })
            knobCol (k, c);
        revType->setAccent (c);
        revMix.setAccent (spaze::Colours::desaturate (spaze::Colours::phosphor, revAct));
    }
    if (tChanged)
    {
        // Tremolo amb DEPTH a 0 (o reverb apagada): es mostra en gris, com apagat
        tremApplied = tremAct;
        const auto c = spaze::Colours::desaturate (spaze::Colours::reverb, tremAct);
        knobCol (tremDepth.get(), c);
        knobCol (tremDiv.get(), c);
        tremShape->setAccent (c);
    }
    content.repaint (kDelayPanel.getX(), kDelayPanel.getY(), kReverbPanel.getRight() - kDelayPanel.getX(), 44);
}

// ===========================================================================
// Animació
// ===========================================================================
void SpazeAudioProcessorEditor::timerCallback()
{
    const double now = Time::getMillisecondCounterHiRes();
    const float dt = (float) jlimit (0.001, 0.1, (now - lastTime) * 0.001);
    lastTime = now;
    tick (dt);
}

void SpazeAudioProcessorEditor::tick (float dt)
{
    auto& m = proc.meters;
    auto& s = proc.apvts;
    auto val = [&s] (const char* id) { return s.getRawParameterValue (id)->load(); };
    auto text = [&s] (const char* id) { auto* p = s.getParameter (id); return p->getCurrentValueAsText(); };

    // Knobs de temps: ms o subdivisió segons SYNC; R desactivat si LINK
    const bool sync = val (ID::dlySync) > 0.5f, link = val (ID::dlyLink) > 0.5f;
    dlyTimeL->setVisible (! sync); dlyTimeR->setVisible (! sync);
    dlyDivL->setVisible (sync);    dlyDivR->setVisible (sync);
    dlyTimeR->slider.setEnabled (! link);
    dlyDivR->slider.setEnabled (! link);

    // Transició suau encès/apagat de cada mòdul
    {
        const float k = dt <= 0.0f ? 1.0f : 1.0f - std::exp (-dt / 0.06f);
        const float dT = val (ID::dlyOn) > 0.5f ? 1.0f : 0.0f;
        const float rT = val (ID::revOn) > 0.5f ? 1.0f : 0.0f;
        dlyAct += (dT - dlyAct) * k; if (std::abs (dT - dlyAct) < 0.005f) dlyAct = dT;
        revAct += (rT - revAct) * k; if (std::abs (rT - revAct) < 0.005f) revAct = rT;
        const float tT = val (ID::revTremDepth) > 0.0f ? rT : 0.0f;
        tremAct += (tT - tremAct) * k; if (std::abs (tT - tremAct) < 0.005f) tremAct = tT;
        applyModuleColours();
    }

    DelayScreen::Info di;
    di.peakL = m.dlyL.exchange (0.0f);
    di.peakR = m.dlyR.exchange (0.0f);
    di.msL = m.delayMsL.load();
    di.msR = m.delayMsR.load();
    di.divL = text (ID::dlyDivL);
    di.divR = link ? di.divL : text (ID::dlyDivR);
    di.sync = sync;
    di.pingPong = val (ID::dlyPingPong) > 0.5f;
    di.on = val (ID::dlyOn) > 0.5f;
    di.active = dlyAct;
    di.feedback = val (ID::dlyFeedback) * 0.01f;
    di.duck = m.duckDly.load();
    di.diffusion = val (ID::dlyDiffusion) * 0.01f;
    delayScreen.update (di, dt);

    ReverbScreen::Info ri;
    ri.levelL = m.revL.exchange (0.0f);
    ri.levelR = m.revR.exchange (0.0f);
    ri.type = (int) val (ID::revType);
    ri.size = val (ID::revSize) * 0.01f;
    ri.decay = val (ID::revDecay);
    ri.preDelay = val (ID::revPreDelay);
    ri.width = val (ID::revWidth) * 0.01f;
    ri.damp = val (ID::revDamp) * 0.01f;
    ri.tremDepth = val (ID::revTremDepth) * 0.01f;
    ri.tremDiv = text (ID::revTremDiv);
    ri.on = val (ID::revOn) > 0.5f;
    ri.active = revAct;
    ri.shimmer = val (ID::revShimmer) * 0.01f;
    reverbScreen.update (ri, dt);

    TremoloScreen::Info ti;
    ti.shape = (int) val (ID::revTremShape);
    ti.depth = val (ID::revTremDepth) * 0.01f;
    ti.phase = m.tremPhase.load();
    ti.hz = m.tremHz.load();
    ti.rate = text (ID::revTremDiv);
    ti.active = tremAct;
    tremScreen.update (ti, dt);

    m.inL.exchange (0.0f); m.inR.exchange (0.0f); m.outL.exchange (0.0f); m.outR.exchange (0.0f);
    const float inPkL = m.inPkL.exchange (0.0f), inPkR = m.inPkR.exchange (0.0f);
    vuIn.update (inPkL, inPkR, dt);

    DuckScreen::Info dki;
    dki.inputPeak = jmax (inPkL, inPkR);
    dki.dlyGain = m.duckDly.load();
    dki.revGain = m.duckRev.load();
    dki.threshDb = val (ID::duckThresh);
    dki.dlyActive = val (ID::dlyOn) > 0.5f && val (ID::dlyDuck) > 0.0f;
    dki.revActive = val (ID::revOn) > 0.5f && val (ID::revDuck) > 0.0f;
    duckScreen.update (dki, dt);
    vuOut.update (m.outPkL.exchange (0.0f), m.outPkR.exchange (0.0f), dt);

    if (proc.getCurrentProgram() != lastProgram)
    {
        lastProgram = proc.getCurrentProgram();
        presetBox.setIndex (lastProgram);
    }

    delayScreen.repaint();
    reverbScreen.repaint();
    tremScreen.repaint();
    vuIn.repaint();
    duckScreen.repaint();
    vuOut.repaint();
}
