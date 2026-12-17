#pragma once

#include <cmath>
#include <array>
#include <vector>
#include <algorithm>
#include "../Parameters.h"
#include "DspUtils.h"

namespace apex
{

/**
 * State-of-the-Art Stereo Compressor Core (Slides 1-35 + 2026 SOTA):
 *  - 6 Topologies: Clean, VCA Glue, FET Punch, Opto Smooth, Vari-Mu Tube, Upward
 *  - Continuous Peak <-> RMS detection + Crest-Factor Dual Release (TDR Kotelnikov / Slide 40)
 *  - Exact Quadratic Soft Knee (Slides 16-20)
 *  - Hold, Auto-Release, Opto Dual-Stage Release, Range Cap, Lookahead (0..20ms)
 *  - Stereo Linking: continuous 0..100% with Sum (L+R) or Max GR (Slide 35)
 *  - Channel Modes: Stereo L/R, Mid/Side, Mid Only, Side Only
 */
class CompressorCore
{
public:
    struct Settings
    {
        CompressorStyle style = CompressorStyle::Clean;
        float thresholdDb     = -18.0f;
        float ratio           = 4.0f;
        float kneeDb          = 4.0f;
        float attackMs        = 10.0f;
        float holdMs          = 0.0f;
        float releaseMs       = 120.0f;
        bool  autoRelease     = false;
        float rangeDb         = -60.0f;   // Max attenuation cap (-60..0 dB)
        float makeupDb        = 0.0f;
        bool  autoGain        = false;
        float analysisPct     = 20.0f;    // 0 = Peak, 100 = RMS
        float crestReleasePct = 30.0f;    // 0 = single release, 100 = full Peak/RMS dual release
        float lookaheadMs     = 0.0f;     // 0..20 ms
        float stereoLinkPct   = 100.0f;   // 0..100%
        StereoLinkMode linkMode = StereoLinkMode::MaxGR;
        MidSideMode msMode    = MidSideMode::LR;
    };

    void prepare(double sampleRate)
    {
        sr = std::max(sampleRate, 8000.0);
        maxLookaheadSamples = static_cast<int>(std::ceil(0.025 * sr)) + 4; // up to 25 ms
        delayL.assign(static_cast<size_t>(maxLookaheadSamples), 0.0f);
        delayR.assign(static_cast<size_t>(maxLookaheadSamples), 0.0f);
        reset();
    }

    void reset()
    {
        std::fill(delayL.begin(), delayL.end(), 0.0f);
        std::fill(delayR.begin(), delayR.end(), 0.0f);
        delayWritePos = 0;

        rmsSq.fill(0.0f);
        grEnvDb.fill(0.0f);
        grSlowEnvDb.fill(0.0f);
        grPeakEnvDb.fill(0.0f);
        holdCounter.fill(0);
        prevOutGain.fill(1.0f);
    }

    int getLookaheadSamples(float lookaheadMs) const noexcept
    {
        return std::clamp(static_cast<int>(std::round(lookaheadMs * 0.001 * sr)), 0, maxLookaheadSamples - 2);
    }

