#include "AdvancedDrawer.h"
#include <cmath>

namespace obelisk::rider
{
AdvancedDrawer::AdvancedDrawer(MonolithRiderAudioProcessor& proc)
    : apvts(proc.getAPVTS()),
      rangeMaxKnob("RANGE MAX", apvts, state::params::rangeMaxDb, "dB"),
      rangeMinKnob("RANGE MIN", apvts, state::params::rangeMinDb, "dB"),
      idleGainKnob("IDLE GAIN", apvts, state::params::idleGainDb, "dB"),
      detectorHpKnob("DET HP", apvts, state::params::detectorHpHz, "Hz"),
      detectorLpKnob("DET LP", apvts, state::params::detectorLpHz, "Hz"),
      scSpeedKnob("SC SPEED", apvts, state::params::sidechainSpeed, "%")
{
    for (auto* k : { &rangeMaxKnob, &rangeMinKnob, &idleGainKnob, &detectorHpKnob, &detectorLpKnob, &scSpeedKnob })
        addAndMakeVisible(*k);

    idleReturnBtn.onClick = [this] { setChoiceParam(state::params::idleMode, 0); };
    idleHoldBtn.onClick   = [this] { setChoiceParam(state::params::idleMode, 1); };
    idleGateBtn.onClick   = [this] { setChoiceParam(state::params::idleMode, 2); };

    listenOffBtn.onClick  = [this] { setChoiceParam(state::params::listenMode, 0); };
    listenDetBtn.onClick  = [this] { setChoiceParam(state::params::listenMode, 1); };
    listenScBtn.onClick   = [this] { setChoiceParam(state::params::listenMode, 2); };

    for (auto* b : { &idleReturnBtn, &idleHoldBtn, &idleGateBtn, &listenOffBtn, &listenDetBtn, &listenScBtn })
        addAndMakeVisible(*b);

    syncChoiceButtons();
}

AdvancedDrawer::~AdvancedDrawer() = default;

void AdvancedDrawer::setChoiceParam(const char* paramId, int idx)
{
    if (auto* p = apvts.getParameter(paramId))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost(p->convertTo0to1(static_cast<float>(idx)));
        p->endChangeGesture();
    }
    syncChoiceButtons();
}

void AdvancedDrawer::syncChoiceButtons()
{
    const int idleIdx = static_cast<int>(std::round(apvts.getRawParameterValue(state::params::idleMode)->load()));
    idleReturnBtn.setToggleState(idleIdx == 0, juce::dontSendNotification);
    idleHoldBtn.setToggleState(idleIdx == 1, juce::dontSendNotification);
    idleGateBtn.setToggleState(idleIdx == 2, juce::dontSendNotification);

    const int listenIdx = static_cast<int>(std::round(apvts.getRawParameterValue(state::params::listenMode)->load()));
    listenOffBtn.setToggleState(listenIdx == 0, juce::dontSendNotification);
    listenDetBtn.setToggleState(listenIdx == 1, juce::dontSendNotification);
    listenScBtn.setToggleState(listenIdx == 2, juce::dontSendNotification);
}

void AdvancedDrawer::paint(juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat().reduced(2.0f);
    g.setColour(ui::colors::Obsidian.withAlpha(0.95f));
    g.fillRoundedRectangle(b, 6.0f);

    g.setColour(ui::colors::RoyalGold.withAlpha(0.88f));
    g.drawRoundedRectangle(b, 6.0f, 1.5f);
    g.setColour(ui::colors::DeepTeal.withAlpha(0.75f));
    g.drawRoundedRectangle(b.reduced(3.5f), 4.0f, 1.0f);

    g.setColour(ui::colors::RoyalGold);
    g.setFont(ui::BrandFonts::instance().uiSemiBold(11.5f));
    g.drawText("ADVANCED DSP & DETECTOR ROUTING",
               juce::Rectangle<float>(b.getX() + 14.0f, b.getY() + 8.0f, b.getWidth() - 28.0f, 18.0f),
               juce::Justification::centredLeft, false);

    g.setColour(ui::colors::WarmIvory.withAlpha(0.70f));
    g.setFont(ui::BrandFonts::instance().uiSemiBold(9.5f));
    g.drawText("IDLE BEHAVIOR",
               juce::Rectangle<float>(b.getX() + 14.0f, b.getBottom() - 62.0f, 220.0f, 14.0f),
               juce::Justification::centredLeft, false);
    g.drawText("AUDITION MONITOR (BYPASSES OUTPUT WHEN ACTIVE)",
               juce::Rectangle<float>(b.getCentreX() + 8.0f, b.getBottom() - 62.0f, b.getWidth() * 0.45f, 14.0f),
               juce::Justification::centredLeft, false);
}

void AdvancedDrawer::resized()
{
    auto area = getLocalBounds().reduced(14, 10);
    area.removeFromTop(22);

    auto bottomArea = area.removeFromBottom(48);
    auto knobRow = area.reduced(0, 4);
    const int kw = knobRow.getWidth() / 6;

    rangeMaxKnob.setBounds(knobRow.removeFromLeft(kw));
    rangeMinKnob.setBounds(knobRow.removeFromLeft(kw));
    idleGainKnob.setBounds(knobRow.removeFromLeft(kw));
    detectorHpKnob.setBounds(knobRow.removeFromLeft(kw));
    detectorLpKnob.setBounds(knobRow.removeFromLeft(kw));
    scSpeedKnob.setBounds(knobRow);

    bottomArea.removeFromTop(16);
    auto leftBtns = bottomArea.removeFromLeft(bottomArea.getWidth() / 2 - 8);
    const int lw = leftBtns.getWidth() / 3;
    idleReturnBtn.setBounds(leftBtns.removeFromLeft(lw).reduced(2));
    idleHoldBtn.setBounds(leftBtns.removeFromLeft(lw).reduced(2));
    idleGateBtn.setBounds(leftBtns.reduced(2));

    bottomArea.removeFromLeft(16);
    const int rw = bottomArea.getWidth() / 3;
    listenOffBtn.setBounds(bottomArea.removeFromLeft(rw).reduced(2));
    listenDetBtn.setBounds(bottomArea.removeFromLeft(rw).reduced(2));
    listenScBtn.setBounds(bottomArea.reduced(2));
}
} // namespace obelisk::rider
