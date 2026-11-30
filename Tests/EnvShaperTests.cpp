// Offline checks for EnvShaper (built only with -DENVSHAPER_TESTS=ON)
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <cstdio>
#include <juce_gui_extra/juce_gui_extra.h>
#include <random>

using namespace juce;

static int failures = 0;
#define CHECK(cond, ...) do { if (! (cond)) { ++failures; std::printf ("FAIL: " __VA_ARGS__); std::printf ("\n"); } else { std::printf ("ok:   " __VA_ARGS__); std::printf ("\n"); } } while (0)

static void setP (EnvShaperProcessor& p, const String& id, float v) { p.setParam (id, v); }

static void process (EnvShaperProcessor& p, AudioBuffer<float>& io, int block)
{
    MidiBuffer m;
    for (int s = 0; s < io.getNumSamples(); s += block)
    {
        const int n = jmin (block, io.getNumSamples() - s);
        AudioBuffer<float> view (io.getArrayOfWritePointers(), io.getNumChannels(), s, n);
        p.processBlock (view, m);
    }
}

static void transparency (double sr, bool look, int block)
{
    EnvShaperProcessor p;
    p.applyShape (builtInShapes()[1]);              // Neutral
    setP (p, ParamIDs::lookahead, look ? 1.0f : 0.0f);
    p.prepareToPlay (sr, block);
    const int L = p.getLatencySamples();

    std::mt19937 rng (1);
    std::uniform_real_distribution<float> dist (-1.0f, 1.0f);
    const int N = (int) sr * 3;
    AudioBuffer<float> in (2, N);
    for (int i = 0; i < N; ++i)
    {
        // noise with loud hits so the detector fires constantly
        const float hit = (i % (int) (sr * 0.25) < 200) ? 4.0f : 0.05f;
        in.setSample (0, i, dist (rng) * hit);
        in.setSample (1, i, dist (rng) * hit);
    }
    AudioBuffer<float> io (in);
    process (p, io, block);

    int bad = 0;
    for (int ch = 0; ch < 2; ++ch)
        for (int i = L; i < N; ++i)
            if (io.getSample (ch, i) != in.getSample (ch, i - L)) ++bad;   // bit-exact compare
    CHECK (bad == 0, "neutral shape is bit-exact (sr %.0f, lookahead %d, block %d, latency %d) mismatches=%d", sr, (int) look, block, L, bad);
    CHECK (p.triggerCount.load() >= 11, "  ...and hits were detected meanwhile (%d)", p.triggerCount.load());
}

static void triggering()
{
    const double sr = 48000.0;
    EnvShaperProcessor p;
    p.prepareToPlay (sr, 256);
    const int N = (int) sr * 4;
    AudioBuffer<float> io (2, N);
    io.clear();
    int hits = 0;
    // kick-like hits every 500 ms: 55 Hz sine, 300 ms decay
    for (int start = 0; start + (int) (sr * 0.5) <= N; start += (int) (sr * 0.5), ++hits)
        for (int i = 0; i < (int) (sr * 0.5); ++i)
        {
            const float t = (float) i / (float) sr;
            const float v = 0.8f * std::exp (-t / 0.08f) * std::sin (2.0f * MathConstants<float>::pi * (55.0f + 100.0f * std::exp (-t / 0.01f)) * t);
            io.setSample (0, start + i, v); io.setSample (1, start + i, v);
        }
    AudioBuffer<float> in (io);
    process (p, io, 256);
    CHECK (p.triggerCount.load() == hits, "kick pattern: %d hits -> %d triggers", hits, p.triggerCount.load());

    // default shape cuts the tail: energy 250..450 ms after each hit should drop a lot
    double eIn = 0, eOut = 0;
    const int L = p.getLatencySamples();
    for (int h = 0; h < hits; ++h)
        for (int i = (int) (sr * 0.28); i < (int) (sr * 0.45); ++i)
        {
            const int idx = h * (int) (sr * 0.5) + i;
            eIn += in.getSample (0, idx) * in.getSample (0, idx);
            eOut += io.getSample (0, idx + L < N ? idx + L : idx) * io.getSample (0, idx + L < N ? idx + L : idx);
        }
    CHECK (eOut < eIn * 0.05, "default shape shortens the tail (%.1f dB)", 10.0 * std::log10 ((eOut + 1e-20) / (eIn + 1e-20)));

    // the attack itself should come through untouched (first 5 ms after each hit)
    int changed = 0;
    for (int h = 0; h < hits; ++h)
        for (int i = 0; i < (int) (sr * 0.005); ++i)
        {
            const int idx = h * (int) (sr * 0.5) + i;
            if (idx + L < N && std::abs (io.getSample (0, idx + L) - in.getSample (0, idx)) > 1.0e-6f) ++changed;
        }
    CHECK (changed == 0, "attack passes untouched with lookahead (changed samples=%d)", changed);
}

