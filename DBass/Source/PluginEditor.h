#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

//==============================================================================
namespace Theme
{
    inline const juce::Colour bg         { 0xff0e0f12 };
    inline const juce::Colour bgTop      { 0xff16181c };
    inline const juce::Colour card       { 0xff181a1f };
    inline const juce::Colour cardEdge   { 0xff2a2d34 };
    inline const juce::Colour text       { 0xffe9eaee };
    inline const juce::Colour dim        { 0xff8b8f99 };
    inline const juce::Colour accent     { 0xffffb020 };
    inline const juce::Colour track      { 0xff2b2e35 };
    inline const juce::Colour knobTop    { 0xff33363e };
    inline const juce::Colour knobBottom { 0xff1a1c21 };
    inline const juce::Colour ledGreen   { 0xff3ddc84 };
    inline const juce::Colour ledRed     { 0xffff4d3d };
}

//==============================================================================
// Flat modern look: thin arc knobs with a lit value arc, power LEDs, flat buttons.
class DBassLookAndFeel : public juce::LookAndFeel_V4
{
public:
    DBassLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider&) override;

    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                               bool highlighted, bool down) override;

    juce::Font getLabelFont (juce::Label&) override;
};

//==============================================================================
// Segmented LED level meter with peak hold (green / amber / red).
class LedMeter : public juce::Component, private juce::Timer
{
public:
    explicit LedMeter (std::atomic<float>& levelSource);
    ~LedMeter() override;

    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;

    std::atomic<float>& source;
    float displayDb = -80.0f, peakDb = -80.0f;
    int holdFrames = 0;
};

//==============================================================================
// Glowing VU meter: amber backlight that brightens with level, swinging needle.
class VUMeter : public juce::Component, private juce::Timer
{
public:
    explicit VUMeter (std::atomic<float>& levelSource);
    ~VUMeter() override;

    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;

    std::atomic<float>& level;
    float needle = 0.0f;   // 0..1
};

//==============================================================================
class DBassAudioProcessorEditor  : public juce::AudioProcessorEditor,
                                   private juce::Timer
{
public:
    DBassAudioProcessorEditor (DBassAudioProcessor&);
    ~DBassAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob
    {
        juce::Slider slider;
        juce::Label  label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    struct Card
    {
        juce::String title;
        juce::Rectangle<int> bounds;
    };

    void timerCallback() override;
    void addKnob (Knob& k, const juce::String& text, const char* paramId, const juce::String& suffix);
    void addPower (juce::ToggleButton& b,
                   std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>& a,
                   const char* paramId);
    void refreshPresetList (const juce::String& selectName = {});
    void presetChosen();
    void stepPreset (int delta);
    void askToSavePreset();

    DBassAudioProcessor& audioProcessor;
    DBassLookAndFeel look;

    Knob gainKnob, gateKnob, threshKnob, ratioKnob, makeupKnob,
         driveKnob, blendKnob, bassKnob, midKnob, midFreqKnob, trebleKnob, masterKnob;

    juce::ToggleButton compPower, drivePower, tonePower;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> compPowerAtt, drivePowerAtt, tonePowerAtt;

    LedMeter inMeter, outMeter;
    VUMeter  vuMeter;

    juce::ComboBox   presetBox;
    juce::TextButton prevButton { "<" }, nextButton { ">" }, saveButton { "SAVE" };
    juce::Array<juce::File> userPresetFiles;

    std::vector<Card> cards;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DBassAudioProcessorEditor)
};
