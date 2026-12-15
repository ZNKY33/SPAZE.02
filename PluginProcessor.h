#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Parameters.h"
#include "dsp/StereoDelay.h"
#include "dsp/FdnReverb.h"

// Dades que l'àudio comparteix amb la interfície (lectura sense bloquejos)
struct SpazeMeters
{
    std::atomic<float> inL { 0 }, inR { 0 }, outL { 0 }, outR { 0 };       // RMS
    std::atomic<float> inPkL { 0 }, inPkR { 0 }, outPkL { 0 }, outPkR { 0 }; // pic
    std::atomic<float> dlyL { 0 }, dlyR { 0 };                              // pic del delay
    std::atomic<float> revL { 0 }, revR { 0 };                              // RMS de la reverb
    std::atomic<float> tremGain { 1 }, duckDly { 1 }, duckRev { 1 };
    std::atomic<float> delayMsL { 375 }, delayMsR { 375 };
    std::atomic<float> bpm { 120 };
    std::atomic<float> tremPhase { 0 }, tremHz { 4 };   // fase actual del tremolo (0..1) i freqüència
};

class SpazeAudioProcessor : public juce::AudioProcessor
{
public:
    SpazeAudioProcessor();
    ~SpazeAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "SPAZE"; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 20.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    SpazeMeters meters;

private:
    struct RawParams;
    std::unique_ptr<RawParams> p;

    spaze::StereoDelay delay;
    spaze::FdnReverb reverb;

    juce::AudioBuffer<float> dryBuf, wetBuf, midBuf;
    std::vector<float> duckBuf;
    juce::SmoothedValue<float> dlyMixS, revMixS, mixS, outS, dlyOnS, revOnS;
    juce::SmoothedValue<float> dlyDuckS, revDuckS;

    double sr = 44100.0;
    float duckEnv = 0.0f;
    double tremPhase = 0.0;
    bool revNeedsReset = false, dlyNeedsReset = false;
    int currentProgram = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SpazeAudioProcessor)
};
