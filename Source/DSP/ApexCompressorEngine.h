#pragma once

#include <juce_dsp/juce_dsp.h>
#include <array>
#include <memory>
#include <algorithm>
#include "../Parameters.h"
#include "DspUtils.h"
#include "SidechainEQ.h"
#include "SaturationStage.h"
#include "GateExpander.h"
#include "CompressorCore.h"
#include "MultibandCrossover.h"
#include "OutputLimiter.h"

namespace apex
{

/**
 * Master DSP Engine for ApexComp Pro:
 *  - Manages 1x / 2x / 4x polyphase Oversampling
 *  - Orchestrates Input Gain -> Pre-Gate/Expander -> Pre-Saturation ->
 *    [Single-Band | 3-Band Multiband LR4 | Split-Band De-Esser] ->
 *    Post-Saturation -> Parallel NY Mix / Delta Listen / SC Audition ->
 *    Output Gain -> Brickwall / True-Peak Limiter
 *  - Zero heap allocations during processBlock()!
 */
class ApexCompressorEngine
{
public:
    struct Parameters
    {
        OperatingMode mode = OperatingMode::SingleBand;
        int oversamplingIdx = 0; // 0: 1x, 1: 2x, 2: 4x
        bool bypass = false;

        float inputGainDb  = 0.0f;
        float outputGainDb = 0.0f;
        float mixPct       = 100.0f;
        bool  deltaListen  = false;

        CompressorCore::Settings mainComp;

        // Sidechain
        bool  scExternal = false;
        bool  scListen   = false;
        bool  scHpfOn    = false;
        float scHpfFreq  = 80.0f;
        bool  scLpfOn    = false;
        float scLpfFreq  = 12000.0f;
        float scBellFreq = 6000.0f;
        float scBellGain = 0.0f;
        float scBellQ    = 1.5f;

        // Character saturation
        CharacterType charType = CharacterType::Off;
        float charDrive = 25.0f;
        bool  charPost  = true;

        // Gate / Expander
        GateExpander::Settings gate;

        // Output Limiter
        bool  limiterOn      = false;
        float limiterCeiling = -0.3f;

        // Multiband
        float xoverLowMid  = 300.0f;
        float xoverMidHigh = 2000.0f;
        std::array<float, 3> bandThresh  { -20.0f, -18.0f, -22.0f };
        std::array<float, 3> bandRatio   { 3.0f, 2.5f, 3.5f };
        std::array<float, 3> bandAttack  { 20.0f, 10.0f, 4.0f };
        std::array<float, 3> bandRelease { 180.0f, 120.0f, 80.0f };
        std::array<float, 3> bandMakeup  { 0.0f, 0.0f, 0.0f };
        std::array<bool,  3> bandSolo    { false, false, false };
        std::array<bool,  3> bandBypass  { false, false, false };
    };

    void prepare(double sampleRate, int maxBlockSize)
    {
        baseSampleRate = std::max(sampleRate, 8000.0);
        baseMaxBlockSize = std::max(maxBlockSize, 64);

        // Pre-allocate 2x (factor 1) and 4x (factor 2) oversamplers
        os2x = std::make_unique<juce::dsp::Oversampling<float>>(
            2, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true);
        os4x = std::make_unique<juce::dsp::Oversampling<float>>(
            2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true);

        os2x->initProcessing(static_cast<size_t>(baseMaxBlockSize));
        os4x->initProcessing(static_cast<size_t>(baseMaxBlockSize));

        scOs2x = std::make_unique<juce::dsp::Oversampling<float>>(
            2, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true);
        scOs4x = std::make_unique<juce::dsp::Oversampling<float>>(
            2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true);

        scOs2x->initProcessing(static_cast<size_t>(baseMaxBlockSize));
        scOs4x->initProcessing(static_cast<size_t>(baseMaxBlockSize));

        scWorkBuffer.setSize(2, baseMaxBlockSize);
        dryDelayBufL.assign(static_cast<size_t>(std::ceil(0.03 * baseSampleRate * 4.0)) + 16, 0.0f);
        dryDelayBufR.assign(dryDelayBufL.size(), 0.0f);

        currentOsFactor = 1;
        prepareSubmodules(baseSampleRate);
    }

    void reset()
    {
        if (os2x) os2x->reset();
        if (os4x) os4x->reset();
        if (scOs2x) scOs2x->reset();
        if (scOs4x) scOs4x->reset();
        scEq.reset();
        saturation.reset();
        gate.reset();
        mainComp.reset();
        crossover.reset();
        for (auto& bc : bandComps) bc.reset();
        limiter.reset();
        std::fill(dryDelayBufL.begin(), dryDelayBufL.end(), 0.0f);
        std::fill(dryDelayBufR.begin(), dryDelayBufR.end(), 0.0f);
        dryDelayWritePos = 0;
        historySampleCounter = 0;
    }

