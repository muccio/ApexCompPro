#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>

namespace apex
{

namespace ParamID
{
    // Global & Mode
    inline constexpr const char* mode             = "mode";             // 0: Single-Band, 1: 3-Band Multiband, 2: De-Esser
    inline constexpr const char* style            = "style";            // 0: Clean, 1: VCA, 2: FET, 3: Opto, 4: Vari-Mu, 5: Upward
    inline constexpr const char* oversampling     = "oversampling";     // 0: 1x, 1: 2x, 2: 4x
    inline constexpr const char* bypass           = "bypass";

    // Core Compressor (Single-Band / Master Macro)
    inline constexpr const char* inputGain        = "inputGain";        // -24 .. +24 dB
    inline constexpr const char* threshold        = "threshold";        // -60 .. 0 dB
    inline constexpr const char* ratio            = "ratio";            // 1.0 .. 100.0 (inf)
    inline constexpr const char* knee             = "knee";             // 0 .. 36 dB
    inline constexpr const char* attack           = "attack";           // 0.02 .. 250 ms
    inline constexpr const char* hold             = "hold";             // 0 .. 250 ms
    inline constexpr const char* release          = "release";          // 5 .. 2500 ms
    inline constexpr const char* autoRelease      = "autoRelease";      // bool
    inline constexpr const char* range            = "range";            // -60 .. 0 dB (max GR cap)
    inline constexpr const char* makeup           = "makeup";           // -12 .. +36 dB
    inline constexpr const char* autoGain         = "autoGain";         // bool
    inline constexpr const char* mix              = "mix";              // 0 .. 100 % (NY Parallel)
    inline constexpr const char* outputGain       = "outputGain";       // -24 .. +24 dB

    // Detection, Lookahead, Stereo & Monitoring
    inline constexpr const char* analysis         = "analysis";         // 0 (Peak) .. 100% (RMS)
    inline constexpr const char* crestRelease     = "crestRelease";     // 0 .. 100% (Dual Peak/RMS release blend)
    inline constexpr const char* lookahead        = "lookahead";        // 0 .. 20 ms
    inline constexpr const char* stereoLink       = "stereoLink";       // 0 .. 100%
    inline constexpr const char* stereoLinkMode   = "stereoLinkMode";   // 0: Sum (L+R), 1: Max GR
    inline constexpr const char* msMode           = "msMode";           // 0: L/R, 1: M/S, 2: Mid Only, 3: Side Only
    inline constexpr const char* deltaListen      = "deltaListen";      // bool (hear removed difference)

    // Sidechain & Sidechain EQ
    inline constexpr const char* scExternal       = "scExternal";       // bool
    inline constexpr const char* scListen         = "scListen";         // bool
    inline constexpr const char* scHpfFreq        = "scHpfFreq";        // 20 .. 500 Hz
    inline constexpr const char* scHpfOn          = "scHpfOn";          // bool
    inline constexpr const char* scLpfFreq        = "scLpfFreq";        // 1000 .. 20000 Hz
    inline constexpr const char* scLpfOn          = "scLpfOn";          // bool
    inline constexpr const char* scBellFreq       = "scBellFreq";       // 100 .. 16000 Hz (also De-Esser center freq)
    inline constexpr const char* scBellGain       = "scBellGain";       // -18 .. +18 dB
    inline constexpr const char* scBellQ          = "scBellQ";          // 0.3 .. 10.0

    // Character / Analog Saturation (Pro-C 3 2026 SOTA)
    inline constexpr const char* charType         = "charType";         // 0: Off, 1: Tube, 2: Diode/Tape, 3: FET/Bright
    inline constexpr const char* charDrive        = "charDrive";        // 0 .. 100%
    inline constexpr const char* charPost         = "charPost";         // false: Pre, true: Post

    // Pre-Gate / Downward Expander (Slides 49-57)
    inline constexpr const char* gateMode         = "gateMode";         // 0: Off, 1: Expander, 2: Gate
    inline constexpr const char* gateThreshold    = "gateThreshold";    // -80 .. 0 dB
    inline constexpr const char* gateHysteresis   = "gateHysteresis";   // 0 .. 24 dB
    inline constexpr const char* gateRange        = "gateRange";        // -80 .. 0 dB
    inline constexpr const char* gateAttack       = "gateAttack";       // 0.1 .. 100 ms
    inline constexpr const char* gateHold         = "gateHold";         // 0 .. 500 ms
    inline constexpr const char* gateRelease      = "gateRelease";      // 5 .. 1500 ms

    // Output Brickwall / True-Peak Limiter (Slides 46-48)
    inline constexpr const char* limiterOn        = "limiterOn";        // bool
    inline constexpr const char* limiterCeiling   = "limiterCeiling";   // -12 .. 0 dB

