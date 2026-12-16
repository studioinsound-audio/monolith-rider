#include "AdvancedDrawer.h"
#include <cmath>

namespace obelisk::rider
{
AdvancedDrawer::AdvancedDrawer(MonolithRiderAudioProcessor& proc)
    : apvts(proc.getAPVTS()),
      rangeMaxKnob("RANGE MAX", apvts, state::params::rangeMaxDb, "dB"),
      rangeMinKnob("RANGE MIN", apvts, state::params::rangeMinDb, "dB"),
      idleGainKnob("PAUSE GAIN", apvts, state::params::idleGainDb, "dB"),
      detectorHpKnob("DET HP", apvts, state::params::detectorHpHz, "Hz"),
      detectorLpKnob("DET LP", apvts, state::params::detectorLpHz, "Hz"),
      scSpeedKnob("SC SPEED", apvts, state::params::sidechainSpeed, "%")
{
    for (auto* k : { &rangeMaxKnob, &rangeMinKnob, &idleGainKnob, &detectorHpKnob, &detectorLpKnob, &scSpeedKnob })
    {
        k->setLightSurface(true);
        addAndMakeVisible(*k);
    }

    idleReturnBtn.onClick = [this] { setChoiceParam(state::params::idleMode, 0); };
    idleHoldBtn.onClick   = [this] { setChoiceParam(state::params::idleMode, 1); };
    idleGateBtn.onClick   = [this] { setChoiceParam(state::params::idleMode, 2); };

    listenOffBtn.onClick  = [this] { setChoiceParam(state::params::listenMode, 0); };
    listenDetBtn.onClick  = [this] { setChoiceParam(state::params::listenMode, 1); };
    listenScBtn.onClick   = [this] { setChoiceParam(state::params::listenMode, 2); };

    closeBtn.onClick = [this]
    {
        if (onCloseRequested)
            onCloseRequested();
    };

    idleReturnBtn.setSegmentEdge(ui::ObeliskPillButton::SegmentEdge::Left);
    idleHoldBtn.setSegmentEdge(ui::ObeliskPillButton::SegmentEdge::Middle);
    idleGateBtn.setSegmentEdge(ui::ObeliskPillButton::SegmentEdge::Right);

    listenOffBtn.setSegmentEdge(ui::ObeliskPillButton::SegmentEdge::Left);
    listenDetBtn.setSegmentEdge(ui::ObeliskPillButton::SegmentEdge::Middle);
    listenScBtn.setSegmentEdge(ui::ObeliskPillButton::SegmentEdge::Right);

    idleReturnBtn.setActiveAccent(ui::colors::BrandAmber);
    idleHoldBtn.setActiveAccent(ui::colors::BrandAmber);
    idleGateBtn.setActiveAccent(ui::colors::FloorTerracotta);
    listenOffBtn.setActiveAccent(ui::colors::BrandAmber);
    listenDetBtn.setActiveAccent(ui::colors::TechPetrol);
    listenScBtn.setActiveAccent(ui::colors::TechPetrol);

    for (auto* b : { &idleReturnBtn, &idleHoldBtn, &idleGateBtn, &listenOffBtn, &listenDetBtn, &listenScBtn, &closeBtn })
        addAndMakeVisible(*b);

    applyLanguage(state::Language::English);
    syncChoiceButtons();
}

AdvancedDrawer::~AdvancedDrawer() = default;

void AdvancedDrawer::applyLanguage(state::Language lang)
{
    using state::TextId;
    currentLanguage = lang;

    rangeMaxKnob.setTooltipText(state::getText(TextId::TooltipRangeMax, lang));
    rangeMinKnob.setTooltipText(state::getText(TextId::TooltipRangeMin, lang));
    idleGainKnob.setTooltipText(state::getText(TextId::TooltipPauseGain, lang));
    detectorHpKnob.setTooltipText(state::getText(TextId::TooltipDetectorHp, lang));
    detectorLpKnob.setTooltipText(state::getText(TextId::TooltipDetectorLp, lang));
    scSpeedKnob.setTooltipText(state::getText(TextId::TooltipSidechainSpeed, lang));

    idleReturnBtn.setTooltip(state::getText(TextId::TooltipIdleReturn, lang));
    idleHoldBtn.setTooltip(state::getText(TextId::TooltipIdleHold, lang));
    idleGateBtn.setTooltip(state::getText(TextId::TooltipIdleGate, lang));
    listenOffBtn.setTooltip(state::getText(TextId::TooltipListenOff, lang));
    listenDetBtn.setTooltip(state::getText(TextId::TooltipListenDet, lang));
    listenScBtn.setTooltip(state::getText(TextId::TooltipListenSc, lang));
    closeBtn.setTooltip(state::getText(TextId::TooltipCloseAdv, lang));

    repaint();
}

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
    const auto b = getLocalBounds().toFloat().reduced(4.0f);
    ui::drawElevatedCard(g, b, 10.0f, ui::colors::ChassisBase);

    // Solar Amber top accent bar
    g.setColour(ui::colors::BrandAmber);
    g.fillRoundedRectangle(b.getX(), b.getY(), b.getWidth(), 4.5f, 3.0f);

    const bool useCjk = state::isCjkLanguage(currentLanguage);
    const juce::Font titleFont = useCjk
                                     ? juce::Font(juce::FontOptions(13.0f, juce::Font::bold))
                                     : ui::BrandFonts::instance().displayBold(13.0f);
    const juce::Font subFont = useCjk
                                   ? juce::Font(juce::FontOptions(9.5f, juce::Font::bold))
                                   : ui::BrandFonts::instance().labelSemiBold(9.5f);

    g.setColour(ui::colors::TextPrimary);
    g.setFont(titleFont);
    g.drawText(state::getText(state::TextId::AdvHeadingTitle, currentLanguage),
               juce::Rectangle<float>(b.getX() + 14.0f, b.getY() + 10.0f, b.getWidth() - 54.0f, 18.0f),
               juce::Justification::centredLeft, false);

    g.setColour(ui::colors::TextSecondary);
    g.setFont(subFont);
    g.drawText(state::getText(state::TextId::AdvHeadingPause, currentLanguage),
               juce::Rectangle<float>(b.getX() + 14.0f, b.getBottom() - 62.0f, 220.0f, 14.0f),
               juce::Justification::centredLeft, false);
    g.drawText(state::getText(state::TextId::AdvHeadingListen, currentLanguage),
               juce::Rectangle<float>(b.getCentreX() + 8.0f, b.getBottom() - 62.0f, b.getWidth() * 0.45f, 14.0f),
               juce::Justification::centredLeft, false);
}

void AdvancedDrawer::resized()
{
    closeBtn.setBounds(getWidth() - 38, 12, 24, 20);

    auto area = getLocalBounds().reduced(16, 12);
    area.removeFromTop(24);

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
    idleReturnBtn.setBounds(leftBtns.removeFromLeft(lw));
    idleHoldBtn.setBounds(leftBtns.removeFromLeft(lw));
    idleGateBtn.setBounds(leftBtns);

    bottomArea.removeFromLeft(16);
    const int rw = bottomArea.getWidth() / 3;
    listenOffBtn.setBounds(bottomArea.removeFromLeft(rw));
    listenDetBtn.setBounds(bottomArea.removeFromLeft(rw));
    listenScBtn.setBounds(bottomArea);
}
} // namespace obelisk::rider
