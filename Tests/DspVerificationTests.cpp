#include <iostream>
#include <cmath>
#include <cassert>
#include <vector>
#include "../Source/DSP/ApexCompressorEngine.h"

namespace
{
    int testsPassed = 0;

    void check(bool cond, const char* name)
    {
        if (!cond)
        {
            std::cerr << "[FAIL] " << name << std::endl;
            std::exit(1);
        }
        std::cout << "[PASS] " << name << std::endl;
        ++testsPassed;
    }

    juce::AudioBuffer<float> makeSine(int samples, double sr, float freqHz, float ampL, float ampR)
    {
        juce::AudioBuffer<float> buf(2, samples);
        for (int i = 0; i < samples; ++i)
        {
            const float v = std::sin(2.0f * apex::kPi * freqHz * static_cast<float>(i) / static_cast<float>(sr));
            buf.setSample(0, i, v * ampL);
            buf.setSample(1, i, v * ampR);
        }
        return buf;
    }

    float measureRmsDb(const juce::AudioBuffer<float>& buf, int ch, int startSample)
    {
        double sumSq = 0.0;
        const int n = buf.getNumSamples() - startSample;
        for (int i = startSample; i < buf.getNumSamples(); ++i)
        {
            const float x = buf.getSample(ch, i);
            sumSq += static_cast<double>(x) * static_cast<double>(x);
        }
        return apex::linToDb(static_cast<float>(std::sqrt(sumSq / std::max(1, n))));
    }
}