    // Multiband Crossover & Per-Band Overrides (Slides 37-42)
    inline constexpr const char* xoverLowMid      = "xoverLowMid";      // 60 .. 1000 Hz (default 300 Hz)
    inline constexpr const char* xoverMidHigh     = "xoverMidHigh";     // 800 .. 10000 Hz (default 2000 Hz)

    // Band 0 (Low), Band 1 (Mid), Band 2 (High)
    inline constexpr std::array<const char*, 3> bandThresh  = { "mbLowThresh",  "mbMidThresh",  "mbHighThresh"  };
    inline constexpr std::array<const char*, 3> bandRatio   = { "mbLowRatio",   "mbMidRatio",   "mbHighRatio"   };
    inline constexpr std::array<const char*, 3> bandAttack  = { "mbLowAttack",  "mbMidAttack",  "mbHighAttack"  };
    inline constexpr std::array<const char*, 3> bandRelease = { "mbLowRelease", "mbMidRelease", "mbHighRelease" };
    inline constexpr std::array<const char*, 3> bandMakeup  = { "mbLowMakeup",  "mbMidMakeup",  "mbHighMakeup"  };
    inline constexpr std::array<const char*, 3> bandSolo    = { "mbLowSolo",    "mbMidSolo",    "mbHighSolo"    };
    inline constexpr std::array<const char*, 3> bandBypass  = { "mbLowBypass",  "mbMidBypass",  "mbHighBypass"  };
}

enum class OperatingMode : int
{
    SingleBand = 0,
    Multiband  = 1,
    DeEsser    = 2
};

enum class CompressorStyle : int
{
    Clean  = 0,
    VCA    = 1,
    FET    = 2,
    Opto   = 3,
    VariMu = 4,
    Upward = 5
};

enum class CharacterType : int
{
    Off   = 0,
    Tube  = 1,
    Diode = 2,
    FET   = 3
};

enum class GateMode : int
{
    Off      = 0,
    Expander = 1,
    Gate     = 2
};

enum class StereoLinkMode : int
{
    SumLR = 0,
    MaxGR = 1
};

enum class MidSideMode : int
{
    LR       = 0,
    MS       = 1,
    MidOnly  = 2,
    SideOnly = 3
};

inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using APF = juce::AudioParameterFloat;
    using APB = juce::AudioParameterBool;
    using APC = juce::AudioParameterChoice;
    using NR  = juce::NormalisableRange<float>;

    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    // Global & Mode
    p.push_back(std::make_unique<APC>(juce::ParameterID{ ParamID::mode, 1 }, "Mode",
        juce::StringArray{ "Single-Band", "3-Band Multiband", "De-Esser" }, 0));
    p.push_back(std::make_unique<APC>(juce::ParameterID{ ParamID::style, 1 }, "Style",
        juce::StringArray{ "Modern Clean", "VCA Glue", "FET Punch", "Opto Smooth", "Vari-Mu Tube", "Upward" }, 0));
    p.push_back(std::make_unique<APC>(juce::ParameterID{ ParamID::oversampling, 1 }, "Oversampling",
        juce::StringArray{ "1x (Off)", "2x", "4x" }, 0));
    p.push_back(std::make_unique<APB>(juce::ParameterID{ ParamID::bypass, 1 }, "Bypass", false));

    // Core Compressor
    p.push_back(std::make_unique<APF>(juce::ParameterID{ ParamID::inputGain, 1 }, "Input Gain",
        NR{ -24.0f, 24.0f, 0.1f }, 0.0f));
    p.push_back(std::make_unique<APF>(juce::ParameterID{ ParamID::threshold, 1 }, "Threshold",
        NR{ -60.0f, 0.0f, 0.1f }, -18.0f));
    p.push_back(std::make_unique<APF>(juce::ParameterID{ ParamID::ratio, 1 }, "Ratio",
        NR{ 1.0f, 100.0f, 0.05f, 0.35f }, 4.0f));
    p.push_back(std::make_unique<APF>(juce::ParameterID{ ParamID::knee, 1 }, "Knee",
        NR{ 0.0f, 36.0f, 0.1f }, 4.0f));
    p.push_back(std::make_unique<APF>(juce::ParameterID{ ParamID::attack, 1 }, "Attack",
        NR{ 0.02f, 250.0f, 0.01f, 0.3f }, 10.0f));
    p.push_back(std::make_unique<APF>(juce::ParameterID{ ParamID::hold, 1 }, "Hold",
        NR{ 0.0f, 250.0f, 0.1f, 0.4f }, 0.0f));
    p.push_back(std::make_unique<APF>(juce::ParameterID{ ParamID::release, 1 }, "Release",
        NR{ 5.0f, 2500.0f, 0.1f, 0.3f }, 120.0f));
    p.push_back(std::make_unique<APB>(juce::ParameterID{ ParamID::autoRelease, 1 }, "Auto Release", false));
    p.push_back(std::make_unique<APF>(juce::ParameterID{ ParamID::range, 1 }, "Range",
        NR{ -60.0f, 0.0f, 0.1f }, -60.0f));
    p.push_back(std::make_unique<APF>(juce::ParameterID{ ParamID::makeup, 1 }, "Makeup Gain",
        NR{ -12.0f, 36.0f, 0.1f }, 0.0f));
    p.push_back(std::make_unique<APB>(juce::ParameterID{ ParamID::autoGain, 1 }, "Auto Gain", false));
    p.push_back(std::make_unique<APF>(juce::ParameterID{ ParamID::mix, 1 }, "Mix (NY Parallel)",
        NR{ 0.0f, 100.0f, 0.1f }, 100.0f));
    p.push_back(std::make_unique<APF>(juce::ParameterID{ ParamID::outputGain, 1 }, "Output Gain",
        NR{ -24.0f, 24.0f, 0.1f }, 0.0f));

