#pragma once

#include <juce_dsp/juce_dsp.h>
#include <vector>
#include <cmath>
#include <array>

namespace spaze
{

// Filtre d'un pol (passa-baixos / passa-alts), molt barat i estable dins un bucle de feedback
struct OnePole
{
    float a = 0.0f, z = 0.0f;
    void setLowpass (float freq, float sr)  { a = std::exp (-juce::MathConstants<float>::twoPi * freq / sr); }
    float lp (float x) noexcept             { z = x + a * (z - x); return z; }
    float hp (float x) noexcept             { return x - lp (x); }
    void reset() noexcept                   { z = 0.0f; }
};

// Interpolació d'Hermite (4 punts) per a lectures fraccionals
inline float hermite (float xm1, float x0, float x1, float x2, float t) noexcept
{
    const float c0 = x0;
    const float c1 = 0.5f * (x1 - xm1);
    const float c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
    const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
    return ((c3 * t + c2) * t + c1) * t + c0;
}

// All-pass senzill per a la difusió del delay
struct DiffuserStage
{
    std::vector<float> buf;
    int len = 1, pos = 0;
    void prepare (int samples) { buf.assign ((size_t) juce::jmax (1, samples), 0.0f); len = (int) buf.size(); pos = 0; }
    void reset() { std::fill (buf.begin(), buf.end(), 0.0f); pos = 0; }
    float process (float x, float g) noexcept
    {
        const float d = buf[(size_t) pos];
        const float v = x + g * d;
        buf[(size_t) pos] = v;
        if (++pos >= len) pos = 0;
        return d - g * v;
    }
};

class StereoDelay
{
public:
    struct Params
    {
        float timeLms = 375.0f, timeRms = 375.0f;
        float feedback = 0.4f;     // 0..1
        float lowCut = 80.0f, highCut = 8000.0f;
        float drive = 0.2f;        // 0..1
        float modRate = 0.6f;      // Hz
        float modDepth = 0.2f;     // 0..1
        float diffusion = 0.0f;    // 0..1: les repeticions es difuminen fins a sonar com una reverb
        bool  pingPong = false;
    };

    void prepare (double sampleRate)
    {
        sr = (float) sampleRate;
        const int needed = (int) std::ceil (sr * maxDelaySeconds) + 16;
        size = juce::nextPowerOfTwo (needed);
        mask = size - 1;
        bufL.assign ((size_t) size, 0.0f);
        bufR.assign ((size_t) size, 0.0f);
        timeL.reset (sampleRate, 0.25);
        timeR.reset (sampleRate, 0.25);
        timeL.setCurrentAndTargetValue (0.375f * sr);
        timeR.setCurrentAndTargetValue (0.375f * sr);
        fbSmooth.reset (sampleRate, 0.05);
        diffSmooth.reset (sampleRate, 0.05);
        // Longituds primeres entre elles; el canal R una mica més llarg per obrir l'estèreo
        static constexpr float apMs[numStages] { 4.7f, 7.3f, 11.1f, 17.3f, 23.9f, 31.7f };
        for (int k = 0; k < numStages; ++k)
        {
            apL[(size_t) k].prepare ((int) (apMs[k] * 0.001f * sr));
            apR[(size_t) k].prepare ((int) (apMs[k] * 1.13f * 0.001f * sr));
        }
        driveSmooth.reset (sampleRate, 0.05);
        reset();
    }

    void reset()
    {
        std::fill (bufL.begin(), bufL.end(), 0.0f);
        std::fill (bufR.begin(), bufR.end(), 0.0f);
        writePos = 0;
        lastL = lastR = 0.0f;
        for (auto* f : { &hpL, &hpR, &lpL, &lpR, &flutterL, &flutterR }) f->reset();
        for (auto& a : apL) a.reset();
        for (auto& a : apR) a.reset();
    }

    void setParams (const Params& p)
    {
        const float maxSamples = sr * (maxDelaySeconds - 0.05f);
        timeL.setTargetValue (juce::jlimit (2.0f, maxSamples, p.timeLms * 0.001f * sr));
        timeR.setTargetValue (juce::jlimit (2.0f, maxSamples, p.timeRms * 0.001f * sr));
        fbSmooth.setTargetValue (juce::jlimit (0.0f, 1.0f, p.feedback));
        driveSmooth.setTargetValue (p.drive);
        diffSmooth.setTargetValue (juce::jlimit (0.0f, 1.0f, p.diffusion));
        hpL.setLowpass (p.lowCut, sr);  hpR.setLowpass (p.lowCut, sr);
        lpL.setLowpass (p.highCut, sr); lpR.setLowpass (p.highCut, sr);
        flutterL.setLowpass (6.0f, sr); flutterR.setLowpass (6.0f, sr);

        modRate = p.modRate;
        // Limita la desviació de to a ~2 % sigui quina sigui la velocitat
        const float maxAmpSec = juce::jmin (0.003f, 0.02f / (juce::MathConstants<float>::twoPi * juce::jmax (0.05f, modRate)));
        modAmp = p.modDepth * maxAmpSec * sr;
        pingPong = p.pingPong;
    }

