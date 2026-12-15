#include "PluginState.h"
#include <cmath>

namespace obelisk::state
{
const std::vector<FactoryPreset>& getFactoryPresets()
{
    static const std::vector<FactoryPreset> presets = {
        // Gentle studio defaults: 0 VU (-18 dBFS RMS), +/-3 dB gentle ride, 0% Ear Weight, 0% SC
        { "LEAD VOCAL - STUDIO",    -18.0f, -42.0f, 40.0f, 100.0f,  0.0f,   0.0f, 0.0f, 3.0f, -3.0f, 0.0f,  80.0f, 14000.0f, 20.0f, 1, 0, 0, 0 },
        { "LIVE STAGE VOCAL (0MS)", -18.0f, -38.0f, 55.0f, 100.0f, 25.0f,  35.0f, 0.0f, 4.5f, -4.5f, 0.0f, 140.0f, 11000.0f, 25.0f, 0, 0, 0, 1 },
        { "PODCAST & DIALOG",       -18.0f, -46.0f, 35.0f, 100.0f, 30.0f,   0.0f, 0.0f, 6.0f, -4.5f, 0.0f, 100.0f, 10000.0f, 20.0f, 1, 0, 0, 1 },
        { "GENTLE PHRASE RIDE",     -18.0f, -44.0f, 20.0f,  75.0f,  0.0f,   0.0f, 0.0f, 3.0f, -3.0f, 0.0f,  70.0f, 15000.0f, 15.0f, 1, 0, 0, 0 },
        { "BASS CONSISTENCY",       -18.0f, -44.0f, 48.0f, 100.0f,  0.0f,   0.0f, 0.0f, 4.0f, -4.0f, 0.0f,  35.0f,  2200.0f, 20.0f, 1, 0, 0, 1 },
        { "SIDECHAIN MIX FOLLOW",   -18.0f, -42.0f, 40.0f, 100.0f, 20.0f,  65.0f, 0.0f, 4.5f, -3.0f, 0.0f,  80.0f, 14000.0f, 18.0f, 1, 1, 0, 0 },
        { "VOCAL DUCKING (SC)",     -18.0f, -42.0f, 62.0f, 100.0f,  0.0f,  70.0f, 0.0f, 0.0f, -6.0f, 0.0f,  60.0f, 16000.0f, 65.0f, 1, 2, 1, 0 }
    };
    return presets;
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> layout;

    auto dbString = [](float v, int)
    {
        return juce::String(v, 1) + " dB";
    };
    auto pctString = [](float v, int)
    {
        return juce::String(juce::roundToInt(v)) + " %";
    };
    auto hzString = [](float v, int)
    {
        if (v >= 1000.0f)
            return juce::String(v * 0.001f, 2) + " kHz";
        return juce::String(juce::roundToInt(v)) + " Hz";
    };

    layout.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { params::targetDb, 1 }, "Target",
        juce::NormalisableRange<float>(-42.0f, 0.0f, 0.1f), -18.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(dbString)));

    layout.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { params::noiseFloorDb, 1 }, "Activity Floor",
        juce::NormalisableRange<float>(-72.0f, -6.0f, 0.1f), -42.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(dbString)));

    layout.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { params::speed, 1 }, "Speed",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 40.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(pctString)));

    layout.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { params::mix, 1 }, "Mix",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 100.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(pctString)));

    layout.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { params::perceptual, 1 }, "Ear Weight",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 0.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(pctString)));

    layout.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { params::sidechainSens, 1 }, "Sidechain",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 0.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(pctString)));

    layout.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { params::outputDb, 1 }, "Output",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(dbString)));

    layout.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { params::riderGainDb, 1 }, "Rider Fader",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.05f), 0.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(dbString)));

    layout.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { params::dawFaderOut, 1 }, "DAW Fader Copy",
        juce::NormalisableRange<float>(-34.0f, 6.0f, 0.05f), 0.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(dbString)));

    layout.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { params::rangeMaxDb, 1 }, "Range Max",
        juce::NormalisableRange<float>(-11.0f, 12.0f, 0.1f), 3.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(dbString)));

    layout.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { params::rangeMinDb, 1 }, "Range Min",
        juce::NormalisableRange<float>(-12.0f, 11.0f, 0.1f), -3.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(dbString)));

    layout.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { params::idleGainDb, 1 }, "Pause Gain",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(dbString)));

    juce::NormalisableRange<float> hpRange(20.0f, 1000.0f, 1.0f);
    hpRange.setSkewForCentre(140.0f);
    layout.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { params::detectorHpHz, 1 }, "Detector HP",
        hpRange, 80.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(hzString)));

    juce::NormalisableRange<float> lpRange(1000.0f, 20000.0f, 10.0f);
    lpRange.setSkewForCentre(6000.0f);
    layout.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { params::detectorLpHz, 1 }, "Detector LP",
        lpRange, 14000.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(hzString)));

    layout.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { params::sidechainSpeed, 1 }, "Sidechain Speed",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 20.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(pctString)));

    layout.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { params::latencyMode, 1 }, "Latency Mode",
        juce::StringArray { "Live 0ms", "Studio" }, 1));

    layout.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { params::automationMode, 1 }, "Automation",
        juce::StringArray { "Off", "Write", "Read" }, 0,
        juce::AudioParameterChoiceAttributes().withAutomatable(false)));

    layout.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { params::gainDirection, 1 }, "Gain Direction",
        juce::StringArray { "Both", "Boost Only", "Cut Only" }, 0));

    layout.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { params::sidechainMode, 1 }, "Sidechain Mode",
        juce::StringArray { "Follow", "Duck" }, 0));

    layout.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { params::idleMode, 1 }, "Pause Mode",
        juce::StringArray { "Return", "Hold", "Soft Gate" }, 0));

    layout.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { params::listenMode, 1 }, "Listen",
        juce::StringArray { "Off", "Detector", "Sidechain" }, 0,
        juce::AudioParameterChoiceAttributes().withAutomatable(false)));

    return { layout.begin(), layout.end() };
}

