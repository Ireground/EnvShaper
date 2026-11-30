#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;

//==============================================================================
const std::vector<ShapePreset>& builtInShapes()
{
    //                         y0     x1     y1     x2     y2     x3     y3     b1     b2     b3     time ms
    static const std::vector<ShapePreset> shapes {
        { "Default (Shorter Tail)", { 1.0f,  0.03f, 1.0f,  0.35f, 1.0f,  1.0f,  0.0f,  0.0f,  0.0f,  0.35f }, 300.0f },
        { "Neutral (No Change)",    { 1.0f,  0.0f,  1.0f,  0.5f,  1.0f,  1.0f,  1.0f,  0.0f,  0.0f,  0.0f  }, 300.0f },
        { "Tight Kick",             { 1.0f,  0.0f,  1.0f,  0.25f, 1.0f,  0.8f,  0.0f,  0.0f,  0.0f,  0.5f  }, 250.0f },
        { "Punchy Snare",           { 1.0f,  0.0f,  1.0f,  0.2f,  1.0f,  0.9f,  0.45f, 0.0f,  0.0f,  0.3f  }, 300.0f },
        { "Short Hat",              { 1.0f,  0.0f,  1.0f,  0.15f, 1.0f,  0.7f,  0.0f,  0.0f,  0.0f,  0.4f  }, 80.0f  },
        { "Soften Attack",          { 0.55f, 0.12f, 1.0f,  0.5f,  1.0f,  1.0f,  1.0f, -0.4f,  0.0f,  0.0f  }, 60.0f  },
        { "Pluck",                  { 1.0f,  0.0f,  1.0f,  0.05f, 1.0f,  1.0f,  0.0f,  0.0f,  0.0f, -0.5f  }, 400.0f },
        { "Gate Tail",              { 1.0f,  0.0f,  1.0f,  0.7f,  1.0f,  0.75f, 0.0f,  0.0f,  0.0f,  0.0f  }, 400.0f },
        { "Swell",                  { 0.0f,  0.8f,  1.0f,  0.9f,  1.0f,  1.0f,  1.0f,  0.5f,  0.0f,  0.0f  }, 500.0f },
    };
    return shapes;
}

static String levelText (float y, int)
{
    if (y <= 0.0f) return "-inf dB";
    const float db = Env::yToDb (y);
    return (std::abs (db) < 0.05f ? String ("0.0") : String (db, 1)) + " dB";
}

AudioProcessorValueTreeState::ParameterLayout EnvShaperProcessor::createLayout()
{
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    const auto& d = builtInShapes().front();
    auto pct = [] (float v, int) { return String (roundToInt (v * 100.0f)) + " %"; };
    auto bendTxt = [] (float v, int) { const int n = roundToInt (v * 100.0f); return n == 0 ? String ("Straight") : String (n); };

    auto level = [&] (const String& id, const String& name, float def)
    {
        p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (0.0f, 1.0f), def,
                                                            AudioParameterFloatAttributes().withStringFromValueFunction (levelText)));
    };
    auto when = [&] (const String& id, const String& name, float def)
    {
        p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (0.0f, 1.0f), def,
                                                            AudioParameterFloatAttributes().withStringFromValueFunction (pct)));
    };
    auto bend = [&] (const String& id, const String& name, float def)
    {
        p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (-1.0f, 1.0f), def,
                                                            AudioParameterFloatAttributes().withStringFromValueFunction (bendTxt)));
    };

    level (ParamIDs::y0, "Start Level", d.shape.y0);
    when  (ParamIDs::x1, "Attack Time", d.shape.x1);
    level (ParamIDs::y1, "Attack Level", d.shape.y1);
    when  (ParamIDs::x2, "Hold Time", d.shape.x2);
    level (ParamIDs::y2, "Hold Level", d.shape.y2);
    when  (ParamIDs::x3, "Release Time", d.shape.x3);
    level (ParamIDs::y3, "End Level", d.shape.y3);
    bend  (ParamIDs::b1, "Attack Curve", d.shape.b1);
    bend  (ParamIDs::b2, "Hold Curve", d.shape.b2);
    bend  (ParamIDs::b3, "Release Curve", d.shape.b3);

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::time, 1 }, "Time",
        NormalisableRange<float> (10.0f, 2000.0f, 0.0f, 0.35f), d.timeMs, AudioParameterFloatAttributes().withLabel ("ms")
            .withStringFromValueFunction ([] (float v, int) { return v >= 1000.0f ? String (v / 1000.0f, 2) + " s" : String (roundToInt (v)) + " ms"; })));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::sens, 1 }, "Sensitivity",
        NormalisableRange<float> (0.0f, 1.0f), 0.5f, AudioParameterFloatAttributes().withStringFromValueFunction (pct)));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::mix, 1 }, "Mix",
        NormalisableRange<float> (0.0f, 1.0f), 1.0f, AudioParameterFloatAttributes().withStringFromValueFunction (pct)));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::output, 1 }, "Output",
        NormalisableRange<float> (-24.0f, 12.0f), 0.0f, AudioParameterFloatAttributes().withLabel ("dB")
            .withStringFromValueFunction ([] (float v, int) { return (v > 0.04f ? "+" : "") + String (v, 1) + " dB"; })));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { ParamIDs::lookahead, 1 }, "Lookahead", true));
    return { p.begin(), p.end() };
}

