#pragma once

#include <atomic>
#include <juce_audio_processors/juce_audio_processors.h>
#include "VinylDSP.h"

class GrooveDustAudioProcessor : public juce::AudioProcessor
{
public:
    GrooveDustAudioProcessor();
    ~GrooveDustAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    float getPlatterSpeedForUI() const noexcept
    {
        return platterSpeedAtomic.load(std::memory_order_relaxed);
    }

    float getWarpOffsetForUI() const noexcept
    {
        return warpOffsetAtomic.load(std::memory_order_relaxed);
    }

    float consumeMeterLevelL() noexcept
    {
        return meterLevelL.exchange(0.0f, std::memory_order_relaxed);
    }

    float consumeMeterLevelR() noexcept
    {
        return meterLevelR.exchange(0.0f, std::memory_order_relaxed);
    }

    double getCurrentSampleRate() const noexcept
    {
        return currentSampleRateAtomic.load(std::memory_order_relaxed);
    }

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    groovedust::VinylEngine engine;
    std::atomic<float> platterSpeedAtomic { 1.0f };
    std::atomic<float> warpOffsetAtomic   { 0.0f };
    std::atomic<float> meterLevelL        { 0.0f };
    std::atomic<float> meterLevelR        { 0.0f };
    std::atomic<double> currentSampleRateAtomic { 44100.0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GrooveDustAudioProcessor)
};
