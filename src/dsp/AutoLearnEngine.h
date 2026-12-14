#pragma once

#include "Sanitizer.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>

namespace obelisk::dsp
{
/**
 * Lock-free continuous Auto-Learn engine.
 * Listens continuously while active, captures a 64-bin dBFS histogram on the
 * audio thread without allocations or locks, and computes optimal Target,
 * Noise Floor, and Range Min/Max representing the musical midpoint between
 * active low phrases and high peaks.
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
        float targetDb = -21.0f;
        float noiseFloorDb = -48.0f;
        float rangeMinDb = -6.0f;
        float rangeMaxDb = 6.0f;
        float observedMinDb = -48.0f;
        float observedMaxDb = -12.0f;
        uint32_t sampleFrames = 0;
    };

    AutoLearnEngine() noexcept
    {
        resetState();
    }

    /** Idempotent start: clears histogram and begins listening. */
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

    /** Called on the audio thread per block/frame (~every 10ms or block). 100% lock-free. */
    void feedLevelDb(float levelDb) noexcept
    {
        if (!active.load(std::memory_order_acquire))
            return;

        const float clamped = sanitizeDb(levelDb, kHistMinDb, kHistMaxDb);
        const float norm = (clamped - kHistMinDb) / (kHistMaxDb - kHistMinDb);
        const int bin = std::clamp(static_cast<int>(norm * static_cast<float>(kNumBins - 1)), 0, kNumBins - 1);

        bins[static_cast<size_t>(bin)].fetch_add(1u, std::memory_order_relaxed);
        const uint32_t count = frameCount.fetch_add(1u, std::memory_order_relaxed) + 1u;

        // Update live rough bounds atomically for UI display
        float curMax = liveMaxDb.load(std::memory_order_relaxed);
        if (clamped > curMax)
            liveMaxDb.store(clamped, std::memory_order_relaxed);

        if (clamped > -66.0f)
        {
            float curMin = liveMinDb.load(std::memory_order_relaxed);
            if (curMin < -71.5f || clamped < curMin)
                liveMinDb.store(clamped, std::memory_order_relaxed);
        }

        // Periodically refresh live midpoint estimate
        if ((count & 7u) == 0u)
        {
            const auto est = computeCalibration();
            if (est.valid)
                liveMidDb.store(est.targetDb, std::memory_order_relaxed);
        }
    }

    /** Computes calibration from current histogram (idempotent & safe from UI/test thread). */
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
            return kHistMinDb + (static_cast<float>(bin) + 0.5f) * (kHistMaxDb - kHistMinDb) / static_cast<float>(kNumBins);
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
        if (rawPeak95 <= -68.0f)
            return result; // Silence — not enough meaningful signal

        const float floor15 = percentileDb(localBins, total, 0.15f);
        // Keep active-voice threshold meaningfully separated from noise floor
        const float roughActivityGate = std::max(floor15 + 4.0f, rawPeak95 - 26.0f);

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
        const float activeHigh = percentileDb(activeBins, activeTotal, 0.92f);
        const float midpoint = 0.5f * (activeLow + activeHigh);

        // Place Noise Floor safely below the quietest active voice phrases, above silence floor
        const float computedNoiseFloor = std::clamp(std::min(activeLow - 4.0f, floor15 + 3.0f), -60.0f, -12.0f);
        const float computedTarget = std::clamp(midpoint, -42.0f, -3.0f);

        const float upwardSpread = std::max(3.0f, computedTarget - activeLow + 1.5f);
        const float downwardSpread = std::max(3.0f, activeHigh - computedTarget + 1.5f);

        result.valid = true;
        result.targetDb = std::round(computedTarget * 10.0f) * 0.1f;
        result.noiseFloorDb = std::round(std::min(computedNoiseFloor, result.targetDb - 4.0f) * 10.0f) * 0.1f;
        result.rangeMaxDb = std::round(std::clamp(upwardSpread, 3.0f, 12.0f) * 10.0f) * 0.1f;
        result.rangeMinDb = std::round(-std::clamp(downwardSpread, 3.0f, 12.0f) * 10.0f) * 0.1f;
        result.observedMinDb = activeLow;
        result.observedMaxDb = activeHigh;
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
        frameCount.store(0u, std::memory_order_relaxed);
        liveMinDb.store(-72.0f, std::memory_order_relaxed);
        liveMidDb.store(-21.0f, std::memory_order_relaxed);
        liveMaxDb.store(-72.0f, std::memory_order_relaxed);
    }

    std::array<std::atomic<uint32_t>, kNumBins> bins {};
    std::atomic<uint32_t> frameCount { 0u };
    std::atomic<bool> active { false };
    std::atomic<float> liveMinDb { -72.0f };
    std::atomic<float> liveMidDb { -21.0f };
    std::atomic<float> liveMaxDb { -72.0f };
};
} // namespace obelisk::dsp
