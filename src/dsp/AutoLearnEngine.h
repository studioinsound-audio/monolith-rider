#pragma once

#include "Sanitizer.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>

namespace obelisk::dsp
{
/**
 * Lock-free continuous Auto-Learn engine.
 * Listens continuously to main RMS loudness AND optional sidechain mix RMS,
 * preserves the track's gain structure via active median Target, and caps
 * Range Min/Max gently at +/-3.0 dB (only expanding for extreme dynamics).
 */
class AutoLearnEngine
{
public:
    static constexpr int kNumBins = 64;
    static constexpr float kHistMinDb = -72.0f;
    static constexpr float kHistMaxDb = 0.0f;

    struct CalibrationResult
    {
        bool valid = false;
        float targetDb = -18.0f;
        float noiseFloorDb = -42.0f;
        float rangeMinDb = -3.0f;
        float rangeMaxDb = 3.0f;
        float observedMinDb = -42.0f;
        float observedMaxDb = -12.0f;
        uint32_t sampleFrames = 0;

        bool sidechainValid = false;
        float observedScMidDb = -20.0f;
        float recommendedSidechainSens = 0.0f;
    };

    AutoLearnEngine() noexcept
    {
        resetState();
    }

    /** Idempotent start: clears histograms and begins listening. */
    void start() noexcept
    {
        active.store(false, std::memory_order_release);
        resetState();
        active.store(true, std::memory_order_release);
    }

    /** Idempotent stop without applying. */
    void cancel() noexcept
    {
        active.store(false, std::memory_order_release);
    }

    bool isActive() const noexcept
    {
        return active.load(std::memory_order_acquire);
    }

    /** Called on audio thread (~100 Hz). Captures main vocal RMS and optional sidechain RMS. */
    void feedLevelDb(float levelDb, float sidechainDb = kMinDb) noexcept
    {
        if (!active.load(std::memory_order_acquire))
            return;

        auto toBin = [](float db) noexcept -> int
        {
            const float clamped = sanitizeDb(db, kHistMinDb, kHistMaxDb);
            const float norm = (clamped - kHistMinDb) / (kHistMaxDb - kHistMinDb);
            return std::clamp(static_cast<int>(norm * static_cast<float>(kNumBins - 1)), 0, kNumBins - 1);
        };

        const float clamped = sanitizeDb(levelDb, kHistMinDb, kHistMaxDb);
        bins[static_cast<size_t>(toBin(clamped))].fetch_add(1u, std::memory_order_relaxed);
        const uint32_t count = frameCount.fetch_add(1u, std::memory_order_relaxed) + 1u;

        if (sidechainDb > -66.0f)
        {
            scBins[static_cast<size_t>(toBin(sidechainDb))].fetch_add(1u, std::memory_order_relaxed);
            scFrameCount.fetch_add(1u, std::memory_order_relaxed);
        }

        float curMax = liveMaxDb.load(std::memory_order_relaxed);
        if (clamped > curMax)
            liveMaxDb.store(clamped, std::memory_order_relaxed);

        if (clamped > -66.0f)
        {
            float curMin = liveMinDb.load(std::memory_order_relaxed);
            if (curMin < -71.5f || clamped < curMin)
                liveMinDb.store(clamped, std::memory_order_relaxed);
        }

        if ((count & 7u) == 0u)
        {
            const auto est = computeCalibration();
            if (est.valid)
                liveMidDb.store(est.targetDb, std::memory_order_relaxed);
        }
    }

