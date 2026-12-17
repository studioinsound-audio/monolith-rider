#include "../src/PluginProcessor.h"
#include "../src/state/Localization.h"
#include <algorithm>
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

void processBlocks(MonolithRiderAudioProcessor& proc, float amp, int numBlocks, int blockSize = 512, double sr = 48000.0, double freqHz = 1000.0)
{
    juce::AudioBuffer<float> buf(2, blockSize);
    juce::MidiBuffer midi;
    double phase = 0.0;
    const double inc = 2.0 * 3.14159265358979323846 * freqHz / sr;
    for (int b = 0; b < numBlocks; ++b)
    {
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

    {
        juce::AudioBuffer<float> buf(2, 128);
        for (int i = 0; i < 128; ++i)
        {
            float v = 0.0f;
            if (i % 5 == 0) v = std::numeric_limits<float>::quiet_NaN();
            else if (i % 5 == 1) v = std::numeric_limits<float>::infinity();
            else if (i % 5 == 2) v = -std::numeric_limits<float>::infinity();
            else if (i % 5 == 3) v = 1.0e-38f;
            else v = 100.0f;
            buf.setSample(0, i, v);
            buf.setSample(1, i, v);
        }
        proc.processBlock(buf, midi);

        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < 128; ++i)
                expect(std::isfinite(buf.getSample(ch, i)), "Output contains NaN/Inf after fuzz input");
    }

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

    const float quietAmp = obelisk::dsp::dbToLinear(-28.0f) * 1.41421356f;
    processBlocks(proc, quietAmp, 180);
    expect(proc.getRiderGainDb() > 4.0f, "Quiet signal should receive significant positive boost");
    expect(proc.isRidingActive(), "Signal above activity floor should enter Ride state");

    const float loudAmp = obelisk::dsp::dbToLinear(-6.0f) * 1.41421356f;
    processBlocks(proc, loudAmp, 220);
    expect(proc.getRiderGainDb() < -4.0f, "Loud signal should receive significant negative attenuation");
}

// 3. Activity Floor & Idle Modes (Return, Hold, Soft Gate)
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

    const float quietVoice = obelisk::dsp::dbToLinear(-28.0f) * 1.41421356f;
    const float roomNoise = obelisk::dsp::dbToLinear(-55.0f) * 1.41421356f;

    // Return mode -> returns to idleGain (0 dB)
    setParam(proc, pIds::idleMode, 0.0f);
    processBlocks(proc, quietVoice, 180);
    expect(proc.getRiderGainDb() > 3.0f, "Active voice should boost before idle test");
    processBlocks(proc, roomNoise, 240);
    expect(!proc.isRidingActive(), "Signal below activity floor must transition to Idle");
    expect(std::abs(proc.getRiderGainDb() - 0.0f) < 0.8f, "Idle Return mode must return to idleGainDb");

    // Hold mode -> holds last active positive gain
    setParam(proc, pIds::idleMode, 1.0f);
    processBlocks(proc, quietVoice, 180);
    const float activeGainBeforePause = proc.getRiderGainDb();
    processBlocks(proc, roomNoise, 200);
    expect(!proc.isRidingActive(), "Signal below activity floor must exit Ride in Hold mode");
    expect(std::abs(proc.getRiderGainDb() - activeGainBeforePause) < 1.0f, "Idle Hold mode must preserve active gain");

    // Soft Gate mode -> moves down toward rangeMinDb (-12 dB)
    setParam(proc, pIds::idleMode, 2.0f);
    processBlocks(proc, quietVoice, 140);
    processBlocks(proc, roomNoise, 260);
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
    processBlocks(proc, obelisk::dsp::dbToLinear(-4.0f), 180);
    expect(proc.getRiderGainDb() >= -0.05f, "Boost Only must never apply negative cut");

    // Cut Only on very quiet signal (-34 dBFS) must NEVER boost above 0 dB
    setParam(proc, pIds::gainDirection, 2.0f);
    processBlocks(proc, obelisk::dsp::dbToLinear(-34.0f), 180);
    expect(proc.getRiderGainDb() <= 0.05f, "Cut Only must never apply positive boost");
}

