#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"

using namespace spaze;

// ===========================================================================
// Paràmetres
// ===========================================================================
namespace
{
using APF = juce::AudioParameterFloat;
using APB = juce::AudioParameterBool;
using APC = juce::AudioParameterChoice;
using Attr = juce::AudioParameterFloatAttributes;

juce::NormalisableRange<float> skewed (float lo, float hi, float centre)
{
    juce::NormalisableRange<float> r (lo, hi);
    r.setSkewForCentre (centre);
    return r;
}

Attr unit (const juce::String& suffix, int decimals = 0)
{
    return Attr().withStringFromValueFunction ([suffix, decimals] (float v, int)
                 { return juce::String (v, decimals) + suffix; });
}

Attr hzAttr()
{
    return Attr().withStringFromValueFunction ([] (float v, int)
                 { return v >= 1000.0f ? juce::String (v / 1000.0f, 1) + " kHz" : juce::String ((int) v) + " Hz"; })
                 .withLabel ("Hz");
}

Attr msAttr()
{
    return Attr().withStringFromValueFunction ([] (float v, int)
                 { return v >= 1000.0f ? juce::String (v / 1000.0f, 2) + " s" : juce::String ((int) std::round (v)) + " ms"; })
                 .withLabel ("ms");
}
}

juce::AudioProcessorValueTreeState::ParameterLayout spaze::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> ps;
    auto pid = [] (const char* id) { return juce::ParameterID { id, 1 }; };

    // ---- Delay
    ps.push_back (std::make_unique<APB> (pid (ID::dlyOn),       "Delay On", true));
    ps.push_back (std::make_unique<APB> (pid (ID::dlySync),     "Delay Sync", true));
    ps.push_back (std::make_unique<APB> (pid (ID::dlyLink),     "Delay Link L/R", true));
    ps.push_back (std::make_unique<APB> (pid (ID::dlyPingPong), "Delay Ping-Pong", false));
    ps.push_back (std::make_unique<APF> (pid (ID::dlyTimeL), "Delay Time L", skewed (1.0f, 2000.0f, 300.0f), 375.0f, msAttr()));
    ps.push_back (std::make_unique<APF> (pid (ID::dlyTimeR), "Delay Time R", skewed (1.0f, 2000.0f, 300.0f), 375.0f, msAttr()));
    ps.push_back (std::make_unique<APC> (pid (ID::dlyDivL), "Delay Division L", divisionNames(), 8));
    ps.push_back (std::make_unique<APC> (pid (ID::dlyDivR), "Delay Division R", divisionNames(), 8));
    ps.push_back (std::make_unique<APF> (pid (ID::dlyFeedback), "Delay Feedback", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 35.0f, unit (" %")));
    ps.push_back (std::make_unique<APF> (pid (ID::dlyLowCut),   "Delay Low Cut",  skewed (20.0f, 2000.0f, 200.0f), 120.0f, hzAttr()));
    ps.push_back (std::make_unique<APF> (pid (ID::dlyHighCut),  "Delay High Cut", skewed (1000.0f, 20000.0f, 5000.0f), 7000.0f, hzAttr()));
    ps.push_back (std::make_unique<APF> (pid (ID::dlyDrive),    "Delay Drive",    juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 15.0f, unit (" %")));
    ps.push_back (std::make_unique<APF> (pid (ID::dlyModRate),  "Delay Mod Rate", skewed (0.05f, 8.0f, 1.0f), 0.6f, unit (" Hz", 2)));
    ps.push_back (std::make_unique<APF> (pid (ID::dlyModDepth), "Delay Mod Depth", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 15.0f, unit (" %")));
    ps.push_back (std::make_unique<APF> (pid (ID::dlyDiffusion), "Delay Diffusion", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f, unit (" %")));
    ps.push_back (std::make_unique<APF> (pid (ID::dlyDuck),     "Delay Duck",     juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f, unit (" %")));
    ps.push_back (std::make_unique<APF> (pid (ID::dlyMix),      "Delay Mix",      juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 30.0f, unit (" %")));

    // ---- Reverb
    ps.push_back (std::make_unique<APB> (pid (ID::revOn),     "Reverb On", true));
    ps.push_back (std::make_unique<APC> (pid (ID::revType),   "Reverb Type", reverbTypeNames(), 1));
    ps.push_back (std::make_unique<APF> (pid (ID::revSize),   "Reverb Size",  juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 55.0f, unit (" %")));
    ps.push_back (std::make_unique<APF> (pid (ID::revDecay),  "Reverb Decay", skewed (0.2f, 20.0f, 3.0f), 2.8f, unit (" s", 1)));
    ps.push_back (std::make_unique<APF> (pid (ID::revPreDelay), "Reverb Pre-Delay", juce::NormalisableRange<float> (0.0f, 250.0f, 0.1f), 20.0f, msAttr()));
    ps.push_back (std::make_unique<APF> (pid (ID::revDamp),   "Reverb Damping", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 40.0f, unit (" %")));
    ps.push_back (std::make_unique<APF> (pid (ID::revLowCut), "Reverb Low Cut",  skewed (20.0f, 1000.0f, 150.0f), 150.0f, hzAttr()));
    ps.push_back (std::make_unique<APF> (pid (ID::revHighCut),"Reverb High Cut", skewed (1000.0f, 20000.0f, 6000.0f), 9000.0f, hzAttr()));
    ps.push_back (std::make_unique<APF> (pid (ID::revWidth),  "Reverb Width",  juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f, unit (" %")));
    ps.push_back (std::make_unique<APF> (pid (ID::revShimmer),"Reverb Shimmer",juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f, unit (" %")));
    ps.push_back (std::make_unique<APF> (pid (ID::revDuck),   "Reverb Duck",   juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f, unit (" %")));
    ps.push_back (std::make_unique<APF> (pid (ID::revMix),    "Reverb Mix",    juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 25.0f, unit (" %")));
    ps.push_back (std::make_unique<APF> (pid (ID::revTremDepth), "Tremolo Depth", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f, unit (" %")));
    ps.push_back (std::make_unique<APC> (pid (ID::revTremDiv),   "Tremolo Rate",  tremRateNames(), 2));
    ps.push_back (std::make_unique<APC> (pid (ID::revTremShape), "Tremolo Shape", tremShapeNames(), 0));

    // ---- Global
    ps.push_back (std::make_unique<APF> (pid (ID::duckThresh),  "Duck Threshold", juce::NormalisableRange<float> (-60.0f, 0.0f, 0.1f), -30.0f, unit (" dB", 1)));
    ps.push_back (std::make_unique<APF> (pid (ID::duckRelease), "Duck Release",   skewed (20.0f, 2000.0f, 300.0f), 250.0f, msAttr()));
    ps.push_back (std::make_unique<APF> (pid (ID::mix),         "Mix",            juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f, unit (" %")));
    ps.push_back (std::make_unique<APF> (pid (ID::output),      "Output",         juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f, unit (" dB", 1)));

    return { ps.begin(), ps.end() };
}

