#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Parameters.h"
#include "DSP/ApexCompressorEngine.h"

class ApexCompProProcessor : public juce::AudioProcessor
{
public:
    ApexCompProProcessor();
    ~ApexCompProProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    using juce::AudioProcessor::processBlock;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "ApexComp Pro"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.1; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentPresetIndex; }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // A/B comparison helpers
    void toggleAB();
    bool isSlotBActive() const noexcept { return slotBActive; }
    void copyActiveToInactiveSlot();

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    const apex::MeteringData& getMeteringData() const noexcept { return meters; }
    apex::CompressorCore::Settings getCurrentCompSettings() const noexcept;

private:
    apex::ApexCompressorEngine::Parameters readEngineParameters() const noexcept;
    void setParam(const char* id, float plainValue);
    void applyFactoryPreset(int index);

    juce::AudioProcessorValueTreeState apvts;
    apex::ApexCompressorEngine engine;
    apex::MeteringData meters;

    int currentPresetIndex = 0;
    int lastReportedLatency = -1;

    bool slotBActive = false;
    juce::ValueTree savedSlotA;
    juce::ValueTree savedSlotB;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ApexCompProProcessor)
};