    // Entrada estèreo -> senyal humit (només repeticions)
    void process (const float* inL, const float* inR, float* outL, float* outR, int n) noexcept
    {
        const float phaseInc = juce::MathConstants<float>::twoPi * modRate / sr;

        for (int i = 0; i < n; ++i)
        {
            const float tL = timeL.getNextValue();
            const float tR = timeR.getNextValue();
            const float fb = fbSmooth.getNextValue();
            const float drive = driveSmooth.getNextValue();
            const float diff = diffSmooth.getNextValue();

            // Modulació: LFO sinusoïdal + "flutter" (soroll filtrat), esquerra/dreta desfasats
            lfoPhase += phaseInc;
            if (lfoPhase > juce::MathConstants<float>::twoPi) lfoPhase -= juce::MathConstants<float>::twoPi;
            const float nL = flutterL.lp (rng.nextFloat() * 2.0f - 1.0f) * 8.0f;
            const float nR = flutterR.lp (rng.nextFloat() * 2.0f - 1.0f) * 8.0f;
            const float modL = modAmp * (0.75f * std::sin (lfoPhase) + 0.25f * nL);
            const float modR = modAmp * (0.75f * std::sin (lfoPhase + 1.5708f) + 0.25f * nR);

            const float yL = read (bufL, tL + modAmp + modL);
            const float yR = read (bufR, tR + modAmp + modR);

            float wL, wR;
            if (pingPong)
            {
                const float mono = 0.5f * (inL[i] + inR[i]);
                wL = mono + fb * yR;
                wR = fb * yL;
            }
            else
            {
                wL = inL[i] + fb * yL;
                wR = inR[i] + fb * yR;
            }

            // Difusió dins del bucle: cada repetició torna a passar pels all-pass,
            // així que es va difuminant (atac cada cop més suau) fins a convertir-se en una cua
            if (diff > 0.0005f)
            {
                const float g = 0.45f + 0.3f * diff;
                float dL = wL, dR = wR;
                for (int k = 0; k < numStages; ++k)
                {
                    dL = apL[(size_t) k].process (dL, g);
                    dR = apR[(size_t) k].process (dR, g);
                }
                wL += (dL - wL) * diff;
                wR += (dR - wR) * diff;
            }

            wL = lpL.lp (hpL.hp (saturate (wL, drive)));
            wR = lpR.lp (hpR.hp (saturate (wR, drive)));

            bufL[(size_t) writePos] = wL;
            bufR[(size_t) writePos] = wR;
            writePos = (writePos + 1) & mask;

            outL[i] = yL;
            outR[i] = yR;
        }
    }

    static constexpr float maxDelaySeconds = 4.0f;

private:
    float read (const std::vector<float>& buf, float delaySamples) const noexcept
    {
        float pos = (float) writePos - delaySamples;
        while (pos < 0.0f) pos += (float) size;
        const int i0 = (int) pos;
        const float t = pos - (float) i0;
        return hermite (buf[(size_t) ((i0 - 1) & mask)], buf[(size_t) (i0 & mask)],
                        buf[(size_t) ((i0 + 1) & mask)], buf[(size_t) ((i0 + 2) & mask)], t);
    }

    // Saturació tipus cinta: guany unitari per a senyals petits, comprimeix els forts,
    // amb una mica d'asimetria (harmònics parells)
    static float saturate (float x, float drive) noexcept
    {
        const float g = 1.0f + 5.0f * drive;
        const float b = 0.15f * drive;
        return (std::tanh (g * (x + b)) - std::tanh (g * b)) / g;
    }

    float sr = 44100.0f;
    std::vector<float> bufL, bufR;
    int size = 0, mask = 0, writePos = 0;
    juce::SmoothedValue<float> timeL, timeR, fbSmooth, driveSmooth, diffSmooth;
    static constexpr int numStages = 6;
    std::array<DiffuserStage, numStages> apL, apR;
    OnePole hpL, hpR, lpL, lpR, flutterL, flutterR;
    float lfoPhase = 0.0f, modRate = 0.5f, modAmp = 0.0f;
    float lastL = 0.0f, lastR = 0.0f;
    bool pingPong = false;
    juce::Random rng { 1234 };
};

} // namespace spaze
