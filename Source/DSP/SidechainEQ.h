#pragma once

#include <juce_dsp/juce_dsp.h>
#include <array>
#include <cmath>
#include "DspUtils.h"

namespace apex
{

/**
 * 3-Section Stereo Sidechain EQ:
 *  - High-Pass Filter (2nd-order Butterworth, 20..500 Hz)
 *  - Low-Pass Filter  (2nd-order Butterworth, 1000..20000 Hz)
 *  - Parametric Bell  (100..16000 Hz, -18..+18 dB, Q 0.3..10)
 *    OR Band-Pass mode for De-Esser (Slide 43: 2.5 - 9 kHz sibilance isolation)
 */
class SidechainEQ
{
public:
    void prepare(double sampleRate)
    {
        sr = std::max(sampleRate, 8000.0);
        reset();
        updateCoefficients(80.0f, false, 12000.0f, false, 6000.0f, 0.0f, 1.5f, false);
    }

    void reset()
    {
        for (int ch = 0; ch < 2; ++ch)
        {
            hpf[ch].reset();
            lpf[ch].reset();
            bell[ch].reset();
        }
    }

    void updateCoefficients(float hpfFreq, bool hpfEnabled,
                            float lpfFreq, bool lpfEnabled,
                            float bellFreq, float bellGainDb, float bellQ,
                            bool bandpassDeEsserMode)
    {
        hpfOn = hpfEnabled;
        lpfOn = lpfEnabled;
        deEsserBpf = bandpassDeEsserMode;
        bellOn = bandpassDeEsserMode || (std::abs(bellGainDb) > 0.05f);

        const float nyquist = static_cast<float>(sr) * 0.48f;
        const float safeHpf = std::clamp(hpfFreq, 20.0f, std::min(500.0f, nyquist));
        const float safeLpf = std::clamp(lpfFreq, 500.0f, std::min(20000.0f, nyquist));
        const float safeBell = std::clamp(bellFreq, 80.0f, std::min(16000.0f, nyquist));
        const float safeQ = std::clamp(bellQ, 0.3f, 10.0f);

        if (hpfOn && std::abs(safeHpf - lastHpfFreq) > 0.1f)
        {
            lastHpfFreq = safeHpf;
            auto coeffs = juce::dsp::IIR::Coefficients<float>::makeHighPass(sr, safeHpf, 0.7071f);
            for (auto& f : hpf) f.coefficients = coeffs;
        }

        if (lpfOn && std::abs(safeLpf - lastLpfFreq) > 0.5f)
        {
            lastLpfFreq = safeLpf;
            auto coeffs = juce::dsp::IIR::Coefficients<float>::makeLowPass(sr, safeLpf, 0.7071f);
            for (auto& f : lpf) f.coefficients = coeffs;
        }

        if (bellOn && (std::abs(safeBell - lastBellFreq) > 0.5f
                       || std::abs(bellGainDb - lastBellGain) > 0.05f
                       || std::abs(safeQ - lastBellQ) > 0.01f
                       || deEsserBpf != lastDeEsserBpf))
        {
            lastBellFreq = safeBell;
            lastBellGain = bellGainDb;
            lastBellQ = safeQ;
            lastDeEsserBpf = deEsserBpf;

            juce::dsp::IIR::Coefficients<float>::Ptr coeffs;
            if (deEsserBpf)
                coeffs = juce::dsp::IIR::Coefficients<float>::makeBandPass(sr, safeBell, safeQ);
            else
                coeffs = juce::dsp::IIR::Coefficients<float>::makePeakFilter(sr, safeBell, safeQ, dbToLin(bellGainDb));

            for (auto& f : bell) f.coefficients = coeffs;
        }
    }

    inline float processSample(int ch, float x) noexcept
    {
        const size_t c = static_cast<size_t>(std::clamp(ch, 0, 1));
        float y = x;
        if (deEsserBpf)
        {
            y = bell[c].processSample(y);
            return flushDenormal(y);
        }
        if (hpfOn)  y = hpf[c].processSample(y);
        if (lpfOn)  y = lpf[c].processSample(y);
        if (bellOn) y = bell[c].processSample(y);
        return flushDenormal(y);
    }

private:
    double sr = 44100.0;
    std::array<juce::dsp::IIR::Filter<float>, 2> hpf;
    std::array<juce::dsp::IIR::Filter<float>, 2> lpf;
    std::array<juce::dsp::IIR::Filter<float>, 2> bell;

    bool hpfOn = false, lpfOn = false, bellOn = false, deEsserBpf = false;
    bool lastDeEsserBpf = false;
    float lastHpfFreq = -1.0f, lastLpfFreq = -1.0f;
    float lastBellFreq = -1.0f, lastBellGain = 999.0f, lastBellQ = -1.0f;
};

} // namespace apex