    // Detection, Lookahead, Stereo
    p.push_back(std::make_unique<APF>(juce::ParameterID{ ParamID::analysis, 1 }, "Peak / RMS",
        NR{ 0.0f, 100.0f, 0.5f }, 20.0f));
    p.push_back(std::make_unique<APF>(juce::ParameterID{ ParamID::crestRelease, 1 }, "Crest Dual-Rel",
        NR{ 0.0f, 100.0f, 0.5f }, 30.0f));
    p.push_back(std::make_unique<APF>(juce::ParameterID{ ParamID::lookahead, 1 }, "Lookahead",
        NR{ 0.0f, 20.0f, 0.1f }, 0.0f));
    p.push_back(std::make_unique<APF>(juce::ParameterID{ ParamID::stereoLink, 1 }, "Stereo Link",
        NR{ 0.0f, 100.0f, 0.5f }, 100.0f));
    p.push_back(std::make_unique<APC>(juce::ParameterID{ ParamID::stereoLinkMode, 1 }, "Link Algo",
        juce::StringArray{ "Sum (L+R)", "Max GR" }, 1));
    p.push_back(std::make_unique<APC>(juce::ParameterID{ ParamID::msMode, 1 }, "Channel Mode",
        juce::StringArray{ "Stereo L/R", "Mid / Side", "Mid Only", "Side Only" }, 0));
    p.push_back(std::make_unique<APB>(juce::ParameterID{ ParamID::deltaListen, 1 }, "Delta Listen", false));

    // Sidechain & EQ
    p.push_back(std::make_unique<APB>(juce::ParameterID{ ParamID::scExternal, 1 }, "External SC", false));
    p.push_back(std::make_unique<APB>(juce::ParameterID{ ParamID::scListen, 1 }, "SC Audition", false));
    p.push_back(std::make_unique<APF>(juce::ParameterID{ ParamID::scHpfFreq, 1 }, "SC HPF Freq",
        NR{ 20.0f, 500.0f, 1.0f, 0.4f }, 80.0f));
    p.push_back(std::make_unique<APB>(juce::ParameterID{ ParamID::scHpfOn, 1 }, "SC HPF On", false));
    p.push_back(std::make_unique<APF>(juce::ParameterID{ ParamID::scLpfFreq, 1 }, "SC LPF Freq",
        NR{ 1000.0f, 20000.0f, 10.0f, 0.4f }, 12000.0f));
    p.push_back(std::make_unique<APB>(juce::ParameterID{ ParamID::scLpfOn, 1 }, "SC LPF On", false));
    p.push_back(std::make_unique<APF>(juce::ParameterID{ ParamID::scBellFreq, 1 }, "SC Bell / De-Ess Freq",
        NR{ 100.0f, 16000.0f, 1.0f, 0.35f }, 6000.0f));
    p.push_back(std::make_unique<APF>(juce::ParameterID{ ParamID::scBellGain, 1 }, "SC Bell Gain",
        NR{ -18.0f, 18.0f, 0.1f }, 0.0f));
    p.push_back(std::make_unique<APF>(juce::ParameterID{ ParamID::scBellQ, 1 }, "SC Bell Q",
        NR{ 0.3f, 10.0f, 0.05f, 0.4f }, 1.5f));

    // Character / Analog Saturation
    p.push_back(std::make_unique<APC>(juce::ParameterID{ ParamID::charType, 1 }, "Character",
        juce::StringArray{ "Off", "Tube (Warm)", "Diode / Tape", "FET (Bright)" }, 0));
    p.push_back(std::make_unique<APF>(juce::ParameterID{ ParamID::charDrive, 1 }, "Drive",
        NR{ 0.0f, 100.0f, 0.5f }, 25.0f));
    p.push_back(std::make_unique<APB>(juce::ParameterID{ ParamID::charPost, 1 }, "Char Post", true));

