#pragma once

#include "StereoDelay.h"
#include <array>

namespace spaze
{

// Línia de retard circular amb lectura fraccional (lineal)
struct DelayLine
{
    std::vector<float> buf;
    int mask = 0, w = 0;

    void allocate (int maxSamples)
    {
        const int s = juce::nextPowerOfTwo (maxSamples + 4);
        buf.assign ((size_t) s, 0.0f);
        mask = s - 1;
        w = 0;
    }
    void clear()                   { std::fill (buf.begin(), buf.end(), 0.0f); w = 0; }
    void push (float x) noexcept   { buf[(size_t) w] = x; w = (w + 1) & mask; }
    float readInt (int d) const noexcept { return buf[(size_t) ((w - d) & mask)]; }
    float readFrac (float d) const noexcept
    {
        const int di = (int) d;
        const float t = d - (float) di;
        const float a = buf[(size_t) ((w - di) & mask)];
        const float b = buf[(size_t) ((w - di - 1) & mask)];
        return a + t * (b - a);
    }
};

// All-pass de Schroeder per difondre l'entrada
struct Allpass
{
    DelayLine line;
    int len = 1;
    float g = 0.7f;
    float process (float x) noexcept
    {
        const float d = line.readInt (len);
        const float v = x + g * d;
        line.push (v);
        return d - g * v;
    }
};

// Transposador d'octava per al "shimmer" (dos capçals creuats amb finestra)
struct OctaveShifter
{
    DelayLine line;
    float window = 2048.0f, phase = 0.0f;

    void prepare (float sr)
    {
        window = 0.06f * sr;
        line.allocate ((int) window + 8);
        phase = 0.0f;
    }
    void clear() { line.clear(); phase = 0.0f; }

    float process (float x) noexcept
    {
        line.push (x);
        // ràtio 2 => el retard decreix 1 mostra per mostra
        phase += 1.0f / window;
        if (phase >= 1.0f) phase -= 1.0f;
        const float p2 = phase + 0.5f >= 1.0f ? phase - 0.5f : phase + 0.5f;
        const float d1 = (1.0f - phase) * window + 2.0f;
        const float d2 = (1.0f - p2) * window + 2.0f;
        const float g1 = std::sin (juce::MathConstants<float>::pi * phase);
        const float g2 = std::sin (juce::MathConstants<float>::pi * p2);
        return line.readFrac (d1) * g1 * g1 + line.readFrac (d2) * g2 * g2;
    }
};

// Reverb de xarxa de retards realimentats (FDN) de 8 línies amb matriu de Hadamard
class FdnReverb
{
public:
    enum Type { Room = 0, Hall = 1, Plate = 2 };

    struct Params
    {
        int   type = Hall;
        float size = 0.5f;      // 0..1
        float decay = 2.5f;     // segons (RT60)
        float preDelayMs = 20.0f;
        float damp = 0.4f;      // 0..1
        float lowCut = 120.0f, highCut = 9000.0f;
        float width = 1.0f;     // 0..1
        float shimmer = 0.0f;   // 0..1
        bool  freeze = false;
    };

    static constexpr int N = 8;

    void prepare (double sampleRate, int maxBlock)
    {
        juce::ignoreUnused (maxBlock);
        sr = (float) sampleRate;
        for (auto& l : lines) l.allocate ((int) (0.4f * sr));
        for (auto& a : diffL) a.line.allocate ((int) (0.05f * sr));
        for (auto& a : diffR) a.line.allocate ((int) (0.05f * sr));
        preL.allocate ((int) (0.3f * sr));
        preR.allocate ((int) (0.3f * sr));
        shL.prepare (sr); shR.prepare (sr);

        for (int i = 0; i < N; ++i)
        {
            lenSmooth[(size_t) i].reset (sampleRate, 0.4);
            modPhase[(size_t) i] = (float) i * 0.77f;
        }
        preSmooth.reset (sampleRate, 0.2);
        inGain.reset (sampleRate, 0.05);
        fbGainSmooth.reset (sampleRate, 0.1);
        shimSmooth.reset (sampleRate, 0.1);

        juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) juce::jmax (1, maxBlock), 2 };
        lowCutF.prepare (spec);  lowCutF.setType (juce::dsp::StateVariableTPTFilterType::highpass);
        highCutF.prepare (spec); highCutF.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
        lowCutF.setResonance (0.707f); highCutF.setResonance (0.707f);