// 5. Sidechain Follow (Mix Volume Reference) & Duck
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
    setParam(proc, pIds::sidechainSens, 100.0f);
    setParam(proc, pIds::perceptual, 0.0f);
    setParam(proc, pIds::rangeMaxDb, 12.0f);
    setParam(proc, pIds::rangeMinDb, -12.0f);

    auto runWithSc = [&](float mainRmsDb, float scRmsDb) -> float
    {
        const float mainAmp = obelisk::dsp::dbToLinear(mainRmsDb) * 1.41421356f;
        const float scAmp = obelisk::dsp::dbToLinear(scRmsDb) * 1.41421356f;
        juce::AudioBuffer<float> buf(4, 512);
        juce::MidiBuffer midi;
        double phM = 0.0, phS = 0.0;
        for (int b = 0; b < 200; ++b)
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

    // Follow mode: 100% Sidechain tracks mix RMS directly (-32 dBFS SC vs -12 dBFS SC)
    setParam(proc, pIds::sidechainMode, 0.0f);
    const float gQuietSc = runWithSc(-22.0f, -32.0f);
    const float gLoudSc  = runWithSc(-22.0f, -12.0f);
    expect(gLoudSc > gQuietSc + 8.0f, "Follow sidechain must shift vocal Target to match mix volume");

    // Duck mode: louder sidechain attenuates main signal negatively
    setParam(proc, pIds::sidechainMode, 1.0f);
    const float gDuck = runWithSc(-16.0f, -10.0f);
    expect(gDuck < -4.0f, "Duck sidechain must attenuate main signal when sidechain is hot");
}

// 6. Latency & Idempotency
void testLatencyAndIdempotency()
{
    std::cout << "[TEST 6] LatencyAndIdempotency\n";
    MonolithRiderAudioProcessor proc;

    setParam(proc, pIds::latencyMode, 0.0f);
    proc.prepareToPlay(48000.0, 512);
    expect(proc.getLatencySamples() == 0, "Live 0ms mode must report exactly 0 latency samples");

    setParam(proc, pIds::latencyMode, 1.0f);
    proc.prepareToPlay(48000.0, 512);
    const int studioLatency = proc.getLatencySamples();
    expect(studioLatency > 0, "Studio mode must report > 0 look-ahead latency samples");

    proc.prepareToPlay(48000.0, 512);
    expect(proc.getLatencySamples() == studioLatency, "Calling prepareToPlay twice must remain idempotent");
    proc.releaseResources();
    proc.releaseResources();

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

    setParam(proc, pIds::targetDb, -18.0f);
    proc.startAutoLearn();
    proc.startAutoLearn();
    processBlocks(proc, 0.0f, 30);
    const auto silenceCalib = proc.stopAndApplyAutoLearn();
    expect(!silenceCalib.valid, "Auto-Learn on silence must report invalid without corrupting parameters");
    expect(std::abs(proc.getAPVTS().getRawParameterValue(pIds::targetDb)->load() - (-18.0f)) < 0.05f,
           "Silent Auto-Learn must leave Target unchanged");

    proc.startAutoLearn();
    processBlocks(proc, obelisk::dsp::dbToLinear(-58.0f) * 1.41421356f, 40);
    processBlocks(proc, obelisk::dsp::dbToLinear(-24.0f) * 1.41421356f, 90);
    processBlocks(proc, obelisk::dsp::dbToLinear(-12.0f) * 1.41421356f, 90);
    processBlocks(proc, obelisk::dsp::dbToLinear(-58.0f) * 1.41421356f, 40);
    const auto calib = proc.stopAndApplyAutoLearn();

    expect(calib.valid, "Auto-Learn on dynamic vocal signal must produce valid calibration");
    expect(calib.targetDb > -25.0f && calib.targetDb < -11.5f,
           "Auto-Learn Target must preserve gain structure between soft and loud phrases");
    expect(calib.noiseFloorDb < -24.0f && calib.noiseFloorDb > -61.0f,
           "Auto-Learn Activity Floor must sit safely below active soft phrases");
    expect(!proc.isAutoLearnActive(), "Auto-Learn must deactivate after stopAndApplyAutoLearn()");
}

