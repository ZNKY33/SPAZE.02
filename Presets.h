#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>
#include <utility>

namespace spaze
{
struct Preset
{
    juce::String name;
    std::vector<std::pair<juce::String, float>> values; // valors en unitats reals; la resta queda per defecte
};

const std::vector<Preset>& factoryPresets();

// Aplica un preset: primer tot a valors per defecte i després els valors del preset
void applyPreset (juce::AudioProcessorValueTreeState& state, const Preset& preset);
}
