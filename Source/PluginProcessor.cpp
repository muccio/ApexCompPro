#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    const juce::StringArray kFactoryPresetNames = {
        "Init - Modern Clean",
        "Drum Bus - VCA Glue (SSL)",
        "Vocal Lead - Opto Smooth (LA-2A)",
        "Vocal / Snare - FET Punch (1176)",
        "Mix Bus - Vari-Mu Tube (Fairchild)",
        "Drums - NY Parallel Smash",
        "Bass - Kick Sidechain Duck",
        "Vocal - Split-Band De-Esser",
        "Mastering - 3-Band Multiband Polish",
        "Guitar - Noise Gate + Punch"
    };
}

ApexCompProProcessor::ApexCompProProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)
                         .withInput("Sidechain", juce::AudioChannelSet::stereo(), false)),
      apvts(*this, nullptr, "APEX_COMP_STATE", apex::createParameterLayout())
{
    savedSlotA = apvts.copyState();
    savedSlotB = apvts.copyState();
}

void ApexCompProProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    engine.prepare(sampleRate, samplesPerBlock);
    lastReportedLatency = -1;
}

void ApexCompProProcessor::releaseResources()
{
    engine.reset();
}

bool ApexCompProProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto& mainIn  = layouts.getMainInputChannelSet();
    const auto& mainOut = layouts.getMainOutputChannelSet();

    if (mainOut != juce::AudioChannelSet::mono() && mainOut != juce::AudioChannelSet::stereo())
        return false;
    if (mainIn != mainOut)
        return false;

    if (layouts.inputBuses.size() > 1)
    {
        const auto& sc = layouts.getChannelSet(true, 1);
        if (!sc.isDisabled() && sc != juce::AudioChannelSet::mono() && sc != juce::AudioChannelSet::stereo())
            return false;
    }

    return true;
}

apex::CompressorCore::Settings ApexCompProProcessor::getCurrentCompSettings() const noexcept
{
    apex::CompressorCore::Settings s;
    s.style           = static_cast<apex::CompressorStyle>(static_cast<int>(*apvts.getRawParameterValue(apex::ParamID::style)));
    s.thresholdDb     = *apvts.getRawParameterValue(apex::ParamID::threshold);
    s.ratio           = *apvts.getRawParameterValue(apex::ParamID::ratio);
    s.kneeDb          = *apvts.getRawParameterValue(apex::ParamID::knee);
    s.attackMs        = *apvts.getRawParameterValue(apex::ParamID::attack);
    s.holdMs          = *apvts.getRawParameterValue(apex::ParamID::hold);
    s.releaseMs       = *apvts.getRawParameterValue(apex::ParamID::release);
    s.autoRelease     = *apvts.getRawParameterValue(apex::ParamID::autoRelease) > 0.5f;
    s.rangeDb         = *apvts.getRawParameterValue(apex::ParamID::range);
    s.makeupDb        = *apvts.getRawParameterValue(apex::ParamID::makeup);
    s.autoGain        = *apvts.getRawParameterValue(apex::ParamID::autoGain) > 0.5f;
    s.analysisPct     = *apvts.getRawParameterValue(apex::ParamID::analysis);
    s.crestReleasePct = *apvts.getRawParameterValue(apex::ParamID::crestRelease);
    s.lookaheadMs     = *apvts.getRawParameterValue(apex::ParamID::lookahead);
    s.stereoLinkPct   = *apvts.getRawParameterValue(apex::ParamID::stereoLink);
    s.linkMode        = static_cast<apex::StereoLinkMode>(static_cast<int>(*apvts.getRawParameterValue(apex::ParamID::stereoLinkMode)));
    s.msMode          = static_cast<apex::MidSideMode>(static_cast<int>(*apvts.getRawParameterValue(apex::ParamID::msMode)));
    return s;
}