// 8. Concurrent Audio & UI Stress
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

    setParam(proc, pIds::automationMode, 1.0f);
    processBlocks(proc, obelisk::dsp::dbToLinear(-28.0f) * 1.41421356f, 60);
    proc.processAutomationTick();
    expect(proc.isAutomationGestureActive(), "Write mode tick must begin change gesture");

    proc.processAutomationTick();
    expect(proc.isAutomationGestureActive(), "Repeated Write tick must keep gesture cleanly active");

    setParam(proc, pIds::automationMode, 2.0f);
    proc.processAutomationTick();
    expect(!proc.isAutomationGestureActive(), "Switching to Read must end automation gesture");

    setParam(proc, pIds::riderGainDb, -7.5f);
    processBlocks(proc, obelisk::dsp::dbToLinear(-20.0f) * 1.41421356f, 180);
    expect(std::abs(proc.getRiderGainDb() - (-7.5f)) < 0.6f, "Read mode must obey host riderGainDb parameter");

    setParam(proc, pIds::automationMode, 1.0f);
    proc.processAutomationTick();
    expect(proc.isAutomationGestureActive(), "Write mode re-entered cleanly");
}

// 10. Unity Gain Structure & Studio 0 VU Calibration (Zero Mystery +3 dB Boost)
void testUnityGainStructureNoMysteryBoost()
{
    std::cout << "[TEST 10] UnityGainStructureNoMysteryBoost\n";
    MonolithRiderAudioProcessor proc;
    proc.prepareToPlay(48000.0, 512);

    setParam(proc, pIds::targetDb, -18.0f);
    setParam(proc, pIds::noiseFloorDb, -42.0f);
    setParam(proc, pIds::speed, 40.0f);
    setParam(proc, pIds::mix, 100.0f);
    setParam(proc, pIds::outputDb, 0.0f);

    const float ampMinus18Rms = obelisk::dsp::dbToLinear(-18.0f) * 1.41421356f;

    // 0% Ear Weight
    setParam(proc, pIds::perceptual, 0.0f);
    processBlocks(proc, ampMinus18Rms, 220, 512, 48000.0, 1000.0);
    expect(std::abs(proc.getRiderGainDb()) < 0.35f, "Unity -18 dBFS RMS must apply ~0 dB gain (0% Ear Weight)");
    expect(std::abs(proc.getOutputVuDb()) < 0.6f, "Output VU must read ~0 VU for -18 dBFS RMS output");

    // 100% Ear Weight (unity-gain matched at 1 kHz)
    setParam(proc, pIds::perceptual, 100.0f);
    processBlocks(proc, ampMinus18Rms, 220, 512, 48000.0, 1000.0);
    expect(std::abs(proc.getRiderGainDb()) < 0.45f, "Unity -18 dBFS RMS must remain ~0 dB at 100% Ear Weight");
}

