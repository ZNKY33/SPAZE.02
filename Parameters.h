#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace spaze
{
namespace ID
{
    // Delay
    inline constexpr auto dlyOn        = "dly_on";
    inline constexpr auto dlySync      = "dly_sync";
    inline constexpr auto dlyLink      = "dly_link";
    inline constexpr auto dlyPingPong  = "dly_pingpong";
    inline constexpr auto dlyTimeL     = "dly_time_l";
    inline constexpr auto dlyTimeR     = "dly_time_r";
    inline constexpr auto dlyDivL      = "dly_div_l";
    inline constexpr auto dlyDivR      = "dly_div_r";
    inline constexpr auto dlyFeedback  = "dly_feedback";
    inline constexpr auto dlyLowCut    = "dly_lowcut";
    inline constexpr auto dlyHighCut   = "dly_highcut";
    inline constexpr auto dlyDrive     = "dly_drive";
    inline constexpr auto dlyModRate   = "dly_mod_rate";
    inline constexpr auto dlyModDepth  = "dly_mod_depth";
    inline constexpr auto dlyDiffusion = "dly_diffusion";
    inline constexpr auto dlyDuck      = "dly_duck";
    inline constexpr auto dlyMix       = "dly_mix";

    // Reverb
    inline constexpr auto revOn        = "rev_on";
    inline constexpr auto revType      = "rev_type";
    inline constexpr auto revSize      = "rev_size";
    inline constexpr auto revDecay     = "rev_decay";
    inline constexpr auto revPreDelay  = "rev_predelay";
    inline constexpr auto revDamp      = "rev_damp";
    inline constexpr auto revLowCut    = "rev_lowcut";
    inline constexpr auto revHighCut   = "rev_highcut";
    inline constexpr auto revWidth     = "rev_width";
    inline constexpr auto revShimmer   = "rev_shimmer";
    inline constexpr auto revDuck      = "rev_duck";
    inline constexpr auto revMix       = "rev_mix";
    inline constexpr auto revTremDepth = "rev_trem_depth";
    inline constexpr auto revTremDiv   = "rev_trem_div";
    inline constexpr auto revTremShape = "rev_trem_shape";

    // Global
    inline constexpr auto duckThresh   = "duck_thresh";
    inline constexpr auto duckRelease  = "duck_release";
    inline constexpr auto mix          = "mix";
    inline constexpr auto output       = "output";
}

// Subdivisions musicals, en negres (1/4 = 1 temps)
inline const juce::StringArray& divisionNames()
{
    static const juce::StringArray names { "1/32", "1/16T", "1/16", "1/16D", "1/8T", "1/8", "1/8D",
                                           "1/4T", "1/4", "1/4D", "1/2T", "1/2", "1/2D", "1/1", "2/1" };
    return names;
}

inline double divisionInBeats (int index)
{
    static const double beats[] { 0.125, 0.25 * 2.0 / 3.0, 0.25, 0.375, 0.5 * 2.0 / 3.0, 0.5, 0.75,
                                  2.0 / 3.0, 1.0, 1.5, 4.0 / 3.0, 2.0, 3.0, 4.0, 8.0 };
    return beats[juce::jlimit (0, 14, index)];
}

// Velocitats del tremolo
inline const juce::StringArray& tremRateNames()
{
    static const juce::StringArray names { "1/2", "1/4", "1/8", "1/16", "1/32", "1/64" };
    return names;
}

inline double tremRateInBeats (int index)
{
    static const double beats[] { 2.0, 1.0, 0.5, 0.25, 0.125, 0.0625 };
    return beats[juce::jlimit (0, 5, index)];
}

// Forma del tremolo: retorna 0..1 (quantitat de reducció) per a una fase 0..1
inline float tremShapeValue (int shape, double phase) noexcept
{
    const float ph = (float) phase;
    switch (shape)
    {
        case 1:  return 1.0f - std::abs (2.0f * ph - 1.0f);                                          // triangle
        case 2:  return 0.5f + 0.5f * std::tanh (8.0f * std::sin (juce::MathConstants<float>::twoPi * ph)); // quadrat suau
        default: return 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * ph);                // sinus
    }
}

inline const juce::StringArray& reverbTypeNames()
{
    static const juce::StringArray names { "Room", "Hall", "Plate" };
    return names;
}

inline const juce::StringArray& tremShapeNames()
{
    static const juce::StringArray names { "Sine", "Triangle", "Square" };
    return names;
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
}
