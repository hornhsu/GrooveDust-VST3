#include "PluginEditor.h"

#include <cmath>

namespace theme
{
    const juce::Colour bgTop       { 0xFF15181F };
    const juce::Colour bgBottom    { 0xFF0C0E13 };
    const juce::Colour cardTop     { 0xFF1D212B };
    const juce::Colour cardBottom  { 0xFF14171F };
    const juce::Colour cardBorder  { 0xFF282E3B };
    const juce::Colour cardHiLight { 0xFF353D4E };
    const juce::Colour fieldBg     { 0xFF0E1117 };
    const juce::Colour track       { 0xFF282E3A };
    const juce::Colour accent      { 0xFFF0A04B }; // Warm vinyl gold
    const juce::Colour copper      { 0xFFD96B43 }; // Analog wear copper
    const juce::Colour accentBlue  { 0xFF4CC2CC }; // Vintage teal
    const juce::Colour accentRed   { 0xFFE05252 }; // Brake crimson
    const juce::Colour textPrimary { 0xFFF2EFE9 };
    const juce::Colour textMuted   { 0xFF8A94A6 };
    const juce::Colour textDark    { 0xFF101319 };
}

// ==============================================================================
// GrooveDustLookAndFeel
// ==============================================================================

GrooveDustLookAndFeel::GrooveDustLookAndFeel()
{
    setColour(juce::ResizableWindow::backgroundColourId, theme::bgBottom);
    setColour(juce::Slider::textBoxTextColourId, theme::textPrimary);
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour(juce::ComboBox::backgroundColourId, theme::fieldBg);
    setColour(juce::ComboBox::textColourId, theme::textPrimary);
    setColour(juce::ComboBox::outlineColourId, theme::cardBorder);
    setColour(juce::ComboBox::arrowColourId, theme::textMuted);
    setColour(juce::PopupMenu::backgroundColourId, theme::cardTop);
    setColour(juce::PopupMenu::textColourId, theme::textPrimary);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, theme::accent.withAlpha(0.24f));
    setColour(juce::PopupMenu::highlightedTextColourId, theme::textPrimary);
}

void GrooveDustLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                             float sliderPosProportional, float rotaryStartAngle,
                                             float rotaryEndAngle, juce::Slider& slider)
{
    const auto accentCol = slider.findColour(juce::Slider::rotarySliderFillColourId);
    const auto rawBounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                                  static_cast<float>(width), static_cast<float>(height));
    const bool isCompact = (juce::jmin(rawBounds.getWidth(), rawBounds.getHeight()) < 48.0f);
    const auto bounds = rawBounds.reduced(isCompact ? 1.5f : 4.5f);
    const float radius = juce::jmax(10.0f, juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f - (isCompact ? 1.0f : 3.0f));
    const auto centre = bounds.getCentre();
    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);
    const float strokeW = isCompact ? 2.4f : 3.2f;

    // Subtle radial graduation ticks on full-size knobs
    if (!isCompact)
    {
        constexpr int numTicks = 11;
        const float tickIn = radius + 2.2f;
        const float tickOut = radius + 4.8f;
        for (int i = 0; i < numTicks; ++i)
        {
            const float norm = static_cast<float>(i) / static_cast<float>(numTicks - 1);
            const float a = rotaryStartAngle + norm * (rotaryEndAngle - rotaryStartAngle);
            const float sinA = std::sin(a);
            const float cosA = -std::cos(a);
            const bool lit = norm <= sliderPosProportional + 0.01f;
            g.setColour(lit ? accentCol.withAlpha(0.75f) : theme::cardHiLight.withAlpha(0.65f));
            g.drawLine(centre.x + sinA * tickIn, centre.y + cosA * tickIn,
                       centre.x + sinA * tickOut, centre.y + cosA * tickOut,
                       (i == 0 || i == 5 || i == 10) ? 1.4f : 0.9f);
        }
    }

    // Background arc
    juce::Path bgArc;
    bgArc.addCentredArc(centre.x, centre.y, radius - 1.5f, radius - 1.5f, 0.0f,
                        rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(theme::track);
    g.strokePath(bgArc, juce::PathStrokeType(strokeW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Active value arc with subtle glow
    if (sliderPosProportional > 0.002f)
    {
        juce::Path valArc;
        valArc.addCentredArc(centre.x, centre.y, radius - 1.5f, radius - 1.5f, 0.0f,
                             rotaryStartAngle, angle, true);
        g.setColour(accentCol.withAlpha(0.18f));
        g.strokePath(valArc, juce::PathStrokeType(strokeW + 4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(accentCol);
        g.strokePath(valArc, juce::PathStrokeType(strokeW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Tactile metallic knob body
    const float knobR = juce::jmax(6.0f, radius - (isCompact ? 5.0f : 8.0f));
    g.setColour(juce::Colours::black.withAlpha(0.50f));
    g.fillEllipse(centre.x - knobR, centre.y - knobR + 2.0f, knobR * 2.0f, knobR * 2.0f);

    juce::ColourGradient rimGrad(juce::Colour(0xFF394050), centre.x, centre.y - knobR,
                                 juce::Colour(0xFF14171E), centre.x, centre.y + knobR, false);
    g.setGradientFill(rimGrad);
    g.fillEllipse(centre.x - knobR, centre.y - knobR, knobR * 2.0f, knobR * 2.0f);

    const float faceR = knobR - 1.6f;
    juce::ColourGradient faceGrad(juce::Colour(0xFF272D38), centre.x - faceR * 0.35f, centre.y - faceR * 0.7f,
                                  juce::Colour(0xFF171A21), centre.x + faceR * 0.45f, centre.y + faceR * 0.8f, false);
    g.setGradientFill(faceGrad);
    g.fillEllipse(centre.x - faceR, centre.y - faceR, faceR * 2.0f, faceR * 2.0f);

    g.setColour(juce::Colours::white.withAlpha(0.08f));
    g.drawEllipse(centre.x - faceR, centre.y - faceR, faceR * 2.0f, faceR * 2.0f, 0.9f);

    // Indicator pointer
    juce::Path pointer;
    const float ptrW = isCompact ? 2.0f : 2.5f;
    const float ptrLen = faceR * 0.54f;
    pointer.addRoundedRectangle(-ptrW * 0.5f, -faceR + 2.5f, ptrW, ptrLen, ptrW * 0.5f);
    pointer.applyTransform(juce::AffineTransform::rotation(angle).translated(centre.x, centre.y));
    g.setColour(theme::textPrimary);
    g.fillPath(pointer);
}

void GrooveDustLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                                 const juce::Colour& backgroundColour,
                                                 bool shouldDrawButtonAsHighlighted,
                                                 bool shouldDrawButtonAsDown)
{
    const auto bounds = button.getLocalBounds().toFloat().reduced(1.5f);
    const bool isOn = button.getToggleState();
    const auto onCol = button.findColour(juce::TextButton::buttonOnColourId);

    if (isOn)
    {
        g.setColour(onCol.withAlpha(0.18f));
        g.fillRoundedRectangle(bounds.expanded(1.5f), 8.0f);

        juce::ColourGradient onGrad(onCol.brighter(0.12f), bounds.getX(), bounds.getY(),
                                    onCol.darker(0.16f), bounds.getX(), bounds.getBottom(), false);
        g.setGradientFill(onGrad);
        g.fillRoundedRectangle(bounds, 7.0f);

        g.setColour(onCol.brighter(0.40f).withAlpha(0.85f));
        g.drawRoundedRectangle(bounds, 7.0f, 1.0f);
    }
    else
    {
        auto topCol = backgroundColour.brighter(shouldDrawButtonAsDown ? 0.14f : (shouldDrawButtonAsHighlighted ? 0.08f : 0.03f));
        auto botCol = backgroundColour.darker(0.20f);
        juce::ColourGradient offGrad(topCol, bounds.getX(), bounds.getY(),
                                     botCol, bounds.getX(), bounds.getBottom(), false);
        g.setGradientFill(offGrad);
        g.fillRoundedRectangle(bounds, 7.0f);

        g.setColour(shouldDrawButtonAsHighlighted ? theme::cardHiLight : theme::cardBorder);
        g.drawRoundedRectangle(bounds, 7.0f, 1.0f);
    }

    // Subtle status LED dot
    const float ledR = 3.0f;
    const float ledX = bounds.getX() + 14.0f;
    const float ledY = bounds.getCentreY();
    g.setColour(isOn ? juce::Colours::white.withAlpha(0.88f) : onCol.withAlpha(0.30f));
    g.fillEllipse(ledX - ledR, ledY - ledR, ledR * 2.0f, ledR * 2.0f);
}

void GrooveDustLookAndFeel::drawButtonText(juce::Graphics& g, juce::TextButton& button,
                                           bool, bool)
{
    const bool isOn = button.getToggleState();
    g.setColour(isOn ? theme::textDark : theme::textPrimary.withAlpha(0.90f));
    g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
    auto area = button.getLocalBounds().reduced(6, 0);
    area.removeFromLeft(14);
    g.drawText(button.getButtonText(), area, juce::Justification::centred, false);
}

void GrooveDustLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool,
                                         int, int, int, int, juce::ComboBox&)
{
    const auto bounds = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height)).reduced(0.5f);
    g.setColour(theme::fieldBg);
    g.fillRoundedRectangle(bounds, 6.0f);
    g.setColour(theme::cardBorder);
    g.drawRoundedRectangle(bounds, 6.0f, 1.0f);

    juce::Path chevron;
    const float cx = static_cast<float>(width) - 13.0f;
    const float cy = static_cast<float>(height) * 0.5f;
    chevron.startNewSubPath(cx - 3.8f, cy - 1.8f);
    chevron.lineTo(cx, cy + 2.2f);
    chevron.lineTo(cx + 3.8f, cy - 1.8f);
    g.setColour(theme::textMuted);
    g.strokePath(chevron, juce::PathStrokeType(1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

// ==============================================================================
// GrooveDustAudioProcessorEditor
// ==============================================================================

GrooveDustAudioProcessorEditor::GrooveDustAudioProcessorEditor(GrooveDustAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setLookAndFeel(&lnf);

    // Surface & Noise knobs
    configureKnob(mechSlider,    mechLabel,    "MECHANICAL", theme::accent);
    configureKnob(wearSlider,    wearLabel,    "WEAR",       theme::copper);
    configureKnob(elecSlider,    elecLabel,    "ELECTRICAL", theme::accentBlue);
    configureKnob(dustSlider,    dustLabel,    "DUST",       theme::accent);
    configureKnob(scratchSlider, scratchLabel, "SCRATCH",    theme::copper);

    // Tone & Warp knobs (LO-CUT / HI-CUT / WARP DEPTH)
    configureKnob(loCutSlider, loCutLabel, "LO-CUT", theme::accentBlue, "", true, 0);
    configureKnob(hiCutSlider, hiCutLabel, "HI-CUT", theme::accent,     "", true, 0);
    configureKnob(warpSlider,  warpLabel,  "WARP",   theme::accent,     "%", false, 1);

    // Header I/O knobs
    configureKnob(inputSlider,  inputLabel,  "IN",  theme::textMuted, " dB", false, 1);
    configureKnob(outputSlider, outputLabel, "OUT", theme::accent,    " dB", false, 1);
    inputSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 12);
    outputSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 12);

    // Clean 2x2 dropdown selectors
    configureCombo(yearBox,      yearLabel,      "ERA",   { "1930", "1950", "1960", "1970", "1980", "2000" });
    configureCombo(rpmBox,       rpmLabel,       "RPM",   { "33 RPM", "45 RPM", "78 RPM" });
    configureCombo(warpModelBox, warpModelLabel, "MODEL", { "Sine", "Asymmetric", "Flutter", "Drift" });
    configureCombo(humBox,       humLabel,       "MAINS", { "50 Hz", "60 Hz" });

    // Bottom toggles
    configureToggle(lofiButton,     "LO-FI",     theme::accentBlue);
    configureToggle(monoButton,     "MONO",      theme::accentBlue);
    configureToggle(spinDownButton, "SPIN DOWN", theme::accentRed);

    // Connect APVTS parameters
    auto& vts = audioProcessor.apvts;
    mechAtt      = std::make_unique<SliderAttachment>(vts, "mech",       mechSlider);
    wearAtt      = std::make_unique<SliderAttachment>(vts, "wear",       wearSlider);
    elecAtt      = std::make_unique<SliderAttachment>(vts, "elec",       elecSlider);
    dustAtt      = std::make_unique<SliderAttachment>(vts, "dust",       dustSlider);
    scratchAtt   = std::make_unique<SliderAttachment>(vts, "scratch",    scratchSlider);
    loCutAtt     = std::make_unique<SliderAttachment>(vts, "loCut",      loCutSlider);
    hiCutAtt     = std::make_unique<SliderAttachment>(vts, "hiCut",      hiCutSlider);
    warpAtt      = std::make_unique<SliderAttachment>(vts, "warpDepth",  warpSlider);
    inputAtt     = std::make_unique<SliderAttachment>(vts, "inputGain",  inputSlider);
    outputAtt    = std::make_unique<SliderAttachment>(vts, "outputGain", outputSlider);

    // Year selector syncs bidirectionally; user selection applies era filter defaults
    if (auto* yearParam = vts.getParameter("year"))
    {
        yearParamAtt = std::make_unique<juce::ParameterAttachment>(*yearParam, [this](float newValue)
        {
            const int idx = juce::jlimit(0, 5, juce::roundToInt(newValue));
            yearBox.setSelectedItemIndex(idx, juce::dontSendNotification);
        });
        yearParamAtt->sendInitialUpdate();
    }

    yearBox.onChange = [this]
    {
        const int idx = juce::jlimit(0, 5, yearBox.getSelectedItemIndex());
        if (yearParamAtt)
            yearParamAtt->setValueAsCompleteGesture(static_cast<float>(idx));
        applyEraPreset(idx);
    };

    rpmAtt       = std::make_unique<ComboAttachment>(vts, "rpm",       rpmBox);
    warpModelAtt = std::make_unique<ComboAttachment>(vts, "warpModel", warpModelBox);
    humAtt       = std::make_unique<ComboAttachment>(vts, "humFreq",   humBox);

    lofiAtt      = std::make_unique<ButtonAttachment>(vts, "lofi",     lofiButton);
    monoAtt      = std::make_unique<ButtonAttachment>(vts, "mono",     monoButton);
    spinDownAtt  = std::make_unique<ButtonAttachment>(vts, "spinDown", spinDownButton);

    // Call setSize LAST after all child components and attachments are initialized
    setSize(780, 472);
    startTimerHz(30);
}

GrooveDustAudioProcessorEditor::~GrooveDustAudioProcessorEditor()
{
    stopTimer();
    yearBox.onChange = nullptr;
    setLookAndFeel(nullptr);
}

void GrooveDustAudioProcessorEditor::applyEraPreset(int eraIndex)
{
    const auto idx = static_cast<size_t>(juce::jlimit(0, 5, eraIndex));
    const auto& preset = groovedust::kEraPresets[idx];
    auto& vts = audioProcessor.apvts;

    auto setParam = [&vts](const juce::String& id, float plainValue)
    {
        if (auto* param = vts.getParameter(id))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost(param->convertTo0to1(plainValue));
            param->endChangeGesture();
        }
    };

    setParam("loCut",       preset.loCutHz);
    setParam("hiCut",       preset.hiCutHz);
    setParam("filterSlope", static_cast<float>(preset.slopeIndex));
    setParam("filterMix",   preset.filterMixPct);
}

void GrooveDustAudioProcessorEditor::configureKnob(juce::Slider& slider, juce::Label& label,
                                                   const juce::String& title, juce::Colour accentColour,
                                                   const juce::String& suffix, bool useParamFormatter, int decimals)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 17);
    slider.setColour(juce::Slider::rotarySliderFillColourId, accentColour);
    slider.setColour(juce::Slider::textBoxTextColourId, theme::textPrimary.withAlpha(0.92f));
    if (!useParamFormatter)
    {
        slider.setTextValueSuffix(suffix);
        slider.setNumDecimalPlacesToDisplay(decimals);
    }
    addAndMakeVisible(slider);

    label.setText(title, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setColour(juce::Label::textColourId, theme::textMuted);
    label.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
    addAndMakeVisible(label);
}

void GrooveDustAudioProcessorEditor::configureCombo(juce::ComboBox& box, juce::Label& label,
                                                    const juce::String& title, const juce::StringArray& items)
{
    box.addItemList(items, 1);
    box.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(box);

    label.setText(title, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centredLeft);
    label.setColour(juce::Label::textColourId, theme::textMuted);
    label.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
    addAndMakeVisible(label);
}

void GrooveDustAudioProcessorEditor::configureToggle(juce::TextButton& button, const juce::String& title,
                                                     juce::Colour activeColour)
{
    button.setButtonText(title);
    button.setClickingTogglesState(true);
    button.setColour(juce::TextButton::buttonColourId, theme::cardTop);
    button.setColour(juce::TextButton::buttonOnColourId, activeColour);
    button.setColour(juce::TextButton::textColourOffId, theme::textPrimary);
    button.setColour(juce::TextButton::textColourOnId, theme::textDark);
    addAndMakeVisible(button);
}

void GrooveDustAudioProcessorEditor::timerCallback()
{
    const int rpmIdx = static_cast<int>(audioProcessor.apvts.getRawParameterValue("rpm")->load());
    const float rpmHz = (rpmIdx == 0) ? 0.555f : (rpmIdx == 1 ? 0.75f : 1.30f);
    const float speed = audioProcessor.getPlatterSpeedForUI();

    platterAngle += (rpmHz * speed * juce::MathConstants<float>::twoPi) / 30.0f;
    if (platterAngle >= juce::MathConstants<float>::twoPi)
        platterAngle -= juce::MathConstants<float>::twoPi;

    repaint(18, 12, 54, 54);
}

void GrooveDustAudioProcessorEditor::drawCard(juce::Graphics& g, juce::Rectangle<float> bounds,
                                              const juce::String& title) const
{
    g.setColour(juce::Colours::black.withAlpha(0.38f));
    g.fillRoundedRectangle(bounds.translated(0.0f, 3.0f), 11.0f);

    juce::ColourGradient cardGrad(theme::cardTop, bounds.getX(), bounds.getY(),
                                  theme::cardBottom, bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill(cardGrad);
    g.fillRoundedRectangle(bounds, 10.0f);

    g.setColour(theme::cardBorder);
    g.drawRoundedRectangle(bounds, 10.0f, 1.0f);

    g.setColour(theme::cardHiLight.withAlpha(0.60f));
    g.drawHorizontalLine(static_cast<int>(bounds.getY()) + 1, bounds.getX() + 10.0f, bounds.getRight() - 10.0f);

    // Small warm gold section bar
    g.setColour(theme::accent.withAlpha(0.85f));
    g.fillRoundedRectangle(bounds.getX() + 14.0f, bounds.getY() + 15.0f, 3.0f, 11.0f, 1.5f);

    g.setColour(theme::textMuted);
    g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
    g.drawText(title, juce::roundToInt(bounds.getX() + 23.0f), juce::roundToInt(bounds.getY() + 11.0f),
               220, 18, juce::Justification::centredLeft, false);
}

void GrooveDustAudioProcessorEditor::paint(juce::Graphics& g)
{
    juce::ColourGradient bgGrad(theme::bgTop, 0.0f, 0.0f,
                                theme::bgBottom, 0.0f, static_cast<float>(getHeight()), false);
    g.setGradientFill(bgGrad);
    g.fillAll();

    // Subtle header divider
    g.setColour(theme::cardBorder.withAlpha(0.75f));
    g.drawHorizontalLine(74, 20.0f, static_cast<float>(getWidth() - 20));

    // Animated vinyl disc emblem in header
    const juce::Point<float> discCentre(44.0f, 39.0f);
    const float discR = 21.0f;
    g.setColour(juce::Colours::black.withAlpha(0.50f));
    g.fillEllipse(discCentre.x - discR, discCentre.y - discR + 1.5f, discR * 2.0f, discR * 2.0f);

    g.setColour(juce::Colour(0xFF101319));
    g.fillEllipse(discCentre.x - discR, discCentre.y - discR, discR * 2.0f, discR * 2.0f);
    g.setColour(theme::cardHiLight);
    g.drawEllipse(discCentre.x - discR, discCentre.y - discR, discR * 2.0f, discR * 2.0f, 1.1f);

    g.setColour(juce::Colours::white.withAlpha(0.07f));
    g.drawEllipse(discCentre.x - 15.5f, discCentre.y - 15.5f, 31.0f, 31.0f, 0.8f);
    g.drawEllipse(discCentre.x - 11.5f, discCentre.y - 11.5f, 23.0f, 23.0f, 0.8f);

    // Rotating gold label & groove marker
    g.setColour(theme::accent);
    g.fillEllipse(discCentre.x - 7.0f, discCentre.y - 7.0f, 14.0f, 14.0f);

    juce::Path marker;
    marker.startNewSubPath(0.0f, -6.5f);
    marker.lineTo(0.0f, -17.5f);
    marker.applyTransform(juce::AffineTransform::rotation(platterAngle).translated(discCentre.x, discCentre.y));
    g.setColour(theme::accent.brighter(0.2f));
    g.strokePath(marker, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setColour(theme::bgBottom);
    g.fillEllipse(discCentre.x - 2.3f, discCentre.y - 2.3f, 4.6f, 4.6f);

    // Brand typography
    g.setColour(theme::textPrimary);
    g.setFont(juce::Font(juce::FontOptions(20.0f).withStyle("Bold")));
    g.drawText("GROOVEDUST", 76, 17, 220, 26, juce::Justification::centredLeft, false);

    g.setColour(theme::textMuted);
    g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
    g.drawText("ANALOG VINYL ENGINE", 76, 42, 220, 16, juce::Justification::centredLeft, false);

    // Two clean hardware cards
    drawCard(g, { 20.0f,  86.0f, 418.0f, 304.0f }, "SURFACE & NOISE");
    drawCard(g, { 452.0f, 86.0f, 308.0f, 304.0f }, "TONE & WARP");
}

void GrooveDustAudioProcessorEditor::resized()
{
    // Top-right I/O mini knobs
    inputLabel.setBounds(610, 6, 66, 12);
    inputSlider.setBounds(610, 17, 66, 52);

    outputLabel.setBounds(690, 6, 66, 12);
    outputSlider.setBounds(690, 17, 66, 52);

    // Left Card: SURFACE & NOISE (clean 3 + 2 knob grid)
    const int kW = 114;
    const int kH = 98;
    const int lblH = 15;

    mechLabel.setBounds(44, 124, kW, lblH);
    mechSlider.setBounds(44, 139, kW, kH);

    wearLabel.setBounds(172, 124, kW, lblH);
    wearSlider.setBounds(172, 139, kW, kH);

    elecLabel.setBounds(300, 124, kW, lblH);
    elecSlider.setBounds(300, 139, kW, kH);

    dustLabel.setBounds(108, 256, kW, lblH);
    dustSlider.setBounds(108, 271, kW, kH);

    scratchLabel.setBounds(236, 256, kW, lblH);
    scratchSlider.setBounds(236, 271, kW, kH);

    // Right Card: TONE & WARP (3 filter/warp knobs + 2x2 clean selectors)
    const int tkW = 92;
    const int tkH = 96;

    loCutLabel.setBounds(468, 124, tkW, lblH);
    loCutSlider.setBounds(468, 139, tkW, tkH);

    hiCutLabel.setBounds(560, 124, tkW, lblH);
    hiCutSlider.setBounds(560, 139, tkW, tkH);

    warpLabel.setBounds(652, 124, tkW, lblH);
    warpSlider.setBounds(652, 139, tkW, tkH);

    const int col1X = 472;
    const int col2X = 614;
    const int boxW = 128;
    const int boxH = 29;

    yearLabel.setBounds(col1X, 256, boxW, 14);
    yearBox.setBounds(col1X, 272, boxW, boxH);

    rpmLabel.setBounds(col2X, 256, boxW, 14);
    rpmBox.setBounds(col2X, 272, boxW, boxH);

    warpModelLabel.setBounds(col1X, 318, boxW, 14);
    warpModelBox.setBounds(col1X, 334, boxW, boxH);

    humLabel.setBounds(col2X, 318, boxW, 14);
    humBox.setBounds(col2X, 334, boxW, boxH);

    // Bottom Action Bar
    lofiButton.setBounds(20, 408, 150, 44);
    monoButton.setBounds(184, 408, 150, 44);
    spinDownButton.setBounds(452, 408, 308, 44);
}
