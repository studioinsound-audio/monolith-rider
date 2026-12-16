#pragma once

#include "../PluginProcessor.h"
#include "obelisk_ui/ObeliskLookAndFeel.h"
#include "obelisk_ui/ObeliskTheme.h"
#include "state/Localization.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>

namespace obelisk::rider
{
/**
 * Compact Art Deco overlay drawer toggled by the "ADV" button.
 * Houses Range Min/Max, Idle Gain, Idle Mode (Return/Hold/Soft Gate),
 * Detector HP/LP filters, Sidechain Speed, and Listen (Off/Det/SC).
 */
class AdvancedDrawer : public juce::Component
{
public:
    explicit AdvancedDrawer(MonolithRiderAudioProcessor& proc);
    ~AdvancedDrawer() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void syncChoiceButtons();
    void applyLanguage(state::Language lang);

    std::function<void()> onCloseRequested;

private:
    juce::AudioProcessorValueTreeState& apvts;

    ui::ObeliskKnob rangeMaxKnob;
    ui::ObeliskKnob rangeMinKnob;
    ui::ObeliskKnob idleGainKnob;
    ui::ObeliskKnob detectorHpKnob;
    ui::ObeliskKnob detectorLpKnob;
    ui::ObeliskKnob scSpeedKnob;

    ui::ObeliskPillButton idleReturnBtn { "RETURN", ui::colors::DeepTeal };
    ui::ObeliskPillButton idleHoldBtn { "HOLD", ui::colors::DeepTeal };
    ui::ObeliskPillButton idleGateBtn { "SOFT GATE", ui::colors::DeepTeal };

    ui::ObeliskPillButton listenOffBtn { "LISTEN OFF", ui::colors::DeepTeal };
    ui::ObeliskPillButton listenDetBtn { "DETECTOR", ui::colors::RoyalGold };
    ui::ObeliskPillButton listenScBtn { "SIDECHAIN", ui::colors::RoyalGold };
    ui::ObeliskPillButton closeBtn { "X", ui::colors::RoyalGold };
    state::Language currentLanguage = state::Language::English;

    void setChoiceParam(const char* paramId, int idx);
};
} // namespace obelisk::rider
