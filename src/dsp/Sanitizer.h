#pragma once

#include <algorithm>
#include <cmath>

namespace obelisk::dsp
{
constexpr float kMinDb = -96.0f;
constexpr float kMaxGainDb = 24.0f;
constexpr float kMinGainDb = -96.0f;

/** Sanitizes an audio sample against NaN/Inf and extreme host garbage. */
inline float sanitizeSample(float x) noexcept
{
    if (!std::isfinite(x))
        return 0.0f;
    return std::clamp(x, -16.0f, 16.0f);
}

/** Sanitizes a dB parameter or detector value into safe finite bounds. */
inline float sanitizeDb(float db, float minDb = kMinDb, float maxDb = kMaxGainDb) noexcept
{
    if (!std::isfinite(db))
        return minDb;
    return std::clamp(db, minDb, maxDb);
}

/** Converts linear amplitude to dBFS, safely floored at kMinDb. */
inline float linearToDb(float linear) noexcept
{
    if (!std::isfinite(linear) || linear <= 0.0f)
        return kMinDb;
    const float absVal = std::abs(linear);
    if (absVal < 1.584893e-5f) // ~ -96 dB
        return kMinDb;
    return std::max(kMinDb, 20.0f * std::log10(absVal));
}

/** Converts dB value to linear gain, safely clamped to [-96, +24] dB. */
inline float dbToLinear(float db) noexcept
{
    const float clamped = sanitizeDb(db, kMinGainDb, kMaxGainDb);
    if (clamped <= kMinDb + 0.01f)
        return 0.0f;
    return std::pow(10.0f, clamped * 0.05f);
}
} // namespace obelisk::dsp