// ===========================================================================
// Accés ràpid als valors des del fil d'àudio
// ===========================================================================
struct SpazeAudioProcessor::RawParams
{
    explicit RawParams (juce::AudioProcessorValueTreeState& s)
    {
        auto g = [&s] (const char* id) { auto* v = s.getRawParameterValue (id); jassert (v != nullptr); return v; };
        dlyOn = g (ID::dlyOn); dlySync = g (ID::dlySync); dlyLink = g (ID::dlyLink); dlyPingPong = g (ID::dlyPingPong);
        dlyTimeL = g (ID::dlyTimeL); dlyTimeR = g (ID::dlyTimeR); dlyDivL = g (ID::dlyDivL); dlyDivR = g (ID::dlyDivR);
        dlyFeedback = g (ID::dlyFeedback); dlyLowCut = g (ID::dlyLowCut); dlyHighCut = g (ID::dlyHighCut);
        dlyDrive = g (ID::dlyDrive); dlyModRate = g (ID::dlyModRate); dlyModDepth = g (ID::dlyModDepth);
        dlyDiffusion = g (ID::dlyDiffusion); dlyDuck = g (ID::dlyDuck); dlyMix = g (ID::dlyMix);
        revOn = g (ID::revOn); revType = g (ID::revType); revSize = g (ID::revSize); revDecay = g (ID::revDecay);
        revPreDelay = g (ID::revPreDelay); revDamp = g (ID::revDamp); revLowCut = g (ID::revLowCut);
        revHighCut = g (ID::revHighCut); revWidth = g (ID::revWidth); revShimmer = g (ID::revShimmer);
        revDuck = g (ID::revDuck); revMix = g (ID::revMix);
        tremDepth = g (ID::revTremDepth); tremDiv = g (ID::revTremDiv); tremShape = g (ID::revTremShape);
        duckThresh = g (ID::duckThresh); duckRelease = g (ID::duckRelease); mix = g (ID::mix); output = g (ID::output);
    }