apex::ApexCompressorEngine::Parameters ApexCompProProcessor::readEngineParameters() const noexcept
{
    apex::ApexCompressorEngine::Parameters p;
    p.mode            = static_cast<apex::OperatingMode>(static_cast<int>(*apvts.getRawParameterValue(apex::ParamID::mode)));
    p.oversamplingIdx = static_cast<int>(*apvts.getRawParameterValue(apex::ParamID::oversampling));
    p.bypass          = *apvts.getRawParameterValue(apex::ParamID::bypass) > 0.5f;

    p.inputGainDb     = *apvts.getRawParameterValue(apex::ParamID::inputGain);
    p.outputGainDb    = *apvts.getRawParameterValue(apex::ParamID::outputGain);
    p.mixPct          = *apvts.getRawParameterValue(apex::ParamID::mix);
    p.deltaListen     = *apvts.getRawParameterValue(apex::ParamID::deltaListen) > 0.5f;

    p.mainComp        = getCurrentCompSettings();

    p.scExternal      = *apvts.getRawParameterValue(apex::ParamID::scExternal) > 0.5f;
    p.scListen        = *apvts.getRawParameterValue(apex::ParamID::scListen) > 0.5f;
    p.scHpfOn         = *apvts.getRawParameterValue(apex::ParamID::scHpfOn) > 0.5f;
    p.scHpfFreq       = *apvts.getRawParameterValue(apex::ParamID::scHpfFreq);
    p.scLpfOn         = *apvts.getRawParameterValue(apex::ParamID::scLpfOn) > 0.5f;
    p.scLpfFreq       = *apvts.getRawParameterValue(apex::ParamID::scLpfFreq);
    p.scBellFreq      = *apvts.getRawParameterValue(apex::ParamID::scBellFreq);
    p.scBellGain      = *apvts.getRawParameterValue(apex::ParamID::scBellGain);
    p.scBellQ         = *apvts.getRawParameterValue(apex::ParamID::scBellQ);

    p.charType        = static_cast<apex::CharacterType>(static_cast<int>(*apvts.getRawParameterValue(apex::ParamID::charType)));
    p.charDrive       = *apvts.getRawParameterValue(apex::ParamID::charDrive);
    p.charPost        = *apvts.getRawParameterValue(apex::ParamID::charPost) > 0.5f;

    p.gate.mode       = static_cast<apex::GateMode>(static_cast<int>(*apvts.getRawParameterValue(apex::ParamID::gateMode)));
    p.gate.thresholdDb  = *apvts.getRawParameterValue(apex::ParamID::gateThreshold);
    p.gate.hysteresisDb = *apvts.getRawParameterValue(apex::ParamID::gateHysteresis);
    p.gate.rangeDb      = *apvts.getRawParameterValue(apex::ParamID::gateRange);
    p.gate.attackMs     = *apvts.getRawParameterValue(apex::ParamID::gateAttack);
    p.gate.holdMs       = *apvts.getRawParameterValue(apex::ParamID::gateHold);
    p.gate.releaseMs    = *apvts.getRawParameterValue(apex::ParamID::gateRelease);

    p.limiterOn       = *apvts.getRawParameterValue(apex::ParamID::limiterOn) > 0.5f;
    p.limiterCeiling  = *apvts.getRawParameterValue(apex::ParamID::limiterCeiling);

    p.xoverLowMid     = *apvts.getRawParameterValue(apex::ParamID::xoverLowMid);
    p.xoverMidHigh    = *apvts.getRawParameterValue(apex::ParamID::xoverMidHigh);

    for (size_t b = 0; b < 3; ++b)
    {
        p.bandThresh[b]  = *apvts.getRawParameterValue(apex::ParamID::bandThresh[b]);
        p.bandRatio[b]   = *apvts.getRawParameterValue(apex::ParamID::bandRatio[b]);
        p.bandAttack[b]  = *apvts.getRawParameterValue(apex::ParamID::bandAttack[b]);
        p.bandRelease[b] = *apvts.getRawParameterValue(apex::ParamID::bandRelease[b]);
        p.bandMakeup[b]  = *apvts.getRawParameterValue(apex::ParamID::bandMakeup[b]);
        p.bandSolo[b]    = *apvts.getRawParameterValue(apex::ParamID::bandSolo[b]) > 0.5f;
        p.bandBypass[b]  = *apvts.getRawParameterValue(apex::ParamID::bandBypass[b]) > 0.5f;
    }

    return p;
}

void ApexCompProProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const auto params = readEngineParameters();

    const int latency = engine.getLatencySamples(params);
    if (latency != lastReportedLatency)
    {
        lastReportedLatency = latency;
        setLatencySamples(latency);
    }

    auto mainBuf = getBusBuffer(buffer, true, 0);
    const juce::AudioBuffer<float>* scPtr = nullptr;
    juce::AudioBuffer<float> scBusBuf;
    if (getBusCount(true) > 1 && getBus(true, 1)->isEnabled())
    {
        scBusBuf = getBusBuffer(buffer, true, 1);
        if (scBusBuf.getNumChannels() > 0)
            scPtr = &scBusBuf;
    }

    engine.processBlock(mainBuf, scPtr, params, meters);
}

int ApexCompProProcessor::getNumPrograms()
{
    return kFactoryPresetNames.size();
}

const juce::String ApexCompProProcessor::getProgramName(int index)
{
    if (index >= 0 && index < kFactoryPresetNames.size())
        return kFactoryPresetNames[index];
    return {};
}

void ApexCompProProcessor::setCurrentProgram(int index)
{
    if (index < 0 || index >= kFactoryPresetNames.size())
        return;
    currentPresetIndex = index;
    applyFactoryPreset(index);
}

void ApexCompProProcessor::setParam(const char* id, float plainValue)
{
    if (auto* param = apvts.getParameter(id))
        param->setValueNotifyingHost(param->convertTo0to1(plainValue));
}

