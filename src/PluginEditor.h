#pragma once

#include "PluginProcessor.h"
#include "../libs/obelisk_ui/AnalogVuMeter.h"
#include "../libs/obelisk_ui/ConsoleFader.h"
#include "../libs/obelisk_ui/ObeliskLookAndFeel.h"
#include "../libs/obelisk_ui/ObeliskTheme.h"
#include "ui/AdvancedDrawer.h"
#include "ui/OscilloscopeDisplay.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace obelisk::rider
{
class MonolithRiderAudioProcessorEditor : public juce::AudioProcessorEditor,
                                          private juce::Timer
{
public:
    explicit MonolithRiderAudioProcessorEditor(MonolithRiderAudioProcessor& processor);
    ~MonolithRiderAudioProcessorEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& e) override;

private:
    void timerCallback() override;
    void syncUiFromProcessorState();
    void setChoiceParameter(const char* paramId, int index);
    void openPresetMenu();
    void applyTooltipPreference();

    MonolithRiderAudioProcessor& processor;
    juce::AudioProcessorValueTreeState& apvts;

    ui::ObeliskLookAndFeel lookAndFeel;
    juce::Image agedFaceplate;
    std::unique_ptr<juce::Drawable> brandLogoDrawable;

    // Top Header Controls
    ui::ObeliskPillButton prevPresetBtn { "<", ui::colors::DeepTeal };
    ui::ObeliskPillButton presetNameBtn { "LEAD VOCAL - STUDIO", ui::colors::DeepTeal };
    ui::ObeliskPillButton nextPresetBtn { ">", ui::colors::DeepTeal };
    ui::ObeliskPillButton slotABtn { "A", ui::colors::DeepTeal };
    ui::ObeliskPillButton slotBBtn { "B", ui::colors::DeepTeal };

    ui::ObeliskPillButton liveModeBtn { "LIVE 0ms", ui::colors::DeepTeal };
    ui::ObeliskPillButton studioModeBtn { "STUDIO", ui::colors::DeepTeal };
    ui::ObeliskPillButton tooltipToggleBtn { "?", ui::colors::DeepTeal };
    ui::ObeliskPillButton advDrawerBtn { "ADV", ui::colors::RoyalGold };

    // Twin Arched VUs & Oscilloscope
    ui::AnalogVuMeter inputVu { "INPUT" };
    ui::AnalogVuMeter outputVu { "OUTPUT" };
    OscilloscopeDisplay oscilloscope;

    // Right Hero Motorized Fader
    ui::ConsoleFader riderFader;

    // Lower 7-Knob Bank
    ui::ObeliskKnob targetKnob;
    ui::ObeliskKnob noiseKnob;
    ui::ObeliskKnob speedKnob;
    ui::ObeliskKnob mixKnob;
    ui::ObeliskKnob perceptualKnob;
    ui::ObeliskKnob sidechainKnob;
    ui::ObeliskKnob outputKnob;

    // Bottom Footer Controls
    ui::ObeliskPillButton autoOffBtn { "OFF", ui::colors::DeepTeal };
    ui::ObeliskPillButton autoWriteBtn { "WRITE", ui::colors::AlertCrimson };
    ui::ObeliskPillButton autoReadBtn { "READ", ui::colors::DeepTeal };

    ui::ObeliskPillButton dirBothBtn { "BOTH", ui::colors::RoyalGold };
    ui::ObeliskPillButton dirBoostBtn { "BOOST", ui::colors::ImperialEmerald };
    ui::ObeliskPillButton dirCutBtn { "CUT", ui::colors::CutCopper };

    ui::ObeliskPillButton scFollowBtn { "FOLLOW", ui::colors::DeepTeal };
    ui::ObeliskPillButton scDuckBtn { "DUCK", ui::colors::CutCopper };

    // Advanced Overlay Drawer
    AdvancedDrawer advancedDrawer;
    bool drawerOpen = false;

    // Cached visual LED states
    bool rideLedOn = false;
    bool clipLedOn = false;
    float scLedGlow = 0.0f;
    juce::Rectangle<float> clipLedBounds;
    juce::Rectangle<float> rideLedBounds;
    juce::Rectangle<float> idleLedBounds;
    juce::Rectangle<float> scLedBounds;

    std::unique_ptr<juce::TooltipWindow> tooltipWindow;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MonolithRiderAudioProcessorEditor)
};
} // namespace obelisk::rider