static void steadyTone()
{
    for (float hz : { 40.0f, 110.0f, 1000.0f })
    {
        EnvShaperProcessor p;
        setP (p, ParamIDs::sens, 1.0f);   // most sensitive
        p.prepareToPlay (44100.0, 128);
        const int N = 44100 * 3;
        AudioBuffer<float> io (1, N);
        for (int i = 0; i < N; ++i) io.setSample (0, i, 0.5f * std::sin (2.0f * MathConstants<float>::pi * hz * (float) i / 44100.0f));
        process (p, io, 128);
        CHECK (p.triggerCount.load() <= 1, "steady %.0f Hz tone at max sensitivity doesn't retrigger (%d triggers)", hz, p.triggerCount.load());
    }
}

static void stress()
{
    EnvShaperProcessor p;
    p.prepareToPlay (96000.0, 1024);
    std::mt19937 rng (7);
    std::uniform_real_distribution<float> dist (-1.0f, 1.0f);
    bool finite = true;
    for (int round = 0; round < 300; ++round)
    {
        // random parameters, random block sizes, lookahead flips
        for (auto* prm : p.getParameters())
            prm->setValueNotifyingHost ((dist (rng) + 1.0f) * 0.5f);
        if (round % 50 == 0) p.prepareToPlay (round % 100 == 0 ? 44100.0 : 96000.0, 1024);
        const int n = 1 + (int) ((dist (rng) + 1.0f) * 512.0f);
        AudioBuffer<float> io (2, n);
        for (int i = 0; i < n; ++i) { io.setSample (0, i, dist (rng) * 10.0f); io.setSample (1, i, dist (rng)); }
        MidiBuffer m;
        p.processBlock (io, m);
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < n; ++i)
                finite &= std::isfinite (io.getSample (ch, i));
    }
    CHECK (finite, "300 random parameter/block-size rounds: output always finite");

    // state round trip
    MemoryBlock mb;
    p.getStateInformation (mb);
    EnvShaperProcessor q;
    q.setStateInformation (mb.getData(), (int) mb.getSize());
    bool same = true;
    for (int i = 0; i < p.getParameters().size(); ++i)
    {
        const auto a = p.getParameters()[i]->getCurrentValueAsText(), b = q.getParameters()[i]->getCurrentValueAsText();
        if (a != b) { same = false; std::printf ("  %s: %s vs %s\n", p.getParameters()[i]->getName (64).toRawUTF8(), a.toRawUTF8(), b.toRawUTF8()); }
    }
    CHECK (same, "state save/load round trip");
}

static void snapshot (const char* path, int w, int h, float ph)
{
    EnvShaperProcessor p;
    p.prepareToPlay (48000.0, 256);
    // a decaying hit so the waveform shows
    AudioBuffer<float> io (2, 48000);
    io.clear();
    std::mt19937 rng (3);
    std::uniform_real_distribution<float> dist (-1.0f, 1.0f);
    for (int i = 0; i < 48000; ++i)
    {
        const float t = (float) i / 48000.0f;
        const float v = 0.8f * std::exp (-t / 0.12f) * (0.7f * std::sin (6.2832f * 70.0f * t) + 0.3f * dist (rng));
        io.setSample (0, i, v); io.setSample (1, i, v);
    }
    process (p, io, 256);
    p.playhead = ph;
    p.editorWidth = w; p.editorHeight = h;
    std::unique_ptr<AudioProcessorEditor> ed (p.createEditor());
    ed->setSize (w, h);
    if (auto* t = dynamic_cast<Timer*> (ed.get())) t->stopTimer();
    for (auto* c : ed->getChildren()) if (c->getComponentID().isEmpty()) {}
    // let the graph pull the captured hit
    for (int i = 0; i < ed->getNumChildComponents(); ++i)
        if (auto* gph = dynamic_cast<EnvGraph*> (ed->getChildComponent (i))) gph->refresh();
    auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
    File (path).deleteFile();
    FileOutputStream os { File (path) };
    PNGImageFormat().writeImageToStream (img, os);
}

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init;
    if (argc > 1) { snapshot (argv[1], 900, 560, 0.42f); snapshot ((String (argv[1]) + "_big.png").toRawUTF8(), 1350, 840, -1.0f); return 0; }
    for (double sr : { 44100.0, 48000.0, 96000.0 })
        for (bool look : { true, false })
            for (int block : { 1, 64, 517 })
                transparency (sr, look, block);
    triggering();
    steadyTone();
    stress();
    std::printf (failures == 0 ? "\nALL PASSED\n" : "\n%d FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
