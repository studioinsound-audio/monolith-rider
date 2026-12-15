#include "PluginProcessor.h"
#include <cmath>

namespace obelisk::rider
{
MonolithRiderAudioProcessor::MonolithRiderAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)
                         .withInput("Sidechain", juce::AudioChannelSet::stereo(), false)),
      apvts(*this, &undoManager, "MONOLITH_RIDER_STATE", state::createParameterLayout())
{
    pTargetDb = apvts.getRawParameterValue(state::params::targetDb);
    pNoiseFloorDb = apvts.getRawParameterValue(state::params::noiseFloorDb);
    pSpeed = apvts.getRawParameterValue(state::params::speed);
    pMix = apvts.getRawParameterValue(state::params::mix);
    pPerceptual = apvts.getRawParameterValue(state::params::perceptual);
    pSidechainSens = apvts.getRawParameterValue(state::params::sidechainSens);
    pOutputDb = apvts.getRawParameterValue(state::params::outputDb);
    pRiderGainDb = apvts.getRawParameterValue(state::params::riderGainDb);
    pRangeMaxDb = apvts.getRawParameterValue(state::params::rangeMaxDb);
    pRangeMinDb = apvts.getRawParameterValue(state::params::rangeMinDb);
    pIdleGainDb = apvts.getRawParameterValue(state::params::idleGainDb);
    pDetectorHpHz = apvts.getRawParameterValue(state::params::detectorHpHz);
    pDetectorLpHz = apvts.getRawParameterValue(state::params::detectorLpHz);
    pSidechainSpeed = apvts.getRawParameterValue(state::params::sidechainSpeed);
    pLatencyMode = apvts.getRawParameterValue(state::params::latencyMode);
    pAutomationMode = apvts.getRawParameterValue(state::params::automationMode);
    pGainDirection = apvts.getRawParameterValue(state::params::gainDirection);
    pSidechainMode = apvts.getRawParameterValue(state::params::sidechainMode);
    pIdleMode = apvts.getRawParameterValue(state::params::idleMode);
    pListenMode = apvts.getRawParameterValue(state::params::listenMode);

    automationBridge.attachParameters(apvts.getParameter(state::params::riderGainDb),
                                      apvts.getParameter(state::params::dawFaderOut));
    abManager.initialiseFrom(apvts);

    apvts.addParameterListener(state::params::latencyMode, this);
    apvts.addParameterListener(state::params::automationMode, this);

    currentProgramIndex = 0;
    syncLatency();
    startTimerHz(30);
}

MonolithRiderAudioProcessor::~MonolithRiderAudioProcessor()
{
    stopTimer();
    automationBridge.endGestureIfActive();
    apvts.removeParameterListener(state::params::latencyMode, this);
    apvts.removeParameterListener(state::params::automationMode, this);
}

void MonolithRiderAudioProcessor::prepareToPlay(double sampleRate, int /*samplesPerBlock*/)
{
    const int mainCh = std::max(1, getTotalNumOutputChannels());
    riderEngine.prepare(sampleRate, std::max(2, mainCh));
    scopeFifo.clear();
    inputVuDbAtomic.store(-24.0f, std::memory_order_relaxed);
    outputVuDbAtomic.store(-24.0f, std::memory_order_relaxed);
    inputRmsDbAtomic.store(dsp::kMinDb, std::memory_order_relaxed);
    outputRmsDbAtomic.store(dsp::kMinDb, std::memory_order_relaxed);
    sidechainDbAtomic.store(dsp::kMinDb, std::memory_order_relaxed);
    effectiveTargetDbAtomic.store(pTargetDb != nullptr ? pTargetDb->load() : -18.0f, std::memory_order_relaxed);
    riderGainDbAtomic.store(0.0f, std::memory_order_relaxed);
    sidechainActivityAtomic.store(0.0f, std::memory_order_relaxed);
    isRidingAtomic.store(false, std::memory_order_relaxed);
    syncLatency();
}

void MonolithRiderAudioProcessor::releaseResources()
{
    riderEngine.reset();
    scopeFifo.clear();
}

