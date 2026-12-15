#pragma once

#include "dsp/AutoLearnEngine.h"
#include "dsp/RiderEngine.h"
#include "state/PluginState.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <algorithm>
#include <array>
#include <atomic>

namespace obelisk::rider
{
/** Lock-free single-producer / single-consumer ring buffer for oscilloscope frames. */
class ScopeFifo
{
public:
    void push(const dsp::ScopeFrame& frame) noexcept
    {
        const auto scope = fifo.write(1);
        if (scope.blockSize1 > 0)
            buffer[static_cast<size_t>(scope.startIndex1)] = frame;
    }

    int popAll(dsp::ScopeFrame* dest, int maxCount) noexcept
    {
        if (dest == nullptr || maxCount <= 0)
            return 0;

        const int ready = std::min(fifo.getNumReady(), maxCount);
        if (ready <= 0)
            return 0;

        const auto scope = fifo.read(ready);
        int copied = 0;
        if (scope.blockSize1 > 0)
        {
            std::copy_n(buffer.data() + scope.startIndex1, scope.blockSize1, dest);
            copied += scope.blockSize1;
        }
        if (scope.blockSize2 > 0)
        {
            std::copy_n(buffer.data() + scope.startIndex2, scope.blockSize2, dest + copied);
            copied += scope.blockSize2;
        }
        return copied;
    }