// 11. Preserves Transients (True Fader-Hand Riding, NOT a Compressor)
void testPreservesTransientsNotACompressor()
{
    std::cout << "[TEST 11] PreservesTransientsNotACompressor\n";
    MonolithRiderAudioProcessor proc;
    proc.prepareToPlay(48000.0, 512);
    // Default LEAD VOCAL - STUDIO preset (speed=40%, studio lookahead, range +/-3 dB)

    const double sr = 48000.0;
    const int blockSize = 512;
    const int totalBlocks = 180;
    juce::AudioBuffer<float> buf(2, blockSize);
    juce::MidiBuffer midi;

    double inPeak = 0.0, inSq = 0.0, outPeak = 0.0, outSq = 0.0;
    long long measuredSamples = 0;
    double phase = 0.0;
    const double inc = 2.0 * 3.14159265358979323846 * 440.0 / sr;

    int sampleIdx = 0;
    for (int b = 0; b < totalBlocks; ++b)
    {
        for (int i = 0; i < blockSize; ++i)
        {
            // Repeat 30 ms loud consonant/transient burst (-4 dBFS) every 220 ms over -22 dBFS body
            const int cyclePos = sampleIdx % static_cast<int>(0.22 * sr);
            const float envAmp = (cyclePos < static_cast<int>(0.03 * sr))
                                     ? obelisk::dsp::dbToLinear(-4.0f)
                                     : obelisk::dsp::dbToLinear(-22.0f);
            const float inS = envAmp * static_cast<float>(std::sin(phase));
            phase += inc;
            buf.setSample(0, i, inS);
            buf.setSample(1, i, inS);

            if (b >= totalBlocks / 2)
            {
                inPeak = std::max(inPeak, static_cast<double>(std::abs(inS)));
                inSq += static_cast<double>(inS) * static_cast<double>(inS);
            }
            ++sampleIdx;
        }

        proc.processBlock(buf, midi);

        if (b >= totalBlocks / 2)
        {
            for (int i = 0; i < blockSize; ++i)
            {
                const float outS = buf.getSample(0, i);
                outPeak = std::max(outPeak, static_cast<double>(std::abs(outS)));
                outSq += static_cast<double>(outS) * static_cast<double>(outS);
                ++measuredSamples;
            }
        }
    }

    const float inCrestDb = obelisk::dsp::linearToDb(static_cast<float>(inPeak))
                            - obelisk::dsp::linearToDb(static_cast<float>(std::sqrt(inSq / measuredSamples)));
    const float outCrestDb = obelisk::dsp::linearToDb(static_cast<float>(outPeak))
                             - obelisk::dsp::linearToDb(static_cast<float>(std::sqrt(outSq / measuredSamples)));

    expect(std::abs(outCrestDb - inCrestDb) < 1.2f,
           "Transients/crest factor must be preserved within 1.2 dB (not squashed like a compressor)");
}

// 12. Auto-Learn Gentle +/-3 dB Cap, Median Target & Sidechain Detection
void testAutoLearnGentleThreeDbCapAndUnityTarget()
{
    std::cout << "[TEST 12] AutoLearnGentleThreeDbCapAndUnityTarget\n";
    MonolithRiderAudioProcessor proc;
    proc.prepareToPlay(48000.0, 512);

    // Part A: Normal 8 dB dynamic vocal (-22 dBFS soft, -14 dBFS loud) -> capped at +/-3.0 dB
    proc.startAutoLearn();
    processBlocks(proc, obelisk::dsp::dbToLinear(-22.0f) * 1.41421356f, 90);
    processBlocks(proc, obelisk::dsp::dbToLinear(-14.0f) * 1.41421356f, 90);
    const auto normalCalib = proc.stopAndApplyAutoLearn();
    expect(normalCalib.valid, "Normal dynamic Auto-Learn must be valid");
    expect(normalCalib.rangeMaxDb <= 3.05f && normalCalib.rangeMinDb >= -3.05f,
           "Normal dynamic Auto-Learn must cap range gently within +/-3.0 dB");
    expect(normalCalib.targetDb >= -22.5f && normalCalib.targetDb <= -13.5f,
           "Normal Auto-Learn Target must match track median gain structure");

    // Part B: Extreme 20 dB dynamic vocal (-32 dBFS soft, -12 dBFS loud) -> expands beyond 3 dB
    proc.startAutoLearn();
    processBlocks(proc, obelisk::dsp::dbToLinear(-32.0f) * 1.41421356f, 90);
    processBlocks(proc, obelisk::dsp::dbToLinear(-12.0f) * 1.41421356f, 90);
    const auto extremeCalib = proc.stopAndApplyAutoLearn();
    expect(extremeCalib.valid, "Extreme dynamic Auto-Learn must be valid");
    expect(extremeCalib.rangeMaxDb > 3.05f && extremeCalib.rangeMinDb < -3.05f,
           "Extreme 20 dB vocal swing should expand Auto-Learn range beyond +/-3 dB");

    // Part C: Auto-Learn with active Sidechain detects mix reference
    auto layout = proc.getBusesLayout();
    layout.inputBuses.getReference(1) = juce::AudioChannelSet::stereo();
    proc.setBusesLayout(layout);
    proc.prepareToPlay(48000.0, 512);
    proc.startAutoLearn();
    {
        juce::AudioBuffer<float> buf(4, 512);
        juce::MidiBuffer midi;
        const float vAmp = obelisk::dsp::dbToLinear(-18.0f) * 1.41421356f;
        const float sAmp = obelisk::dsp::dbToLinear(-20.0f) * 1.41421356f;
        double ph = 0.0;
        for (int b = 0; b < 80; ++b)
        {
            for (int i = 0; i < 512; ++i)
            {
                const float sv = std::sin(static_cast<float>(ph));
                ph += 0.05;
                buf.setSample(0, i, vAmp * sv);
                buf.setSample(1, i, vAmp * sv);
                buf.setSample(2, i, sAmp * sv);
                buf.setSample(3, i, sAmp * sv);
            }
            proc.processBlock(buf, midi);
        }
    }
    const auto scCalib = proc.stopAndApplyAutoLearn();
    expect(scCalib.sidechainValid, "Auto-Learn with active sidechain must detect valid sidechain reference");
    expect(scCalib.recommendedSidechainSens > 0.0f, "Sidechain Auto-Learn must suggest positive blend");
}

