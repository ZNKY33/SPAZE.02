// Eina de proves: DSP offline + captures de la interfície
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"

using namespace juce;

static void setParam (SpazeAudioProcessor& p, const char* id, float v)
{
    auto* rp = p.apvts.getParameter (id);
    rp->setValueNotifyingHost (rp->convertTo0to1 (v));
}

// Senyal de prova: cops percussius a cada temps (120 BPM) + nota sostinguda curta
struct TestSignal
{
    double sr; int64 n = 0; Random rng { 5 };
    float next (int ch)
    {
        const double t = (double) n / sr;
        const double beat = std::fmod (t, 0.5);
        const double bar = std::fmod (t, 2.0);
        float s = 0.0f;
        if (bar < 1.0) // compàs i mig sona, mig calla (per veure les cues)
        {
            s += (float) (std::exp (-beat * 30.0) * (rng.nextFloat() * 2.0 - 1.0) * 0.5);
            s += (float) (std::exp (-beat * 8.0) * std::sin (2.0 * MathConstants<double>::pi * (ch ? 220.0 : 220.5) * t) * 0.35);
        }
        return s;
    }
};

static bool runBlock (SpazeAudioProcessor& p, AudioBuffer<float>& buf, MidiBuffer& midi, float& peak)
{
    p.processBlock (buf, midi);
    for (int c = 0; c < 2; ++c)
        for (int i = 0; i < buf.getNumSamples(); ++i)
        {
            const float v = buf.getSample (c, i);
            if (! std::isfinite (v)) return false;
            peak = jmax (peak, std::abs (v));
        }
    return true;
}

static int dspTests()
{
    const double sr = 48000.0; const int bs = 512;
    int failures = 0;

    // 1) Cada preset amb un impuls + senyal de prova
    for (int pi = 0; pi < (int) spaze::factoryPresets().size(); ++pi)
    {
        SpazeAudioProcessor p;
        p.setPlayConfigDetails (2, 2, sr, bs);
        p.prepareToPlay (sr, bs);
        p.setCurrentProgram (pi);
        AudioBuffer<float> buf (2, bs); MidiBuffer midi;
        TestSignal sig { sr };
        float peak = 0.0f; bool ok = true;
        double tailEnergy = 0.0;
        const int blocks = (int) (6.0 * sr / bs);
        for (int b = 0; b < blocks; ++b)
        {
            for (int i = 0; i < bs; ++i) { const bool on = b * bs < (int) (2.0 * sr); buf.setSample (0, i, on ? sig.next (0) : 0.0f); buf.setSample (1, i, on ? sig.next (1) : 0.0f); ++sig.n; }
            ok &= runBlock (p, buf, midi, peak);
            if (b * bs > (int) (2.0 * sr)) tailEnergy += buf.getRMSLevel (0, 0, bs);
        }
        std::printf ("  preset %-16s ok=%d peak=%.3f tail=%.3f\n", spaze::factoryPresets()[(size_t) pi].name.toRawUTF8(), ok, peak, tailEnergy);
        if (! ok || peak > 4.0f) ++failures;
    }

    // 2) Paràmetres aleatoris extrems (estabilitat)
    {
        SpazeAudioProcessor p;
        p.setPlayConfigDetails (2, 2, sr, bs);
        p.prepareToPlay (sr, bs);
        Random rng (99);
        AudioBuffer<float> buf (2, bs); MidiBuffer midi;
        float worst = 0.0f; bool ok = true;
        for (int round = 0; round < 300; ++round)
        {
            for (auto* param : p.getParameters())
                param->setValueNotifyingHost (rng.nextFloat());
            for (int k = 0; k < 8; ++k)
            {
                for (int c = 0; c < 2; ++c) for (int i = 0; i < bs; ++i) buf.setSample (c, i, (rng.nextFloat() * 2 - 1) * 0.5f);
                float pk = 0; ok &= runBlock (p, buf, midi, pk); worst = jmax (worst, pk);
            }
        }
        std::printf ("  random params: ok=%d worst peak=%.3f\n", ok, worst);
        if (! ok || worst > 8.0f) ++failures;
    }

    // 3) Pitjor cas: shimmer i feedback al màxim, decay 20 s, freeze intermitent
    {
        SpazeAudioProcessor p;
        p.setPlayConfigDetails (2, 2, sr, bs);
        p.prepareToPlay (sr, bs);
        setParam (p, spaze::ID::dlyFeedback, 100); setParam (p, spaze::ID::dlyDrive, 100);
        setParam (p, spaze::ID::revShimmer, 100); setParam (p, spaze::ID::revDecay, 20); setParam (p, spaze::ID::revSize, 100);
        setParam (p, spaze::ID::revMix, 100); setParam (p, spaze::ID::dlyMix, 100);
        AudioBuffer<float> buf (2, bs); MidiBuffer midi; Random rng (3);
        float worst = 0; bool ok = true;
        for (int b = 0; b < (int) (30.0 * sr / bs); ++b)
        {
            if (b % 300 == 150) setParam (p, spaze::ID::revTremDepth, (b / 300) % 2 ? 100.0f : 0.0f);
            for (int c = 0; c < 2; ++c) for (int i = 0; i < bs; ++i) buf.setSample (c, i, b < 200 ? (rng.nextFloat() * 2 - 1) * 0.9f : 0.0f);
            float pk = 0; ok &= runBlock (p, buf, midi, pk); worst = jmax (worst, pk);
        }
        std::printf ("  worst case (shimmer/feedback/tremolo 30 s): ok=%d peak=%.3f\n", ok, worst);
        if (! ok || worst > 8.0f) ++failures;
    }

    // 3b) La difusió ha de difuminar les repeticions (pic més baix, energia repartida)
    {
        float peaks[2] {};
        for (int k = 0; k < 2; ++k)
        {
            SpazeAudioProcessor p;
            p.setPlayConfigDetails (2, 2, sr, bs);
            p.prepareToPlay (sr, bs);
            setParam (p, spaze::ID::dlySync, 0); setParam (p, spaze::ID::dlyTimeL, 250); setParam (p, spaze::ID::dlyFeedback, 50);
            setParam (p, spaze::ID::dlyMix, 50); setParam (p, spaze::ID::revOn, 0); setParam (p, spaze::ID::dlyDrive, 0);
            setParam (p, spaze::ID::dlyModDepth, 0); setParam (p, spaze::ID::dlyDiffusion, k == 0 ? 0.0f : 100.0f);
            AudioBuffer<float> buf (2, bs); MidiBuffer midi;
            for (int b = 0; b < 40; ++b)
            {
                buf.clear();
                if (b == 4) { buf.setSample (0, 0, 1.0f); buf.setSample (1, 0, 1.0f); }
                p.processBlock (buf, midi);
                if (b > 6) peaks[k] = jmax (peaks[k], buf.getMagnitude (0, 0, bs));
            }
        }
        std::printf ("  diffusion: echo peak without=%.3f with=%.3f\n", peaks[0], peaks[1]);
        if (! (peaks[1] < peaks[0] * 0.6f)) ++failures;
    }

    // 4) Entrada mono
    {
        SpazeAudioProcessor p;
        AudioProcessor::BusesLayout l; l.inputBuses.add (AudioChannelSet::mono()); l.outputBuses.add (AudioChannelSet::stereo());
        const bool ok = p.setBusesLayout (l);
        p.prepareToPlay (sr, bs);
        AudioBuffer<float> buf (2, bs); MidiBuffer midi; buf.clear(); buf.setSample (0, 0, 1.0f);
        float pk = 0; const bool fin = runBlock (p, buf, midi, pk);
        std::printf ("  mono->stereo layout: accepted=%d finite=%d\n", ok, fin);
        if (! ok || ! fin) ++failures;
    }

    // 5) Desa i recupera l'estat
    {
        SpazeAudioProcessor a, b;
        a.setCurrentProgram (5);
        MemoryBlock mb; a.getStateInformation (mb);
        b.setStateInformation (mb.getData(), (int) mb.getSize());
        bool same = true;
        for (int i = 0; i < a.getParameters().size(); ++i)
            same &= std::abs (a.getParameters()[i]->getValue() - b.getParameters()[i]->getValue()) < 1e-6f;
        std::printf ("  state save/restore: %d (program %d)\n", same, b.getCurrentProgram());
        if (! same) ++failures;
    }
    return failures;
}

