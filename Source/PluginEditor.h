#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "UI/ApexLookAndFeel.h"
#include "UI/RotaryKnob.h"
#include "UI/TransferCurveDisplay.h"
#include "UI/WaveformHistoryDisplay.h"
#include "UI/MeterComponent.h"

class ApexCompProEditor : public juce::AudioProcessorEditor,
                          private juce::Timer
{
public:
    explicit ApexCompProEditor(ApexCompProProcessor& p);
    ~ApexCompProEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void timerCallback() override;
    void showExpertTab(int tabIndex);

    ApexCompProProcessor& processor;
    apex::ApexLookAndFeel lnf;

    // Header controls
    juce::ComboBox modeBox, styleBox, presetBox, osBox;
    juce::TextButton abButton { "A" }, copyAbButton { "A>B" };
    juce::TextButton deltaBtn { "DELTA" }, scListenBtn { "SC" }, bypassBtn { "BYPASS" };

    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modeAtt, styleAtt, osAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> deltaAtt, scListenAtt, bypassAtt;

    // Visual displays & meters
    apex::TransferCurveDisplay transferDisplay;
    apex::WaveformHistoryDisplay historyDisplay;
    apex::MeterComponent inMeter  { "IN",  apex::MeterComponent::Kind::Level };
    apex::MeterComponent grMeter  { "GR",  apex::MeterComponent::Kind::GainReduction };
    apex::MeterComponent outMeter { "OUT", apex::MeterComponent::Kind::Level };

    // Main row knobs & toggles
    std::unique_ptr<apex::RotaryKnob> kInput, kThresh, kRatio, kKnee, kAttack, kHold, kRelease, kRange, kMakeup, kMix, kOutput;
    juce::TextButton autoRelBtn { "AUTO REL" }, autoGainBtn { "AUTO GAIN" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> autoRelAtt, autoGainAtt;

    // Bottom expert drawer tabs
    juce::TextButton tabScBtn   { "SIDECHAIN & STEREO" };
    juce::TextButton tabCharBtn { "CHARACTER & LIMITER" };
    juce::TextButton tabGateBtn { "PRE-GATE / EXPANDER" };
    juce::TextButton tabMbBtn   { "3-BAND MULTIBAND" };
    int activeTab = 0;

    // Tab 0: Sidechain & Stereo
    juce::Component scPanel;
    juce::TextButton scExtBtn { "EXT SC" }, scHpfBtn { "HPF" }, scLpfBtn { "LPF" };
    juce::ComboBox linkModeBox, msModeBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> scExtAtt, scHpfAtt, scLpfAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> linkModeAtt, msModeAtt;
    std::unique_ptr<apex::RotaryKnob> kScHpf, kScLpf, kScBellF, kScBellG, kScBellQ, kAnalysis, kCrest, kLookahead, kStereoLink;

    // Tab 1: Character & Output Limiter
    juce::Component charPanel;
    juce::ComboBox charTypeBox;
    juce::TextButton charPostBtn { "POST COMP" }, limOnBtn { "LIMITER ON" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> charTypeAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> charPostAtt, limOnAtt;
    std::unique_ptr<apex::RotaryKnob> kCharDrive, kLimCeiling;

    // Tab 2: Pre-Gate / Expander
    juce::Component gatePanel;
    juce::ComboBox gateModeBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> gateModeAtt;
    std::unique_ptr<apex::RotaryKnob> kGateThresh, kGateHyst, kGateRange, kGateAtt, kGateHold, kGateRel;

    // Tab 3: 3-Band Multiband
    juce::Component mbPanel;
    std::unique_ptr<apex::RotaryKnob> kXover1, kXover2;
    std::array<std::unique_ptr<apex::RotaryKnob>, 3> kMbThresh, kMbRatio, kMbMakeup;
    std::array<juce::TextButton, 3> mbSoloBtns, mbBypassBtns;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>, 3> mbSoloAtts, mbBypassAtts;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ApexCompProEditor)
};