bool MonolithRiderAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto& mainOut = layouts.getMainOutputChannelSet();
    const auto& mainIn = layouts.getMainInputChannelSet();

    if (mainOut != juce::AudioChannelSet::mono() && mainOut != juce::AudioChannelSet::stereo())
        return false;

    if (mainIn != mainOut)
        return false;

    if (layouts.inputBuses.size() > 1)
    {
        const auto& sc = layouts.getChannelSet(true, 1);
        if (!sc.isDisabled() && sc != juce::AudioChannelSet::mono() && sc != juce::AudioChannelSet::stereo())
            return false;
    }

    return true;
}

void MonolithRiderAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& /*midiMessages*/)
{
    juce::ScopedNoDenormals noDenormals;

    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
            hostTransportPlayingAtomic.store(pos->getIsPlaying(), std::memory_order_relaxed);
    }

    const int numSamples = buffer.getNumSamples();
    if (numSamples <= 0)
        return;

    auto mainOut = getBusBuffer(buffer, false, 0);
    const int numMainCh = mainOut.getNumChannels();
    if (numMainCh <= 0)
        return;

    for (int ch = numMainCh; ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear(ch, 0, numSamples);

    const float* const* scPtrs = nullptr;
    int numScCh = 0;
    if (getBusCount(true) > 1 && getBus(true, 1)->isEnabled())
    {
        auto scBus = getBusBuffer(buffer, true, 1);
        if (scBus.getNumChannels() > 0 && scBus.getNumSamples() == numSamples)
        {
            scPtrs = scBus.getArrayOfReadPointers();
            numScCh = scBus.getNumChannels();
        }
    }

    auto loadOr = [](std::atomic<float>* ptr, float fallback) noexcept -> float
    {
        return ptr != nullptr ? ptr->load(std::memory_order_relaxed) : fallback;
    };

    dsp::RiderParams rp;
    rp.targetDb = loadOr(pTargetDb, -18.0f);
    rp.noiseFloorDb = loadOr(pNoiseFloorDb, -42.0f);
    rp.speed = loadOr(pSpeed, 40.0f);
    rp.mix = loadOr(pMix, 100.0f);
    rp.perceptual = loadOr(pPerceptual, 0.0f);
    rp.sidechainSens = loadOr(pSidechainSens, 0.0f);
    rp.outputDb = loadOr(pOutputDb, 0.0f);
    rp.rangeMaxDb = loadOr(pRangeMaxDb, 3.0f);
    rp.rangeMinDb = loadOr(pRangeMinDb, -3.0f);
    rp.idleGainDb = loadOr(pIdleGainDb, 0.0f);
    rp.detectorHpHz = loadOr(pDetectorHpHz, 80.0f);
    rp.detectorLpHz = loadOr(pDetectorLpHz, 14000.0f);
    rp.sidechainSpeed = loadOr(pSidechainSpeed, 20.0f);

    rp.latencyMode = (static_cast<int>(std::round(loadOr(pLatencyMode, 1.0f))) == 0)
                         ? dsp::LatencyMode::LiveZeroMs
                         : dsp::LatencyMode::StudioLookAhead;

    const int autoInt = std::clamp(static_cast<int>(std::round(loadOr(pAutomationMode, 0.0f))), 0, 2);
    rp.automationMode = static_cast<dsp::AutomationMode>(autoInt);

    const int dirInt = std::clamp(static_cast<int>(std::round(loadOr(pGainDirection, 0.0f))), 0, 2);
    rp.gainDirection = static_cast<dsp::GainDirection>(dirInt);

    const int scModeInt = std::clamp(static_cast<int>(std::round(loadOr(pSidechainMode, 0.0f))), 0, 1);
    rp.sidechainMode = static_cast<dsp::SidechainMode>(scModeInt);

    const int idleModeInt = std::clamp(static_cast<int>(std::round(loadOr(pIdleMode, 0.0f))), 0, 2);
    rp.idleMode = static_cast<dsp::IdleMode>(idleModeInt);

    const int listenInt = std::clamp(static_cast<int>(std::round(loadOr(pListenMode, 0.0f))), 0, 2);
    rp.listenMode = static_cast<dsp::ListenMode>(listenInt);

    rp.readAutomationGainDb = loadOr(pRiderGainDb, 0.0f);
    rp.manualOverrideActive = manualTouchActive.load(std::memory_order_acquire);
    rp.manualGainDb = manualTouchGainDb.load(std::memory_order_relaxed);

    dsp::RiderTelemetry telemetry;
    riderEngine.process(mainOut.getArrayOfWritePointers(),
                        numMainCh,
                        scPtrs,
                        numScCh,
                        numSamples,
                        rp,
                        telemetry,
                        &autoLearn);

    inputVuDbAtomic.store(telemetry.inputVuDb, std::memory_order_relaxed);
    outputVuDbAtomic.store(telemetry.outputVuDb, std::memory_order_relaxed);
    inputRmsDbAtomic.store(telemetry.inputRmsDb, std::memory_order_relaxed);
    outputRmsDbAtomic.store(telemetry.outputRmsDb, std::memory_order_relaxed);
    sidechainDbAtomic.store(telemetry.sidechainDb, std::memory_order_relaxed);
    effectiveTargetDbAtomic.store(telemetry.effectiveTargetDb, std::memory_order_relaxed);
    riderGainDbAtomic.store(telemetry.riderGainDb, std::memory_order_relaxed);
    sidechainActivityAtomic.store(telemetry.sidechainActivity01, std::memory_order_relaxed);
    isRidingAtomic.store(telemetry.isRiding, std::memory_order_relaxed);

    if (telemetry.clipDetected)
    {
        clipFlagAtomic.store(true, std::memory_order_relaxed);
        clipLatchedAtomic.store(true, std::memory_order_relaxed);
    }

    if (telemetry.scopeFrameReady)
        scopeFifo.push(telemetry.scopeFrame);
}