    std::atomic<float> *dlyOn, *dlySync, *dlyLink, *dlyPingPong, *dlyTimeL, *dlyTimeR, *dlyDivL, *dlyDivR,
                       *dlyFeedback, *dlyLowCut, *dlyHighCut, *dlyDrive, *dlyModRate, *dlyModDepth, *dlyDiffusion, *dlyDuck, *dlyMix,
                       *revOn, *revType, *revSize, *revDecay, *revPreDelay, *revDamp, *revLowCut, *revHighCut,
                       *revWidth, *revShimmer, *revDuck, *revMix, *tremDepth, *tremDiv, *tremShape,
                       *duckThresh, *duckRelease, *mix, *output;
};

// ===========================================================================
SpazeAudioProcessor::SpazeAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "SPAZE", createParameterLayout())
{
    p = std::make_unique<RawParams> (apvts);
}

SpazeAudioProcessor::~SpazeAudioProcessor() = default;

bool SpazeAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    const auto in  = layouts.getMainInputChannelSet();
    if (out != juce::AudioChannelSet::stereo())
        return false;
    return in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo();
}

void SpazeAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    delay.prepare (sampleRate);
    reverb.prepare (sampleRate, samplesPerBlock);

    dryBuf.setSize (2, samplesPerBlock);
    wetBuf.setSize (2, samplesPerBlock);
    midBuf.setSize (2, samplesPerBlock);
    duckBuf.assign ((size_t) juce::jmax (1, samplesPerBlock), 1.0f);

    for (auto* s : { &dlyMixS, &revMixS, &mixS, &outS, &dlyOnS, &revOnS })
        s->reset (sampleRate, 0.03);
    dlyDuckS.reset (sampleRate, 0.005);
    revDuckS.reset (sampleRate, 0.005);

    dlyOnS.setCurrentAndTargetValue (p->dlyOn->load() > 0.5f ? 1.0f : 0.0f);
    revOnS.setCurrentAndTargetValue (p->revOn->load() > 0.5f ? 1.0f : 0.0f);
    dlyDuckS.setCurrentAndTargetValue (1.0f);
    revDuckS.setCurrentAndTargetValue (1.0f);
    duckEnv = 0.0f;
    tremPhase = 0.0;
}

// Corba de barreja "sec es manté": al 50 % ambdós senyals a guany unitari
static inline void mixGains (float m, float& dry, float& wet) noexcept
{
    dry = juce::jmin (1.0f, 2.0f * (1.0f - m));
    wet = juce::jmin (1.0f, 2.0f * m);
}

void SpazeAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int numIn = getTotalNumInputChannels();
    if (n == 0) return;

    if (dryBuf.getNumSamples() < n)
    {
        dryBuf.setSize (2, n, false, false, true);
        wetBuf.setSize (2, n, false, false, true);
        midBuf.setSize (2, n, false, false, true);
        duckBuf.resize ((size_t) n);
    }

    // ---- Tempo i posició del projecte
    double bpm = 120.0, ppq = 0.0;
    bool playing = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = juce::jlimit (20.0, 400.0, *b);
            if (auto q = pos->getPpqPosition()) ppq = *q;
            playing = pos->getIsPlaying();
        }
    meters.bpm.store ((float) bpm);

    // ---- Entrada (mono -> estèreo si cal)
    dryBuf.copyFrom (0, 0, buffer, 0, 0, n);
    dryBuf.copyFrom (1, 0, buffer, numIn > 1 ? 1 : 0, 0, n);
    const float* dL = dryBuf.getReadPointer (0);
    const float* dR = dryBuf.getReadPointer (1);

    // ---- Paràmetres del delay
    const bool sync = p->dlySync->load() > 0.5f;
    const bool link = p->dlyLink->load() > 0.5f;
    const double msPerBeat = 60000.0 / bpm;
    float tL = sync ? (float) (divisionInBeats ((int) p->dlyDivL->load()) * msPerBeat) : p->dlyTimeL->load();
    float tR = link ? tL : (sync ? (float) (divisionInBeats ((int) p->dlyDivR->load()) * msPerBeat) : p->dlyTimeR->load());
    const float maxMs = (StereoDelay::maxDelaySeconds - 0.06f) * 1000.0f;
    tL = juce::jmin (tL, maxMs);
    tR = juce::jmin (tR, maxMs);
    meters.delayMsL.store (tL);
    meters.delayMsR.store (tR);

    StereoDelay::Params dp;
    dp.timeLms = tL; dp.timeRms = tR;
    dp.feedback = p->dlyFeedback->load() * 0.01f;
    dp.lowCut = p->dlyLowCut->load();
    dp.highCut = p->dlyHighCut->load();
    dp.drive = p->dlyDrive->load() * 0.01f;
    dp.modRate = p->dlyModRate->load();
    dp.modDepth = p->dlyModDepth->load() * 0.01f;
    dp.diffusion = p->dlyDiffusion->load() * 0.01f;
    dp.pingPong = p->dlyPingPong->load() > 0.5f;
    delay.setParams (dp);

    FdnReverb::Params rp;
    rp.type = (int) p->revType->load();
    rp.size = p->revSize->load() * 0.01f;
    rp.decay = p->revDecay->load();
    rp.preDelayMs = p->revPreDelay->load();
    rp.damp = p->revDamp->load() * 0.01f;
    rp.lowCut = p->revLowCut->load();
    rp.highCut = p->revHighCut->load();
    rp.width = p->revWidth->load() * 0.01f;
    rp.shimmer = p->revShimmer->load() * 0.01f;
    rp.freeze = false;
    reverb.setParams (rp);

    dlyOnS.setTargetValue (p->dlyOn->load() > 0.5f ? 1.0f : 0.0f);
    revOnS.setTargetValue (p->revOn->load() > 0.5f ? 1.0f : 0.0f);
    dlyMixS.setTargetValue (p->dlyMix->load() * 0.01f);
    revMixS.setTargetValue (p->revMix->load() * 0.01f);
    mixS.setTargetValue (p->mix->load() * 0.01f);
    outS.setTargetValue (juce::Decibels::decibelsToGain (p->output->load()));

    // ---- Ducking (envolupant del senyal d'entrada)
    const float duckAmtD = p->dlyDuck->load() * 0.01f;
    const float duckAmtR = p->revDuck->load() * 0.01f;
    const float threshDb = p->duckThresh->load();
    const float attCoef = std::exp (-1.0f / (0.002f * (float) sr));
    const float relCoef = std::exp (-1.0f / (p->duckRelease->load() * 0.001f * (float) sr));

    // ---- Tremolo sincronitzat
    const double tremBeats = tremRateInBeats ((int) p->tremDiv->load());
    const float tremDepth = p->tremDepth->load() * 0.01f;
    const int tremShape = (int) p->tremShape->load();
    if (playing)
        tremPhase = std::fmod (ppq / tremBeats, 1.0);
    if (tremPhase < 0.0) tremPhase += 1.0;
    const double tremInc = (bpm / 60.0) / tremBeats / sr;

    // ================= DELAY =================
    const bool dlyActive = dlyOnS.isSmoothing() || dlyOnS.getTargetValue() > 0.5f;
    float* wL = wetBuf.getWritePointer (0);
    float* wR = wetBuf.getWritePointer (1);
    float* mL = midBuf.getWritePointer (0);
    float* mR = midBuf.getWritePointer (1);

    if (dlyActive)
    {
        if (dlyNeedsReset) { delay.reset(); dlyNeedsReset = false; }
        delay.process (dL, dR, wL, wR, n);
    }
    else
    {
        dlyNeedsReset = true;
        std::fill (wL, wL + n, 0.0f);
        std::fill (wR, wR + n, 0.0f);
        dlyOnS.skip (n);
    }

    float dlyPeakL = 0.0f, dlyPeakR = 0.0f;
    float minDuckD = 1.0f, minDuckR = 1.0f;
    // Guany de ducking de la reverb per mostra (es calcula aquí i s'aplica després)
    float* duckGainR = duckBuf.data();

    for (int i = 0; i < n; ++i)
    {
        // Envolupant d'entrada
        const float x = juce::jmax (std::abs (dL[i]), std::abs (dR[i]));
        const float c = x > duckEnv ? attCoef : relCoef;
        duckEnv = x + c * (duckEnv - x);
        const float envDb = juce::Decibels::gainToDecibels (duckEnv + 1.0e-9f, -120.0f);
        const float amount = juce::jlimit (0.0f, 1.0f, (envDb - threshDb) / 18.0f);

        dlyDuckS.setTargetValue (1.0f - duckAmtD * amount);
        revDuckS.setTargetValue (1.0f - duckAmtR * amount);
        const float gD = dlyDuckS.getNextValue();
        duckGainR[i] = revDuckS.getNextValue();
        minDuckD = juce::jmin (minDuckD, gD);
        minDuckR = juce::jmin (minDuckR, duckGainR[i]);

        const float on = dlyActive ? dlyOnS.getNextValue() : 0.0f;
        float dg, wg;
        mixGains (dlyMixS.getNextValue() * on, dg, wg);
        // Quan el mòdul està apagat el sec passa sencer
        dg = dg * on + (1.0f - on);

        const float eL = wL[i] * gD;
        const float eR = wR[i] * gD;
        dlyPeakL = juce::jmax (dlyPeakL, std::abs (eL) * on);
        dlyPeakR = juce::jmax (dlyPeakR, std::abs (eR) * on);

        mL[i] = dL[i] * dg + eL * wg;
        mR[i] = dR[i] * dg + eR * wg;
    }

    // ================= REVERB =================
    const bool revActive = revOnS.isSmoothing() || revOnS.getTargetValue() > 0.5f;
    if (revActive)
    {
        if (revNeedsReset) { reverb.reset(); revNeedsReset = false; }
        reverb.process (mL, mR, wL, wR, n);
    }
    else
    {
        revNeedsReset = true;
        std::fill (wL, wL + n, 0.0f);
        std::fill (wR, wR + n, 0.0f);
        revOnS.skip (n);
    }

    float revSqL = 0.0f, revSqR = 0.0f, tremMin = 1.0f;
    float inSqL = 0.0f, inSqR = 0.0f, outSqL = 0.0f, outSqR = 0.0f;
    float inPkL = 0.0f, inPkR = 0.0f, outPkL = 0.0f, outPkR = 0.0f;
    float* oL = buffer.getWritePointer (0);
    float* oR = buffer.getWritePointer (1);

    for (int i = 0; i < n; ++i)
    {
        tremPhase += tremInc;
        if (tremPhase >= 1.0) tremPhase -= 1.0;
        const float trem = 1.0f - tremDepth * tremShapeValue (tremShape, tremPhase);
        tremMin = juce::jmin (tremMin, trem);

        const float on = revActive ? revOnS.getNextValue() : 0.0f;
        float dg, wg;
        mixGains (revMixS.getNextValue() * on, dg, wg);
        dg = dg * on + (1.0f - on);

        const float g = trem * duckGainR[i];
        const float eL = wL[i] * g;
        const float eR = wR[i] * g;
        revSqL += eL * eL * on;
        revSqR += eR * eR * on;

        const float yL = mL[i] * dg + eL * wg;
        const float yR = mR[i] * dg + eR * wg;

        float gd, gw;
        mixGains (mixS.getNextValue(), gd, gw);
        const float og = outS.getNextValue();

        inSqL += dL[i] * dL[i];
        inSqR += dR[i] * dR[i];
        inPkL = juce::jmax (inPkL, std::abs (dL[i]));
        inPkR = juce::jmax (inPkR, std::abs (dR[i]));

        float outL = (dL[i] * gd + yL * gw) * og;
        float outR = (dR[i] * gd + yR * gw) * og;
        if (! std::isfinite (outL)) outL = 0.0f;
        if (! std::isfinite (outR)) outR = 0.0f;
        oL[i] = outL;
        oR[i] = outR;
        outSqL += outL * outL;
        outSqR += outR * outR;
        outPkL = juce::jmax (outPkL, std::abs (outL));
        outPkR = juce::jmax (outPkR, std::abs (outR));
    }

    // ---- Mesuradors per a la interfície
    const float inv = 1.0f / (float) n;
    auto store = [] (std::atomic<float>& a, float v) { a.store (juce::jmax (a.load (std::memory_order_relaxed), v), std::memory_order_relaxed); };
    store (meters.inL,  std::sqrt (inSqL * inv));
    store (meters.inR,  std::sqrt (inSqR * inv));
    store (meters.outL, std::sqrt (outSqL * inv));
    store (meters.outR, std::sqrt (outSqR * inv));
    store (meters.inPkL, inPkL);
    store (meters.inPkR, inPkR);
    store (meters.outPkL, outPkL);
    store (meters.outPkR, outPkR);
    store (meters.dlyL, dlyPeakL);
    store (meters.dlyR, dlyPeakR);
    store (meters.revL, std::sqrt (revSqL * inv));
    store (meters.revR, std::sqrt (revSqR * inv));
    meters.tremGain.store (tremMin);
    meters.tremPhase.store ((float) tremPhase);
    meters.tremHz.store ((float) ((bpm / 60.0) / tremBeats));
    meters.duckDly.store (minDuckD);
    meters.duckRev.store (minDuckR);
}

// ===========================================================================
int SpazeAudioProcessor::getNumPrograms() { return (int) factoryPresets().size(); }

void SpazeAudioProcessor::setCurrentProgram (int index)
{
    const auto& presets = factoryPresets();
    if (juce::isPositiveAndBelow (index, (int) presets.size()))
    {
        currentProgram = index;
        applyPreset (apvts, presets[(size_t) index]);
    }
}

const juce::String SpazeAudioProcessor::getProgramName (int index)
{
    const auto& presets = factoryPresets();
    return juce::isPositiveAndBelow (index, (int) presets.size()) ? presets[(size_t) index].name : juce::String();
}

void SpazeAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void SpazeAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentProgram = tree.getProperty ("program", 0);
            apvts.replaceState (tree);
        }
}

juce::AudioProcessorEditor* SpazeAudioProcessor::createEditor()
{
    return new SpazeAudioProcessorEditor (*this);
}

#ifndef SPAZE_TEST_BUILD
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SpazeAudioProcessor();
}
#endif