    /** Computes gentle, gain-structure-preserving calibration from current histograms. */
    CalibrationResult computeCalibration() const noexcept
    {
        CalibrationResult result;
        std::array<uint32_t, kNumBins> localBins {};
        uint32_t total = 0;

        for (int i = 0; i < kNumBins; ++i)
        {
            localBins[static_cast<size_t>(i)] = bins[static_cast<size_t>(i)].load(std::memory_order_relaxed);
            total += localBins[static_cast<size_t>(i)];
        }

        result.sampleFrames = total;
        if (total < 10u)
            return result;

        auto binToDb = [](int bin) noexcept -> float
        {
            return kHistMinDb + (static_cast<float>(bin) / static_cast<float>(kNumBins - 1)) * (kHistMaxDb - kHistMinDb);
        };

        auto percentileDb = [&](const std::array<uint32_t, kNumBins>& hist, uint32_t count, float p01) noexcept -> float
        {
            if (count == 0u)
                return kHistMinDb;
            const uint32_t targetIdx = static_cast<uint32_t>(std::clamp(p01, 0.0f, 1.0f) * static_cast<float>(count - 1u));
            uint32_t acc = 0;
            for (int i = 0; i < kNumBins; ++i)
            {
                acc += hist[static_cast<size_t>(i)];
                if (acc > targetIdx)
                    return binToDb(i);
            }
            return kHistMaxDb;
        };

        const float rawPeak95 = percentileDb(localBins, total, 0.95f);
        if (rawPeak95 <= -66.0f)
            return result; // Silence — not enough meaningful signal

        const float floor15 = percentileDb(localBins, total, 0.15f);
        const float roughActivityGate = std::max(-54.0f, rawPeak95 - 26.0f);

        std::array<uint32_t, kNumBins> activeBins {};
        uint32_t activeTotal = 0;
        for (int i = 0; i < kNumBins; ++i)
        {
            if (binToDb(i) >= roughActivityGate)
            {
                activeBins[static_cast<size_t>(i)] = localBins[static_cast<size_t>(i)];
                activeTotal += activeBins[static_cast<size_t>(i)];
            }
        }

        if (activeTotal < 5u)
            return result;

        const float activeLow = percentileDb(activeBins, activeTotal, 0.15f);
        const float activeHigh = percentileDb(activeBins, activeTotal, 0.90f);
        const float activeMidpoint = 0.5f * (activeLow + activeHigh);

        // Preserve track gain structure: Target = midpoint between active min and max
        const float computedTarget = std::clamp(activeMidpoint, -42.0f, -3.0f);
        const float computedNoiseFloor = std::clamp(std::min(activeLow - 5.0f, floor15 + 3.0f), -60.0f, -12.0f);

        // Gentle <= +/-3.0 dB cap for normal tracks; only expand (up to +/-6 dB) for extreme >12 dB swings
        const float activeSpread = std::max(0.0f, activeHigh - activeLow);
        const float capLimit = (activeSpread > 12.0f)
                                   ? std::clamp(3.0f + (activeSpread - 12.0f) * 0.35f, 3.0f, 6.0f)
                                   : 3.0f;

        const float upNeeded = std::max(1.5f, (computedTarget - activeLow) * 0.6f);
        const float downNeeded = std::max(1.5f, (activeHigh - computedTarget) * 0.6f);

        result.valid = true;
        result.targetDb = std::round(computedTarget * 10.0f) * 0.1f;
        result.noiseFloorDb = std::round(std::min(computedNoiseFloor, result.targetDb - 4.0f) * 10.0f) * 0.1f;
        result.rangeMaxDb = std::round(std::clamp(upNeeded, 1.5f, capLimit) * 10.0f) * 0.1f;
        result.rangeMinDb = std::round(-std::clamp(downNeeded, 1.5f, capLimit) * 10.0f) * 0.1f;
        result.observedMinDb = activeLow;
        result.observedMaxDb = activeHigh;

        // Sidechain Mix reference calibration if sidechain signal was active
        std::array<uint32_t, kNumBins> localScBins {};
        uint32_t scTotal = 0;
        for (int i = 0; i < kNumBins; ++i)
        {
            localScBins[static_cast<size_t>(i)] = scBins[static_cast<size_t>(i)].load(std::memory_order_relaxed);
            scTotal += localScBins[static_cast<size_t>(i)];
        }
        if (scTotal >= 10u)
        {
            const float scPeak95 = percentileDb(localScBins, scTotal, 0.95f);
            if (scPeak95 > -60.0f)
            {
                result.sidechainValid = true;
                result.observedScMidDb = std::round(percentileDb(localScBins, scTotal, 0.50f) * 10.0f) * 0.1f;
                result.recommendedSidechainSens = 50.0f;
            }
        }

        return result;
    }

    CalibrationResult stopAndCompute() noexcept
    {
        active.store(false, std::memory_order_release);
        return computeCalibration();
    }

    float getLiveMinDb() const noexcept { return liveMinDb.load(std::memory_order_relaxed); }
    float getLiveMidDb() const noexcept { return liveMidDb.load(std::memory_order_relaxed); }
    float getLiveMaxDb() const noexcept { return liveMaxDb.load(std::memory_order_relaxed); }
    uint32_t getFrameCount() const noexcept { return frameCount.load(std::memory_order_relaxed); }

private:
    void resetState() noexcept
    {
        for (auto& b : bins)
            b.store(0u, std::memory_order_relaxed);
        for (auto& b : scBins)
            b.store(0u, std::memory_order_relaxed);
        frameCount.store(0u, std::memory_order_relaxed);
        scFrameCount.store(0u, std::memory_order_relaxed);
        liveMinDb.store(-72.0f, std::memory_order_relaxed);
        liveMidDb.store(-18.0f, std::memory_order_relaxed);
        liveMaxDb.store(-72.0f, std::memory_order_relaxed);
    }

    std::array<std::atomic<uint32_t>, kNumBins> bins {};
    std::array<std::atomic<uint32_t>, kNumBins> scBins {};
    std::atomic<uint32_t> frameCount { 0u };
    std::atomic<uint32_t> scFrameCount { 0u };
    std::atomic<bool> active { false };
    std::atomic<float> liveMinDb { -72.0f };
    std::atomic<float> liveMidDb { -18.0f };
    std::atomic<float> liveMaxDb { -72.0f };
};
} // namespace obelisk::dsp