void ABStateManager::initialiseFrom(juce::AudioProcessorValueTreeState& apvts)
{
    auto copy = apvts.copyState();
    slots[0] = copy.createCopy();
    slots[1] = copy.createCopy();
    activeSlot = 0;
    initialized = true;
}

void ABStateManager::selectSlot(int slotIndex, juce::AudioProcessorValueTreeState& apvts)
{
    const int targetSlot = (slotIndex == 1) ? 1 : 0;
    if (!initialized)
        initialiseFrom(apvts);

    if (targetSlot == activeSlot)
        return;

    slots[static_cast<size_t>(activeSlot)] = apvts.copyState();
    activeSlot = targetSlot;
    if (slots[static_cast<size_t>(activeSlot)].isValid())
        apvts.replaceState(slots[static_cast<size_t>(activeSlot)].createCopy());
}

void ABStateManager::copyActiveToOther(juce::AudioProcessorValueTreeState& apvts)
{
    if (!initialized)
        initialiseFrom(apvts);

    const int otherSlot = 1 - activeSlot;
    slots[static_cast<size_t>(otherSlot)] = apvts.copyState();
}

void ABStateManager::snapshotToInactiveSlot(juce::AudioProcessorValueTreeState& apvts)
{
    copyActiveToOther(apvts);
}

AutomationBridge::~AutomationBridge()
{
    endGestureIfActive();
}

void AutomationBridge::attachParameter(juce::RangedAudioParameter* param) noexcept
{
    attachParameters(param, nullptr);
}

void AutomationBridge::attachParameters(juce::RangedAudioParameter* rider, juce::RangedAudioParameter* dawFader) noexcept
{
    if (riderParam != rider || dawFaderParam != dawFader)
        endGestureIfActive();
    riderParam = rider;
    dawFaderParam = dawFader;
}

void AutomationBridge::update(dsp::AutomationMode mode, float riderGainDb, float totalOutputGainDb, bool transportPlaying)
{
    if (riderParam == nullptr)
        return;

    if (mode != dsp::AutomationMode::Write || !transportPlaying)
    {
        endGestureIfActive();
        return;
    }

    if (!gestureActive)
    {
        riderParam->beginChangeGesture();
        if (dawFaderParam != nullptr)
            dawFaderParam->beginChangeGesture();
        gestureActive = true;
        lastSentNormalized = -1.0f;
        lastSentDawNormalized = -1.0f;
    }

    const float clampedRiderDb = std::clamp(riderGainDb, -12.0f, 12.0f);
    const float norm = riderParam->convertTo0to1(clampedRiderDb);
    if (lastSentNormalized < 0.0f || std::abs(norm - lastSentNormalized) > 0.002f)
    {
        riderParam->setValueNotifyingHost(norm);
        lastSentNormalized = norm;
    }

    if (dawFaderParam != nullptr)
    {
        const float clampedDawDb = std::clamp(totalOutputGainDb, -12.0f, 6.0f);
        const float dawNorm = dawFaderParam->convertTo0to1(clampedDawDb);
        if (lastSentDawNormalized < 0.0f || std::abs(dawNorm - lastSentDawNormalized) > 0.0015f)
        {
            dawFaderParam->setValueNotifyingHost(dawNorm);
            lastSentDawNormalized = dawNorm;
        }
    }
}

void AutomationBridge::endGestureIfActive() noexcept
{
    if (gestureActive)
    {
        if (riderParam != nullptr)
            riderParam->endChangeGesture();
        if (dawFaderParam != nullptr)
            dawFaderParam->endChangeGesture();
    }
    gestureActive = false;
    lastSentNormalized = -1.0f;
    lastSentDawNormalized = -1.0f;
}
} // namespace obelisk::state