EnvShaperProcessor::EnvShaperProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", AudioChannelSet::stereo(), true)
                          .withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "EnvShaper", createLayout())
{
    const String* ids[] = { &ParamIDs::y0, &ParamIDs::x1, &ParamIDs::y1, &ParamIDs::x2, &ParamIDs::y2,
                            &ParamIDs::x3, &ParamIDs::y3, &ParamIDs::b1, &ParamIDs::b2, &ParamIDs::b3 };
    for (int i = 0; i < 10; ++i) p[i] = apvts.getRawParameterValue (*ids[i]);
    pTime = apvts.getRawParameterValue (ParamIDs::time);
    pSens = apvts.getRawParameterValue (ParamIDs::sens);
    pMix  = apvts.getRawParameterValue (ParamIDs::mix);
    pOut  = apvts.getRawParameterValue (ParamIDs::output);
    pLook = apvts.getRawParameterValue (ParamIDs::lookahead);
    apvts.addParameterListener (ParamIDs::lookahead, this);
    for (auto& b : hitPeaks) b.store (0.0f);
}

EnvShaperProcessor::~EnvShaperProcessor()
{
    apvts.removeParameterListener (ParamIDs::lookahead, this);
    cancelPendingUpdate();
}

bool EnvShaperProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != AudioChannelSet::mono() && out != AudioChannelSet::stereo()) return false;
    return layouts.getMainInputChannelSet() == out;
}

//==============================================================================
Env::Shape EnvShaperProcessor::currentShape() const
{
    Env::Shape s;
    s.y0 = p[0]->load(); s.x1 = p[1]->load(); s.y1 = p[2]->load(); s.x2 = p[3]->load(); s.y2 = p[4]->load();
    s.x3 = p[5]->load(); s.y3 = p[6]->load(); s.b1 = p[7]->load(); s.b2 = p[8]->load(); s.b3 = p[9]->load();
    return s;
}

void EnvShaperProcessor::rebuildTable (const Env::Shape& s)
{
    for (int i = 0; i <= tableSize; ++i)
        table[(size_t) i] = Env::yToGain (Env::evalY (s, (float) i / (float) tableSize));
    endGain = Env::yToGain (s.y3);
    tableShape = s;
    tableValid = true;
}

float EnvShaperProcessor::tableGain (float u) const
{
    const float pos = jlimit (0.0f, 1.0f, u) * (float) tableSize;
    const int i = jmin ((int) pos, tableSize - 1);
    const float a = table[(size_t) i], b = table[(size_t) i + 1];
    return a + (b - a) * (pos - (float) i);
}

void EnvShaperProcessor::parameterChanged (const String&, float) { triggerAsyncUpdate(); }

void EnvShaperProcessor::handleAsyncUpdate()
{
    const int L = pLook->load() > 0.5f ? roundToInt (0.002 * sr) : 0;
    if (L != lookSamples.load())
    {
        lookSamples = L;
        setLatencySamples (L);
    }
}

void EnvShaperProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    const int L = pLook->load() > 0.5f ? roundToInt (0.002 * sr) : 0;
    lookSamples = L;
    activeLook = L;
    setLatencySamples (L);

    delaySize = (int) std::ceil (0.002 * sr) + 2;
    delay.setSize (2, delaySize);
    delay.clear();
    writePos = 0;

    fastRel  = (float) std::exp (-1.0 / (0.050 * sr));
    slowCoef = (float) (1.0 - std::exp (-1.0 / (0.020 * sr)));
    gainCoef = (float) (1.0 - std::exp (-1.0 / (0.0001 * sr)));
    holdoffLen = roundToInt (0.020 * sr);
    fastEnv = slowEnv = 0.0f;
    armed = true; holdoff = 0;

    rebuildTable (currentShape().sanitised());
    stage = Stage::idle;
    waitLeft = -1; rampLeft = 0;
    gain = endGain;
    phase = 0.0;
    capturing = false;
    playhead = -1.0f;

    mixSm.reset (sr, 0.02); mixSm.setCurrentAndTargetValue (pMix->load());
    outSm.reset (sr, 0.02); outSm.setCurrentAndTargetValue (Decibels::decibelsToGain (pOut->load()));
}

void EnvShaperProcessor::publishCapture()
{
    for (int i = 0; i < numBins; ++i)
        hitPeaks[(size_t) i].store (capture[(size_t) i], std::memory_order_relaxed);
    hitVersion.fetch_add (1);
    capturing = false;
}

void EnvShaperProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer&)
{
    ScopedNoDenormals noDenormals;
    const int numCh = jmin (2, getTotalNumInputChannels(), buffer.getNumChannels());
    const int n = buffer.getNumSamples();
    for (int ch = numCh; ch < buffer.getNumChannels(); ++ch) buffer.clear (ch, 0, n);
    if (numCh == 0) return;

    // lookahead switched? restart the delay line cleanly
    if (const int L = lookSamples.load(); L != activeLook)
    {
        activeLook = jlimit (0, delaySize - 2, L);
        delay.clear();
        writePos = 0;
    }

    const auto shape = currentShape().sanitised();
    if (! tableValid || shape != tableShape) rebuildTable (shape);

    const int L = activeLook;
    const int R = L > 0 ? jlimit (1, L, roundToInt (0.001 * sr)) : jmax (1, roundToInt (0.0003 * sr));
    const double total = jmax (1.0, (double) pTime->load() * 0.001 * sr);

    // sensitivity -> how far the fast level must jump above the slow level (15 dB .. 2 dB)
    const float thrDb = 15.0f - 13.0f * jlimit (0.0f, 1.0f, pSens->load());
    const float thrLin = Decibels::decibelsToGain (thrDb);
    const float rearmLin = Decibels::decibelsToGain (jmax (0.5f, thrDb - 1.5f));
    const float floorLin = Decibels::decibelsToGain (-50.0f);

    mixSm.setTargetValue (pMix->load());
    outSm.setTargetValue (Decibels::decibelsToGain (pOut->load()));

    float* data[2] = { buffer.getWritePointer (0), buffer.getWritePointer (numCh > 1 ? 1 : 0) };
    float* dl[2] = { delay.getWritePointer (0), delay.getWritePointer (1) };

    for (int i = 0; i < n; ++i)
    {
        // ---- detector (on the undelayed input) ----
        float x = 0.0f;
        for (int ch = 0; ch < numCh; ++ch) x = jmax (x, std::abs (data[ch][i]));
        fastEnv = x > fastEnv ? x : fastEnv * fastRel;
        slowEnv = x > slowEnv ? slowEnv + (x - slowEnv) * slowCoef : jmax (x, slowEnv * fastRel);
        if (holdoff > 0) --holdoff;

        if (armed)
        {
            if (holdoff == 0 && fastEnv > floorLin && fastEnv > slowEnv * thrLin && waitLeft < 0)
            {
                armed = false;
                holdoff = holdoffLen;
                waitLeft = jmax (0, L - R);   // so the curve starts right on the hit in the delayed audio
                triggerCount.fetch_add (1, std::memory_order_relaxed);
            }
        }
        else if (holdoff == 0 && fastEnv < slowEnv * rearmLin)
        {
            armed = true;
        }

        // ---- lookahead delay ----
        float d[2];
        const int readPos = (writePos - L + delaySize) % delaySize;
        for (int ch = 0; ch < numCh; ++ch)
        {
            dl[ch][writePos] = data[ch][i];
            d[ch] = dl[ch][readPos];
        }
        if (++writePos >= delaySize) writePos = 0;

        // ---- envelope ----
        if (waitLeft >= 0)
        {
            if (waitLeft == 0)
            {
                stage = Stage::ramp;
                rampFrom = gain;
                rampLeft = R;
                rampLen = R;
            }
            --waitLeft;
        }

        float target = endGain;
        bool direct = false;
        if (stage == Stage::ramp)
        {
            const float g0 = table[0];
            --rampLeft;
            target = rampFrom + (g0 - rampFrom) * (1.0f - (float) rampLeft / (float) rampLen);
            direct = true;
            if (rampLeft <= 0)
            {
                target = g0;
                if (capturing) publishCapture();
                stage = Stage::curve;
                phase = 0.0;
                capture.fill (0.0f);
                capturing = true;
            }
        }
        else if (stage == Stage::curve)
        {
            const float u = (float) (phase / total);
            if (u >= 1.0f)
            {
                stage = Stage::idle;
                target = endGain;
                if (capturing) publishCapture();
            }
            else
            {
                target = tableGain (u);
                if (capturing)
                {
                    float peak = 0.0f;
                    for (int ch = 0; ch < numCh; ++ch) peak = jmax (peak, std::abs (d[ch]));
                    auto& bin = capture[(size_t) jmin (numBins - 1, (int) (u * numBins))];
                    bin = jmax (bin, peak);
                }
                phase += 1.0;
            }
        }

        if (direct) gain = target;
        else
        {
            gain += (target - gain) * gainCoef;
            if (std::abs (target - gain) < 1.0e-6f) gain = target;   // land exactly (unity stays bit-exact)
        }

        // ---- apply: only gain changes, nothing else touches the sound ----
        const float m = mixSm.getNextValue();
        const float o = outSm.getNextValue();
        const float wetGain = gain * m, dryGain = 1.0f - m;
        for (int ch = 0; ch < numCh; ++ch)
            data[ch][i] = (d[ch] * wetGain + d[ch] * dryGain) * o;
    }

    playhead.store (stage == Stage::curve ? (float) (phase / total) : -1.0f, std::memory_order_relaxed);
}

