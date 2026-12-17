#pragma once

#include <cmath>
#include <algorithm>
#include <atomic>
#include <array>

namespace apex
{

inline constexpr float kMinDb = -120.0f;
inline constexpr float kMinLin = 1.0e-6f;
inline constexpr float kPi = 3.14159265358979323846f;

inline float linToDb(float lin) noexcept
{
    return 20.0f * std::log10(std::max(lin, kMinLin));
}

inline float dbToLin(float db) noexcept
{
    return (db <= kMinDb) ? 0.0f : std::pow(10.0f, db * 0.05f);
}

inline float timeMsToCoeff(float timeMs, double sampleRate) noexcept
{
    if (timeMs <= 0.001f || sampleRate <= 0.0)
        return 0.0f;
    return std::exp(-1.0f / (static_cast<float>(sampleRate) * (timeMs * 0.001f)));
}

inline float flushDenormal(float x) noexcept
{
    return (std::abs(x) < 1.0e-20f) ? 0.0f : x;
}

/**
 * Lock-free atomic metering telemetry shared between Audio Thread (writer) and UI Thread (reader).
 */
struct MeteringData
{
    std::atomic<float> inputPeakDb  { -96.0f };
    std::atomic<float> inputRmsDb   { -96.0f };
    std::atomic<float> outputPeakDb { -96.0f };
    std::atomic<float> outputRmsDb  { -96.0f };
    std::atomic<float> gainRedDb    { 0.0f };   // Negative or 0 (positive for upward)
    std::atomic<float> gateRedDb    { 0.0f };   // Negative or 0
    std::atomic<float> limRedDb     { 0.0f };   // Negative or 0
    std::atomic<float> scLevelDb    { -96.0f };
    std::atomic<float> bandGrDb[3]  { 0.0f, 0.0f, 0.0f };

    // Circular history buffer for real-time Pro-C 3 style scrolling waveform & GR display
    static constexpr int kHistorySize = 256;
    std::array<std::atomic<float>, kHistorySize> inHistory {};
    std::array<std::atomic<float>, kHistorySize> outHistory {};
    std::array<std::atomic<float>, kHistorySize> grHistory {};
    std::atomic<int> historyWriteIdx { 0 };

    void pushHistory(float inDb, float outDb, float grDb) noexcept
    {
        const int idx = historyWriteIdx.load(std::memory_order_relaxed);
        inHistory[static_cast<size_t>(idx)].store(inDb, std::memory_order_relaxed);
        outHistory[static_cast<size_t>(idx)].store(outDb, std::memory_order_relaxed);
        grHistory[static_cast<size_t>(idx)].store(grDb, std::memory_order_relaxed);
        historyWriteIdx.store((idx + 1) % kHistorySize, std::memory_order_release);
    }
};

} // namespace apex
