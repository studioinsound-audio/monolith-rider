#include "../src/PluginProcessor.h"
#include <cmath>
#include <iostream>
#include <limits>
#include <string>
#include <thread>
#include <vector>

namespace obelisk::rider
{
juce::AudioProcessorEditor* MonolithRiderAudioProcessor::createEditor()
{
    return nullptr;
}
} // namespace obelisk::rider

namespace
{
using namespace obelisk::rider;
namespace pIds = obelisk::state::params;

int gFailures = 0;

void expect(bool cond, const std::string& msg)
{
    if (!cond)
    {
        ++gFailures;
        std::cerr << "  [FAIL] " << msg << "\n";
    }
}

void setParam(MonolithRiderAudioProcessor& proc, const char* id, float plainValue)
{
    auto& apvts = proc.getAPVTS();
    if (auto* param = apvts.getParameter(id))
        param->setValueNotifyingHost(param->convertTo0to1(plainValue));
}

void processBlocks(MonolithRiderAudioProcessor& proc, float amp, int numBlocks, int blockSize = 512, double sr = 48000.0)
{
    juce::AudioBuffer<float> buf(2, blockSize);
    juce::MidiBuffer midi;
    double phase = 0.0;
    for (int b = 0; b < numBlocks; ++b)
    {
        const double inc = 2.0 * 3.14159265358979323846 * 330.0 / sr;
        for (int i = 0; i < blockSize; ++i)
        {
            const float s = amp * static_cast<float>(std::sin(phase));
            phase += inc;
            buf.setSample(0, i, s);
            buf.setSample(1, i, s);
        }
        proc.processBlock(buf, midi);
    }
}

// 1. Sanitization & Host Fuzzing
void testSanitizationAndHostFuzzing()
{
    std::cout << "[TEST 1] SanitizationAndHostFuzzing\n";
    MonolithRiderAudioProcessor proc;
    proc.prepareToPlay(48000.0, 512);
    juce::MidiBuffer midi;

    // NaN, +Inf, -Inf, denormal, +40 dB spike
    {
        juce::AudioBuffer<float> buf(2, 128);
        for (int i = 0; i < 128; ++i)
        {
            float v = 0.0f;
            if (i % 5 == 0) v = std::numeric_limits<float>::quiet_NaN();
            else if (i % 5 == 1) v = std::numeric_limits<float>::infinity();
            else if (i % 5 == 2) v = -std::numeric_limits<float>::infinity();
            else if (i % 5 == 3) v = 1.0e-38f;
            else v = 100.0f; // +40 dB garbage spike
            buf.setSample(0, i, v);
            buf.setSample(1, i, v);
        }
        proc.processBlock(buf, midi);

        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < 128; ++i)
                expect(std::isfinite(buf.getSample(ch, i)), "Output contains NaN/Inf after fuzz input");
    }

    // Sudden blockSize = 1 and blockSize = 4096 (> prepared 512)
    {
        juce::AudioBuffer<float> tiny(2, 1);
        tiny.setSample(0, 0, 0.2f);
        tiny.setSample(1, 0, 0.2f);
        proc.processBlock(tiny, midi);
        expect(std::isfinite(tiny.getSample(0, 0)), "blockSize=1 produced non-finite sample");

        juce::AudioBuffer<float> huge(2, 4096);
        huge.clear();
        for (int i = 0; i < 4096; ++i)
        {
            huge.setSample(0, i, 0.1f * std::sin(0.05f * static_cast<float>(i)));
            huge.setSample(1, i, 0.1f * std::sin(0.05f * static_cast<float>(i)));
        }
        proc.processBlock(huge, midi);
        expect(std::isfinite(huge.getSample(0, 4095)), "blockSize=4096 produced non-finite sample");
    }
}

