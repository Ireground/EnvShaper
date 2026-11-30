#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"

namespace Pal
{
    const juce::Colour bgTop { 0xff22303f }, bgBottom { 0xff111a23 }, panel { 0xff0e161f }, panelEdge { 0xff2a3a4b },
        text { 0xffe9eef3 }, dim { 0xff8394a6 }, faint { 0xff3b4d60 }, blue { 0xff5ab4e8 }, gold { 0xfff2c14e },
        knobTop { 0xff3c4c5e }, knobBottom { 0xff17212b }, graphBg { 0xff0a1118 };
}

juce::Font uiFont (float h, bool bold = false);

//==============================================================================
class ProRLook : public juce::LookAndFeel_V4
{
public:
    ProRLook();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool over, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    float uiScale = 1.0f;
};

//==============================================================================
class Knob : public juce::Component, private juce::Slider::Listener
{
public:
    Knob (EnvShaperProcessor&, const juce::String& paramId, const juce::String& title,
          const juce::String& lo, const juce::String& hi, bool big = false);
    ~Knob() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void mouseUp (const juce::MouseEvent&) override { repaint(); }

    juce::Slider slider;
private:
    void sliderValueChanged (juce::Slider*) override { repaint(); }
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    juce::String title, lo, hi;
    bool big;
};

//==============================================================================
class EnvGraph : public juce::Component
{
public:
    explicit EnvGraph (EnvShaperProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

    void refresh();   // called by the editor's timer
    float uiScale = 1.0f;

private:
    // targets: 0..3 = points, 10..12 = curve handles of segments 1..3
    int hitTest (juce::Point<float>) const;
    juce::Point<float> pointPos (const Env::Shape&, int i) const;
    bool handlePos (const Env::Shape&, int seg, juce::Point<float>& out) const;
    float xToPx (float u) const { return plot.getX() + u * plot.getWidth(); }
    float yToPx (float y) const { return plot.getBottom() - y * plot.getHeight(); }
    float pxToX (float px) const { return juce::jlimit (0.0f, 1.0f, (px - plot.getX()) / plot.getWidth()); }
    float pxToY (float py) const { return juce::jlimit (0.0f, 1.0f, (plot.getBottom() - py) / plot.getHeight()); }
    juce::StringArray paramsFor (int target) const;
    juce::String timeText (float u) const;

    EnvShaperProcessor& proc;
    juce::Rectangle<float> plot;
    int hover = -1, dragging = -1;
    std::array<float, EnvShaperProcessor::numBins> peaks {};
    int lastVersion = -1;
    float lastPlayhead = -1.0f;
};

//==============================================================================
class EnvShaperEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit EnvShaperEditor (EnvShaperProcessor&);
    ~EnvShaperEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void savePreset();
    void loadPreset();

    EnvShaperProcessor& proc;
    ProRLook look;
    Knob sensitivity, time, mix, output;
    EnvGraph graph;
    juce::ToggleButton lookahead { "Lookahead 2 ms" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> lookAttachment;
    juce::ComboBox shapes;
    juce::TextButton saveButton { "SAVE AS" }, loadButton { "LOAD" };
    std::unique_ptr<juce::FileChooser> chooser;

    juce::Rectangle<int> headerArea, knobArea;
    juce::Rectangle<float> led;
    float sc = 1.0f, flash = 0.0f;
    int lastTrigger = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EnvShaperEditor)
};