// 13. Smooth Automation Curve & Transport Safety
void testSmoothAutomationCurveAndTransportSafety()
{
    std::cout << "[TEST 13] SmoothAutomationCurveAndTransportSafety\n";
    MonolithRiderAudioProcessor proc;
    proc.prepareToPlay(48000.0, 512);
    setParam(proc, pIds::targetDb, -18.0f);
    setParam(proc, pIds::noiseFloorDb, -50.0f);
    setParam(proc, pIds::speed, 40.0f);
    setParam(proc, pIds::rangeMaxDb, 6.0f);
    setParam(proc, pIds::rangeMinDb, -6.0f);
    setParam(proc, pIds::automationMode, 1.0f); // Write

    float prevGain = 0.0f;
    float maxTickDelta = 0.0f;

    // 3 blocks (~32 ms) per tick = ~30 Hz automation rate across sudden -26 dBFS -> -10 dBFS jump
    for (int step = 0; step < 80; ++step)
    {
        const float amp = (step < 40)
                              ? obelisk::dsp::dbToLinear(-26.0f) * 1.41421356f
                              : obelisk::dsp::dbToLinear(-10.0f) * 1.41421356f;
        processBlocks(proc, amp, 3);
        proc.processAutomationTick();
        const float g = proc.getRiderGainDb();
        if (step > 0)
            maxTickDelta = std::max(maxTickDelta, std::abs(g - prevGain));
        prevGain = g;
    }

    expect(proc.isAutomationGestureActive(), "Write mode automation gesture must be active while running");
    expect(maxTickDelta < 1.5f, "Written automation curve must move smoothly (< 1.5 dB per 30 Hz tick)");
}

