#pragma once

#include "ParameterIds.h"
#include "../dsp/RiderEngine.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <string>
#include <vector>

namespace obelisk::state
{
struct FactoryPreset
{
    const char* name;
    float targetDb;
    float noiseFloorDb;
    float speed;
    float mix;
    float perceptual;
    float sidechainSens;
    float outputDb;
    float rangeMaxDb;
    float rangeMinDb;
    float idleGainDb;
    float detectorHpHz;
    float detectorLpHz;
    float sidechainSpeed;
    int latencyMode;
    int gainDirection;
    int sidechainMode;
    int idleMode;
};

const std::vector<FactoryPreset>& getFactoryPresets();

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

/** Manages A/B comparison slots cleanly on the message thread. */
class ABStateManager
{
public:
    void initialiseFrom(juce::AudioProcessorValueTreeState& apvts);
    int getActiveSlot() const noexcept { return activeSlot; }

    void selectSlot(int slotIndex, juce::AudioProcessorValueTreeState& apvts);
    void copyActiveToOther(juce::AudioProcessorValueTreeState& apvts);
    void snapshotToInactiveSlot(juce::AudioProcessorValueTreeState& apvts);

private:
    std::array<juce::ValueTree, 2> slots;
    int activeSlot = 0;
    bool initialized = false;
};

/**
 * Idempotent DAW automation bridge for Rider Fader and DAW Fader Copy parameters.
 * Always operates on the message thread (never from processBlock) and safely
 * closes gestures when DAW transport stops, mode leaves Write, or on destruction.
 */
class AutomationBridge
{
public:
    AutomationBridge() = default;
    ~AutomationBridge();

    void attachParameter(juce::RangedAudioParameter* param) noexcept;
    void attachParameters(juce::RangedAudioParameter* rider, juce::RangedAudioParameter* dawFader) noexcept;
    void update(dsp::AutomationMode mode, float riderGainDb, float totalOutputGainDb, bool transportPlaying = true);
    void endGestureIfActive() noexcept;
    bool isGestureActive() const noexcept { return gestureActive; }

private:
    juce::RangedAudioParameter* riderParam = nullptr;
    juce::RangedAudioParameter* dawFaderParam = nullptr;
    bool gestureActive = false;
    float lastSentNormalized = -1.0f;
    float lastSentDawNormalized = -1.0f;
};
} // namespace obelisk::state
