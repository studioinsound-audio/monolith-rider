#pragma once

#include "PluginProcessor.h"
#include "obelisk_ui/AnalogVuMeter.h"
#include "obelisk_ui/ConsoleFader.h"
#include "obelisk_ui/ObeliskLookAndFeel.h"
#include "obelisk_ui/ObeliskTheme.h"
#include "state/Localization.h"
#include "ui/AdvancedDrawer.h"
#include "ui/OscilloscopeDisplay.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>

namespace obelisk::rider
{
class MonolithRiderAudioProcessorEditor : public juce::AudioProcessorEditor,
                                          private juce::Timer
{
public:
    explicit MonolithRiderAudioProcessorEditor(MonolithRiderAudioProcessor& processor);
    ~MonolithRiderAudioProcessorEditor() override;

    void resized() override;
    void applyLanguage(state::Language lang, bool persistGlobal = false);

private:
    class ContentCanvas : public juce::Component
    {
    public:
        explicit ContentCanvas(MonolithRiderAudioProcessorEditor& o) : owner(o) {}
        void paint(juce::Graphics& g) override { owner.paintCanvas(g); }
        void mouseDown(const juce::MouseEvent& e) override { owner.mouseDownCanvas(e); }

    private:
        MonolithRiderAudioProcessorEditor& owner;
    };

    void paintCanvas(juce::Graphics& g);
    void mouseDownCanvas(const juce::MouseEvent& e);
    void layoutFixedCanvas();

    void timerCallback() override;
    void syncUiFromProcessorState();
    void setChoiceParameter(const char* paramId, int index);
    void openPresetMenu();
    void openSettingsMenu(juce::Component* anchor = nullptr);
    state::SystemInfoContext makeSystemInfoContext() const;
    void applyTooltipPreference();

    MonolithRiderAudioProcessor& processor;
    juce::AudioProcessorValueTreeState& apvts;

    ui::ObeliskLookAndFeel lookAndFeel;
    std::unique_ptr<juce::Drawable> brandLogoDrawable;

    // Fixed 1040x585 virtual canvas scaled proportionally via AffineTransform
    ContentCanvas content { *this };

    // Top Header Controls (inside #F5B400 Amber Solar bar)
    ui::ObeliskPillButton prevPresetBtn { "<", ui::colors::BrandAmberBright };
    ui::ObeliskPillButton presetNameBtn { "LEAD VOCAL - STUDIO", ui::colors::BrandAmberBright };
    ui::ObeliskPillButton nextPresetBtn { ">", ui::colors::BrandAmberBright };
    ui::ObeliskPillButton slotABtn { "A", ui::colors::BrandAmberBright };
    ui::ObeliskPillButton slotBBtn { "B", ui::colors::BrandAmberBright };

    ui::ObeliskPillButton autoLearnBtn { "AUTO LEARN", ui::colors::BrandAmber };

    ui::ObeliskPillButton liveModeBtn { "LIVE 0ms", ui::colors::BrandAmberBright };
    ui::ObeliskPillButton studioModeBtn { "STUDIO", ui::colors::BrandAmberBright };
    ui::ObeliskPillButton tooltipToggleBtn { "?", ui::colors::BrandAmberBright };
    ui::ObeliskPillButton settingsMenuBtn { "", ui::colors::BrandAmberBright };
    ui::ObeliskPillButton advDrawerBtn { "ADV", ui::colors::BrandAmberBright };

    // Twin VUs & Light Oscilloscope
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
    ui::ObeliskPillButton autoOffBtn { "OFF", ui::colors::ModuleSurface };
    ui::ObeliskPillButton autoWriteBtn { "WRITE", ui::colors::ClipRed };
    ui::ObeliskPillButton autoReadBtn { "READ", ui::colors::BrandAmber };

    ui::ObeliskPillButton dirBothBtn { "BOTH", ui::colors::BrandAmber };
    ui::ObeliskPillButton dirBoostBtn { "BOOST", ui::colors::BrandAmber };
    ui::ObeliskPillButton dirCutBtn { "CUT", ui::colors::FloorTerracotta };

    ui::ObeliskPillButton scFollowBtn { "FOLLOW", ui::colors::BrandAmber };
    ui::ObeliskPillButton scDuckBtn { "DUCK", ui::colors::FloorTerracotta };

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
    juce::Rectangle<float> footerLogoBounds;

    state::Language activeLanguage = state::Language::English;
    std::unique_ptr<juce::TooltipWindow> tooltipWindow;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MonolithRiderAudioProcessorEditor)
};
} // namespace obelisk::rider