// 2. Core Leveling Converges Toward Target
void testCoreLevelingConvergesTowardTarget()
{
    std::cout << "[TEST 2] CoreLevelingConvergesTowardTarget\n";
    MonolithRiderAudioProcessor proc;
    proc.prepareToPlay(48000.0, 512);
    setParam(proc, pIds::targetDb, -18.0f);
    setParam(proc, pIds::noiseFloorDb, -54.0f);
    setParam(proc, pIds::speed, 90.0f);
    setParam(proc, pIds::mix, 100.0f);
    setParam(proc, pIds::perceptual, 0.0f);
    setParam(proc, pIds::rangeMaxDb, 12.0f);
    setParam(proc, pIds::rangeMinDb, -12.0f);
    setParam(proc, pIds::outputDb, 0.0f);

    // Quiet signal (~ -28 dBFS peak -> ~ -31 dBFS RMS) should be boosted positively
    const float quietAmp = obelisk::dsp::dbToLinear(-28.0f);
    processBlocks(proc, quietAmp, 120);
    expect(proc.getRiderGainDb() > 4.0f, "Quiet signal should receive significant positive boost");
    expect(proc.isRidingActive(), "Signal above noise floor should enter Ride state");

    // Loud signal (~ -6 dBFS peak) should be attenuated negatively
    const float loudAmp = obelisk::dsp::dbToLinear(-6.0f);
    processBlocks(proc, loudAmp, 120);
    expect(proc.getRiderGainDb() < -4.0f, "Loud signal should receive significant negative attenuation");
}

// 3. Noise Floor & Idle Modes (Return, Hold, Soft Gate)
void testNoiseFloorAndIdleModes()
{
    std::cout << "[TEST 3] NoiseFloorAndIdleModes\n";
    MonolithRiderAudioProcessor proc;
    proc.prepareToPlay(48000.0, 512);
    setParam(proc, pIds::targetDb, -18.0f);
    setParam(proc, pIds::noiseFloorDb, -36.0f);
    setParam(proc, pIds::speed, 95.0f);
    setParam(proc, pIds::mix, 100.0f);
    setParam(proc, pIds::perceptual, 0.0f);
    setParam(proc, pIds::rangeMaxDb, 12.0f);
    setParam(proc, pIds::rangeMinDb, -12.0f);
    setParam(proc, pIds::idleGainDb, 0.0f);

    const float quietVoice = obelisk::dsp::dbToLinear(-28.0f);
    const float roomNoise = obelisk::dsp::dbToLinear(-55.0f);

    // Return mode -> returns to idleGain (0 dB)
    setParam(proc, pIds::idleMode, 0.0f);
    processBlocks(proc, quietVoice, 100);
    expect(proc.getRiderGainDb() > 3.0f, "Active voice should boost before idle test");
    processBlocks(proc, roomNoise, 120);
    expect(!proc.isRidingActive(), "Signal below noise floor must transition to Idle");
    expect(std::abs(proc.getRiderGainDb() - 0.0f) < 0.8f, "Idle Return mode must return to idleGainDb");

    // Hold mode -> holds last active positive gain
    setParam(proc, pIds::idleMode, 1.0f);
    processBlocks(proc, quietVoice, 100);
    const float activeGainBeforePause = proc.getRiderGainDb();
    processBlocks(proc, roomNoise, 100);
    expect(!proc.isRidingActive(), "Signal below noise floor must exit Ride in Hold mode");
    expect(std::abs(proc.getRiderGainDb() - activeGainBeforePause) < 1.0f, "Idle Hold mode must preserve active gain");

    // Soft Gate mode -> moves down toward rangeMinDb (-12 dB)
    setParam(proc, pIds::idleMode, 2.0f);
    processBlocks(proc, quietVoice, 80);
    processBlocks(proc, roomNoise, 140);
    expect(proc.getRiderGainDb() < -6.0f, "Idle Soft Gate mode must attenuate during silence");
}

