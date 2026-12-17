#pragma once

#include <juce_dsp/juce_dsp.h>
#include <array>
#include <algorithm>
#include "DspUtils.h"

namespace apex
{

/**
 * Phase-Coherent 3-Band Linkwitz-Riley 4th-Order (24 dB/oct) Crossover (Slide 39):
 *   Splits stereo input into Low [0..f1], Mid [f1..f2], High [f2..Nyquist].
 *   Uses cascaded 2nd-order Butterworth filters (LR4) plus an all-pass filter at f2
 *   on the Low band so that Low + Mid + High sums to a flat magnitude response (0 dB ripple)!
 */
class MultibandCrossover
{
public:
    void prepare(double sampleRate)
    {
        sr = std::max(sampleRate, 8000.0);
        juce::dsp::ProcessSpec spec { sr, 512, 1 };

        for (int ch = 0; ch < 2; ++ch)
        {
            lowPass1[ch].prepare(spec);
            highPass1[ch].prepare(spec);
            lowPass2[ch].prepare(spec);
            highPass2[ch].prepare(spec);
            lowAllPass2[ch].prepare(spec);

            lowPass1[ch].setType(juce::dsp::LinkwitzRileyFilterType::lowpass);
            highPass1[ch].setType(juce::dsp::LinkwitzRileyFilterType::highpass);
            lowPass2[ch].setType(juce::dsp::LinkwitzRileyFilterType::lowpass);
            highPass2[ch].setType(juce::dsp::LinkwitzRileyFilterType::highpass);
            lowAllPass2[ch].setType(juce::dsp::LinkwitzRileyFilterType::allpass);
        }

        lastF1 = -1.0f;
        lastF2 = -1.0f;
        setCrossoverFrequencies(300.0f, 2000.0f);
    }

    void reset()
    {
        for (int ch = 0; ch < 2; ++ch)
        {
            lowPass1[ch].reset();
            highPass1[ch].reset();
            lowPass2[ch].reset();
            highPass2[ch].reset();
            lowAllPass2[ch].reset();
        }
    }

    void setCrossoverFrequencies(float lowMidHz, float midHighHz)
    {
        const float nyquist = static_cast<float>(sr) * 0.45f;
        const float f1 = std::clamp(lowMidHz, 40.0f, std::min(1500.0f, nyquist * 0.5f));
        const float f2 = std::clamp(midHighHz, std::max(f1 * 1.4f, 400.0f), std::min(14000.0f, nyquist));

        if (std::abs(f1 - lastF1) > 0.5f)
        {
            lastF1 = f1;
            for (int ch = 0; ch < 2; ++ch)
            {
                lowPass1[ch].setCutoffFrequency(f1);
                highPass1[ch].setCutoffFrequency(f1);
            }
        }

        if (std::abs(f2 - lastF2) > 0.5f)
        {
            lastF2 = f2;
            for (int ch = 0; ch < 2; ++ch)
            {
                lowPass2[ch].setCutoffFrequency(f2);
                highPass2[ch].setCutoffFrequency(f2);
                lowAllPass2[ch].setCutoffFrequency(f2);
            }
        }
    }

    inline void splitSample(int ch, float x, float& outLow, float& outMid, float& outHigh) noexcept
    {
        const size_t c = static_cast<size_t>(std::clamp(ch, 0, 1));
        const float rawLow  = lowPass1[c].processSample(0, x);
        const float rawHigh = highPass1[c].processSample(0, x);

        // Phase-align Low band with the Mid/High split at f2 using an LR4 all-pass
        outLow  = flushDenormal(lowAllPass2[c].processSample(0, rawLow));
        outMid  = flushDenormal(lowPass2[c].processSample(0, rawHigh));
        outHigh = flushDenormal(highPass2[c].processSample(0, rawHigh));
    }

private:
    double sr = 44100.0;
    float lastF1 = -1.0f;
    float lastF2 = -1.0f;

    std::array<juce::dsp::LinkwitzRileyFilter<float>, 2> lowPass1;
    std::array<juce::dsp::LinkwitzRileyFilter<float>, 2> highPass1;
    std::array<juce::dsp::LinkwitzRileyFilter<float>, 2> lowPass2;
    std::array<juce::dsp::LinkwitzRileyFilter<float>, 2> highPass2;
    std::array<juce::dsp::LinkwitzRileyFilter<float>, 2> lowAllPass2;
};

} // namespace apex