int main()
{
    constexpr double sr = 48000.0;
    constexpr int blockSize = 512;

    // 1. Exact Static Transfer Curve (Slide 1-2 & 19-20: T=-20 dB, Ratio=3:1, Hard Knee -> +30 dB overshoot = -20 dB GR)
    {
        apex::CompressorCore::Settings s;
        s.style = apex::CompressorStyle::Clean;
        s.thresholdDb = -20.0f;
        s.ratio = 3.0f;
        s.kneeDb = 0.0f;

        const float grBelow = apex::CompressorCore::computeStaticGainChangeDb(-30.0f, s);
        const float grAbove = apex::CompressorCore::computeStaticGainChangeDb(+10.0f, s); // 30 dB overshoot -> -20 dB GR
        check(std::abs(grBelow) < 1e-4f, "Hard-knee below threshold has 0 dB GR");
        check(std::abs(grAbove - (-20.0f)) < 1e-3f, "3:1 compression on 30 dB overshoot yields exact -20 dB GR (Slide 2)");
    }

    // 2. Soft Knee Continuity (Slide 16-20: knee=6 dB starts at T-3 dB, ends at T+3 dB)
    {
        apex::CompressorCore::Settings s;
        s.style = apex::CompressorStyle::Clean;
        s.thresholdDb = -20.0f;
        s.ratio = 4.0f;
        s.kneeDb = 6.0f;

        const float grStart = apex::CompressorCore::computeStaticGainChangeDb(-23.0f, s);
        const float grMid   = apex::CompressorCore::computeStaticGainChangeDb(-20.0f, s);
        const float grEnd   = apex::CompressorCore::computeStaticGainChangeDb(-17.0f, s);
        check(std::abs(grStart) < 1e-4f, "Soft knee starts smoothly at T - W/2");
        check(grMid < -0.5f && grMid > -1.5f, "Soft knee applies gradual GR at threshold");
        check(std::abs(grEnd - (-2.25f)) < 0.05f, "Soft knee merges smoothly into linear ratio slope at T + W/2");
    }

    // 3. Upward Compression (Slides 26-27)
    {
        apex::CompressorCore::Settings s;
        s.style = apex::CompressorStyle::Upward;
        s.thresholdDb = -20.0f;
        s.ratio = 2.0f;
        s.kneeDb = 0.0f;
        s.rangeDb = -18.0f;

        const float grAbove = apex::CompressorCore::computeStaticGainChangeDb(-10.0f, s);
        const float grBelow = apex::CompressorCore::computeStaticGainChangeDb(-40.0f, s); // 20 dB below -> +10 dB boost
        check(std::abs(grAbove) < 1e-4f, "Upward compression leaves peaks above threshold untouched");
        check(std::abs(grBelow - 10.0f) < 1e-3f, "Upward compression boosts quiet passages below threshold");
    }

    // 4. All 6 Compressor Topologies + Oversampling 2x/4x + Character Saturation
    {
        for (int st = 0; st < 6; ++st)
        {
            apex::ApexCompressorEngine eng;
            eng.prepare(sr, blockSize);
            apex::ApexCompressorEngine::Parameters p;
            p.mainComp.style = static_cast<apex::CompressorStyle>(st);
            p.mainComp.thresholdDb = -18.0f;
            p.mainComp.ratio = 4.0f;
            p.mainComp.attackMs = 2.0f;
            p.mainComp.releaseMs = 40.0f;
            p.oversamplingIdx = (st % 3); // test 1x, 2x, 4x
            p.charType = static_cast<apex::CharacterType>(st % 4);
            p.charDrive = 30.0f;

            apex::MeteringData meters;
            auto buf = makeSine(4096, sr, 440.0f, 0.5f, 0.5f);
            for (int pos = 0; pos < 4096; pos += blockSize)
            {
                juce::AudioBuffer<float> slice(buf.getArrayOfWritePointers(), 2, pos, blockSize);
                eng.processBlock(slice, nullptr, p, meters);
            }

            bool allFinite = true;
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < 4096; ++i)
                    if (!std::isfinite(buf.getSample(c, i))) allFinite = false;

            check(allFinite, "Compressor style + oversampling + saturation produces finite audio");
        }
    }

    // 5. External Sidechain Ducking (Slides 29-32)
    {
        apex::ApexCompressorEngine eng;
        eng.prepare(sr, blockSize);
        apex::ApexCompressorEngine::Parameters p;
        p.scExternal = true;
        p.mainComp.thresholdDb = -24.0f;
        p.mainComp.ratio = 10.0f;
        p.mainComp.attackMs = 1.0f;
        p.mainComp.releaseMs = 50.0f;

        auto bass = makeSine(4096, sr, 80.0f, 0.25f, 0.25f);
        auto kick = makeSine(4096, sr, 60.0f, 0.9f, 0.9f);
        const float bassInDb = measureRmsDb(bass, 0, 2048);

        apex::MeteringData meters;
        for (int pos = 0; pos < 4096; pos += blockSize)
        {
            juce::AudioBuffer<float> bSlice(bass.getArrayOfWritePointers(), 2, pos, blockSize);
            juce::AudioBuffer<float> kSlice(kick.getArrayOfWritePointers(), 2, pos, blockSize);
            eng.processBlock(bSlice, &kSlice, p, meters);
        }
        const float bassOutDb = measureRmsDb(bass, 0, 2048);
        check(bassOutDb < bassInDb - 10.0f, "External sidechain kick ducks bass by >10 dB");
    }

    // 6. Stereo Link (Slide 34-35): Hard-panned loud L compresses quiet R equally when linked 100%
    {
        apex::ApexCompressorEngine eng;
        eng.prepare(sr, blockSize);
        apex::ApexCompressorEngine::Parameters p;
        p.mainComp.thresholdDb = -20.0f;
        p.mainComp.ratio = 8.0f;
        p.mainComp.attackMs = 1.0f;
        p.mainComp.stereoLinkPct = 100.0f;
        p.mainComp.linkMode = apex::StereoLinkMode::MaxGR;

        auto buf = makeSine(4096, sr, 440.0f, 0.9f, 0.05f); // L loud, R quiet
        const float rInDb = measureRmsDb(buf, 1, 2048);

        apex::MeteringData meters;
        for (int pos = 0; pos < 4096; pos += blockSize)
        {
            juce::AudioBuffer<float> slice(buf.getArrayOfWritePointers(), 2, pos, blockSize);
            eng.processBlock(slice, nullptr, p, meters);
        }
        const float rOutDb = measureRmsDb(buf, 1, 2048);
        check(rOutDb < rInDb - 8.0f, "Stereo Link MaxGR applies identical GR to quiet R channel");
    }

    // 7. 3-Band Multiband LR4 Flat Reconstruction (Slide 39)
    {
        apex::ApexCompressorEngine eng;
        eng.prepare(sr, blockSize);
        apex::ApexCompressorEngine::Parameters p;
        p.mode = apex::OperatingMode::Multiband;
        p.bandBypass = { true, true, true }; // all bands bypassed -> test pure crossover sum

        auto buf = makeSine(4096, sr, 1000.0f, 0.5f, 0.5f);
        const float inDb = measureRmsDb(buf, 0, 2048);
        apex::MeteringData meters;
        for (int pos = 0; pos < 4096; pos += blockSize)
        {
            juce::AudioBuffer<float> slice(buf.getArrayOfWritePointers(), 2, pos, blockSize);
            eng.processBlock(slice, nullptr, p, meters);
        }
        const float outDb = measureRmsDb(buf, 0, 2048);
        check(std::abs(outDb - inDb) < 0.25f, "3-Band LR4 crossover sums flat within 0.25 dB");
    }

    // 8. Split-Band De-Esser (Slide 43-44): attenuates 6.5 kHz sibilance, preserves 300 Hz body
    {
        apex::ApexCompressorEngine eng;
        eng.prepare(sr, blockSize);
        apex::ApexCompressorEngine::Parameters p;
        p.mode = apex::OperatingMode::DeEsser;
        p.scBellFreq = 6500.0f;
        p.scBellQ = 1.5f;
        p.mainComp.thresholdDb = -24.0f;
        p.mainComp.ratio = 10.0f;
        p.mainComp.attackMs = 1.0f;

        auto sib = makeSine(4096, sr, 6500.0f, 0.6f, 0.6f);
        const float sibInDb = measureRmsDb(sib, 0, 2048);
        apex::MeteringData meters;
        for (int pos = 0; pos < 4096; pos += blockSize)
        {
            juce::AudioBuffer<float> slice(sib.getArrayOfWritePointers(), 2, pos, blockSize);
            eng.processBlock(slice, nullptr, p, meters);
        }
        const float sibOutDb = measureRmsDb(sib, 0, 2048);

        eng.reset();
        auto body = makeSine(4096, sr, 300.0f, 0.6f, 0.6f);
        const float bodyInDb = measureRmsDb(body, 0, 2048);
        for (int pos = 0; pos < 4096; pos += blockSize)
        {
            juce::AudioBuffer<float> slice(body.getArrayOfWritePointers(), 2, pos, blockSize);
            eng.processBlock(slice, nullptr, p, meters);
        }
        const float bodyOutDb = measureRmsDb(body, 0, 2048);

        check(sibOutDb < sibInDb - 6.0f, "De-Esser strongly attenuates 6.5 kHz sibilance");
        check(std::abs(bodyOutDb - bodyInDb) < 0.6f, "De-Esser preserves 300 Hz vocal fundamental");
    }

    // 9. Noise Gate with Hysteresis (Slides 53-57)
    {
        apex::GateExpander gate;
        gate.prepare(sr);
        apex::GateExpander::Settings gs;
        gs.mode = apex::GateMode::Gate;
        gs.thresholdDb = -30.0f;
        gs.hysteresisDb = 6.0f; // opens at -30, closes at -36
        gs.rangeDb = -60.0f;
        gs.attackMs = 1.0f;
        gs.holdMs = 0.0f;
        gs.releaseMs = 20.0f;

        float red = 0.0f, g = 1.0f;
        // Signal at -45 dB -> gate stays closed
        for (int i = 0; i < 4000; ++i) g = gate.computeGainLinear(apex::dbToLin(-45.0f), gs, red);
        check(red < -40.0f, "Noise gate attenuates noise below threshold");

        // Signal rises to -20 dB -> gate opens
        for (int i = 0; i < 4000; ++i) g = gate.computeGainLinear(apex::dbToLin(-20.0f), gs, red);
        check(red > -1.0f, "Noise gate opens above opening threshold");

        // Signal drops to -33 dB (between -30 and -36 hysteresis band) -> gate stays OPEN!
        for (int i = 0; i < 4000; ++i) g = gate.computeGainLinear(apex::dbToLin(-33.0f), gs, red);
        check(red > -1.0f, "Noise gate hysteresis prevents closing/chattering between open & close thresholds");
    }

    // 10. Brickwall Output Limiter (Slides 46-48)
    {
        apex::ApexCompressorEngine eng;
        eng.prepare(sr, blockSize);
        apex::ApexCompressorEngine::Parameters p;
        p.inputGainDb = 12.0f; // hot +12 dB drive
        p.mainComp.ratio = 1.0f; // bypass comp, test limiter directly
        p.limiterOn = true;
        p.limiterCeiling = -1.0f;

        auto buf = makeSine(4096, sr, 440.0f, 0.8f, 0.8f);
        apex::MeteringData meters;
        for (int pos = 0; pos < 4096; pos += blockSize)
        {
            juce::AudioBuffer<float> slice(buf.getArrayOfWritePointers(), 2, pos, blockSize);
            eng.processBlock(slice, nullptr, p, meters);
        }

        float maxPeak = 0.0f;
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < 4096; ++i)
                maxPeak = std::max(maxPeak, std::abs(buf.getSample(c, i)));

        check(apex::linToDb(maxPeak) <= -0.95f, "Brickwall Limiter strictly enforces -1.0 dB Ceiling");
    }

    std::cout << "\nAll " << testsPassed << " DSP verification tests passed successfully!" << std::endl;
    return 0;
}
