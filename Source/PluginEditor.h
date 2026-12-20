#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

class GrooveDustLookAndFeel : public juce::LookAndFeel_V4
{
public:
    GrooveDustLookAndFeel();

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider& slider) override;

    void drawButtonBackground(juce::Graphics& g, juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override;

    void drawButtonText(juce::Graphics& g, juce::TextButton& button,
                        bool shouldDrawButtonAsHighlighted,
                        bool shouldDrawButtonAsDown) override;

    void drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                      int buttonX, int buttonY, int buttonW, int buttonH,
                      juce::ComboBox& box) override;
};

class GrooveDustAudioProcessorEditor : public juce::AudioProcessorEditor,
                                       private juce::Timer
{
public:
    explicit GrooveDustAudioProcessorEditor(GrooveDustAudioProcessor& processor);
    ~GrooveDustAudioProcessorEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void timerCallback() override;
    void applyEraPreset(int eraIndex);

    void configureKnob(juce::Slider& slider, juce::Label& label, const juce::String& title,
                       juce::Colour accentColour, const juce::String& suffix = "%",
                       bool useParamFormatter = false, int decimals = 1);
    void configureCombo(juce::ComboBox& box, juce::Label& label, const juce::String& title,
                        const juce::StringArray& items);
    void configureToggle(juce::TextButton& button, const juce::String& title,
                         juce::Colour activeColour);
    void drawCard(juce::Graphics& g, juce::Rectangle<float> bounds, const juce::String& title) const;

    GrooveDustAudioProcessor& audioProcessor;
    GrooveDustLookAndFeel lnf;

    // Animated vinyl disc angle
    float platterAngle = 0.0f;

    // Surface & Noise knobs
    juce::Slider mechSlider, wearSlider, elecSlider, dustSlider, scratchSlider;
    juce::Label  mechLabel,  wearLabel,  elecLabel,  dustLabel,  scratchLabel;

    // Tone & Warp knobs
    juce::Slider loCutSlider, hiCutSlider, warpSlider;
    juce::Label  loCutLabel,  hiCutLabel,  warpLabel;

    // Header I/O knobs
    juce::Slider inputSlider, outputSlider;
    juce::Label  inputLabel,  outputLabel;

    // Clean 2x2 selectors
    juce::ComboBox yearBox, rpmBox, warpModelBox, humBox;
    juce::Label    yearLabel, rpmLabel, warpModelLabel, humLabel;

    // Bottom action toggles
    juce::TextButton lofiButton, monoButton, spinDownButton;

    // APVTS attachments
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAttachment> mechAtt, wearAtt, elecAtt, dustAtt, scratchAtt;
    std::unique_ptr<SliderAttachment> loCutAtt, hiCutAtt, warpAtt;
    std::unique_ptr<SliderAttachment> inputAtt, outputAtt;
    std::unique_ptr<juce::ParameterAttachment> yearParamAtt;
    std::unique_ptr<ComboAttachment>  rpmAtt, warpModelAtt, humAtt;
    std::unique_ptr<ButtonAttachment> lofiAtt, monoAtt, spinDownAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GrooveDustAudioProcessorEditor)
};