    int getLatencySamples(const Parameters& p) const noexcept
    {
        if (p.bypass)
            return 0;

        float osLat = 0.0f;
        int osFactor = 1;
        if (p.oversamplingIdx == 1 && os2x) { osLat = os2x->getLatencyInSamples(); osFactor = 2; }
        else if (p.oversamplingIdx == 2 && os4x) { osLat = os4x->getLatencyInSamples(); osFactor = 4; }

        int internalLat = mainComp.getLookaheadSamples(p.mainComp.lookaheadMs);
        if (p.limiterOn)
            internalLat += limiter.getLatencySamples();

        return static_cast<int>(std::round(osLat)) + (internalLat / osFactor);
    }

    void processBlock(juce::AudioBuffer<float>& mainBuf,
                      const juce::AudioBuffer<float>* extSidechainBuf,
                      const Parameters& p,
                      MeteringData& meters)
    {
        const int numSamples = mainBuf.getNumSamples();
        const int numCh = mainBuf.getNumChannels();
        if (numSamples <= 0 || numCh <= 0)
            return;

        if (p.bypass)
        {
            updateBypassMeters(mainBuf, meters);
            return;
        }

        // Re-prepare submodules if oversampling factor changed
        const int desiredFactor = (p.oversamplingIdx == 2) ? 4 : (p.oversamplingIdx == 1 ? 2 : 1);
        if (desiredFactor != currentOsFactor)
        {
            currentOsFactor = desiredFactor;
            prepareSubmodules(baseSampleRate * static_cast<double>(currentOsFactor));
        }

        // Prepare sidechain buffer (stereo)
        if (scWorkBuffer.getNumSamples() < numSamples)
            scWorkBuffer.setSize(2, numSamples, false, false, true);

        const bool useExtSc = p.scExternal && extSidechainBuf != nullptr && extSidechainBuf->getNumChannels() > 0;
        for (int ch = 0; ch < 2; ++ch)
        {
            const auto& src = useExtSc ? *extSidechainBuf : mainBuf;
            const int srcCh = std::min(ch, src.getNumChannels() - 1);
            scWorkBuffer.copyFrom(ch, 0, src, srcCh, 0, numSamples);
        }

        // Ensure we work in stereo
        if (numCh == 1)
        {
            // Process mono by duplicating to stereo temp? Simpler: handle mono cleanly inside processAtRate
            juce::dsp::AudioBlock<float> monoBlock(mainBuf);
            juce::dsp::AudioBlock<float> scBlock(scWorkBuffer.getArrayOfWritePointers(), 2, static_cast<size_t>(numSamples));
            processInternal(monoBlock, scBlock, p, meters, true);
            return;
        }

        juce::dsp::AudioBlock<float> mainBlock(mainBuf.getArrayOfWritePointers(), 2, static_cast<size_t>(numSamples));
        juce::dsp::AudioBlock<float> scBlock(scWorkBuffer.getArrayOfWritePointers(), 2, static_cast<size_t>(numSamples));

        if (currentOsFactor == 1)
        {
            processInternal(mainBlock, scBlock, p, meters, false);
        }
        else if (currentOsFactor == 2)
        {
            auto upMain = os2x->processSamplesUp(mainBlock);
            auto upSc   = scOs2x->processSamplesUp(scBlock);
            processInternal(upMain, upSc, p, meters, false);
            os2x->processSamplesDown(mainBlock);
        }
        else // 4x
        {
            auto upMain = os4x->processSamplesUp(mainBlock);
            auto upSc   = scOs4x->processSamplesUp(scBlock);
            processInternal(upMain, upSc, p, meters, false);
            os4x->processSamplesDown(mainBlock);
        }
    }

private:
    void prepareSubmodules(double procSampleRate)
    {
        activeSampleRate = procSampleRate;
        scEq.prepare(procSampleRate);
        saturation.prepare(procSampleRate);
        gate.prepare(procSampleRate);
        mainComp.prepare(procSampleRate);
        crossover.prepare(procSampleRate);
        for (auto& bc : bandComps) bc.prepare(procSampleRate);
        limiter.prepare(procSampleRate);

        inGainSmooth.reset(procSampleRate, 0.015);
        outGainSmooth.reset(procSampleRate, 0.015);
        mixSmooth.reset(procSampleRate, 0.015);

        historyDecimation = std::max(1, static_cast<int>(procSampleRate / 60.0)); // ~60 Hz scrolling history
    }

