#include "Presets.h"
#include "Parameters.h"

namespace spaze
{

// Índexs de subdivisió: 0=1/32 1=1/16T 2=1/16 3=1/16D 4=1/8T 5=1/8 6=1/8D 7=1/4T 8=1/4 9=1/4D 10=1/2T 11=1/2 12=1/2D 13=1/1 14=2/1
const std::vector<Preset>& factoryPresets()
{
    using namespace ID;
    static const std::vector<Preset> presets
    {
        { "Init", {} },

        { "Slapback", {
            { dlySync, 0 }, { dlyTimeL, 110 }, { dlyFeedback, 8 }, { dlyHighCut, 5500 }, { dlyLowCut, 150 },
            { dlyDrive, 35 }, { dlyModDepth, 10 }, { dlyMix, 32 },
            { revType, 0 }, { revSize, 25 }, { revDecay, 0.7f }, { revMix, 12 } } },

        { "Dub Echo", {
            { dlyDivL, 6 }, { dlyFeedback, 72 }, { dlyLowCut, 300 }, { dlyHighCut, 2600 }, { dlyDrive, 55 },
            { dlyModRate, 0.4f }, { dlyModDepth, 30 }, { dlyMix, 40 },
            { revType, 2 }, { revSize, 50 }, { revDecay, 2.2f }, { revMix, 18 } } },

        { "Ping-Pong 1/8", {
            { dlyPingPong, 1 }, { dlyDivL, 5 }, { dlyFeedback, 45 }, { dlyHighCut, 9000 }, { dlyMix, 35 },
            { revSize, 45 }, { revDecay, 1.8f }, { revMix, 15 } } },

        { "Tape Space", {
            { dlyLink, 0 }, { dlyDivL, 6 }, { dlyDivR, 8 }, { dlyFeedback, 55 }, { dlyHighCut, 4200 },
            { dlyDrive, 70 }, { dlyModRate, 1.2f }, { dlyModDepth, 55 }, { dlyMix, 38 },
            { revType, 0 }, { revSize, 60 }, { revDecay, 1.6f }, { revDamp, 60 }, { revMix, 22 } } },

        { "Vocal Plate", {
            { dlyDivL, 8 }, { dlyFeedback, 22 }, { dlyLowCut, 250 }, { dlyHighCut, 6000 }, { dlyMix, 18 },
            { dlyDuck, 60 },
            { revType, 2 }, { revSize, 45 }, { revDecay, 1.9f }, { revPreDelay, 35 }, { revDamp, 30 },
            { revLowCut, 220 }, { revMix, 26 }, { revDuck, 35 } } },

        { "Ducked Throw", {
            { dlyPingPong, 1 }, { dlyDivL, 9 }, { dlyFeedback, 50 }, { dlyLowCut, 200 }, { dlyHighCut, 5000 },
            { dlyMix, 45 }, { dlyDuck, 85 },
            { revSize, 70 }, { revDecay, 3.5f }, { revMix, 30 }, { revDuck, 80 },
            { duckThresh, -36 }, { duckRelease, 400 } } },

        { "Smear Echo", {
            { dlyDivL, 9 }, { dlyFeedback, 62 }, { dlyDiffusion, 85 }, { dlyLowCut, 180 }, { dlyHighCut, 6500 },
            { dlyModDepth, 25 }, { dlyMix, 40 },
            { revSize, 60 }, { revDecay, 2.5f }, { revMix, 18 } } },

        { "Big Hall", {
            { dlyOn, 0 },
            { revType, 1 }, { revSize, 85 }, { revDecay, 6.5f }, { revPreDelay, 40 }, { revDamp, 45 },
            { revWidth, 100 }, { revMix, 40 } } },

        { "Ambient Wash", {
            { dlyLink, 0 }, { dlyDivL, 9 }, { dlyDivR, 12 }, { dlyFeedback, 65 }, { dlyHighCut, 5000 },
            { dlyModDepth, 40 }, { dlyMix, 35 },
            { revType, 1 }, { revSize, 95 }, { revDecay, 12 }, { revPreDelay, 60 }, { revDamp, 50 },
            { revMix, 55 } } },

        { "Shimmer Cloud", {
            { dlyDivL, 9 }, { dlyFeedback, 40 }, { dlyMix, 25 },
            { revType, 1 }, { revSize, 90 }, { revDecay, 9 }, { revPreDelay, 30 }, { revDamp, 35 },
            { revLowCut, 250 }, { revShimmer, 55 }, { revMix, 50 } } },

        { "Tremolo Hall", {
            { dlyOn, 0 },
            { revType, 1 }, { revSize, 70 }, { revDecay, 4 }, { revMix, 45 },
            { revTremDepth, 80 }, { revTremDiv, 2 }, { revTremShape, 0 } } },

        { "Choppy Plate", {
            { dlyDivL, 5 }, { dlyFeedback, 30 }, { dlyMix, 25 },
            { revType, 2 }, { revSize, 60 }, { revDecay, 3 }, { revMix, 50 },
            { revTremDepth, 100 }, { revTremDiv, 3 }, { revTremShape, 2 } } },
    };
    return presets;
}

void applyPreset (juce::AudioProcessorValueTreeState& state, const Preset& preset)
{
    for (auto* param : state.processor.getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (param))
            rp->setValueNotifyingHost (rp->getDefaultValue());

    for (const auto& [id, value] : preset.values)
        if (auto* rp = state.getParameter (id))
            rp->setValueNotifyingHost (rp->convertTo0to1 (value));
}

} // namespace spaze
