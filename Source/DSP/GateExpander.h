#pragma once

#include <cmath>
#include <algorithm>
#include "../Parameters.h"
#include "DspUtils.h"

namespace apex
{

/**
 * Pre-Gate / Downward Expander (Slides 49-57):
 *  - Mode 0: Off
 *  - Mode 1: Downward Expander (2.5:1 smooth expansion below threshold, capped by Range)
 *  - Mode 2: Noise Gate with dual-threshold Hysteresis (Opening = Threshold, Closing = Threshold - Hysteresis)
 *            to eliminate chattering (Slide 56-57), plus Attack, Hold, Release, and Range.
 */
class GateExpander
{
public:
    struct Settings
    {
        GateMode mode = GateMode::Off;
        float thresholdDb = -45.0f;
        float hysteresisDb = 4.0f;
        float rangeDb = -40.0f;
        float attackMs = 2.0f;
        float holdMs = 30.0f;
        float releaseMs = 120.0f;
    };

    void prepare(double sampleRate)
    {
        sr = std::max(sampleRate, 8000.0);
        reset();
    }

    void reset()
    {
        envLin = 0.0f;
        gainDb = 0.0f;
        isOpen = false;
        holdCounter = 0;
    }

    inline float computeGainLinear(float detectorLin, const Settings& s, float& outRedDb) noexcept
    {
        if (s.mode == GateMode::Off)
        {
            outRedDb = 0.0f;
            gainDb = 0.0f;
            return 1.0f;
        }

        // Fast RMS-like envelope follower (~3ms attack, 25ms release) for stable level reading
        const float envAtt = timeMsToCoeff(2.0f, sr);
        const float envRel = timeMsToCoeff(25.0f, sr);
        const float coeff = (detectorLin > envLin) ? envAtt : envRel;
        envLin = flushDenormal(coeff * envLin + (1.0f - coeff) * detectorLin);
        const float levelDb = linToDb(envLin);

        const float openThresh = s.thresholdDb;
        const float closeThresh = s.thresholdDb - std::max(0.0f, s.hysteresisDb);
        const int holdSamples = static_cast<int>(s.holdMs * 0.001 * sr);

        float targetDb = 0.0f;

        if (s.mode == GateMode::Gate)
        {
            if (isOpen)
            {
                if (levelDb < closeThresh)
                {
                    if (holdCounter > 0)
                        --holdCounter;
                    else
                        isOpen = false;
                }
                else
                {
                    holdCounter = holdSamples;
                }
            }
            else
            {
                if (levelDb >= openThresh)
                {
                    isOpen = true;
                    holdCounter = holdSamples;
                }
            }

            targetDb = isOpen ? 0.0f : s.rangeDb;
        }
        else // GateMode::Expander (Downward Expansion, Slide 49)
        {
            if (levelDb >= openThresh)
            {
                targetDb = 0.0f;
                holdCounter = holdSamples;
            }
            else
            {
                if (holdCounter > 0)
                {
                    --holdCounter;
                    targetDb = 0.0f;
                }
                else
                {
                    const float undershoot = openThresh - levelDb;
                    // Smooth 2.5:1 downward expansion below threshold, capped at rangeDb
                    targetDb = std::max(s.rangeDb, -undershoot * 1.5f);
                }
            }
        }

        // Smooth gainDb with Attack (opening, target > current) and Release (closing, target < current)
        const float attC = timeMsToCoeff(s.attackMs, sr);
        const float relC = timeMsToCoeff(s.releaseMs, sr);
        const float gCoeff = (targetDb > gainDb) ? attC : relC;
        gainDb = flushDenormal(gCoeff * gainDb + (1.0f - gCoeff) * targetDb);

        outRedDb = gainDb;
        return dbToLin(gainDb);
    }

private:
    double sr = 44100.0;
    float envLin = 0.0f;
    float gainDb = 0.0f;
    bool isOpen = false;
    int holdCounter = 0;
};

} // namespace apex
