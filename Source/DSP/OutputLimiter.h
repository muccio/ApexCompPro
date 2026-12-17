#pragma once

#include <cmath>
#include <vector>
#include <algorithm>
#include "DspUtils.h"

namespace apex
{

/**
 * Brickwall / True-Peak Lookahead Output Limiter (Slides 46-48):
 *  - Prevents output from exceeding Ceiling (-12..0 dB)
 *  - Short 1.5 ms lookahead with smooth gain envelope + safety hard-clip guard
 *  - When run inside 2x/4x oversampling, naturally acts as a True-Peak Limiter!
 */
class OutputLimiter
{
public:
    void prepare(double sampleRate)
    {
        sr = std::max(sampleRate, 8000.0);
        lookaheadSamples = std::max(1, static_cast<int>(std::round(0.0015 * sr))); // 1.5 ms
        delayBufL.assign(static_cast<size_t>(lookaheadSamples + 1), 0.0f);
        delayBufR.assign(static_cast<size_t>(lookaheadSamples + 1), 0.0f);
        reset();
    }

    void reset()
    {
        std::fill(delayBufL.begin(), delayBufL.end(), 0.0f);
        std::fill(delayBufR.begin(), delayBufR.end(), 0.0f);
        writePos = 0;
        envGain = 1.0f;
    }

    int getLatencySamples() const noexcept { return lookaheadSamples; }

    inline void processStereoSample(float& l, float& r, float ceilingDb, bool enabled, float& outGrDb) noexcept
    {
        if (!enabled)
        {
            outGrDb = 0.0f;
            return;
        }

        const float ceilLin = dbToLin(std::clamp(ceilingDb, -12.0f, 0.0f));
        const float peak = std::max(std::abs(l), std::abs(r));

        // Write incoming sample into lookahead ring buffer
        const size_t bufSize = delayBufL.size();
        delayBufL[static_cast<size_t>(writePos)] = l;
        delayBufR[static_cast<size_t>(writePos)] = r;

        const int readPos = (writePos + 1) % static_cast<int>(bufSize);
        const float delL = delayBufL[static_cast<size_t>(readPos)];
        const float delR = delayBufR[static_cast<size_t>(readPos)];
        writePos = readPos;

        // Target gain to keep peak <= ceiling
        const float targetGain = (peak > ceilLin && peak > kMinLin) ? (ceilLin / peak) : 1.0f;

        // Ultra-fast attack (~0.5 ms), smooth 60 ms release
        const float attC = timeMsToCoeff(0.4f, sr);
        const float relC = timeMsToCoeff(60.0f, sr);
        const float c = (targetGain < envGain) ? attC : relC;
        envGain = flushDenormal(c * envGain + (1.0f - c) * targetGain);

        // Apply gain + safety brickwall guard at ceiling
        l = std::clamp(delL * envGain, -ceilLin, ceilLin);
        r = std::clamp(delR * envGain, -ceilLin, ceilLin);

        outGrDb = linToDb(envGain);
    }

private:
    double sr = 44100.0;
    int lookaheadSamples = 64;
    int writePos = 0;
    float envGain = 1.0f;
    std::vector<float> delayBufL;
    std::vector<float> delayBufR;
};

} // namespace apex