    void clear() noexcept { fifo.reset(); }

private:
    static constexpr int kCapacity = 512;
    juce::AbstractFifo fifo { kCapacity };
    std::array<dsp::ScopeFrame, kCapacity> buffer {};
};

class MonolithRiderAudioProcessor : public juce::AudioProcessor,
                                    private juce::AudioProcessorValueTreeState::Listener,
                                    private juce::Timer
{
public:
    MonolithRiderAudioProcessor();
    ~MonolithRiderAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "MONOLITH RIDER"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // State & UI Accessors
    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    juce::UndoManager& getUndoManager() noexcept { return undoManager; }
    state::ABStateManager& getABManager() noexcept { return abManager; }
    ScopeFifo& getScopeFifo() noexcept { return scopeFifo; }

    // Continuous Auto-Learn API (idempotent)
    void startAutoLearn() noexcept;
    dsp::AutoLearnEngine::CalibrationResult stopAndApplyAutoLearn();
    void cancelAutoLearn() noexcept;
    bool isAutoLearnActive() const noexcept { return autoLearn.isActive(); }
    dsp::AutoLearnEngine::CalibrationResult getLiveAutoLearnEstimate() const noexcept;
    float getAutoLearnLiveMinDb() const noexcept { return autoLearn.getLiveMinDb(); }
    float getAutoLearnLiveMidDb() const noexcept { return autoLearn.getLiveMidDb(); }
    float getAutoLearnLiveMaxDb() const noexcept { return autoLearn.getLiveMaxDb(); }

    // Manual fader touch override (called by ConsoleFader on mouse down/drag/up)
    void setManualFaderTouch(bool touched, float gainDb) noexcept;

    // Telemetry getters (atomic, UI-safe)
    float getInputVuDb() const noexcept { return inputVuDbAtomic.load(std::memory_order_relaxed); }
    float getOutputVuDb() const noexcept { return outputVuDbAtomic.load(std::memory_order_relaxed); }
    float getInputRmsDb() const noexcept { return inputRmsDbAtomic.load(std::memory_order_relaxed); }
    float getOutputRmsDb() const noexcept { return outputRmsDbAtomic.load(std::memory_order_relaxed); }
    float getSidechainDb() const noexcept { return sidechainDbAtomic.load(std::memory_order_relaxed); }
    float getEffectiveTargetDb() const noexcept { return effectiveTargetDbAtomic.load(std::memory_order_relaxed); }
    float getRiderGainDb() const noexcept { return riderGainDbAtomic.load(std::memory_order_relaxed); }
    float getSidechainActivity01() const noexcept { return sidechainActivityAtomic.load(std::memory_order_relaxed); }
    bool isRidingActive() const noexcept { return isRidingAtomic.load(std::memory_order_relaxed); }
    bool consumeClipFlag() noexcept { return clipFlagAtomic.exchange(false, std::memory_order_relaxed); }
    bool isClipLatched() const noexcept { return clipLatchedAtomic.load(std::memory_order_relaxed); }
    void clearClipLatch() noexcept { clipLatchedAtomic.store(false, std::memory_order_relaxed); }

    // Exposed for deterministic integration testing
    void processAutomationTick();
    bool isAutomationGestureActive() const noexcept { return automationBridge.isGestureActive(); }

    // UI Tooltip visibility preference (persisted in plugin state)
    bool isTooltipsEnabled() const noexcept { return tooltipsEnabledAtomic.load(std::memory_order_relaxed); }
    void setTooltipsEnabled(bool enabled) noexcept { tooltipsEnabledAtomic.store(enabled, std::memory_order_relaxed); }

private:
    void parameterChanged(const juce::String& parameterID, float newValue) override;
    void timerCallback() override;
    void applyParameterValue(const char* paramId, float plainValue);
    void syncLatency();

    juce::UndoManager undoManager;
    juce::AudioProcessorValueTreeState apvts;
    state::ABStateManager abManager;
    state::AutomationBridge automationBridge;

    dsp::RiderEngine riderEngine;
    dsp::AutoLearnEngine autoLearn;
    ScopeFifo scopeFifo;

    int currentProgramIndex = 0;

    // Cached atomic parameter pointers (zero lookup in processBlock)
    std::atomic<float>* pTargetDb = nullptr;
    std::atomic<float>* pNoiseFloorDb = nullptr;
    std::atomic<float>* pSpeed = nullptr;
    std::atomic<float>* pMix = nullptr;
    std::atomic<float>* pPerceptual = nullptr;
    std::atomic<float>* pSidechainSens = nullptr;
    std::atomic<float>* pOutputDb = nullptr;
    std::atomic<float>* pRiderGainDb = nullptr;
    std::atomic<float>* pRangeMaxDb = nullptr;
    std::atomic<float>* pRangeMinDb = nullptr;
    std::atomic<float>* pIdleGainDb = nullptr;
    std::atomic<float>* pDetectorHpHz = nullptr;
    std::atomic<float>* pDetectorLpHz = nullptr;
    std::atomic<float>* pSidechainSpeed = nullptr;
    std::atomic<float>* pLatencyMode = nullptr;
    std::atomic<float>* pAutomationMode = nullptr;
    std::atomic<float>* pGainDirection = nullptr;
    std::atomic<float>* pSidechainMode = nullptr;
    std::atomic<float>* pIdleMode = nullptr;
    std::atomic<float>* pListenMode = nullptr;

    // Manual override atomics
    std::atomic<bool> manualTouchActive { false };
    std::atomic<float> manualTouchGainDb { 0.0f };
    std::atomic<bool> hostTransportPlayingAtomic { true };

    // Telemetry atomics (Audio -> UI)
    std::atomic<float> inputVuDbAtomic { -24.0f };
    std::atomic<float> outputVuDbAtomic { -24.0f };
    std::atomic<float> inputRmsDbAtomic { dsp::kMinDb };
    std::atomic<float> outputRmsDbAtomic { dsp::kMinDb };
    std::atomic<float> sidechainDbAtomic { dsp::kMinDb };
    std::atomic<float> effectiveTargetDbAtomic { -18.0f };
    std::atomic<float> riderGainDbAtomic { 0.0f };
    std::atomic<float> sidechainActivityAtomic { 0.0f };
    std::atomic<bool> isRidingAtomic { false };
    std::atomic<bool> clipFlagAtomic { false };
    std::atomic<bool> clipLatchedAtomic { false };
    std::atomic<bool> tooltipsEnabledAtomic { true };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MonolithRiderAudioProcessor)
};
} // namespace obelisk::rider