// 4. Gain Direction Constraints (Both / Boost Only / Cut Only)
void testGainDirectionConstraints()
{
    std::cout << "[TEST 4] GainDirectionConstraints\n";
    MonolithRiderAudioProcessor proc;
    proc.prepareToPlay(48000.0, 512);
    setParam(proc, pIds::targetDb, -20.0f);
    setParam(proc, pIds::noiseFloorDb, -54.0f);
    setParam(proc, pIds::speed, 95.0f);
    setParam(proc, pIds::mix, 100.0f);
    setParam(proc, pIds::perceptual, 0.0f);
    setParam(proc, pIds::rangeMaxDb, 12.0f);
    setParam(proc, pIds::rangeMinDb, -12.0f);

    // Boost Only on very loud signal (-4 dBFS) must NEVER cut below 0 dB
    setParam(proc, pIds::gainDirection, 1.0f);
    processBlocks(proc, obelisk::dsp::dbToLinear(-4.0f), 100);
    expect(proc.getRiderGainDb() >= -0.05f, "Boost Only must never apply negative cut");

    // Cut Only on very quiet signal (-34 dBFS) must NEVER boost above 0 dB
    setParam(proc, pIds::gainDirection, 2.0f);
    processBlocks(proc, obelisk::dsp::dbToLinear(-34.0f), 100);
    expect(proc.getRiderGainDb() <= 0.05f, "Cut Only must never apply positive boost");
}

// 5. Sidechain Follow & Duck
void testSidechainFollowAndDuck()
{
    std::cout << "[TEST 5] SidechainFollowAndDuck\n";
    MonolithRiderAudioProcessor proc;
    auto layout = proc.getBusesLayout();
    layout.inputBuses.getReference(1) = juce::AudioChannelSet::stereo();
    expect(proc.setBusesLayout(layout), "Sidechain stereo layout must be accepted");
    proc.prepareToPlay(48000.0, 512);

    setParam(proc, pIds::targetDb, -20.0f);
    setParam(proc, pIds::noiseFloorDb, -54.0f);
    setParam(proc, pIds::speed, 95.0f);
    setParam(proc, pIds::sidechainSpeed, 95.0f);
    setParam(proc, pIds::sidechainSens, 12.0f);
    setParam(proc, pIds::perceptual, 0.0f);
    setParam(proc, pIds::rangeMaxDb, 12.0f);
    setParam(proc, pIds::rangeMinDb, -12.0f);

    auto runWithSc = [&](float mainAmp, float scAmp) -> float
    {
        juce::AudioBuffer<float> buf(4, 512);
        juce::MidiBuffer midi;
        double phM = 0.0, phS = 0.0;
        for (int b = 0; b < 120; ++b)
        {
            for (int i = 0; i < 512; ++i)
            {
                const float vm = mainAmp * std::sin(static_cast<float>(phM));
                const float vs = scAmp * std::sin(static_cast<float>(phS));
                phM += 0.04;
                phS += 0.07;
                buf.setSample(0, i, vm);
                buf.setSample(1, i, vm);
                buf.setSample(2, i, vs);
                buf.setSample(3, i, vs);
            }
            proc.processBlock(buf, midi);
        }
        return proc.getRiderGainDb();
    };

    // Follow mode: louder sidechain lifts effective target -> higher rider gain
    setParam(proc, pIds::sidechainMode, 0.0f);
    const float gQuietSc = runWithSc(obelisk::dsp::dbToLinear(-22.0f), obelisk::dsp::dbToLinear(-32.0f));
    const float gLoudSc  = runWithSc(obelisk::dsp::dbToLinear(-22.0f), obelisk::dsp::dbToLinear(-10.0f));
    expect(gLoudSc > gQuietSc + 4.0f, "Follow sidechain must raise vocal gain when mix grows louder");

    // Duck mode: louder sidechain ducks main signal negatively
    setParam(proc, pIds::sidechainMode, 1.0f);
    const float gDuck = runWithSc(obelisk::dsp::dbToLinear(-16.0f), obelisk::dsp::dbToLinear(-8.0f));
    expect(gDuck < -4.0f, "Duck sidechain must attenuate main signal when sidechain is hot");
}