    void processInternal(juce::dsp::AudioBlock<float>& audioBlock,
                         juce::dsp::AudioBlock<float>& scBlock,
                         const Parameters& p,
                         MeteringData& meters,
                         bool isMono)
    {
        const size_t numSamples = audioBlock.getNumSamples();
        float* chL = audioBlock.getChannelPointer(0);
        float* chR = isMono ? chL : audioBlock.getChannelPointer(1);
        const float* scL = scBlock.getChannelPointer(0);
        const float* scR = scBlock.getChannelPointer(1);

        inGainSmooth.setTargetValue(dbToLin(p.inputGainDb));
        outGainSmooth.setTargetValue(dbToLin(p.outputGainDb));
        mixSmooth.setTargetValue(std::clamp(p.mixPct * 0.01f, 0.0f, 1.0f));

        // Update Sidechain EQ coefficients
        const bool isDeEsser = (p.mode == OperatingMode::DeEsser);
        scEq.updateCoefficients(p.scHpfFreq, p.scHpfOn,
                                p.scLpfFreq, p.scLpfOn,
                                p.scBellFreq, p.scBellGain, p.scBellQ,
                                isDeEsser);

        // Update Multiband crossover frequencies
        if (p.mode == OperatingMode::Multiband)
        {
            crossover.setCrossoverFrequencies(p.xoverLowMid, p.xoverMidHigh);
        }
        else if (isDeEsser)
        {
            // Split-band De-Esser: isolate sibilance around scBellFreq (Slide 43: 2.5 - 9 kHz)
            const float lowCut = std::clamp(p.scBellFreq * 0.65f, 1500.0f, 6000.0f);
            const float highCut = std::clamp(p.scBellFreq * 1.55f, lowCut * 1.35f, 14000.0f);
            crossover.setCrossoverFrequencies(lowCut, highCut);
        }

        // Prepare per-band settings if Multiband
        std::array<CompressorCore::Settings, 3> mbSettings;
        bool anyBandSolo = false;
        if (p.mode == OperatingMode::Multiband)
        {
            for (size_t b = 0; b < 3; ++b)
            {
                anyBandSolo = anyBandSolo || p.bandSolo[b];
                mbSettings[b] = p.mainComp;
                mbSettings[b].thresholdDb = p.bandThresh[b];
                mbSettings[b].ratio       = p.bandRatio[b];
                mbSettings[b].attackMs    = p.bandAttack[b];
                mbSettings[b].releaseMs   = p.bandRelease[b];
                mbSettings[b].makeupDb    = p.bandMakeup[b];
            }
        }

        // Metering accumulators for this block
        float blkInPeak = 0.0f, blkOutPeak = 0.0f;
        float blkInSq = 0.0f, blkOutSq = 0.0f;
        float blkMaxGr = 0.0f, blkMaxGateGr = 0.0f, blkMaxLimGr = 0.0f, blkMaxSc = -96.0f;
        std::array<float, 3> blkBandGr { 0.0f, 0.0f, 0.0f };

        const int laSamples = mainComp.getLookaheadSamples(p.mainComp.lookaheadMs);
        const size_t dryBufSize = dryDelayBufL.size();

        for (size_t i = 0; i < numSamples; ++i)
        {
            const float inG = inGainSmooth.getNextValue();
            const float outG = outGainSmooth.getNextValue();
            const float wetMix = mixSmooth.getNextValue();

            float l = chL[i] * inG;
            float r = (isMono ? chL[i] : chR[i]) * inG;

            // Input metering
            const float inAbs = std::max(std::abs(l), std::abs(r));
            blkInPeak = std::max(blkInPeak, inAbs);
            blkInSq += 0.5f * (l * l + r * r);

            // Delay dry signal to stay phase-aligned with lookahead during NY parallel mix & Delta listen!
            dryDelayBufL[static_cast<size_t>(dryDelayWritePos)] = l;
            dryDelayBufR[static_cast<size_t>(dryDelayWritePos)] = r;
            float dryL = l, dryR = r;
            if (laSamples > 0)
            {
                int rPos = dryDelayWritePos - laSamples;
                if (rPos < 0) rPos += static_cast<int>(dryBufSize);
                dryL = dryDelayBufL[static_cast<size_t>(rPos)];
                dryR = dryDelayBufR[static_cast<size_t>(rPos)];
            }
            dryDelayWritePos = (dryDelayWritePos + 1) % static_cast<int>(dryBufSize);

            // Sidechain input + Sidechain EQ
            float sL = scEq.processSample(0, scL[i] * (p.scExternal ? 1.0f : inG));
            float sR = scEq.processSample(1, scR[i] * (p.scExternal ? 1.0f : inG));

            // 1. Pre-Gate / Downward Expander (Slides 49-57)
            float gateRedDb = 0.0f;
            const float gateLin = gate.computeGainLinear(std::max(std::abs(l), std::abs(r)), p.gate, gateRedDb);
            l *= gateLin;
            r *= gateLin;
            if (gateRedDb < blkMaxGateGr) blkMaxGateGr = gateRedDb;

            // 2. Pre-Compression Analog Character Saturation
            if (!p.charPost && p.charType != CharacterType::Off)
            {
                l = saturation.processSample(0, l, p.charType, p.charDrive);
                r = saturation.processSample(1, r, p.charType, p.charDrive);
            }

            // 3. Core Dynamics Processing (Single-Band, 3-Band Multiband, or Split-Band De-Esser)
            float grDb = 0.0f;
            float scDb = -96.0f;

            if (p.mode == OperatingMode::SingleBand)
            {
                mainComp.processStereoSample(l, r, sL, sR, p.mainComp, grDb, scDb);
            }
            else if (p.mode == OperatingMode::Multiband)
            {
                float loL, midL, hiL, loR, midR, hiR;
                crossover.splitSample(0, l, loL, midL, hiL);
                crossover.splitSample(1, r, loR, midR, hiR);

                std::array<float, 3> bL { loL, midL, hiL };
                std::array<float, 3> bR { loR, midR, hiR };

                float sumL = 0.0f, sumR = 0.0f;
                for (size_t b = 0; b < 3; ++b)
                {
                    float bGr = 0.0f, bSc = -96.0f;
                    if (!p.bandBypass[b])
                        bandComps[b].processStereoSample(bL[b], bR[b], bL[b], bR[b], mbSettings[b], bGr, bSc);

                    if (std::abs(bGr) > std::abs(blkBandGr[b]))
                        blkBandGr[b] = bGr;
                    if (std::abs(bGr) > std::abs(grDb))
                        grDb = bGr;
                    scDb = std::max(scDb, bSc);

                    if (!anyBandSolo || p.bandSolo[b])
                    {
                        sumL += bL[b];
                        sumR += bR[b];
                    }
                }
                l = sumL;
                r = sumR;
            }
            else // OperatingMode::DeEsser (Slide 43-44: Split-Band Sibilance Attenuation)
            {
                float loL, sibL, airL, loR, sibR, airR;
                crossover.splitSample(0, l, loL, sibL, airL);
                crossover.splitSample(1, r, loR, sibR, airR);

                // Compress ONLY the sibilance band using the bandpass-filtered sidechain
                CompressorCore::Settings deEssSettings = p.mainComp;
                deEssSettings.style = CompressorStyle::Clean;
                deEssSettings.attackMs = std::min(p.mainComp.attackMs, 2.0f);
                deEssSettings.releaseMs = std::min(p.mainComp.releaseMs, 80.0f);
                deEssSettings.makeupDb = 0.0f;
                deEssSettings.autoGain = false;

                mainComp.processStereoSample(sibL, sibR, sL, sR, deEssSettings, grDb, scDb);
                l = loL + sibL + airL;
                r = loR + sibR + airR;
            }

            if (std::abs(grDb) > std::abs(blkMaxGr)) blkMaxGr = grDb;
            blkMaxSc = std::max(blkMaxSc, scDb);

            // 4. Post-Compression Analog Character Saturation
            if (p.charPost && p.charType != CharacterType::Off)
            {
                l = saturation.processSample(0, l, p.charType, p.charDrive);
                r = saturation.processSample(1, r, p.charType, p.charDrive);
            }

            // 5. Monitoring Modes: SC Audition / Delta Listen / Parallel NY Mix
            if (p.scListen)
            {
                l = sL;
                r = sR;
            }
            else if (p.deltaListen)
            {
                // TDR Kotelnikov Delta Listen: hear ONLY what the compressor removed!
                l = dryL - l;
                r = dryR - r;
            }
            else
            {
                // New York Parallel Compression Blend (Slides 29-30, 33)
                l = dryL * (1.0f - wetMix) + l * wetMix;
                r = dryR * (1.0f - wetMix) + r * wetMix;
            }

            // 6. Output Gain & Brickwall / True-Peak Limiter (Slides 46-48)
            l *= outG;
            r *= outG;

            float limRedDb = 0.0f;
            limiter.processStereoSample(l, r, p.limiterCeiling, p.limiterOn && !p.scListen && !p.deltaListen, limRedDb);
            if (limRedDb < blkMaxLimGr) blkMaxLimGr = limRedDb;

            // Output metering
            const float outAbs = std::max(std::abs(l), std::abs(r));
            blkOutPeak = std::max(blkOutPeak, outAbs);
            blkOutSq += 0.5f * (l * l + r * r);

            // Push decimated scrolling history for Pro-C 3 style display
            histInPeak = std::max(histInPeak, inAbs);
            histOutPeak = std::max(histOutPeak, outAbs);
            if (std::abs(grDb) > std::abs(histGrDb)) histGrDb = grDb;

            if (++historySampleCounter >= historyDecimation)
            {
                meters.pushHistory(linToDb(histInPeak), linToDb(histOutPeak), histGrDb);
                histInPeak = 0.0f;
                histOutPeak = 0.0f;
                histGrDb = 0.0f;
                historySampleCounter = 0;
            }

            chL[i] = l;
            if (!isMono) chR[i] = r;
        }

        const float invN = 1.0f / static_cast<float>(numSamples);
        meters.inputPeakDb.store(linToDb(blkInPeak), std::memory_order_relaxed);
        meters.inputRmsDb.store(linToDb(std::sqrt(blkInSq * invN)), std::memory_order_relaxed);
        meters.outputPeakDb.store(linToDb(blkOutPeak), std::memory_order_relaxed);
        meters.outputRmsDb.store(linToDb(std::sqrt(blkOutSq * invN)), std::memory_order_relaxed);
        meters.gainRedDb.store(blkMaxGr, std::memory_order_relaxed);
        meters.gateRedDb.store(blkMaxGateGr, std::memory_order_relaxed);
        meters.limRedDb.store(blkMaxLimGr, std::memory_order_relaxed);
        meters.scLevelDb.store(blkMaxSc, std::memory_order_relaxed);
        for (size_t b = 0; b < 3; ++b)
            meters.bandGrDb[b].store(blkBandGr[b], std::memory_order_relaxed);
    }

