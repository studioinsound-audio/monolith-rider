#pragma once

#include "Sanitizer.h"
#include <algorithm>
#include <cmath>

namespace obelisk::dsp
{
/** Lock-free, zero-allocation 2nd-order RBJ biquad filter for detector conditioning. */
struct BiquadFilter
{
    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f;
    float a1 = 0.0f, a2 = 0.0f;
    float z1 = 0.0f, z2 = 0.0f;

    void reset() noexcept
    {
        z1 = 0.0f;
        z2 = 0.0f;
    }

    void setHighPass(double sampleRate, float freqHz, float q = 0.70710678f) noexcept
    {
        const double sr = std::max(8000.0, sampleRate);
        const double f = std::clamp(static_cast<double>(freqHz), 10.0, sr * 0.45);
        const double w0 = 2.0 * 3.14159265358979323846 * f / sr;
        const double cosW = std::cos(w0);
        const double alpha = std::sin(w0) / (2.0 * std::max(0.1, static_cast<double>(q)));
        const double a0 = 1.0 + alpha;

        b0 = static_cast<float>(((1.0 + cosW) * 0.5) / a0);
        b1 = static_cast<float>((-(1.0 + cosW)) / a0);
        b2 = static_cast<float>(((1.0 + cosW) * 0.5) / a0);
        a1 = static_cast<float>((-2.0 * cosW) / a0);
        a2 = static_cast<float>((1.0 - alpha) / a0);
    }

    void setLowPass(double sampleRate, float freqHz, float q = 0.70710678f) noexcept
    {
        const double sr = std::max(8000.0, sampleRate);
        const double f = std::clamp(static_cast<double>(freqHz), 20.0, sr * 0.48);
        const double w0 = 2.0 * 3.14159265358979323846 * f / sr;
        const double cosW = std::cos(w0);
        const double alpha = std::sin(w0) / (2.0 * std::max(0.1, static_cast<double>(q)));
        const double a0 = 1.0 + alpha;

        b0 = static_cast<float>(((1.0 - cosW) * 0.5) / a0);
        b1 = static_cast<float>((1.0 - cosW) / a0);
        b2 = static_cast<float>(((1.0 - cosW) * 0.5) / a0);
        a1 = static_cast<float>((-2.0 * cosW) / a0);
        a2 = static_cast<float>((1.0 - alpha) / a0);
    }

    void setHighShelf(double sampleRate, float freqHz, float gainDb, float slope = 0.9f) noexcept
    {
        const double sr = std::max(8000.0, sampleRate);
        const double f = std::clamp(static_cast<double>(freqHz), 100.0, sr * 0.45);
        const double a = std::pow(10.0, static_cast<double>(gainDb) / 40.0);
        const double w0 = 2.0 * 3.14159265358979323846 * f / sr;
        const double cosW = std::cos(w0);
        const double sinW = std::sin(w0);
        const double alpha = sinW * 0.5 * std::sqrt((a + 1.0 / a) * (1.0 / static_cast<double>(slope) - 1.0) + 2.0);
        const double twoSqrtAAlpha = 2.0 * std::sqrt(a) * alpha;

        const double a0 = (a + 1.0) - (a - 1.0) * cosW + twoSqrtAAlpha;
        b0 = static_cast<float>((a * ((a + 1.0) + (a - 1.0) * cosW + twoSqrtAAlpha)) / a0);
        b1 = static_cast<float>((-2.0 * a * ((a - 1.0) + (a + 1.0) * cosW)) / a0);
        b2 = static_cast<float>((a * ((a + 1.0) + (a - 1.0) * cosW - twoSqrtAAlpha)) / a0);
        a1 = static_cast<float>((2.0 * ((a - 1.0) - (a + 1.0) * cosW)) / a0);
        a2 = static_cast<float>(((a + 1.0) - (a - 1.0) * cosW - twoSqrtAAlpha) / a0);
    }

    float processSample(float x) noexcept
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return sanitizeSample(y);
    }
};

/**
 * Detector conditioning with configurable HP/LP filters + K-weighting-style
 * perceptual loudness filter blended cleanly with raw peak/RMS detection.
 */
class PerceptualDetector
{
public:
    void prepare(double sampleRate) noexcept
    {
        sr = std::max(8000.0, sampleRate);
        lastHpHz = -1.0f;
        lastLpHz = -1.0f;
        kHighPass.setHighPass(sr, 120.0f, 0.7071f);
        kHighShelf.setHighShelf(sr, 1800.0f, 3.5f, 0.9f);
        updateUserFilters(20.0f, 20000.0f);
        reset();
    }

    void reset() noexcept
    {
        userHp.reset();
        userLp.reset();
        kHighPass.reset();
        kHighShelf.reset();
        rmsEnv = 0.0f;
        peakEnv = 0.0f;
        percepEnv = 0.0f;
    }

    void updateUserFilters(float hpHz, float lpHz) noexcept
    {
        const float clampedHp = std::clamp(hpHz, 20.0f, 1000.0f);
        const float clampedLp = std::clamp(lpHz, 1000.0f, 20000.0f);

        if (std::abs(clampedHp - lastHpHz) > 0.25f)
        {
            lastHpHz = clampedHp;
            userHp.setHighPass(sr, clampedHp);
        }
        if (std::abs(clampedLp - lastLpHz) > 0.5f)
        {
            lastLpHz = clampedLp;
            userLp.setLowPass(sr, clampedLp);
        }
    }

    struct SampleResult
    {
        float conditionedSample = 0.0f;
        float levelDb = kMinDb;
    };

    SampleResult processSample(float monoSample, float perceptualMix01, float rmsAlpha, float peakReleaseAlpha) noexcept
    {
        float filtered = sanitizeSample(monoSample);
        if (lastHpHz > 21.0f)
            filtered = userHp.processSample(filtered);
        if (lastLpHz < 19900.0f)
            filtered = userLp.processSample(filtered);

        // Peak + RMS detector on user-filtered signal
        const float absFiltered = std::abs(filtered);
        if (absFiltered > peakEnv)
            peakEnv = absFiltered;
        else
            peakEnv = peakReleaseAlpha * peakEnv + (1.0f - peakReleaseAlpha) * absFiltered;

        rmsEnv = std::sqrt(std::max(0.0f, rmsAlpha * (rmsEnv * rmsEnv) + (1.0f - rmsAlpha) * (filtered * filtered)));
        const float rawLevel = 0.65f * rmsEnv + 0.35f * peakEnv;

        // Perceptual (K-weighting style) path
        const float p1 = kHighPass.processSample(filtered);
        const float p2 = kHighShelf.processSample(p1);
        percepEnv = std::sqrt(std::max(0.0f, rmsAlpha * (percepEnv * percepEnv) + (1.0f - rmsAlpha) * (p2 * p2)));

        const float blend = std::clamp(perceptualMix01, 0.0f, 1.0f);
        const float combinedLin = rawLevel * (1.0f - blend) + percepEnv * blend;
        const float conditioned = filtered * (1.0f - blend) + p2 * blend;

        return { conditioned, linearToDb(combinedLin) };
    }

private:
    double sr = 44100.0;
    float lastHpHz = -1.0f;
    float lastLpHz = -1.0f;
    BiquadFilter userHp;
    BiquadFilter userLp;
    BiquadFilter kHighPass;
    BiquadFilter kHighShelf;
    float rmsEnv = 0.0f;
    float peakEnv = 0.0f;
    float percepEnv = 0.0f;
};
} // namespace obelisk::dsp
