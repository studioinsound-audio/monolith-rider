#pragma once

#include "Sanitizer.h"
#include <algorithm>
#include <vector>

namespace obelisk::dsp
{
/**
 * Fixed pre-allocated circular delay line for Studio Look-Ahead mode.
 * Zero allocations during processBlock(); 0 samples latency when bypassed (Live mode).
 */
class LookAheadDelay
{
public:
    static constexpr float kStudioLookAheadMs = 10.0f;

    void prepare(double sampleRate, int numChannels)
    {
        const double sr = std::max(8000.0, sampleRate);
        delaySamples = std::max(1, static_cast<int>(std::round(sr * (kStudioLookAheadMs * 0.001))));
        bufferSize = delaySamples + 8;

        channels.assign(static_cast<size_t>(std::max(1, numChannels)),
                        std::vector<float>(static_cast<size_t>(bufferSize), 0.0f));
        peakWindow.assign(static_cast<size_t>(bufferSize), kMinDb);
        reset();
    }

    void reset() noexcept
    {
        for (auto& ch : channels)
            std::fill(ch.begin(), ch.end(), 0.0f);
        std::fill(peakWindow.begin(), peakWindow.end(), kMinDb);
        writeIndex = 0;
        cachedPeakDb = kMinDb;
    }

    int getLatencySamples(bool studioMode) const noexcept
    {
        return studioMode ? delaySamples : 0;
    }

    /** Push current mono sample for all channels and advance pointer. */
    float processChannelSample(int ch, float inSample, bool studioMode) noexcept
    {
        if (!studioMode || ch < 0 || ch >= static_cast<int>(channels.size()) || bufferSize <= 1)
            return inSample;

        auto& buf = channels[static_cast<size_t>(ch)];
        buf[static_cast<size_t>(writeIndex)] = inSample;
        int readIndex = writeIndex - delaySamples;
        if (readIndex < 0)
            readIndex += bufferSize;
        return buf[static_cast<size_t>(readIndex)];
    }

    /** Records detector level into sliding look-ahead peak window and returns max level over the window. */
    float pushAndGetWindowMaxDb(float instantDb) noexcept
    {
        if (peakWindow.empty())
            return instantDb;

        peakWindow[static_cast<size_t>(writeIndex)] = instantDb;
        float maxDb = kMinDb;
        // delaySamples is small (~441-960), or we track window; keep bounded scan or quick stride
        const int n = static_cast<int>(peakWindow.size());
        for (int i = 0; i < delaySamples && i < n; ++i)
        {
            int idx = writeIndex - i;
            if (idx < 0)
                idx += n;
            maxDb = std::max(maxDb, peakWindow[static_cast<size_t>(idx)]);
        }
        cachedPeakDb = maxDb;
        return maxDb;
    }

    void advance() noexcept
    {
        if (bufferSize <= 0)
            return;
        writeIndex = (writeIndex + 1) % bufferSize;
    }

private:
    int delaySamples = 441;
    int bufferSize = 449;
    int writeIndex = 0;
    float cachedPeakDb = kMinDb;
    std::vector<std::vector<float>> channels;
    std::vector<float> peakWindow;
};
} // namespace obelisk::dsp
