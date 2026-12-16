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
    fastActivitySq = 0.0f;
    inputVuSq = 0.0f;
    outputVuSq = 0.0f;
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
    const float scAmt01 = std::clamp(params.sidechainSens, 0.0f, 100.0f) * 0.01f;
    const float outputTrimDb = sanitizeDb(params.outputDb, -12.0f, 12.0f);

    const float rawMin = sanitizeDb(params.rangeMinDb, -12.0f, 12.0f);
    const float rawMax = sanitizeDb(params.rangeMaxDb, -12.0f, 12.0f);
    const float effectiveMinGain = std::min(rawMin, rawMax);
    const float effectiveMaxGain = std::max(rawMin, rawMax);
    const float idleGainDb = sanitizeDb(params.idleGainDb, -12.0f, 12.0f);

    vocalDetector.updateUserFilters(params.detectorHpHz, params.detectorLpHz);
    sidechainDetector.updateUserFilters(20.0f, 20000.0f);

    // True fader-hand ballistics (musical RMS loudness + smooth fader slew, NOT a compressor)
    const float vocalRmsMs = 220.0f - speed01 * 110.0f;                               // 220 ms -> 110 ms energy window
    const float vocalRmsAlpha = timeMsToAlpha(vocalRmsMs, sampleRate);
    const float gainTimeMs = 800.0f * std::pow(90.0f / 800.0f, speed01);              // 800 ms -> 90 ms
    const float gainSmoothAlpha = timeMsToAlpha(gainTimeMs, sampleRate);
    const float directSmoothAlpha = timeMsToAlpha(12.0f, sampleRate);
    const float maxSlewDbPerSample = (16.0f + speed01 * 32.0f) / static_cast<float>(sampleRate); // 16..48 dB/s

    // Sidechain mix detector time constant (slow macro mix energy, 1400 ms -> 150 ms)
    const float scSpeed01 = std::clamp(params.sidechainSpeed, 0.0f, 100.0f) * 0.01f;
    const float scTimeMs = 1400.0f * std::pow(150.0f / 1400.0f, scSpeed01);
    const float scRmsAlpha = timeMsToAlpha(scTimeMs, sampleRate);

    // Classic Studio 300 ms RMS VU meter ballistics + fast 25 ms voice-activity gate
    const float vuAlpha = timeMsToAlpha(300.0f, sampleRate);
    const float fastActAlpha = timeMsToAlpha(25.0f, sampleRate);
    const int holdSamplesMax = std::max(1, static_cast<int>(std::round(sampleRate * 0.12))); // 120 ms phrase hold

    const bool hasSidechain = (sidechainChannels != nullptr && numSidechainChannels > 0);

    float lastScActivity = 0.0f;
    float lastEffectiveTargetDb = targetDb;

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

        // Input VU true RMS envelope (raw input signal before riding)
        inputVuSq = vuAlpha * inputVuSq + (1.0f - vuAlpha) * (monoIn * monoIn);

        // Pure RMS loudness detector (zero peak clamping)
        const auto vocalRes = vocalDetector.processSample(monoIn, perceptual01, vocalRmsAlpha);
        const float detectDb = vocalRes.levelDb;

        // Sidechain RMS detector
        float monoSc = 0.0f;
        if (hasSidechain)
        {
            for (int sc = 0; sc < numSidechainChannels; ++sc)
                monoSc += sanitizeSample(sidechainChannels[sc][i]);
            monoSc /= static_cast<float>(numSidechainChannels);

            const auto scRes = sidechainDetector.processSample(monoSc, 0.0f, scRmsAlpha);
            scLevelDb = scRes.levelDb;
        }
        else
        {
            scLevelDb = kMinDb;
        }

        // Auto-Learn continuous histogram feed (~100 Hz regardless of host blockSize)
        if (autoLearn != nullptr && autoLearn->isActive())
        {
            if (++autoLearnCounter >= autoLearnStepSamples)
            {
                autoLearnCounter = 0;
                autoLearn->feedLevelDb(detectDb, hasSidechain ? scLevelDb : kMinDb);
            }
        }

        // Sidechain as Mix Volume Reference (Follow) or Ducking
        float effectiveTargetDb = targetDb;
        float scDuckOffsetDb = 0.0f;
        if (hasSidechain && scLevelDb > -60.0f)
        {
            if (scAmt01 > 0.001f)
            {
                if (params.sidechainMode == SidechainMode::Follow)
                {
                    // At 100%, vocal Target directly tracks Mix/Sidechain loudness; at 0%, pure manual Target
                    effectiveTargetDb = std::clamp(targetDb * (1.0f - scAmt01) + scLevelDb * scAmt01, -48.0f, 0.0f);
                }
                else // Duck
                {
                    const float scAboveFloor = std::max(0.0f, scLevelDb - noiseFloorDb);
                    scDuckOffsetDb = -scAmt01 * std::min(12.0f, scAboveFloor * 0.55f);
                }
                lastScActivity = std::clamp(scAmt01 * std::max(0.0f, (scLevelDb + 54.0f) / 48.0f), 0.0f, 1.0f);
            }
            else
            {
                lastScActivity = 0.05f; // Faint signal-present indicator even at 0% blend
            }
        }
        else
        {
            lastScActivity = 0.0f;
        }
        lastEffectiveTargetDb = effectiveTargetDb;

        // Fast 25 ms RMS gate prevents chasing quiet decay tails upward before entering Idle
        fastActivitySq = fastActAlpha * fastActivitySq + (1.0f - fastActAlpha) * (monoIn * monoIn);
        const float fastActDb = linearToDb(std::sqrt(std::max(0.0f, fastActivitySq)));

        // Activity state machine with 2.5 dB hysteresis + 120 ms phrase hold
        const float enterThresh = noiseFloorDb + 1.0f;
        const float exitThresh = noiseFloorDb - 1.5f;
        bool activelySpeaking = false;

        if (fastActDb >= enterThresh)
        {
            ridingState = true;
            activelySpeaking = true;
            holdSamplesRemaining = holdSamplesMax;
        }
        else if (ridingState)
        {
            if (fastActDb >= exitThresh)
            {
                activelySpeaking = true;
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
            ridingState = (std::abs(desiredGainDb) > 0.05f || std::abs(smoothedGainDb) > 0.05f);
        }
        else if (params.sidechainMode == SidechainMode::Duck && hasSidechain && scAmt01 > 0.001f)
        {
            desiredGainDb = std::clamp(scDuckOffsetDb, effectiveMinGain, 0.0f);
            ridingState = (scLevelDb > noiseFloorDb);
        }
        else if (ridingState)
        {
            if (activelySpeaking && fastActDb >= detectDb - 3.0f)
            {
                float rawDelta = effectiveTargetDb - detectDb;
                if (params.gainDirection == GainDirection::BoostOnly)
                    rawDelta = std::max(0.0f, rawDelta);
                else if (params.gainDirection == GainDirection::CutOnly)
                    rawDelta = std::min(0.0f, rawDelta);

                desiredGainDb = std::clamp(rawDelta * mix01, effectiveMinGain, effectiveMaxGain);
                lastActiveGainDb = smoothedGainDb;
            }
            else
            {
                // During fade-out or 120 ms phrase-gap hold, hold steady instead of boosting the tail
                desiredGainDb = std::clamp(lastActiveGainDb, effectiveMinGain, effectiveMaxGain);
            }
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
                    desiredGainDb = std::clamp(std::min(idleGainDb, std::min(effectiveMinGain, -9.0f)), -12.0f, 12.0f);
                    break;
                case IdleMode::Return:
                default:
                    desiredGainDb = idleGainDb;
                    break;
            }
        }

        // Smooth fader movement (fast zipper-free tracking for Read/Manual; musical fader ballistics otherwise)
        if (params.automationMode == AutomationMode::Read || params.manualOverrideActive)
        {
            smoothedGainDb = std::clamp(directSmoothAlpha * smoothedGainDb + (1.0f - directSmoothAlpha) * desiredGainDb,
                                        -12.0f, 12.0f);
        }
        else
        {
            const float nextExp = gainSmoothAlpha * smoothedGainDb + (1.0f - gainSmoothAlpha) * desiredGainDb;
            const float delta = std::clamp(nextExp - smoothedGainDb, -maxSlewDbPerSample, maxSlewDbPerSample);
            smoothedGainDb = std::clamp(smoothedGainDb + delta, -12.0f, 12.0f);
        }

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

        // Output VU true RMS envelope
        outputVuSq = vuAlpha * outputVuSq + (1.0f - vuAlpha) * (monoOut * monoOut);

        // Scope accumulation (~83 Hz fixed cadence independent of host buffer size)
        scopePeakIn = std::max(scopePeakIn, std::abs(monoIn));
        scopePeakOut = std::max(scopePeakOut, std::abs(monoOut));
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

    const float inRmsDb = linearToDb(std::sqrt(std::max(0.0f, inputVuSq)));
    const float outRmsDb = linearToDb(std::sqrt(std::max(0.0f, outputVuSq)));

    // Standard Studio VU calibration: 0 VU = -18 dBFS RMS
    telemetry.inputRmsDb = inRmsDb;
    telemetry.outputRmsDb = outRmsDb;
    telemetry.inputVuDb = inRmsDb + 18.0f;
    telemetry.outputVuDb = outRmsDb + 18.0f;
    telemetry.sidechainDb = scLevelDb;
    telemetry.effectiveTargetDb = lastEffectiveTargetDb;
    telemetry.riderGainDb = smoothedGainDb;
    telemetry.isRiding = ridingState;
    telemetry.sidechainActivity01 = lastScActivity;
}
} // namespace obelisk::dsp
