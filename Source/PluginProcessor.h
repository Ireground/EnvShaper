#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include <vector>
#include "EnvCurve.h"

namespace ParamIDs
{
    inline const juce::String y0 { "startLevel" }, x1 { "p1Time" }, y1 { "p1Level" }, x2 { "p2Time" }, y2 { "p2Level" },
        x3 { "p3Time" }, y3 { "p3Level" }, b1 { "bend1" }, b2 { "bend2" }, b3 { "bend3" },
        time { "time" }, sens { "sensitivity" }, mix { "mix" }, output { "output" }, lookahead { "lookahead" };
}

struct ShapePreset { const char* name; Env::Shape shape; float timeMs; };
const std::vector<ShapePreset>& builtInShapes();

//==============================================================================
class EnvShaperProcessor : public juce::AudioProcessor,
                           private juce::AudioProcessorValueTreeState::Listener,
                           private juce::AsyncUpdater
{
public:
    EnvShaperProcessor();
    ~EnvShaperProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "EnvShaper"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // presets (Save As / Load)
    juce::ValueTree presetState();
    void loadPresetState (const juce::ValueTree&);

    // GUI helpers
    Env::Shape currentShape() const;
    void setParam (const juce::String& id, float value);
    void beginGesture (const juce::String& id);
    void endGesture (const juce::String& id);
    void applyShape (const ShapePreset&);

    juce::AudioProcessorValueTreeState apvts;
    int editorWidth = 900, editorHeight = 560;

    // display data (written by the audio thread, read by the editor)
    static constexpr int numBins = 360;
    std::array<std::atomic<float>, numBins> hitPeaks {};
    std::atomic<int> hitVersion { 0 };
    std::atomic<float> playhead { -1.0f };   // 0..1 while the envelope runs, -1 when idle
    std::atomic<int> triggerCount { 0 };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void parameterChanged (const juce::String&, float) override;
    void handleAsyncUpdate() override;
    void rebuildTable (const Env::Shape&);
    float tableGain (float u) const;
    void publishCapture();

    std::atomic<float>* p[10] {};
    std::atomic<float>* pTime = nullptr; std::atomic<float>* pSens = nullptr;
    std::atomic<float>* pMix = nullptr;  std::atomic<float>* pOut = nullptr; std::atomic<float>* pLook = nullptr;

    double sr = 44100.0;

    // gain lookup table for the curve
    static constexpr int tableSize = 2048;
    std::array<float, tableSize + 1> table {};
    Env::Shape tableShape; bool tableValid = false;
    float endGain = 0.0f;

    // lookahead delay
    juce::AudioBuffer<float> delay;
    int delaySize = 1, writePos = 0;
    std::atomic<int> lookSamples { 0 };
    int activeLook = 0;

    // detector
    float fastEnv = 0, slowEnv = 0, fastRel = 0, slowCoef = 0;
    bool armed = true;
    int holdoff = 0, holdoffLen = 0;

    // envelope state
    enum class Stage { idle, waiting, ramp, curve };
    Stage stage = Stage::idle;
    int waitLeft = 0, rampLeft = 0, rampLen = 1;
    float rampFrom = 0.0f;
    double phase = 0.0;
    float gain = 0.0f, gainCoef = 0.0f;

    juce::SmoothedValue<float> mixSm, outSm;

    // hit capture
    std::array<float, numBins> capture {};
    bool capturing = false;
    int capturedBins = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EnvShaperProcessor)
};