// 14. READ Mode Fast Tracking, Non-Automatable Modes, DAW Fader Copy Scale (0 dB = 0.85) & Pause Gain
void testReadModeFastTrackingAndDawFaderCopyScale()
{
    std::cout << "[TEST 14] ReadModeFastTrackingAndDawFaderCopyScale\n";
    MonolithRiderAudioProcessor proc;
    proc.prepareToPlay(48000.0, 512);

    // 1. automationMode and listenMode must be non-automatable so DAW Write never overwrites user READ choice
    auto* autoModeParam = proc.getAPVTS().getParameter(pIds::automationMode);
    auto* listenModeParam = proc.getAPVTS().getParameter(pIds::listenMode);
    expect(autoModeParam != nullptr && !autoModeParam->isAutomatable(),
           "Automation mode selector must not be automatable");
    expect(listenModeParam != nullptr && !listenModeParam->isAutomatable(),
           "Listen mode selector must not be automatable");

    // 2. READ mode must track fast DAW automation steps even when Speed = 0%
    setParam(proc, pIds::speed, 0.0f);
    setParam(proc, pIds::automationMode, 2.0f); // Read

    const float testAmp = obelisk::dsp::dbToLinear(-20.0f) * 1.41421356f;
    setParam(proc, pIds::riderGainDb, 5.0f);
    processBlocks(proc, testAmp, 8); // ~85 ms
    expect(std::abs(proc.getRiderGainDb() - 5.0f) < 0.5f,
           "READ mode must track +5.0 dB DAW automation rapidly even at 0% Speed");

    setParam(proc, pIds::riderGainDb, -4.5f);
    processBlocks(proc, testAmp, 8); // ~85 ms
    expect(std::abs(proc.getRiderGainDb() - (-4.5f)) < 0.5f,
           "READ mode must track -4.5 dB DAW automation rapidly even at 0% Speed");

    // 3. Single automation curve only (no dawFaderOut) & Rider Fader writes unity 0 dB at 0.85 normalized
    expect(proc.getAPVTS().getParameter("dawFaderOut") == nullptr,
           "Dual dawFaderOut parameter must be removed to avoid DAW automation conflicts");
    auto* riderParam = proc.getAPVTS().getParameter(pIds::riderGainDb);
    expect(riderParam != nullptr, "Rider Fader parameter must exist");

    setParam(proc, pIds::speed, 95.0f);
    setParam(proc, pIds::targetDb, -18.0f);
    setParam(proc, pIds::noiseFloorDb, -54.0f);
    setParam(proc, pIds::rangeMaxDb, 6.0f);
    setParam(proc, pIds::rangeMinDb, -6.0f);
    setParam(proc, pIds::outputDb, 0.0f);
    setParam(proc, pIds::automationMode, 1.0f); // Write

    const float unityAmp = obelisk::dsp::dbToLinear(-18.0f) * 1.41421356f;
    processBlocks(proc, unityAmp, 140);
    proc.processAutomationTick();
    expect(std::abs(riderParam->getValue() - 0.85f) < 0.015f,
           "Rider Fader must sit at 0.85 normalized for 0 dB unity gain");

    const float quietAmp = obelisk::dsp::dbToLinear(-21.0f) * 1.41421356f; // ~ +3 dB boost
    processBlocks(proc, quietAmp, 140);
    proc.processAutomationTick();
    expect(std::abs(riderParam->getValue() - 0.925f) < 0.02f,
           "Rider Fader must write ~0.925 normalized for +3 dB boost");

    const float loudAmp = obelisk::dsp::dbToLinear(-15.0f) * 1.41421356f; // ~ -3 dB cut
    processBlocks(proc, loudAmp, 140);
    proc.processAutomationTick();
    expect(std::abs(riderParam->getValue() - 0.775f) < 0.02f,
           "Rider Fader must write ~0.775 normalized for -3 dB cut");

    // 4. PAUSE GAIN (-9 dB) & SOFT GATE must attenuate below -6 dB during silence even with +/-3 dB Range limits
    setParam(proc, pIds::automationMode, 0.0f); // Off
    setParam(proc, pIds::rangeMaxDb, 3.0f);
    setParam(proc, pIds::rangeMinDb, -3.0f);
    setParam(proc, pIds::idleGainDb, -9.0f);
    setParam(proc, pIds::idleMode, 0.0f); // Return
    const float silenceAmp = obelisk::dsp::dbToLinear(-60.0f) * 1.41421356f;
    processBlocks(proc, silenceAmp, 220);
    expect(proc.getRiderGainDb() < -7.5f,
           "Pause Gain (-9 dB) must work during silence even when active Range Min is -3 dB");

    setParam(proc, pIds::idleGainDb, 0.0f);
    setParam(proc, pIds::idleMode, 2.0f); // Soft Gate
    processBlocks(proc, unityAmp, 120);
    processBlocks(proc, silenceAmp, 240);
    expect(proc.getRiderGainDb() < -7.5f,
           "Soft Gate mode must attenuate cleanly during silence even with +/-3 dB active Range");
}