// Renderitza la interfície mentre passa àudio; desa captures i fotogrames
static void renderUi (const File& outDir, int preset, const String& name, int frames, bool sequence, float scale, float outputDb = 0.0f)
{
    const double sr = 48000.0;
    SpazeAudioProcessor p;
    p.setPlayConfigDetails (2, 2, sr, 800);
    p.prepareToPlay (sr, 800);
    p.setCurrentProgram (preset);
    if (std::abs (outputDb) > 0.001f) setParam (p, spaze::ID::output, outputDb);
    std::unique_ptr<AudioProcessorEditor> ed (p.createEditor());
    auto* editor = dynamic_cast<SpazeAudioProcessorEditor*> (ed.get());
    editor->setSize ((int) (SpazeAudioProcessorEditor::baseW * scale), (int) (SpazeAudioProcessorEditor::baseH * scale));

    TestSignal sig { sr };
    AudioBuffer<float> buf (2, 800); MidiBuffer midi;   // 800 mostres = 1/60 s
    for (int f = 0; f < frames; ++f)
    {
        for (int i = 0; i < 800; ++i) { buf.setSample (0, i, sig.next (0)); buf.setSample (1, i, sig.next (1)); ++sig.n; }
        p.processBlock (buf, midi);
        editor->tick (1.0f / 60.0f);
        if (sequence && f % 2 == 0)
        {
            auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
            File out = outDir.getChildFile (name + String::formatted ("_%04d.png", f / 2));
            out.deleteFile();
            FileOutputStream os (out); PNGImageFormat().writeImageToStream (img, os);
        }
    }
    if (! sequence)
    {
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        File out = outDir.getChildFile (name + ".png");
        out.deleteFile();
        FileOutputStream os (out); PNGImageFormat().writeImageToStream (img, os);
    }
}

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init;
    const String mode = argc > 1 ? String (argv[1]) : "dsp";
    const File outDir = File::getCurrentWorkingDirectory().getChildFile (argc > 2 ? argv[2] : "out");
    outDir.createDirectory();

    if (mode == "dsp")
    {
        const int f = dspTests();
        std::printf (f == 0 ? "ALL DSP TESTS PASSED\n" : "%d DSP TEST(S) FAILED\n", f);
        return f;
    }
    if (mode == "ui")
    {
        renderUi (outDir, 6, "ui_ducked_throw", 70, false, 1.0f);
        renderUi (outDir, 11, "ui_tremolo_hall", 75, false, 1.0f);
        renderUi (outDir, 10, "ui_shimmer", 100, false, 1.0f);
        renderUi (outDir, 7, "ui_smear", 110, false, 1.0f);
        renderUi (outDir, 0, "ui_hot", 31, false, 1.0f, 12.0f);
        renderUi (outDir, 0, "ui_warm", 31, false, 1.0f, 4.0f);
        renderUi (outDir, 3, "ui_pingpong", 80, false, 1.0f);
        return 0;
    }
    if (mode == "anim")
    {
        renderUi (outDir, 7, "frame", 360, true, 0.75f);
        return 0;
    }
    return 1;
}