    /**
     * Static transfer function for both real-time DSP and UI TransferCurveDisplay!
     * Returns Gain Change in dB (<= 0 for downward, >= 0 for upward).
     */
    static float computeStaticGainChangeDb(float inputDb, const Settings& s) noexcept
    {
        const float T = s.thresholdDb;
        const float R = std::max(1.0f, s.ratio);
        float W = std::max(0.0f, s.kneeDb);

        // Style-specific curve shaping
        if (s.style == CompressorStyle::Opto)
            W = std::max(W, 12.0f); // Opto naturally has a soft knee
        else if (s.style == CompressorStyle::VariMu)
            W = std::max(W, 16.0f); // Vari-Mu progressive bias curve

        // Upward Compression (Slides 26-27 & FabFilter Pro-C 3)
        if (s.style == CompressorStyle::Upward)
        {
            const float floorDb = -72.0f;
            if (inputDb <= floorDb)
                return 0.0f;

            const float halfW = W * 0.5f;
            const float undershoot = T - inputDb; // positive when below threshold
            float boostDb = 0.0f;

            if (W > 0.01f && std::abs(undershoot) <= halfW)
            {
                const float x = undershoot + halfW;
                boostDb = (1.0f - 1.0f / R) * (x * x) / (2.0f * W);
            }
            else if (undershoot > halfW)
            {
                boostDb = undershoot * (1.0f - 1.0f / R);
            }

            // Cap maximum upward boost by |rangeDb| (max +24 dB safety)
            const float maxBoost = std::min(24.0f, std::abs(s.rangeDb));
            return std::clamp(boostDb, 0.0f, maxBoost);
        }

        // Downward Compression (Slides 1-20)
        // Vari-Mu progressive ratio: effective ratio increases smoothly with overshoot
        float effRatio = R;
        if (s.style == CompressorStyle::VariMu)
        {
            const float over = std::max(0.0f, inputDb - T);
            effRatio = 1.0f + (R - 1.0f) * (1.0f - std::exp(-over / 14.0f)) * 1.35f;
            effRatio = std::max(1.0f, effRatio);
        }

        const float slope = 1.0f - (1.0f / effRatio);
        const float halfW = W * 0.5f;
        const float diff  = inputDb - T;
        float grDb = 0.0f;

        if (W > 0.01f && std::abs(diff) <= halfW)
        {
            const float x = diff + halfW;
            grDb = -slope * (x * x) / (2.0f * W);
        }
        else if (diff > halfW)
        {
            grDb = -slope * diff;
        }

        // Apply Range cap (max gain reduction, e.g., -6 dB cap like Pro-C 3 / Elysia)
        if (s.rangeDb > -59.9f)
            grDb = std::max(grDb, s.rangeDb);

        return grDb;
    }

    /**
     * Intelligent Auto-Gain compensation based on Threshold, Ratio, and Style.
     */
    static float computeAutoGainDb(const Settings& s) noexcept
    {
        if (!s.autoGain || s.style == CompressorStyle::Upward)
            return 0.0f;
        // Reference operating point at -12 dBFS typical program level
        const float refGr = computeStaticGainChangeDb(-12.0f, s);
        return std::clamp(-refGr * 0.72f, 0.0f, 18.0f);
    }

