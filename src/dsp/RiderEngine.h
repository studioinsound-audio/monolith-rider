#pragma once

#include "AutoLearnEngine.h"
#include "LookAheadDelay.h"
#include "PerceptualDetector.h"
#include "Sanitizer.h"
#include <algorithm>
#include <cmath>

namespace obelisk::dsp
{
enum class LatencyMode : int
{
    LiveZeroMs = 0,
    StudioLookAhead = 1
};

enum class AutomationMode : int
{
    Off = 0,
    Write = 1,
    Read = 2
};

enum class GainDirection : int
{
    Both = 0,
    BoostOnly = 1,
    CutOnly = 2
};

enum class SidechainMode : int
{
    Follow = 0,
    Duck = 1
};

enum class IdleMode : int
{
    Return = 0,
    Hold = 1,
    SoftGate = 2
};

enum class ListenMode : int
{
    Off = 0,
    Detector = 1,
    Sidechain = 2
};

struct RiderParams
{
    float targetDb = -21.0f;          // -42 .. 0 dBFS
    float noiseFloorDb = -48.0f;      // -72 .. -6 dBFS
    float speed = 50.0f;              // 0 .. 100 %
    float mix = 100.0f;               // 0 .. 100 %
    float perceptual = 35.0f;         // 0 .. 100 %
    float sidechainSens = 0.0f;       // -12 .. +12 dB (0 = off/neutral, >0 follow/duck strength)
    float outputDb = 0.0f;            // -12 .. +12 dB
    float rangeMaxDb = 6.0f;          // -11 .. +12 dB
    float rangeMinDb = -6.0f;         // -12 .. +11 dB
    float idleGainDb = 0.0f;          // -12 .. +12 dB
    float detectorHpHz = 60.0f;       // 20 .. 1000 Hz
    float detectorLpHz = 14000.0f;    // 1000 .. 20000 Hz
    float sidechainSpeed = 20.0f;     // 0 .. 100 %

    LatencyMode latencyMode = LatencyMode::StudioLookAhead;
    AutomationMode automationMode = AutomationMode::Off;
    GainDirection gainDirection = GainDirection::Both;
    SidechainMode sidechainMode = SidechainMode::Follow;
    IdleMode idleMode = IdleMode::Return;
    ListenMode listenMode = ListenMode::Off;

    float readAutomationGainDb = 0.0f;
    bool manualOverrideActive = false;
    float manualGainDb = 0.0f;
};

struct ScopeFrame
{
    float inputDb = kMinDb;
    float outputDb = kMinDb;
    float gainDb = 0.0f;
    bool isRiding = false;
};

struct RiderTelemetry
{
    float inputVuDb = kMinDb;
    float outputVuDb = kMinDb;
    float riderGainDb = 0.0f;
    float sidechainActivity01 = 0.0f;
    bool isRiding = false;
    bool clipDetected = false;
    bool scopeFrameReady = false;
    ScopeFrame scopeFrame;
};

/**
 * Pure headless DSP engine for MONOLITH RIDER.
 * Strictly real-time safe: zero allocations, zero locks, zero UI includes.
 */
class RiderEngine
{
public:
    void prepare(double newSampleRate, int maxChannels);
    void reset() noexcept;

    int getLatencySamples(LatencyMode mode) const noexcept;

    void process(float* const* mainChannels,
                 int numMainChannels,
                 const float* const* sidechainChannels,
                 int numSidechainChannels,
                 int numSamples,
                 const RiderParams& params,
                 RiderTelemetry& telemetry,
                 AutoLearnEngine* autoLearn = nullptr) noexcept;

private:
    double sampleRate = 44100.0;
    int preparedChannels = 2;

    PerceptualDetector vocalDetector;
    PerceptualDetector sidechainDetector;
    LookAheadDelay lookAheadDelay;

    float smoothedGainDb = 0.0f;
    float lastActiveGainDb = 0.0f;
    float inputVuLinear = 0.0f;
    float outputVuLinear = 0.0f;
    float scLevelDb = kMinDb;

    bool ridingState = false;
    int holdSamplesRemaining = 0;

    int autoLearnStepSamples = 441;
    int autoLearnCounter = 0;

    int scopeStepSamples = 441;
    int scopeCounter = 0;
    float scopePeakIn = 0.0f;
    float scopePeakOut = 0.0f;
    float scopeLastGainDb = 0.0f;
    bool scopeAnyRiding = false;

    static float timeMsToAlpha(float ms, double sr) noexcept;
};
} // namespace obelisk::dsp