void ApexCompProProcessor::applyFactoryPreset(int index)
{
    // Reset to clean defaults first
    setParam(apex::ParamID::mode, 0.0f);
    setParam(apex::ParamID::style, 0.0f);
    setParam(apex::ParamID::oversampling, 0.0f);
    setParam(apex::ParamID::bypass, 0.0f);
    setParam(apex::ParamID::inputGain, 0.0f);
    setParam(apex::ParamID::threshold, -18.0f);
    setParam(apex::ParamID::ratio, 4.0f);
    setParam(apex::ParamID::knee, 4.0f);
    setParam(apex::ParamID::attack, 10.0f);
    setParam(apex::ParamID::hold, 0.0f);
    setParam(apex::ParamID::release, 120.0f);
    setParam(apex::ParamID::autoRelease, 0.0f);
    setParam(apex::ParamID::range, -60.0f);
    setParam(apex::ParamID::makeup, 0.0f);
    setParam(apex::ParamID::autoGain, 0.0f);
    setParam(apex::ParamID::mix, 100.0f);
    setParam(apex::ParamID::outputGain, 0.0f);
    setParam(apex::ParamID::analysis, 20.0f);
    setParam(apex::ParamID::crestRelease, 30.0f);
    setParam(apex::ParamID::lookahead, 0.0f);
    setParam(apex::ParamID::stereoLink, 100.0f);
    setParam(apex::ParamID::stereoLinkMode, 1.0f);
    setParam(apex::ParamID::msMode, 0.0f);
    setParam(apex::ParamID::deltaListen, 0.0f);
    setParam(apex::ParamID::scExternal, 0.0f);
    setParam(apex::ParamID::scListen, 0.0f);
    setParam(apex::ParamID::scHpfOn, 0.0f);
    setParam(apex::ParamID::scLpfOn, 0.0f);
    setParam(apex::ParamID::scBellGain, 0.0f);
    setParam(apex::ParamID::charType, 0.0f);
    setParam(apex::ParamID::charDrive, 25.0f);
    setParam(apex::ParamID::gateMode, 0.0f);
    setParam(apex::ParamID::limiterOn, 0.0f);
    setParam(apex::ParamID::limiterCeiling, -0.3f);

    switch (index)
    {
        case 1: // Drum Bus - VCA Glue (SSL)
            setParam(apex::ParamID::style, 1.0f); // VCA
            setParam(apex::ParamID::threshold, -16.0f);
            setParam(apex::ParamID::ratio, 4.0f);
            setParam(apex::ParamID::knee, 3.0f);
            setParam(apex::ParamID::attack, 15.0f); // Slide 36: preserve drum transient
            setParam(apex::ParamID::release, 100.0f);
            setParam(apex::ParamID::autoRelease, 1.0f);
            setParam(apex::ParamID::scHpfOn, 1.0f);
            setParam(apex::ParamID::scHpfFreq, 90.0f);
            setParam(apex::ParamID::autoGain, 1.0f);
            setParam(apex::ParamID::charType, 2.0f); // Diode/Tape glue
            setParam(apex::ParamID::charDrive, 20.0f);
            break;

        case 2: // Vocal Lead - Opto Smooth (LA-2A)
            setParam(apex::ParamID::style, 3.0f); // Opto
            setParam(apex::ParamID::threshold, -22.0f);
            setParam(apex::ParamID::ratio, 3.5f);
            setParam(apex::ParamID::knee, 14.0f);
            setParam(apex::ParamID::attack, 12.0f);
            setParam(apex::ParamID::release, 220.0f);
            setParam(apex::ParamID::analysis, 75.0f); // RMS-leaning for vocals (Slide 20)
            setParam(apex::ParamID::autoGain, 1.0f);
            setParam(apex::ParamID::charType, 1.0f); // Tube warmth
            setParam(apex::ParamID::charDrive, 22.0f);
            break;

        case 3: // Vocal / Snare - FET Punch (1176)
            setParam(apex::ParamID::style, 2.0f); // FET
            setParam(apex::ParamID::threshold, -20.0f);
            setParam(apex::ParamID::ratio, 8.0f);
            setParam(apex::ParamID::knee, 1.0f);
            setParam(apex::ParamID::attack, 0.8f);
            setParam(apex::ParamID::release, 65.0f);
            setParam(apex::ParamID::analysis, 5.0f); // Peak
            setParam(apex::ParamID::autoGain, 1.0f);
            setParam(apex::ParamID::charType, 3.0f); // FET bright
            setParam(apex::ParamID::charDrive, 35.0f);
            setParam(apex::ParamID::oversampling, 1.0f); // 2x
            break;

        case 4: // Mix Bus - Vari-Mu Tube (Fairchild)
            setParam(apex::ParamID::style, 4.0f); // Vari-Mu
            setParam(apex::ParamID::threshold, -14.0f);
            setParam(apex::ParamID::ratio, 2.5f);
            setParam(apex::ParamID::knee, 18.0f);
            setParam(apex::ParamID::attack, 25.0f);
            setParam(apex::ParamID::release, 280.0f);
            setParam(apex::ParamID::autoRelease, 1.0f);
            setParam(apex::ParamID::scHpfOn, 1.0f);
            setParam(apex::ParamID::scHpfFreq, 75.0f);
            setParam(apex::ParamID::charType, 1.0f); // Tube
            setParam(apex::ParamID::charDrive, 30.0f);
            setParam(apex::ParamID::oversampling, 1.0f);
            break;

        case 5: // Drums - NY Parallel Smash (Slides 29-30, 33)
            setParam(apex::ParamID::style, 2.0f); // FET
            setParam(apex::ParamID::threshold, -32.0f);
            setParam(apex::ParamID::ratio, 12.0f);
            setParam(apex::ParamID::knee, 2.0f);
            setParam(apex::ParamID::attack, 2.0f);
            setParam(apex::ParamID::release, 70.0f);
            setParam(apex::ParamID::makeup, 10.0f);
            setParam(apex::ParamID::mix, 35.0f); // 35% Wet NY Parallel!
            setParam(apex::ParamID::charType, 3.0f);
            setParam(apex::ParamID::charDrive, 30.0f);
            break;

        case 6: // Bass - Kick Sidechain Duck (Slides 29-32)
            setParam(apex::ParamID::style, 1.0f); // VCA
            setParam(apex::ParamID::scExternal, 1.0f);
            setParam(apex::ParamID::threshold, -26.0f);
            setParam(apex::ParamID::ratio, 8.0f);
            setParam(apex::ParamID::knee, 2.0f);
            setParam(apex::ParamID::attack, 1.0f);
            setParam(apex::ParamID::release, 95.0f);
            setParam(apex::ParamID::lookahead, 2.0f);
            break;

        case 7: // Vocal - Split-Band De-Esser (Slides 43-44)
            setParam(apex::ParamID::mode, 2.0f); // De-Esser
            setParam(apex::ParamID::threshold, -24.0f);
            setParam(apex::ParamID::ratio, 6.0f);
            setParam(apex::ParamID::knee, 4.0f);
            setParam(apex::ParamID::attack, 1.0f);
            setParam(apex::ParamID::release, 45.0f);
            setParam(apex::ParamID::range, -12.0f);
            setParam(apex::ParamID::scBellFreq, 6500.0f);
            setParam(apex::ParamID::scBellQ, 1.8f);
            break;

        case 8: // Mastering - 3-Band Multiband Polish (Slides 37-41)
            setParam(apex::ParamID::mode, 1.0f); // 3-Band Multiband
            setParam(apex::ParamID::style, 0.0f); // Clean
            setParam(apex::ParamID::oversampling, 1.0f); // 2x
            setParam(apex::ParamID::xoverLowMid, 250.0f);
            setParam(apex::ParamID::xoverMidHigh, 2500.0f);
            setParam(apex::ParamID::crestRelease, 65.0f);
            setParam(apex::ParamID::limiterOn, 1.0f);
            setParam(apex::ParamID::limiterCeiling, -0.5f);
            break;

        case 9: // Guitar - Noise Gate + Punch (Slides 51, 53-57)
            setParam(apex::ParamID::gateMode, 2.0f); // Noise Gate
            setParam(apex::ParamID::gateThreshold, -42.0f);
            setParam(apex::ParamID::gateHysteresis, 6.0f);
            setParam(apex::ParamID::gateRange, -55.0f);
            setParam(apex::ParamID::gateAttack, 1.5f);
            setParam(apex::ParamID::gateHold, 25.0f);
            setParam(apex::ParamID::gateRelease, 90.0f);
            setParam(apex::ParamID::style, 1.0f); // VCA
            setParam(apex::ParamID::threshold, -18.0f);
            setParam(apex::ParamID::ratio, 3.5f);
            setParam(apex::ParamID::attack, 18.0f);
            setParam(apex::ParamID::release, 110.0f);
            break;

        default:
            break;
    }
}

void ApexCompProProcessor::toggleAB()
{
    if (!slotBActive)
    {
        savedSlotA = apvts.copyState();
        slotBActive = true;
        if (savedSlotB.isValid())
            apvts.replaceState(savedSlotB.createCopy());
    }
    else
    {
        savedSlotB = apvts.copyState();
        slotBActive = false;
        if (savedSlotA.isValid())
            apvts.replaceState(savedSlotA.createCopy());
    }
}

void ApexCompProProcessor::copyActiveToInactiveSlot()
{
    if (slotBActive)
        savedSlotA = apvts.copyState();
    else
        savedSlotB = apvts.copyState();
}

void ApexCompProProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void ApexCompProProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessorEditor* ApexCompProProcessor::createEditor()
{
    return new ApexCompProEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ApexCompProProcessor();
}