    /**
     * Process one stereo sample pair (audio L/R, sidechain L/R).
     * Outputs applied gain reduction in dB via outGrDb and detector level via outScDb.
     */
    inline void processStereoSample(float& audioL, float& audioR,
                                    float scL, float scR,
                                    const Settings& s,
                                    float& outGrDb, float& outScDb) noexcept
    {
        // 1. Optional Mid/Side encoding for audio and sidechain
        float a0 = audioL, a1 = audioR;
        float d0 = scL,    d1 = scR;
        const bool useMS = (s.msMode != MidSideMode::LR);

        if (useMS)
        {
            constexpr float invSqrt2 = 0.70710678f;
            a0 = (audioL + audioR) * invSqrt2;
            a1 = (audioL - audioR) * invSqrt2;
            d0 = (scL + scR) * invSqrt2;
            d1 = (scL - scR) * invSqrt2;
        }

        // 2. Lookahead delay on audio path (Slide 19-20)
        const int laSamples = getLookaheadSamples(s.lookaheadMs);
        float procA0 = a0, procA1 = a1;

        delayL[static_cast<size_t>(delayWritePos)] = a0;
        delayR[static_cast<size_t>(delayWritePos)] = a1;

        if (laSamples > 0)
        {
            int readPos = delayWritePos - laSamples;
            if (readPos < 0) readPos += maxLookaheadSamples;
            procA0 = delayL[static_cast<size_t>(readPos)];
            procA1 = delayR[static_cast<size_t>(readPos)];
        }
        delayWritePos = (delayWritePos + 1) % maxLookaheadSamples;

        // 3. Feedback topology blend for FET / Opto / Vari-Mu authenticity
        if (s.style == CompressorStyle::FET || s.style == CompressorStyle::Opto)
        {
            // Classic 1176 / LA-2A feedback sensing uses post-attenuation level
            const float fbAmt = (s.style == CompressorStyle::FET) ? 0.55f : 0.65f;
            d0 = d0 * (1.0f - fbAmt) + (d0 * prevOutGain[0]) * fbAmt;
            d1 = d1 * (1.0f - fbAmt) + (d1 * prevOutGain[1]) * fbAmt;
        }

        // 4. Stereo Linking pre-detection (Slide 35: Sum L+R option)
        const float link = std::clamp(s.stereoLinkPct * 0.01f, 0.0f, 1.0f);
        if (s.linkMode == StereoLinkMode::SumLR && !useMS)
        {
            const float monoSum = 0.5f * (d0 + d1);
            d0 = d0 * (1.0f - link) + monoSum * link;
            d1 = d1 * (1.0f - link) + monoSum * link;
        }

        // 5. Peak <-> RMS Envelope Detection (Slide 20 + Cubase Analysis knob)
        const float rmsBlend = std::clamp(s.analysisPct * 0.01f, 0.0f, 1.0f);
        const float rmsCoeff = timeMsToCoeff(18.0f, sr); // 18ms RMS window
        std::array<float, 2> detDb {};
        std::array<float, 2> peakDb {};

        const float rawDet[2] = { std::abs(d0), std::abs(d1) };
        for (int c = 0; c < 2; ++c)
        {
            const float sq = rawDet[c] * rawDet[c];
            rmsSq[static_cast<size_t>(c)] = flushDenormal(rmsCoeff * rmsSq[static_cast<size_t>(c)] + (1.0f - rmsCoeff) * sq);
            const float rmsLin = std::sqrt(rmsSq[static_cast<size_t>(c)]);
            const float peakLin = rawDet[c];
            const float blended = peakLin * (1.0f - rmsBlend) + rmsLin * rmsBlend;
            detDb[static_cast<size_t>(c)] = linToDb(blended);
            peakDb[static_cast<size_t>(c)] = linToDb(peakLin);
        }

        outScDb = std::max(detDb[0], detDb[1]);

        // 6. Compute Target Gain Reduction & Apply Style-Specific Ballistics
        std::array<float, 2> chanGrDb {};
        for (int c = 0; c < 2; ++c)
        {
            const size_t idx = static_cast<size_t>(c);
            const float targetGr = computeStaticGainChangeDb(detDb[idx], s);
            const float targetPeakGr = computeStaticGainChangeDb(peakDb[idx], s);

            // Style-specific attack/release tuning
            float effAttackMs  = s.attackMs;
            float effReleaseMs = s.releaseMs;

            switch (s.style)
            {
                case CompressorStyle::FET:
                    // 1176: ultra-fast attack (down to 20us), snappy release
                    effAttackMs  = std::max(0.02f, s.attackMs * 0.35f);
                    effReleaseMs = std::max(5.0f,  s.releaseMs * 0.7f);
                    break;
                case CompressorStyle::Opto:
                    // LA-2A: gentle ~10ms minimum attack feel, dual-stage release
                    effAttackMs  = std::max(5.0f,  s.attackMs * 1.15f);
                    effReleaseMs = std::max(40.0f, s.releaseMs * 1.3f);
                    break;
                case CompressorStyle::VCA:
                    // SSL Bus: punchy, tight
                    effAttackMs  = std::max(0.1f,  s.attackMs * 0.85f);
                    break;
                case CompressorStyle::VariMu:
                    // Fairchild: smooth, slightly slower attack
                    effAttackMs  = std::max(0.5f,  s.attackMs * 1.1f);
                    break;
                default:
                    break;
            }

            // Program-dependent Auto-Release (VCA/SSL & Modern)
            if (s.autoRelease || s.style == CompressorStyle::Opto)
            {
                const float grDepth = std::abs(grSlowEnvDb[idx]);
                const float slowRelMs = std::min(2500.0f, effReleaseMs * (s.style == CompressorStyle::Opto ? 4.0f : 2.5f));
                const float slowRelC = timeMsToCoeff(slowRelMs, sr);
                const float fastAttC = timeMsToCoeff(effAttackMs, sr);
                const float cSlow = (std::abs(targetGr) > std::abs(grSlowEnvDb[idx])) ? fastAttC : slowRelC;
                grSlowEnvDb[idx] = flushDenormal(cSlow * grSlowEnvDb[idx] + (1.0f - cSlow) * targetGr);

                // Deeper sustained compression slows down release smoothly
                const float progFactor = std::clamp(grDepth / 12.0f, 0.0f, 1.0f);
                effReleaseMs = effReleaseMs * (1.0f + progFactor * 1.8f);
            }

            const float attC = timeMsToCoeff(effAttackMs, sr);
            const float relC = timeMsToCoeff(effReleaseMs, sr);
            const int holdSamps = static_cast<int>(s.holdMs * 0.001 * sr);

            const bool isAttacking = (s.style == CompressorStyle::Upward)
                ? (targetGr > grEnvDb[idx])
                : (targetGr < grEnvDb[idx]);

            if (isAttacking)
            {
                grEnvDb[idx] = flushDenormal(attC * grEnvDb[idx] + (1.0f - attC) * targetGr);
                holdCounter[idx] = holdSamps;
            }
            else
            {
                if (holdCounter[idx] > 0)
                {
                    --holdCounter[idx];
                }
                else
                {
                    grEnvDb[idx] = flushDenormal(relC * grEnvDb[idx] + (1.0f - relC) * targetGr);
                }
            }

            // Crest-Factor Dual Release (TDR Kotelnikov / Slide 40: separate fast Peak transient release)
            const float crestBlend = std::clamp(s.crestReleasePct * 0.01f, 0.0f, 1.0f);
            if (crestBlend > 0.01f && s.style != CompressorStyle::Upward)
            {
                const float fastPeakRelC = timeMsToCoeff(std::max(5.0f, effReleaseMs * 0.22f), sr);
                const float pc = (targetPeakGr < grPeakEnvDb[idx]) ? attC : fastPeakRelC;
                grPeakEnvDb[idx] = flushDenormal(pc * grPeakEnvDb[idx] + (1.0f - pc) * targetPeakGr);

                // Blend RMS/sustained envelope with fast transient envelope
                const float combined = std::min(grEnvDb[idx], grPeakEnvDb[idx]);
                chanGrDb[idx] = grEnvDb[idx] * (1.0f - crestBlend) + combined * crestBlend;
            }
            else if (s.style == CompressorStyle::Opto)
            {
                // Opto two-stage optical decay blend
                chanGrDb[idx] = 0.55f * grEnvDb[idx] + 0.45f * grSlowEnvDb[idx];
            }
            else
            {
                chanGrDb[idx] = grEnvDb[idx];
            }
        }

        // 7. Stereo Linking post-detection (Slide 35: Max GR option)
        if (s.linkMode == StereoLinkMode::MaxGR && !useMS)
        {
            const float maxGr = (s.style == CompressorStyle::Upward)
                ? std::max(chanGrDb[0], chanGrDb[1])
                : std::min(chanGrDb[0], chanGrDb[1]);
            chanGrDb[0] = chanGrDb[0] * (1.0f - link) + maxGr * link;
            chanGrDb[1] = chanGrDb[1] * (1.0f - link) + maxGr * link;
        }

        // Mid-Only / Side-Only masking
        if (s.msMode == MidSideMode::MidOnly)
            chanGrDb[1] = 0.0f;
        else if (s.msMode == MidSideMode::SideOnly)
            chanGrDb[0] = 0.0f;

        // 8. Apply Gain Reduction + Makeup + Auto-Gain
        const float totalMakeupDb = s.makeupDb + computeAutoGainDb(s);
        const float makeupLin = dbToLin(totalMakeupDb);

        const float g0 = dbToLin(chanGrDb[0]);
        const float g1 = dbToLin(chanGrDb[1]);
        prevOutGain[0] = g0;
        prevOutGain[1] = g1;

        float out0 = procA0 * g0 * makeupLin;
        float out1 = procA1 * g1 * makeupLin;

        // 9. Decode back from Mid/Side if needed
        if (useMS)
        {
            constexpr float invSqrt2 = 0.70710678f;
            audioL = (out0 + out1) * invSqrt2;
            audioR = (out0 - out1) * invSqrt2;
        }
        else
        {
            audioL = out0;
            audioR = out1;
        }

        outGrDb = (s.style == CompressorStyle::Upward)
            ? std::max(chanGrDb[0], chanGrDb[1])
            : std::min(chanGrDb[0], chanGrDb[1]);
    }

private:
    double sr = 44100.0;
    int maxLookaheadSamples = 1024;
    int delayWritePos = 0;
    std::vector<float> delayL;
    std::vector<float> delayR;

    std::array<float, 2> rmsSq       { 0.0f, 0.0f };
    std::array<float, 2> grEnvDb     { 0.0f, 0.0f };
    std::array<float, 2> grSlowEnvDb { 0.0f, 0.0f };
    std::array<float, 2> grPeakEnvDb { 0.0f, 0.0f };
    std::array<int,   2> holdCounter { 0, 0 };
    std::array<float, 2> prevOutGain { 1.0f, 1.0f };
};

} // namespace apex
