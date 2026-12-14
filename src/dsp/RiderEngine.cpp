#include "RiderEngine.h"
#include <cmath>

namespace obelisk::dsp
{
float RiderEngine::timeMsToAlpha(float ms, double sr) noexcept
{
    const double clampedMs = std::max(0.5, static_cast<double>(ms));
    const double clampedSr = std::max(8000.0, sr);
    return static_cast<float>(std::exp(-1.0 / ((clampedMs * 0.001) * clampedSr)));
}

void RiderEngine::prepare(double newSampleRate, int maxChannels)
{
    sampleRate = std::max(8000.0, newSampleRate);
    preparedChannels = std::clamp(maxChannels, 1, 8);

    vocalDetector.prepare(sampleRate);
    sidechainDetector.prepare(sampleRate);
    lookAheadDelay.prepare(sampleRate, preparedChannels);

    autoLearnStepSamples = std::max(1, static_cast<int>(std::round(sampleRate * 0.01))); // 10 ms
    scopeStepSamples = std::max(1, static_cast<int>(std::round(sampleRate * 0.012)));    // ~83 Hz
    reset();
}

void RiderEngine::reset() noexcept
{
    vocalDetector.reset();
    sidechainDetector.reset();
    lookAheadDelay.reset();

    smoothedGainDb = 0.0f;
    lastActiveGainDb = 0.0f;
    inputVuLinear = 0.0f;
    outputVuLinear = 0.0f;
    scLevelDb = kMinDb;
    ridingState = false;
    holdSamplesRemaining = 0;

    autoLearnCounter = 0;
    scopeCounter = 0;
    scopePeakIn = 0.0f;
    scopePeakOut = 0.0f;
    scopeLastGainDb = 0.0f;
    scopeAnyRiding = false;
}

int RiderEngine::getLatencySamples(LatencyMode mode) const noexcept
{
    return lookAheadDelay.getLatencySamples(mode == LatencyMode::StudioLookAhead);
}

void RiderEngine::process(float* const* mainChannels,
                          int numMainChannels,
                          const float* const* sidechainChannels,
                          int numSidechainChannels,
                          int numSamples,
                          const RiderParams& params,
                          RiderTelemetry& telemetry,
                          AutoLearnEngine* autoLearn) noexcept
{
    telemetry.clipDetected = false;
    telemetry.scopeFrameReady = false;

    if (mainChannels == nullptr || numMainChannels <= 0 || numSamples <= 0)
        return;

    const int chCount = std::min(numMainChannels, preparedChannels);
    const bool studioMode = (params.latencyMode == LatencyMode::StudioLookAhead);

    // Sanitize all incoming parameters inside the DSP engine (Never Trust Client/UI)
    const float targetDb = sanitizeDb(params.targetDb, -42.0f, 0.0f);
    const float noiseFloorDb = sanitizeDb(params.noiseFloorDb, -72.0f, -6.0f);
    const float speed01 = std::clamp(params.speed, 0.0f, 100.0f) * 0.01f;
    const float mix01 = std::clamp(params.mix, 0.0f, 100.0f) * 0.01f;
    const float perceptual01 = std::clamp(params.perceptual, 0.0f, 100.0f) * 0.01f;
    const float scSensDb = sanitizeDb(params.sidechainSens, -12.0f, 12.0f);
    const float outputTrimDb = sanitizeDb(params.outputDb, -12.0f, 12.0f);

    const float rawMin = sanitizeDb(params.rangeMinDb, -12.0f, 12.0f);
    const float rawMax = sanitizeDb(params.rangeMaxDb, -12.0f, 12.0f);
    const float effectiveMinGain = std::min(rawMin, rawMax);
    const float effectiveMaxGain = std::max(rawMin, rawMax);
    const float idleGainDb = std::clamp(sanitizeDb(params.idleGainDb, -12.0f, 12.0f),
                                        effectiveMinGain,
                                        effectiveMaxGain);

    vocalDetector.updateUserFilters(params.detectorHpHz, params.detectorLpHz);
    sidechainDetector.updateUserFilters(20.0f, 20000.0f);

    // Time constants derived from Speed (0% = 350 ms, 100% = 15 ms)
    const float gainTimeMs = 350.0f * std::pow(15.0f / 350.0f, speed01);
    const float gainSmoothAlpha = timeMsToAlpha(gainTimeMs, sampleRate);
    const float vocalRmsAlpha = timeMsToAlpha(28.0f + (1.0f - speed01) * 45.0f, sampleRate);
    const float peakReleaseAlpha = timeMsToAlpha(65.0f, sampleRate);

    // Sidechain detector time constant (slower by default so mix never fights syllables)
    const float scSpeed01 = std::clamp(params.sidechainSpeed, 0.0f, 100.0f) * 0.01f;
    const float scTimeMs = 1200.0f * std::pow(60.0f / 1200.0f, scSpeed01);
    const float scRmsAlpha = timeMsToAlpha(scTimeMs, sampleRate);

    // Standard ~300 ms VU meter ballistics
    const float vuAlpha = timeMsToAlpha(160.0f, sampleRate);
    const int holdSamplesMax = std::max(1, static_cast<int>(std::round(sampleRate * 0.08)));

    const bool hasSidechain = (sidechainChannels != nullptr && numSidechainChannels > 0);
    const float scWeight = std::clamp(std::abs(scSensDb) / 12.0f, 0.0f, 1.0f);
    const float scSign = (scSensDb >= 0.0f) ? 1.0f : -1.0f;

    float lastScActivity = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        // Sum & sanitize main input channels to mono detector feed
        float monoIn = 0.0f;
        for (int ch = 0; ch < chCount; ++ch)
        {
            const float s = sanitizeSample(mainChannels[ch][i]);
            mainChannels[ch][i] = s;
            monoIn += s;
        }
        monoIn /= static_cast<float>(chCount);

        // Input VU envelope (raw input signal before riding)
        const float absIn = std::abs(monoIn);
        inputVuLinear = vuAlpha * inputVuLinear + (1.0f - vuAlpha) * absIn;

        // Main detector conditioning
        const auto vocalRes = vocalDetector.processSample(monoIn, perceptual01, vocalRmsAlpha, peakReleaseAlpha);
        const float delayedPeakDb = lookAheadDelay.pushAndGetWindowMaxDb(vocalRes.levelDb);
        const float detectDb = studioMode ? (0.45f * vocalRes.levelDb + 0.55f * delayedPeakDb) : vocalRes.levelDb;

        // Auto-Learn continuous histogram feed (~100 Hz regardless of host blockSize)
        if (autoLearn != nullptr && autoLearn->isActive())
        {
            if (++autoLearnCounter >= autoLearnStepSamples)
            {
                autoLearnCounter = 0;
                autoLearn->feedLevelDb(vocalRes.levelDb);
            }
        }

        // Sidechain detector
        float monoSc = 0.0f;
        if (hasSidechain)
        {
            for (int sc = 0; sc < numSidechainChannels; ++sc)
                monoSc += sanitizeSample(sidechainChannels[sc][i]);
            monoSc /= static_cast<float>(numSidechainChannels);

            const auto scRes = sidechainDetector.processSample(monoSc, 0.0f, scRmsAlpha, peakReleaseAlpha);
            scLevelDb = scRes.levelDb;
        }
        else
        {
            scLevelDb = kMinDb;
        }

        // Sidechain modulation around nominal -20 dBFS mix reference
        float effectiveTargetDb = targetDb;
        float scDuckOffsetDb = 0.0f;
        if (hasSidechain && scWeight > 0.001f && scLevelDb > -66.0f)
        {
            const float scDeltaFromRef = std::clamp(scLevelDb - (-20.0f), -18.0f, 18.0f);
            if (params.sidechainMode == SidechainMode::Follow)
            {
                effectiveTargetDb = std::clamp(targetDb + scSign * scWeight * scDeltaFromRef, -48.0f, 0.0f);
            }
            else // Duck
            {
                const float scAboveFloor = std::max(0.0f, scLevelDb - noiseFloorDb);
                scDuckOffsetDb = -scWeight * std::min(12.0f, scAboveFloor * 0.55f);
            }
            lastScActivity = std::clamp(scWeight * std::max(0.0f, (scLevelDb + 54.0f) / 48.0f), 0.0f, 1.0f);
        }
        else
        {
            lastScActivity = 0.0f;
        }

        // Vocal Activity state machine with 2.5 dB hysteresis + 80 ms hold
        const float enterThresh = noiseFloorDb + 1.0f;
        const float exitThresh = noiseFloorDb - 1.5f;

        if (vocalRes.levelDb >= enterThresh)
        {
            ridingState = true;
            holdSamplesRemaining = holdSamplesMax;
        }
        else if (ridingState)
        {
            if (vocalRes.levelDb >= exitThresh)
            {
                holdSamplesRemaining = holdSamplesMax;
            }
            else if (holdSamplesRemaining > 0)
            {
                --holdSamplesRemaining;
            }
            else
            {
                ridingState = false;
            }
        }

        // Compute desired rider gain (dB)
        float desiredGainDb = 0.0f;
        if (params.manualOverrideActive)
        {
            desiredGainDb = std::clamp(sanitizeDb(params.manualGainDb, -12.0f, 12.0f), -12.0f, 12.0f);
        }
        else if (params.automationMode == AutomationMode::Read)
        {
            desiredGainDb = std::clamp(sanitizeDb(params.readAutomationGainDb, -12.0f, 12.0f), -12.0f, 12.0f);
        }
        else if (params.sidechainMode == SidechainMode::Duck && hasSidechain && scWeight > 0.001f)
        {
            desiredGainDb = std::clamp(scDuckOffsetDb, effectiveMinGain, effectiveMaxGain);
            ridingState = (scLevelDb > noiseFloorDb);
        }
        else if (ridingState)
        {
            float rawDelta = effectiveTargetDb - detectDb;
            if (params.gainDirection == GainDirection::BoostOnly)
                rawDelta = std::max(0.0f, rawDelta);
            else if (params.gainDirection == GainDirection::CutOnly)
                rawDelta = std::min(0.0f, rawDelta);

            desiredGainDb = std::clamp(rawDelta * mix01, effectiveMinGain, effectiveMaxGain);
            lastActiveGainDb = desiredGainDb;
        }
        else
        {
            // Idle modes
            switch (params.idleMode)
            {
                case IdleMode::Hold:
                    desiredGainDb = std::clamp(lastActiveGainDb, effectiveMinGain, effectiveMaxGain);
                    break;
                case IdleMode::SoftGate:
                    desiredGainDb = std::clamp(std::min(idleGainDb, effectiveMinGain), -12.0f, 12.0f);
                    break;
                case IdleMode::Return:
                default:
                    desiredGainDb = idleGainDb;
                    break;
            }
        }

        // Smooth rider gain sample-by-sample (zero zipper noise)
        smoothedGainDb = gainSmoothAlpha * smoothedGainDb + (1.0f - gainSmoothAlpha) * desiredGainDb;
        smoothedGainDb = std::clamp(smoothedGainDb, -12.0f, 12.0f);

        const float totalGainLin = dbToLinear(smoothedGainDb + outputTrimDb);

        float monoOut = 0.0f;
        for (int ch = 0; ch < chCount; ++ch)
        {
            const float delayedSample = lookAheadDelay.processChannelSample(ch, mainChannels[ch][i], studioMode);
            float outSample = 0.0f;

            if (params.listenMode == ListenMode::Detector)
                outSample = vocalRes.conditionedSample;
            else if (params.listenMode == ListenMode::Sidechain)
                outSample = monoSc;
            else
                outSample = delayedSample * totalGainLin;

            outSample = sanitizeSample(outSample);
            if (std::abs(outSample) > 0.999f)
                telemetry.clipDetected = true;

            mainChannels[ch][i] = outSample;
            monoOut += outSample;
        }
        monoOut /= static_cast<float>(chCount);

        lookAheadDelay.advance();

        // Output VU envelope
        const float absOut = std::abs(monoOut);
        outputVuLinear = vuAlpha * outputVuLinear + (1.0f - vuAlpha) * absOut;

        // Scope accumulation (~83 Hz fixed cadence independent of host buffer size)
        scopePeakIn = std::max(scopePeakIn, absIn);
        scopePeakOut = std::max(scopePeakOut, absOut);
        scopeLastGainDb = smoothedGainDb;
        if (ridingState)
            scopeAnyRiding = true;

        if (++scopeCounter >= scopeStepSamples)
        {
            scopeCounter = 0;
            telemetry.scopeFrameReady = true;
            telemetry.scopeFrame = {
                linearToDb(scopePeakIn),
                linearToDb(scopePeakOut),
                scopeLastGainDb,
                scopeAnyRiding
            };
            scopePeakIn = 0.0f;
            scopePeakOut = 0.0f;
            scopeAnyRiding = false;
        }
    }

    telemetry.inputVuDb = linearToDb(inputVuLinear * 1.41421356f);  // calibrate sine RMS/peak to classic VU
    telemetry.outputVuDb = linearToDb(outputVuLinear * 1.41421356f);
    telemetry.riderGainDb = smoothedGainDb;
    telemetry.isRiding = ridingState;
    telemetry.sidechainActivity01 = lastScActivity;
}
} // namespace obelisk::dsp