    void updateBypassMeters(const juce::AudioBuffer<float>& buf, MeteringData& meters)
    {
        const int n = buf.getNumSamples();
        const int chs = buf.getNumChannels();
        float pk = 0.0f, sq = 0.0f;
        for (int c = 0; c < chs; ++c)
        {
            const float* d = buf.getReadPointer(c);
            for (int i = 0; i < n; ++i)
            {
                pk = std::max(pk, std::abs(d[i]));
                sq += d[i] * d[i];
            }
        }
        const float pkDb = linToDb(pk);
        const float rmsDb = linToDb(std::sqrt(sq / static_cast<float>(std::max(1, n * chs))));
        meters.inputPeakDb.store(pkDb, std::memory_order_relaxed);
        meters.outputPeakDb.store(pkDb, std::memory_order_relaxed);
        meters.inputRmsDb.store(rmsDb, std::memory_order_relaxed);
        meters.outputRmsDb.store(rmsDb, std::memory_order_relaxed);
        meters.gainRedDb.store(0.0f, std::memory_order_relaxed);
        meters.gateRedDb.store(0.0f, std::memory_order_relaxed);
        meters.limRedDb.store(0.0f, std::memory_order_relaxed);
    }

    double baseSampleRate = 44100.0;
    double activeSampleRate = 44100.0;
    int baseMaxBlockSize = 512;
    int currentOsFactor = 1;

    std::unique_ptr<juce::dsp::Oversampling<float>> os2x, os4x;
    std::unique_ptr<juce::dsp::Oversampling<float>> scOs2x, scOs4x;
    juce::AudioBuffer<float> scWorkBuffer;

    std::vector<float> dryDelayBufL;
    std::vector<float> dryDelayBufR;
    int dryDelayWritePos = 0;

    SidechainEQ scEq;
    SaturationStage saturation;
    GateExpander gate;
    CompressorCore mainComp;
    MultibandCrossover crossover;
    std::array<CompressorCore, 3> bandComps;
    OutputLimiter limiter;

    juce::SmoothedValue<float> inGainSmooth;
    juce::SmoothedValue<float> outGainSmooth;
    juce::SmoothedValue<float> mixSmooth;

    int historyDecimation = 735;
    int historySampleCounter = 0;
    float histInPeak = 0.0f;
    float histOutPeak = 0.0f;
    float histGrDb = 0.0f;
};

} // namespace apex