// 15. Multi-Language Localization, Global Preference Round-Trip & Bug Report Builders
void testLocalizationPreferencesAndBugReportBuilder()
{
    std::cout << "[TEST 15] LocalizationPreferencesAndBugReportBuilder\n";
    using namespace obelisk::state;

    // 1. Every TextId must be populated across all 5 languages
    for (int l = 0; l < kLanguageCount; ++l)
    {
        const auto lang = static_cast<Language>(l);
        expect(languageNativeName(lang).isNotEmpty(), "Language native name must not be empty");
        expect(parseLanguageCode(languageCode(lang)) == lang, "Language code must round-trip cleanly");

        for (int t = 0; t < static_cast<int>(TextId::Count); ++t)
        {
            const auto txt = getText(static_cast<TextId>(t), lang);
            expect(txt.isNotEmpty(), "Every localized string must be non-empty across all 5 languages");
        }
    }

    // 2. Untrusted/garbage language codes must fall back safely to English
    expect(parseLanguageCode("") == Language::English, "Empty code falls back to English");
    expect(parseLanguageCode("klingon-99") == Language::English, "Unknown code falls back to English");
    expect(parseLanguageCode("PT_BR") == Language::PortugueseBR, "Uppercase/underscore pt_BR parses");
    expect(isCjkLanguage(Language::ChineseSimplified) && isCjkLanguage(Language::Japanese), "CJK flag true for ZH/JA");
    expect(!isCjkLanguage(Language::English) && !isCjkLanguage(Language::PortugueseBR) && !isCjkLanguage(Language::Spanish),
           "CJK flag false for Latin languages");

    // 3. Temp-file preference save/load round-trip + idempotency + corrupt XML tolerance
    const auto tempFile = juce::File::getSpecialLocation(juce::File::tempDirectory)
                              .getChildFile("monolith_rider_test_prefs_" + juce::String(juce::Time::getMillisecondCounterHiRes(), 0) + ".settings");
    tempFile.deleteFile();

    expect(loadLanguagePreferenceFromFile(tempFile) == Language::English, "Missing prefs file defaults to English");

    for (auto testLang : { Language::PortugueseBR, Language::Spanish, Language::ChineseSimplified, Language::Japanese, Language::English })
    {
        expect(saveLanguagePreferenceToFile(tempFile, testLang), "Saving language preference to temp file must succeed");
        expect(saveLanguagePreferenceToFile(tempFile, testLang), "Idempotent double-save must succeed");
        expect(loadLanguagePreferenceFromFile(tempFile) == testLang, "Loaded language preference must match saved value");
    }

    expect(tempFile.replaceWithText("<<<CORRUPTED NOT XML>>>"), "Writing corrupt prefs content for fuzz check");
    expect(loadLanguagePreferenceFromFile(tempFile) == Language::English, "Corrupt prefs file must fall back safely to English");
    tempFile.deleteFile();

    // 4. System Info & GitHub Bug Report URL builders
    SystemInfoContext ctx;
    ctx.version = "1.0.0";
    ctx.formatName = "VST3";
    ctx.sampleRate = 48000.0;
    ctx.blockSize = 256;
    ctx.language = Language::PortugueseBR;

    const auto report = buildSystemInfoReport(ctx);
    expect(report.contains("MONOLITH RIDER v1.0.0"), "System info report must include plugin name and version");
    expect(report.contains("48000 Hz"), "System info report must include sample rate");

    const auto bugUrl = buildBugReportUrl(ctx);
    expect(bugUrl.toString(true).startsWith(kBugReportBaseUrl), "Bug report URL must target GitHub Issues new page");
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    std::cout << std::unitbuf;

    testSanitizationAndHostFuzzing();
    testCoreLevelingConvergesTowardTarget();
    testNoiseFloorAndIdleModes();
    testGainDirectionConstraints();
    testSidechainFollowAndDuck();
    testLatencyAndIdempotency();
    testContinuousAutoLearnCalibration();
    testConcurrentAudioAndUiStress();
    testAutomationModeTransitionsAndGestureCleanup();
    testUnityGainStructureNoMysteryBoost();
    testPreservesTransientsNotACompressor();
    testAutoLearnGentleThreeDbCapAndUnityTarget();
    testSmoothAutomationCurveAndTransportSafety();
    testReadModeFastTrackingAndDawFaderCopyScale();
    testLocalizationPreferencesAndBugReportBuilder();

    if (gFailures == 0)
    {
        std::cout << "\nALL 15 INTEGRATION TESTS PASSED.\n";
        return 0;
    }

    std::cerr << "\nFAILED: " << gFailures << " assertion(s) failed.\n";
    return 1;
}
