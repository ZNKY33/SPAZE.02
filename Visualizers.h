#pragma once

#include "VintageLookAndFeel.h"
#include <vector>
#include <array>

namespace spaze
{

// Amplada reservada a la dreta de les pantalles dels mòduls per al fader de MIX
constexpr int mixStripWidth = 40;

// Marc comú de pantalla (vidre fosc amb bisell i línies d'escaneig)
void drawScreenFrame (juce::Graphics&, juce::Rectangle<float> r, juce::Colour glow);
void drawScanlines (juce::Graphics&, juce::Rectangle<float> r);

// ---------------------------------------------------------------------------
// Pantalla del delay: dues esferes (L/R) que bateguen amb cada repetició
// ---------------------------------------------------------------------------
class DelayScreen : public juce::Component
{
public:
    struct Info
    {
        float peakL = 0, peakR = 0;
        float msL = 375, msR = 375;
        juce::String divL, divR;
        bool sync = true, pingPong = false, on = true;
        float active = 1.0f;   // 1 = encès, 0 = apagat (animat)
        float feedback = 0.35f, duck = 1.0f, diffusion = 0.0f;
    };

    void update (const Info& info, float dt);
    void paint (juce::Graphics&) override;

private:
    struct Ring { int side; float radius; float alpha; };
    Info info;
    float levelL = 0, levelR = 0, prevPeakL = 0, prevPeakR = 0;
    float sinceSpawnL = 1, sinceSpawnR = 1, time = 0;
    std::vector<Ring> rings;
};

// ---------------------------------------------------------------------------
// Pantalla de la reverb: dues esferes irregulars que es deformen amb la cua
// ---------------------------------------------------------------------------
class ReverbScreen : public juce::Component
{
public:
    struct Info
    {
        float levelL = 0, levelR = 0;
        int type = 1;
        float size = 0.5f, decay = 2.5f, preDelay = 20, width = 1.0f, damp = 0.4f;
        float tremDepth = 0;
        juce::String tremDiv;
        bool freeze = false, on = true;
        float active = 1.0f;
        float shimmer = 0;
    };

    ReverbScreen();
    void update (const Info& info, float dt);
    void paint (juce::Graphics&) override;

private:
    juce::Path makeBlob (juce::Point<float> c, float radius, float irregularity, int seedOffset, float t) const;

    Info info;
    float levelL = 0, levelR = 0, time = 0, motion = 0;
    std::array<float, 8> amp {}, freq {}, phase {};
    struct Particle { float angle, seed, speed, size; };
    std::vector<Particle> particles;
};

// ---------------------------------------------------------------------------
// Pantalleta del tremolo: dibuix de l'ona i un punt que la segueix al ritme del BPM
// ---------------------------------------------------------------------------
class TremoloScreen : public juce::Component
{
public:
    struct Info
    {
        int shape = 0;
        float depth = 0.0f;
        float phase = 0.0f, hz = 4.0f;   // fase i freqüència del processador
        juce::String rate;
        float active = 1.0f;
    };

    void update (const Info& info, float dt);
    void paint (juce::Graphics&) override;

private:
    Info info;
    float uiPhase = 0.0f;
    bool first = true;
};

// ---------------------------------------------------------------------------
// Mesurador LCD horitzontal (L/R): negre = normal, groc = alt, vermell = clip
// ---------------------------------------------------------------------------
class LcdMeter : public juce::Component
{
public:
    explicit LcdMeter (juce::String labelText) : label (std::move (labelText)) {}
    void update (float peakL, float peakR, float dt);
    void paint (juce::Graphics&) override;

private:
    juce::String label;
    float barDb[2] { -100.0f, -100.0f };   // barres amb caiguda suau
    float holdDb = -100.0f, holdTime = 0.0f; // valor numèric (pic mantingut)
    float clipTime = 0.0f;
};

// ---------------------------------------------------------------------------
// Pantalla del ducking: historial del nivell d'entrada i de la reducció de cada mòdul
// ---------------------------------------------------------------------------
class DuckScreen : public juce::Component
{
public:
    struct Info
    {
        float inputPeak = 0.0f;          // pic d'entrada (lineal)
        float dlyGain = 1.0f, revGain = 1.0f;
        float threshDb = -30.0f;
        bool dlyActive = true, revActive = true;   // mòdul encès i DUCK > 0
    };

    DuckScreen();
    void update (const Info& info, float dt);
    void paint (juce::Graphics&) override;

private:
    static constexpr int historySize = 240;   // ~4 s a 60 fps
    std::array<float, historySize> inHist {}, dlyHist {}, revHist {};
    int writeIndex = 0;
    float inLevel = 0.0f;
    Info info;
};

// ---------------------------------------------------------------------------
// Fader vertical de MIX integrat a la pantalla del mòdul (estil fòsfor)
// ---------------------------------------------------------------------------
class ScreenSlider : public juce::Slider
{
public:
    explicit ScreenSlider (const juce::String& labelText);
    void paint (juce::Graphics&) override;
    void setAccent (juce::Colour c) { if (c != accent) { accent = c; repaint(); } }

private:
    juce::String label;
    juce::Colour accent { Colours::amber };
};

} // namespace spaze
