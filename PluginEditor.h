#pragma once

#include "PluginProcessor.h"
#include "gui/VintageLookAndFeel.h"
#include "gui/Visualizers.h"

class SpazeAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit SpazeAudioProcessorEditor (SpazeAudioProcessor&);
    ~SpazeAudioProcessorEditor() override;

    void paint (juce::Graphics&) override {}
    void resized() override;

    static constexpr int baseW = 1120, baseH = 754;

    // Per a proves: avança l'animació un pas de temps fix
    void tick (float dt);

private:
    void timerCallback() override;

    // Contingut a mida fixa, escalat amb una transformació
    struct Content : public juce::Component
    {
        explicit Content (SpazeAudioProcessorEditor& e) : editor (e) {}
        void paint (juce::Graphics&) override;
        void resized() override;
        SpazeAudioProcessorEditor& editor;
        juce::Image background;
        void renderBackground();
    };

    SpazeAudioProcessor& proc;
    spaze::VintageLookAndFeel lnf;
    Content content { *this };

    using Knob = spaze::Knob;
    using Lamp = spaze::LampButton;

    // Delay
    std::unique_ptr<spaze::ToggleSwitch> dlyOn, revOn;
    std::unique_ptr<Lamp> dlySync, dlyLink, dlyPingPong;
    std::unique_ptr<Knob> dlyTimeL, dlyTimeR, dlyDivL, dlyDivR, dlyFeedback;
    std::unique_ptr<Knob> dlyLowCut, dlyHighCut, dlyDrive, dlyModRate, dlyModDepth, dlyDuck, dlyDiffusion;
    spaze::DelayScreen delayScreen;

    // Reverb
    std::unique_ptr<spaze::SegmentSelector> revType, tremShape;
    std::unique_ptr<Knob> revSize, revDecay, revPreDelay;
    // Faders de MIX dins de les pantalles
    spaze::ScreenSlider dlyMix { "MIX" }, revMix { "MIX" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> dlyMixAtt, revMixAtt;
    std::unique_ptr<Knob> revDamp, revLowCut, revHighCut, revWidth, revShimmer, revDuck;
    std::unique_ptr<Knob> tremDepth, tremDiv;
    spaze::ReverbScreen reverbScreen;
    spaze::TremoloScreen tremScreen;

    // Global
    std::unique_ptr<Knob> duckThresh, duckRelease, mix, output;
    spaze::LcdMeter vuIn { "IN" }, vuOut { "OUT" };
    spaze::DuckScreen duckScreen;

    spaze::PresetDisplay presetBox;
    juce::TextButton prevPreset { "<" }, nextPreset { ">" };
    juce::TooltipWindow tooltips { this, 500 };
    int lastProgram = -1;

    // Estat encès/apagat animat de cada mòdul (1 = encès, 0 = apagat) i colors aplicats
    float dlyAct = 1.0f, revAct = 1.0f, dlyApplied = -1.0f, revApplied = -1.0f;
    float tremAct = 1.0f, tremApplied = -1.0f;   // tremolo actiu (DEPTH > 0) i reverb encesa
    void applyModuleColours();
    double lastTime = 0.0;

    // Rectangles de disseny (coordenades base)
    juce::Rectangle<int> delayPanel, reverbPanel, duckPanel, masterPanel, tremPanel, typePanel, dlySwitchPanel;

    friend struct Content;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SpazeAudioProcessorEditor)
};