//==============================================================================
void EnvShaperProcessor::setParam (const String& id, float value)
{
    if (auto* prm = apvts.getParameter (id))
        prm->setValueNotifyingHost (prm->convertTo0to1 (value));
}
void EnvShaperProcessor::beginGesture (const String& id) { if (auto* prm = apvts.getParameter (id)) prm->beginChangeGesture(); }
void EnvShaperProcessor::endGesture (const String& id)   { if (auto* prm = apvts.getParameter (id)) prm->endChangeGesture(); }

void EnvShaperProcessor::applyShape (const ShapePreset& sp)
{
    const auto& s = sp.shape;
    const std::pair<const String*, float> values[] = {
        { &ParamIDs::y0, s.y0 }, { &ParamIDs::x1, s.x1 }, { &ParamIDs::y1, s.y1 }, { &ParamIDs::x2, s.x2 }, { &ParamIDs::y2, s.y2 },
        { &ParamIDs::x3, s.x3 }, { &ParamIDs::y3, s.y3 }, { &ParamIDs::b1, s.b1 }, { &ParamIDs::b2, s.b2 }, { &ParamIDs::b3, s.b3 },
        { &ParamIDs::time, sp.timeMs } };
    for (auto& [id, v] : values) { beginGesture (*id); setParam (*id, v); endGesture (*id); }
}

ValueTree EnvShaperProcessor::presetState()
{
    auto state = apvts.copyState();
    state.removeProperty ("editorW", nullptr);
    state.removeProperty ("editorH", nullptr);
    return state;
}

void EnvShaperProcessor::loadPresetState (const ValueTree& t)
{
    if (t.hasType (apvts.state.getType()))
        apvts.replaceState (t.createCopy());
}

void EnvShaperProcessor::getStateInformation (MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("editorW", editorWidth, nullptr);
    state.setProperty ("editorH", editorHeight, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void EnvShaperProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto state = ValueTree::fromXml (*xml);
            editorWidth = (int) state.getProperty ("editorW", editorWidth);
            editorHeight = (int) state.getProperty ("editorH", editorHeight);
            apvts.replaceState (state);
        }
}

AudioProcessorEditor* EnvShaperProcessor::createEditor() { return new EnvShaperEditor (*this); }

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new EnvShaperProcessor(); }