        initialised = false;
        reset();
    }

    void reset()
    {
        for (auto& l : lines) l.clear();
        for (auto& a : diffL) a.line.clear();
        for (auto& a : diffR) a.line.clear();
        preL.clear(); preR.clear();
        shL.clear(); shR.clear();
        dampState.fill (0.0f);
        lastOutL = lastOutR = 0.0f;
        lowCutF.reset(); highCutF.reset();
    }

    void setParams (const Params& p)
    {
        // Retards base (ms) primers entre ells; l'escala depèn del tipus i de la mida
        static constexpr float base[N] { 31.7f, 37.1f, 41.9f, 47.3f, 53.9f, 59.3f, 67.1f, 73.7f };
        float typeScale = 1.0f, diffScale = 1.0f, diffG = 0.7f, dampMul = 1.0f;
        switch (p.type)
        {
            case Room:  typeScale = 0.38f; diffScale = 0.6f; diffG = 0.65f; dampMul = 0.8f; break;
            case Plate: typeScale = 0.6f;  diffScale = 1.0f; diffG = 0.78f; dampMul = 1.8f; break;
            default:    typeScale = 1.0f;  diffScale = 1.4f; diffG = 0.7f;  dampMul = 1.0f; break;
        }
        const float sizeScale = 0.5f + 1.5f * p.size;   // 0.5x .. 2x

        for (int i = 0; i < N; ++i)
        {
            const float len = base[i] * typeScale * sizeScale * 0.001f * sr;
            if (! initialised) lenSmooth[(size_t) i].setCurrentAndTargetValue (len);
            else               lenSmooth[(size_t) i].setTargetValue (len);
        }

        static constexpr float apBase[4] { 4.77f, 3.59f, 2.73f, 1.83f };
        for (int k = 0; k < 4; ++k)
        {
            diffL[(size_t) k].len = juce::jmax (1, (int) (apBase[k] * diffScale * (0.6f + 0.6f * p.size) * 0.001f * sr));
            diffR[(size_t) k].len = juce::jmax (1, (int) (apBase[k] * 1.13f * diffScale * (0.6f + 0.6f * p.size) * 0.001f * sr));
            diffL[(size_t) k].g = diffR[(size_t) k].g = diffG;
        }

        decay = juce::jmax (0.1f, p.decay);
        freeze = p.freeze;

        // Esmorteïment: freqüència de tall del filtre de cada línia (20 kHz -> 1,2 kHz)
        const float fc = juce::jlimit (500.0f, 0.45f * sr, 1200.0f * std::pow (16.0f, 1.0f - p.damp) * dampMul);
        dampCoef = freeze ? 0.0f : std::exp (-juce::MathConstants<float>::twoPi * fc / sr);

        preSmooth.setTargetValue (juce::jlimit (1.0f, 0.28f * sr, p.preDelayMs * 0.001f * sr));
        inGain.setTargetValue (freeze ? 0.0f : 1.0f);
        shimSmooth.setTargetValue (freeze ? 0.0f : p.shimmer);
        width = p.width;

        lowCutF.setCutoffFrequency (p.lowCut);
        highCutF.setCutoffFrequency (juce::jmin (p.highCut, 0.45f * sr));

        if (! initialised)
        {
            preSmooth.setCurrentAndTargetValue (preSmooth.getTargetValue());
            initialised = true;
        }
    }

    void process (const float* inL, const float* inR, float* outL, float* outR, int n) noexcept
    {
        const float modInc = juce::MathConstants<float>::twoPi * 0.31f / sr;
        const float modDepth = 0.0012f * sr;   // ±1,2 ms de modulació lenta: evita el so metàl·lic

        std::array<float, N> gains;
        for (int i = 0; i < N; ++i)
            gains[(size_t) i] = freeze ? 1.0f
                                       : std::pow (10.0f, -3.0f * lenSmooth[(size_t) i].getTargetValue() / (decay * sr));

        for (int s = 0; s < n; ++s)
        {
            const float pd = preSmooth.getNextValue();
            const float ig = inGain.getNextValue();
            const float shim = shimSmooth.getNextValue();

            preL.push (inL[s]);
            preR.push (inR[s]);
            float xL = preL.readFrac (pd) * ig;
            float xR = preR.readFrac (pd) * ig;

            // Shimmer: la cua transposada una octava amunt torna a entrar a la reverb
            float sL = 0.0f, sR = 0.0f;
            if (shim > 0.0001f)
            {
                sL = shL.process (lastOutL);
                sR = shR.process (lastOutR);
                xL += std::tanh (sL * shim * 0.55f);
                xR += std::tanh (sR * shim * 0.55f);
            }

            for (auto& a : diffL) xL = a.process (xL);
            for (auto& a : diffR) xR = a.process (xR);

            // Lectura de les línies (amb modulació lenta)
            std::array<float, N> y;
            for (int i = 0; i < N; ++i)
            {
                auto& ph = modPhase[(size_t) i];
                ph += modInc * (1.0f + 0.13f * (float) i);
                if (ph > juce::MathConstants<float>::twoPi) ph -= juce::MathConstants<float>::twoPi;
                const float len = lenSmooth[(size_t) i].getNextValue();
                const float d = len + modDepth * (1.0f + std::sin (ph));
                float v = lines[(size_t) i].readFrac (d);
                // Esmorteïment (filtre d'un pol)
                auto& z = dampState[(size_t) i];
                z = v + dampCoef * (z - v);
                y[(size_t) i] = z;
            }

            // Sortides estèreo (combinacions ortogonals)
            float oL = (y[0] - y[1] + y[2] - y[3] + y[4] - y[5] + y[6] - y[7]) * 0.35f;
            float oR = (y[0] + y[1] - y[2] - y[3] + y[4] + y[5] - y[6] - y[7]) * 0.35f;

            // Matriu de Hadamard 8x8 (transformada ràpida)
            hadamard (y);

            for (int i = 0; i < N; ++i)
            {
                const float inj = (i & 1) ? xR : xL;
                const float sign = (i & 2) ? -1.0f : 1.0f;
                float v = y[(size_t) i] * gains[(size_t) i] + sign * inj * 0.5f;
                if (freeze) v = juce::jlimit (-4.0f, 4.0f, v);
                lines[(size_t) i].push (v);
            }

            lastOutL = oL;
            lastOutR = oR;

            // Afegeix una mica del shimmer directament a la sortida
            oL += sL * shim * 0.25f;
            oR += sR * shim * 0.25f;

            // Amplada estèreo (mid/side)
            const float m = 0.5f * (oL + oR);
            const float sd = 0.5f * (oL - oR) * width;
            oL = m + sd;
            oR = m - sd;

            // EQ de la cua
            oL = highCutF.processSample (0, lowCutF.processSample (0, oL));
            oR = highCutF.processSample (1, lowCutF.processSample (1, oR));

            outL[s] = oL;
            outR[s] = oR;
        }
        lowCutF.snapToZero(); highCutF.snapToZero();
    }

private:
    static void hadamard (std::array<float, N>& v) noexcept
    {
        for (int h = 1; h < N; h <<= 1)
            for (int i = 0; i < N; i += h << 1)
                for (int j = i; j < i + h; ++j)
                {
                    const float a = v[(size_t) j], b = v[(size_t) (j + h)];
                    v[(size_t) j] = a + b;
                    v[(size_t) (j + h)] = a - b;
                }
        constexpr float norm = 0.35355339f; // 1/sqrt(8)
        for (auto& x : v) x *= norm;
    }

    float sr = 44100.0f;
    std::array<DelayLine, N> lines;
    std::array<juce::SmoothedValue<float>, N> lenSmooth;
    std::array<float, N> modPhase {}, dampState {};
    std::array<Allpass, 4> diffL, diffR;
    DelayLine preL, preR;
    OctaveShifter shL, shR;
    juce::SmoothedValue<float> preSmooth, inGain, fbGainSmooth, shimSmooth;
    juce::dsp::StateVariableTPTFilter<float> lowCutF, highCutF;
    float decay = 2.0f, dampCoef = 0.0f, width = 1.0f;
    float lastOutL = 0.0f, lastOutR = 0.0f;
    bool freeze = false, initialised = false;
};

} // namespace spaze
