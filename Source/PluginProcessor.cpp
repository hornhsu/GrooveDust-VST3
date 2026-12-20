#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    juce::String formatFrequency(float hz, int)
    {
        if (hz >= 1000.0f)
            return juce::String(hz / 1000.0f, 1) + " kHz";
        return juce::String(juce::roundToInt(hz)) + " Hz";
    }

    float parseFrequency(const juce::String& text)
    {
        const auto trimmed = text.trim().toLowerCase();
        if (trimmed.contains("k"))
            return trimmed.upToFirstOccurrenceOf("k", false, false).trim().getFloatValue() * 1000.0f;
        return trimmed.getFloatValue();
    }

    void updatePeakAtomic(std::atomic<float>& target, float newPeak) noexcept
    {
        float prev = target.load(std::memory_order_relaxed);
        while (newPeak > prev && !target.compare_exchange_weak(prev, newPeak, std::memory_order_relaxed))
        {
        }
    }
}

GrooveDustAudioProcessor::GrooveDustAudioProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout GrooveDustAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    auto pctRange = juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f);
    auto pctAttrs = juce::AudioParameterFloatAttributes().withLabel("%");
    auto dbAttrs = juce::AudioParameterFloatAttributes().withLabel("dB");

    auto loCutRange = juce::NormalisableRange<float>(20.0f, 2000.0f, 1.0f);
    loCutRange.setSkewForCentre(250.0f);

    auto hiCutRange = juce::NormalisableRange<float>(800.0f, 20000.0f, 1.0f);
    hiCutRange.setSkewForCentre(5000.0f);

    auto freqAttrs = juce::AudioParameterFloatAttributes()
        .withStringFromValueFunction(formatFrequency)
        .withValueFromStringFunction(parseFrequency);

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("mech", 1), "Mechanical", pctRange, 0.0f, pctAttrs));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("wear", 1), "Wear", pctRange, 10.0f, pctAttrs));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("elec", 1), "Electrical", pctRange, 0.0f, pctAttrs));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("dust", 1), "Dust", pctRange, 12.0f, pctAttrs));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("scratch", 1), "Scratch", pctRange, 0.0f, pctAttrs));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("warpDepth", 1), "Warp Depth", pctRange, 0.0f, pctAttrs));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("warpModel", 1), "Warp Model",
        juce::StringArray { "Sine", "Asymmetric", "Flutter", "Drift" }, 0));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("year", 1), "Year",
        juce::StringArray { "1930", "1950", "1960", "1970", "1980", "2000" }, 0));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("rpm", 1), "RPM",
        juce::StringArray { "33", "45", "78" }, 0));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("humFreq", 1), "Mains Hum",
        juce::StringArray { "50 Hz", "60 Hz" }, 1));

    // New user-adjustable filter & vintage glue parameters (defaults match 1930 era)
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("loCut", 1), "Lo-Cut", loCutRange, groovedust::kEraPresets[0].loCutHz, freqAttrs));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("hiCut", 1), "Hi-Cut", hiCutRange, groovedust::kEraPresets[0].hiCutHz, freqAttrs));
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("filterSlope", 1), "Filter Slope",
        juce::StringArray { "12 dB", "24 dB" }, 0));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("filterMix", 1), "Filter Mix", pctRange, 100.0f, pctAttrs));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("glue", 1), "Vintage Glue", false));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("lofi", 1), "Lo-Fi", false));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("mono", 1), "Mono", false));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("spinDown", 1), "Spin Down", false));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("inputGain", 1), "Input Gain",
        juce::NormalisableRange<float>(-24.0f, 12.0f, 0.1f), 0.0f, dbAttrs));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("outputGain", 1), "Output Gain",
        juce::NormalisableRange<float>(-24.0f, 12.0f, 0.1f), 0.0f, dbAttrs));

    return { params.begin(), params.end() };
}

void GrooveDustAudioProcessor::prepareToPlay(double sampleRate, int /*samplesPerBlock*/)
{
    currentSampleRateAtomic.store(sampleRate > 8000.0 ? sampleRate : 44100.0, std::memory_order_relaxed);
    engine.prepare(sampleRate, getTotalNumOutputChannels());
}

void GrooveDustAudioProcessor::releaseResources()
{
    engine.reset();
}

bool GrooveDustAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto mainOut = layouts.getMainOutputChannelSet();
    if (mainOut != juce::AudioChannelSet::mono() && mainOut != juce::AudioChannelSet::stereo())
        return false;

    return mainOut == layouts.getMainInputChannelSet();
}

void GrooveDustAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const int numInputs = getTotalNumInputChannels();
    const int numOutputs = getTotalNumOutputChannels();
    for (int ch = numInputs; ch < numOutputs; ++ch)
        buffer.clear(ch, 0, buffer.getNumSamples());

    groovedust::VinylParams params;
    params.mech         = apvts.getRawParameterValue("mech")->load() * 0.01f;
    params.wear         = apvts.getRawParameterValue("wear")->load() * 0.01f;
    params.elec         = apvts.getRawParameterValue("elec")->load() * 0.01f;
    params.dust         = apvts.getRawParameterValue("dust")->load() * 0.01f;
    params.scratch      = apvts.getRawParameterValue("scratch")->load() * 0.01f;
    params.warpDepth    = apvts.getRawParameterValue("warpDepth")->load() * 0.01f;
    params.warpModel    = static_cast<int>(apvts.getRawParameterValue("warpModel")->load());
    params.yearIndex    = static_cast<int>(apvts.getRawParameterValue("year")->load());
    params.rpmIndex     = static_cast<int>(apvts.getRawParameterValue("rpm")->load());
    params.humIndex     = static_cast<int>(apvts.getRawParameterValue("humFreq")->load());
    params.loCutHz      = apvts.getRawParameterValue("loCut")->load();
    params.hiCutHz      = apvts.getRawParameterValue("hiCut")->load();
    params.filterSlope  = static_cast<int>(apvts.getRawParameterValue("filterSlope")->load());
    params.filterMix    = apvts.getRawParameterValue("filterMix")->load() * 0.01f;
    params.glue         = apvts.getRawParameterValue("glue")->load() >= 0.5f;
    params.lofi         = apvts.getRawParameterValue("lofi")->load() >= 0.5f;
    params.mono         = apvts.getRawParameterValue("mono")->load() >= 0.5f;
    params.spinDown     = apvts.getRawParameterValue("spinDown")->load() >= 0.5f;
    params.inputGainDb  = apvts.getRawParameterValue("inputGain")->load();
    params.outputGainDb = apvts.getRawParameterValue("outputGain")->load();

    engine.processBlock(buffer.getArrayOfWritePointers(), buffer.getNumChannels(), buffer.getNumSamples(), params);

    platterSpeedAtomic.store(static_cast<float>(engine.getCurrentPlatterSpeed()), std::memory_order_relaxed);
    warpOffsetAtomic.store(static_cast<float>(engine.getCurrentWarpOffset()), std::memory_order_relaxed);
    updatePeakAtomic(meterLevelL, engine.getLastBlockPeakL());
    updatePeakAtomic(meterLevelR, engine.getLastBlockPeakR());
}

juce::AudioProcessorEditor* GrooveDustAudioProcessor::createEditor()
{
    return new GrooveDustAudioProcessorEditor(*this);
}

void GrooveDustAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    if (auto state = apvts.copyState(); auto xml = state.createXml())
        copyXmlToBinary(*xml, destData);
}

void GrooveDustAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
        if (xml->hasTagName(apvts.state.getType()))
            apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new GrooveDustAudioProcessor();
}
