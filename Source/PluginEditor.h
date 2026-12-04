#pragma once
#include "PluginProcessor.h"
#include <memory>
#include <vector>

//==============================================================================
class SpaceLookAndFeel : public juce::LookAndFeel_V4
{
public:
    SpaceLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool, int, int, int, int, juce::ComboBox&) override;
};

//==============================================================================
class DeanSynthAudioProcessorEditor : public juce::AudioProcessorEditor,
                                      private juce::Timer
{
public:
    explicit DeanSynthAudioProcessorEditor (DeanSynthAudioProcessor&);
    ~DeanSynthAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    enum class Fmt { Percent, Hz, HzFine, Sec, Cents, Semi, Db, Q };

    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    struct Item { juce::Label* label; juce::Component* comp; };
    struct Panel
    {
        juce::String title;
        juce::Rectangle<int> bounds;
        std::vector<Item> items;
    };

    struct Star { float x, y, size, phase, speed; juce::Colour colour; };

    Panel& addPanel (const juce::String& title);
    void addKnob (Panel&, const char* id, const char* name, Fmt);
    void addChoice (Panel&, const char* id, const char* name, const juce::StringArray& options);
    void drawEqCurve (juce::Graphics&, juce::Rectangle<int> area);
    void buildBackground();
    void timerCallback() override;
    static juce::String formatValue (Fmt, double);

    DeanSynthAudioProcessor& proc;
    SpaceLookAndFeel laf;

    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<Panel> panels;

    struct Choice
    {
        juce::ComboBox box;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;
    };
    std::vector<std::unique_ptr<Choice>> choices;
    int eqPanel = -1;

    juce::ToggleButton monoButton { "MONO / LEGATO" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> monoAttachment;

    juce::ComboBox presetBox;
    juce::TextButton prevButton { "<" }, nextButton { ">" };

    std::vector<Star> stars;
    juce::Image background;
    juce::Rectangle<int> headerArea;
    float time = 0.f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DeanSynthAudioProcessorEditor)
};