int MonolithRiderAudioProcessor::getNumPrograms()
{
    return static_cast<int>(state::getFactoryPresets().size());
}

int MonolithRiderAudioProcessor::getCurrentProgram()
{
    return currentProgramIndex;
}

void MonolithRiderAudioProcessor::setCurrentProgram(int index)
{
    const auto& presets = state::getFactoryPresets();
    if (presets.empty())
        return;

    const int clamped = std::clamp(index, 0, static_cast<int>(presets.size()) - 1);
    currentProgramIndex = clamped;
    const auto& preset = presets[static_cast<size_t>(clamped)];

    automationBridge.endGestureIfActive();
    undoManager.beginNewTransaction("Load Preset");

    applyParameterValue(state::params::targetDb, preset.targetDb);
    applyParameterValue(state::params::noiseFloorDb, preset.noiseFloorDb);
    applyParameterValue(state::params::speed, preset.speed);
    applyParameterValue(state::params::mix, preset.mix);
    applyParameterValue(state::params::perceptual, preset.perceptual);
    applyParameterValue(state::params::sidechainSens, preset.sidechainSens);
    applyParameterValue(state::params::outputDb, preset.outputDb);
    applyParameterValue(state::params::rangeMaxDb, preset.rangeMaxDb);
    applyParameterValue(state::params::rangeMinDb, preset.rangeMinDb);
    applyParameterValue(state::params::idleGainDb, preset.idleGainDb);
    applyParameterValue(state::params::detectorHpHz, preset.detectorHpHz);
    applyParameterValue(state::params::detectorLpHz, preset.detectorLpHz);
    applyParameterValue(state::params::sidechainSpeed, preset.sidechainSpeed);
    applyParameterValue(state::params::latencyMode, static_cast<float>(preset.latencyMode));
    applyParameterValue(state::params::gainDirection, static_cast<float>(preset.gainDirection));
    applyParameterValue(state::params::sidechainMode, static_cast<float>(preset.sidechainMode));
    applyParameterValue(state::params::idleMode, static_cast<float>(preset.idleMode));
    syncLatency();
}

const juce::String MonolithRiderAudioProcessor::getProgramName(int index)
{
    const auto& presets = state::getFactoryPresets();
    if (index >= 0 && index < static_cast<int>(presets.size()))
        return presets[static_cast<size_t>(index)].name;
    return {};
}

void MonolithRiderAudioProcessor::changeProgramName(int, const juce::String&)
{
}

void MonolithRiderAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto stateTree = apvts.copyState();
    stateTree.setProperty("schemaVersion", 1, nullptr);
    stateTree.setProperty("programIndex", currentProgramIndex, nullptr);
    stateTree.setProperty("showTooltips", isTooltipsEnabled(), nullptr);
    std::unique_ptr<juce::XmlElement> xml(stateTree.createXml());
    if (xml != nullptr)
        copyXmlToBinary(*xml, destData);
}

void MonolithRiderAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    automationBridge.endGestureIfActive();
    autoLearn.cancel();

    if (data == nullptr || sizeInBytes <= 0)
        return;

    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml == nullptr)
        return;

    if (!xml->hasTagName(apvts.state.getType()))
        return;

    auto restored = juce::ValueTree::fromXml(*xml);
    if (!restored.isValid())
        return;

    if (restored.hasProperty("programIndex"))
    {
        const int idx = static_cast<int>(restored.getProperty("programIndex"));
        currentProgramIndex = std::clamp(idx, 0, std::max(0, getNumPrograms() - 1));
    }
    if (restored.hasProperty("showTooltips"))
        setTooltipsEnabled(static_cast<bool>(restored.getProperty("showTooltips")));

    apvts.replaceState(restored);
    abManager.initialiseFrom(apvts);
    syncLatency();
}

void MonolithRiderAudioProcessor::startAutoLearn() noexcept
{
    autoLearn.start();
}

dsp::AutoLearnEngine::CalibrationResult MonolithRiderAudioProcessor::stopAndApplyAutoLearn()
{
    const auto result = autoLearn.stopAndCompute();
    if (!result.valid)
        return result;

    abManager.snapshotToInactiveSlot(apvts);
    undoManager.beginNewTransaction("Auto Learn Calibration");

    applyParameterValue(state::params::targetDb, result.targetDb);
    applyParameterValue(state::params::noiseFloorDb, result.noiseFloorDb);
    applyParameterValue(state::params::rangeMaxDb, result.rangeMaxDb);
    applyParameterValue(state::params::rangeMinDb, result.rangeMinDb);
    if (result.sidechainValid)
        applyParameterValue(state::params::sidechainSens, result.recommendedSidechainSens);
    return result;
}

void MonolithRiderAudioProcessor::cancelAutoLearn() noexcept
{
    autoLearn.cancel();
}

dsp::AutoLearnEngine::CalibrationResult MonolithRiderAudioProcessor::getLiveAutoLearnEstimate() const noexcept
{
    return autoLearn.computeCalibration();
}

void MonolithRiderAudioProcessor::setManualFaderTouch(bool touched, float gainDb) noexcept
{
    manualTouchGainDb.store(std::clamp(gainDb, -12.0f, 12.0f), std::memory_order_relaxed);
    manualTouchActive.store(touched, std::memory_order_release);
}

void MonolithRiderAudioProcessor::processAutomationTick()
{
    const int autoInt = pAutomationMode != nullptr
                            ? std::clamp(static_cast<int>(std::round(pAutomationMode->load(std::memory_order_relaxed))), 0, 2)
                            : 0;
    const auto mode = static_cast<dsp::AutomationMode>(autoInt);
    const float currentGain = riderGainDbAtomic.load(std::memory_order_relaxed);
    const float outputTrim = (pOutputDb != nullptr) ? pOutputDb->load(std::memory_order_relaxed) : 0.0f;
    const bool playing = hostTransportPlayingAtomic.load(std::memory_order_relaxed);
    automationBridge.update(mode, currentGain, currentGain + outputTrim, playing);
}

void MonolithRiderAudioProcessor::parameterChanged(const juce::String& parameterID, float newValue)
{
    if (parameterID == state::params::latencyMode)
    {
        syncLatency();
    }
    else if (parameterID == state::params::automationMode)
    {
        if (static_cast<int>(std::round(newValue)) != static_cast<int>(dsp::AutomationMode::Write))
            automationBridge.endGestureIfActive();
    }
}

void MonolithRiderAudioProcessor::timerCallback()
{
    processAutomationTick();
}

void MonolithRiderAudioProcessor::applyParameterValue(const char* paramId, float plainValue)
{
    if (auto* param = apvts.getParameter(paramId))
    {
        param->beginChangeGesture();
        param->setValueNotifyingHost(param->convertTo0to1(plainValue));
        param->endChangeGesture();
    }
}

void MonolithRiderAudioProcessor::syncLatency()
{
    const bool liveMode = (pLatencyMode != nullptr && static_cast<int>(std::round(pLatencyMode->load(std::memory_order_relaxed))) == 0);
    setLatencySamples(riderEngine.getLatencySamples(liveMode ? dsp::LatencyMode::LiveZeroMs : dsp::LatencyMode::StudioLookAhead));
}
} // namespace obelisk::rider