    // Pre-Gate / Expander
    p.push_back(std::make_unique<APC>(juce::ParameterID{ ParamID::gateMode, 1 }, "Gate Mode",
        juce::StringArray{ "Off", "Expander", "Noise Gate" }, 0));
    p.push_back(std::make_unique<APF>(juce::ParameterID{ ParamID::gateThreshold, 1 }, "Gate Thresh",
        NR{ -80.0f, 0.0f, 0.1f }, -45.0f));
    p.push_back(std::make_unique<APF>(juce::ParameterID{ ParamID::gateHysteresis, 1 }, "Gate Hysteresis",
        NR{ 0.0f, 24.0f, 0.1f }, 4.0f));
    p.push_back(std::make_unique<APF>(juce::ParameterID{ ParamID::gateRange, 1 }, "Gate Range",
        NR{ -80.0f, 0.0f, 0.1f }, -40.0f));
    p.push_back(std::make_unique<APF>(juce::ParameterID{ ParamID::gateAttack, 1 }, "Gate Attack",
        NR{ 0.1f, 100.0f, 0.1f, 0.35f }, 2.0f));
    p.push_back(std::make_unique<APF>(juce::ParameterID{ ParamID::gateHold, 1 }, "Gate Hold",
        NR{ 0.0f, 500.0f, 0.5f, 0.4f }, 30.0f));
    p.push_back(std::make_unique<APF>(juce::ParameterID{ ParamID::gateRelease, 1 }, "Gate Release",
        NR{ 5.0f, 1500.0f, 0.5f, 0.35f }, 120.0f));

    // Output Brickwall Limiter
    p.push_back(std::make_unique<APB>(juce::ParameterID{ ParamID::limiterOn, 1 }, "Limiter On", false));
    p.push_back(std::make_unique<APF>(juce::ParameterID{ ParamID::limiterCeiling, 1 }, "Ceiling",
        NR{ -12.0f, 0.0f, 0.05f }, -0.3f));

    // Multiband Crossover (Slide 39 default: 300 Hz & 2000 Hz)
    p.push_back(std::make_unique<APF>(juce::ParameterID{ ParamID::xoverLowMid, 1 }, "XOver Low-Mid",
        NR{ 60.0f, 1000.0f, 1.0f, 0.4f }, 300.0f));
    p.push_back(std::make_unique<APF>(juce::ParameterID{ ParamID::xoverMidHigh, 1 }, "XOver Mid-High",
        NR{ 800.0f, 10000.0f, 1.0f, 0.4f }, 2000.0f));

    const std::array<const char*, 3> bandLabels = { "Low", "Mid", "High" };
    const std::array<float, 3> defThresh = { -20.0f, -18.0f, -22.0f };
    const std::array<float, 3> defRatio  = { 3.0f, 2.5f, 3.5f };
    const std::array<float, 3> defAttack = { 20.0f, 10.0f, 4.0f };
    const std::array<float, 3> defRel    = { 180.0f, 120.0f, 80.0f };

    for (size_t b = 0; b < 3; ++b)
    {
        juce::String lbl(bandLabels[b]);
        p.push_back(std::make_unique<APF>(juce::ParameterID{ ParamID::bandThresh[b], 1 }, lbl + " Thresh",
            NR{ -60.0f, 0.0f, 0.1f }, defThresh[b]));
        p.push_back(std::make_unique<APF>(juce::ParameterID{ ParamID::bandRatio[b], 1 }, lbl + " Ratio",
            NR{ 1.0f, 40.0f, 0.05f, 0.35f }, defRatio[b]));
        p.push_back(std::make_unique<APF>(juce::ParameterID{ ParamID::bandAttack[b], 1 }, lbl + " Attack",
            NR{ 0.1f, 200.0f, 0.1f, 0.3f }, defAttack[b]));
        p.push_back(std::make_unique<APF>(juce::ParameterID{ ParamID::bandRelease[b], 1 }, lbl + " Release",
            NR{ 5.0f, 1500.0f, 0.5f, 0.3f }, defRel[b]));
        p.push_back(std::make_unique<APF>(juce::ParameterID{ ParamID::bandMakeup[b], 1 }, lbl + " Makeup",
            NR{ -12.0f, 24.0f, 0.1f }, 0.0f));
        p.push_back(std::make_unique<APB>(juce::ParameterID{ ParamID::bandSolo[b], 1 }, lbl + " Solo", false));
        p.push_back(std::make_unique<APB>(juce::ParameterID{ ParamID::bandBypass[b], 1 }, lbl + " Bypass", false));
    }

    return { p.begin(), p.end() };
}

} // namespace apex