// 6. Latency & Idempotency
void testLatencyAndIdempotency()
{
    std::cout << "[TEST 6] LatencyAndIdempotency\n";
    MonolithRiderAudioProcessor proc;

    setParam(proc, pIds::latencyMode, 0.0f); // Live 0ms
    proc.prepareToPlay(48000.0, 512);
    expect(proc.getLatencySamples() == 0, "Live 0ms mode must report exactly 0 latency samples");

    setParam(proc, pIds::latencyMode, 1.0f); // Studio Look-Ahead
    proc.prepareToPlay(48000.0, 512);
    const int studioLatency = proc.getLatencySamples();
    expect(studioLatency > 0, "Studio mode must report > 0 look-ahead latency samples");

    // Idempotent double prepareToPlay & double releaseResources
    proc.prepareToPlay(48000.0, 512);
    expect(proc.getLatencySamples() == studioLatency, "Calling prepareToPlay twice must remain idempotent");
    proc.releaseResources();
    proc.releaseResources();

    // State save & double restore idempotency
    setParam(proc, pIds::targetDb, -15.5f);
    setParam(proc, pIds::noiseFloorDb, -42.5f);
    juce::MemoryBlock stateMem;
    proc.getStateInformation(stateMem);
    expect(stateMem.getSize() > 0, "Serialized state must be non-empty");

    setParam(proc, pIds::targetDb, -35.0f);
    proc.setStateInformation(stateMem.getData(), static_cast<int>(stateMem.getSize()));
    proc.setStateInformation(stateMem.getData(), static_cast<int>(stateMem.getSize()));
    const float restoredTarget = proc.getAPVTS().getRawParameterValue(pIds::targetDb)->load();
    expect(std::abs(restoredTarget - (-15.5f)) < 0.05f, "Double setStateInformation must restore exact Target");

    // Malformed XML / garbage bytes must not crash or corrupt valid state
    const char garbage[] = "<NOT_VALID_XML><<<corrupt";
    proc.setStateInformation(garbage, static_cast<int>(sizeof(garbage)));
    const float targetAfterGarbage = proc.getAPVTS().getRawParameterValue(pIds::targetDb)->load();
    expect(std::abs(targetAfterGarbage - (-15.5f)) < 0.05f, "Corrupt XML must leave valid state intact");
}

// 7. Continuous Auto-Learn Calibration
void testContinuousAutoLearnCalibration()
{
    std::cout << "[TEST 7] ContinuousAutoLearnCalibration\n";
    MonolithRiderAudioProcessor proc;
    proc.prepareToPlay(48000.0, 512);

    // Silence Auto-Learn must remain safe & invalid (no NaN, doesn't overwrite)
    setParam(proc, pIds::targetDb, -21.0f);
    proc.startAutoLearn();
    proc.startAutoLearn(); // idempotent restart
    processBlocks(proc, 0.0f, 30);
    const auto silenceCalib = proc.stopAndApplyAutoLearn();
    expect(!silenceCalib.valid, "Auto-Learn on silence must report invalid without corrupting parameters");
    expect(std::abs(proc.getAPVTS().getRawParameterValue(pIds::targetDb)->load() - (-21.0f)) < 0.05f,
           "Silent Auto-Learn must leave Target unchanged");

    // Dynamic vocal-like stream: alternating -26 dBFS soft phrases, -10 dBFS loud phrases, -58 dBFS noise gaps
    proc.startAutoLearn();
    processBlocks(proc, obelisk::dsp::dbToLinear(-58.0f), 30);
    processBlocks(proc, obelisk::dsp::dbToLinear(-26.0f), 60);
    processBlocks(proc, obelisk::dsp::dbToLinear(-10.0f), 60);
    processBlocks(proc, obelisk::dsp::dbToLinear(-58.0f), 25);
    const auto calib = proc.stopAndApplyAutoLearn();

    expect(calib.valid, "Auto-Learn on dynamic vocal signal must produce valid calibration");
    expect(calib.targetDb > -26.0f && calib.targetDb < -10.0f,
           "Auto-Learn Target must land near midpoint between soft (-26 dB) and loud (-10 dB) phrases");
    expect(calib.noiseFloorDb < -26.0f && calib.noiseFloorDb > -60.0f,
           "Auto-Learn Noise Floor must sit safely below active soft phrases");
    expect(!proc.isAutoLearnActive(), "Auto-Learn must deactivate after stopAndApplyAutoLearn()");
}

