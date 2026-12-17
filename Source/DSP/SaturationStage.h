#pragma once

#include <cmath>
#include <array>
#include <algorithm>
#include "../Parameters.h"
#include "DspUtils.h"

namespace apex
{

/**
 * Analog Character Saturation Stage (Pro-C 3 2026 SOTA):
 *  - Tube: asymmetric even-harmonic triode warmth + DC blocker
 *  - Diode / Tape: soft symmetric + subtle 2nd harmonic transformer glue
 *  - FET / Bright: crisp odd-harmonic soft clipper with slight high-mid presence
 */
class SaturationStage
{
public:
    void prepare(double sampleRate)
    {
        sr = std::max(sampleRate, 8000.0);
        // 1-pole DC blocker at ~15 Hz
        dcR = std::exp(-2.0f * kPi * 15.0f / static_cast<float>(sr));
        reset();
    }

    void reset()
    {
        dcPrevX.fill(0.0f);
        dcPrevY.fill(0.0f);
    }

    inline float processSample(int ch, float x, CharacterType type, float drivePct) noexcept
    {
        if (type == CharacterType::Off || drivePct <= 0.01f)
            return x;

        const size_t c = static_cast<size_t>(std::clamp(ch, 0, 1));
        const float driveNorm = std::clamp(drivePct * 0.01f, 0.0f, 1.0f);
        float y = x;

        switch (type)
        {
            case CharacterType::Tube:
            {
                // Asymmetric triode curve: rich 2nd harmonic + gentle 3rd harmonic
                const float g = 1.0f + driveNorm * 3.5f;
                const float bias = 0.14f * driveNorm;
                const float driven = x * g + bias;
                const float shaped = (std::tanh(driven) - std::tanh(bias)) / (g * 0.85f + 0.15f);
                y = x * (1.0f - driveNorm) + shaped * driveNorm;
                break;
            }
            case CharacterType::Diode:
            {
                // Tape / Diode bridge: smooth arctan saturation with subtle asymmetry
                const float g = 1.0f + driveNorm * 4.5f;
                const float driven = x * g;
                const float pos = (2.0f / kPi) * std::atan(driven * 1.15f);
                const float neg = (2.0f / kPi) * std::atan(driven * 0.92f);
                const float shaped = (driven >= 0.0f ? pos : neg) / (0.65f + 0.35f * g);
                y = x * (1.0f - driveNorm) + shaped * driveNorm * 1.15f;
                break;
            }
            case CharacterType::FET:
            {
                // FET odd-harmonic punch: cubic soft-clipper + tanh
                const float g = 1.0f + driveNorm * 5.0f;
                const float driven = x * g;
                const float shaped = std::tanh(driven + 0.12f * driven * driven * driven) / (0.55f + 0.45f * g);
                y = x * (1.0f - driveNorm) + shaped * driveNorm * 1.1f;
                break;
            }
            default:
                return x;
        }

        // Remove any DC offset introduced by asymmetric saturation
        const float dcOut = y - dcPrevX[c] + dcR * dcPrevY[c];
        dcPrevX[c] = y;
        dcPrevY[c] = flushDenormal(dcOut);
        return dcPrevY[c];
    }

private:
    double sr = 44100.0;
    float dcR = 0.997f;
    std::array<float, 2> dcPrevX { 0.0f, 0.0f };
    std::array<float, 2> dcPrevY { 0.0f, 0.0f };
};

} // namespace apex