// 8. Concurrent Audio & UI Stress (Race Condition Verification)
void testConcurrentAudioAndUiStress()
{
    std::cout << "[TEST 8] ConcurrentAudioAndUiStress\n";
    MonolithRiderAudioProcessor proc;
    proc.prepareToPlay(48000.0, 256);

    std::atomic<bool> stopFlag { false };
    std::atomic<bool> nonFiniteSeen { false };

    std::thread audioThread([&]
    {
        juce::AudioBuffer<float> buf(2, 256);
        juce::MidiBuffer midi;
        double phase = 0.0;
        while (!stopFlag.load(std::memory_order_acquire))
        {
            for (int i = 0; i < 256; ++i)
            {
                const float s = 0.25f * static_cast<float>(std::sin(phase));
                phase += 0.06;
                buf.setSample(0, i, s);
                buf.setSample(1, i, s);
            }
            proc.processBlock(buf, midi);
            for (int i = 0; i < 256; ++i)
            {
                if (!std::isfinite(buf.getSample(0, i)))
                    nonFiniteSeen.store(true, std::memory_order_release);
            }
        }
    });

    std::array<obelisk::dsp::ScopeFrame, 32> drainBuf {};
    for (int iter = 0; iter < 150; ++iter)
    {
        setParam(proc, pIds::targetDb, -30.0f + static_cast<float>(iter % 20));
        setParam(proc, pIds::speed, static_cast<float>((iter * 7) % 100));
        setParam(proc, pIds::latencyMode, static_cast<float>(iter % 2));
        proc.getScopeFifo().popAll(drainBuf.data(), static_cast<int>(drainBuf.size()));
        volatile float vuIn = proc.getInputVuDb();
        volatile float vuOut = proc.getOutputVuDb();
        juce::ignoreUnused(vuIn, vuOut);
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }

    stopFlag.store(true, std::memory_order_release);
    audioThread.join();

    expect(!nonFiniteSeen.load(), "Concurrent audio/UI mutation produced non-finite audio");
    expect(std::isfinite(proc.getRiderGainDb()), "Rider gain became non-finite under concurrency");
}

// 9. Automation Mode Transitions & Gesture Cleanup
void testAutomationModeTransitionsAndGestureCleanup()
{
    std::cout << "[TEST 9] AutomationModeTransitionsAndGestureCleanup\n";
    MonolithRiderAudioProcessor proc;
    proc.prepareToPlay(48000.0, 512);
    setParam(proc, pIds::targetDb, -18.0f);
    setParam(proc, pIds::noiseFloorDb, -50.0f);
    setParam(proc, pIds::speed, 90.0f);

    // Switch to Write -> process audio -> tick automation -> gesture active
    setParam(proc, pIds::automationMode, 1.0f);
    processBlocks(proc, obelisk::dsp::dbToLinear(-28.0f), 40);
    proc.processAutomationTick();
    expect(proc.isAutomationGestureActive(), "Write mode tick must begin change gesture");

    // Idempotent second tick in Write mode
    proc.processAutomationTick();
    expect(proc.isAutomationGestureActive(), "Repeated Write tick must keep gesture cleanly active");

    // Switch to Read -> gesture must close cleanly and follow host parameter
    setParam(proc, pIds::automationMode, 2.0f);
    proc.processAutomationTick();
    expect(!proc.isAutomationGestureActive(), "Switching to Read must end automation gesture");

    setParam(proc, pIds::riderGainDb, -7.5f);
    processBlocks(proc, obelisk::dsp::dbToLinear(-20.0f), 80);
    expect(std::abs(proc.getRiderGainDb() - (-7.5f)) < 0.6f, "Read mode must obey host riderGainDb parameter");

    // Switch back to Write and exit via destructor (RAII cleanup must not crash or leak)
    setParam(proc, pIds::automationMode, 1.0f);
    proc.processAutomationTick();
    expect(proc.isAutomationGestureActive(), "Write mode re-entered cleanly");
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    testSanitizationAndHostFuzzing();
    testCoreLevelingConvergesTowardTarget();
    testNoiseFloorAndIdleModes();
    testGainDirectionConstraints();
    testSidechainFollowAndDuck();
    testLatencyAndIdempotency();
    testContinuousAutoLearnCalibration();
    testConcurrentAudioAndUiStress();
    testAutomationModeTransitionsAndGestureCleanup();

    if (gFailures == 0)
    {
        std::cout << "\nALL 9 INTEGRATION TESTS PASSED.\n";
        return 0;
    }

    std::cerr << "\nFAILED: " << gFailures << " assertion(s) failed.\n";
    return 1;
}
