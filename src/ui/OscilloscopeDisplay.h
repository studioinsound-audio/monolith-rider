#pragma once

#include "../PluginProcessor.h"
#include "obelisk_ui/ObeliskLookAndFeel.h"
#include "obelisk_ui/ObeliskTheme.h"
#include "state/Localization.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>

namespace obelisk::rider
{
/**
 * Minimalist light recessed oscilloscope display with scrolling amber waveform,
 * OUT | DIFF segmented toggle, external side-margin drag triangles, and directly
 * draggable TARGET (#F5B400) / ACTIVITY FLOOR (#D96B43) guide lines.
 */
class OscilloscopeDisplay : public juce::Component
{
public:
    explicit OscilloscopeDisplay(MonolithRiderAudioProcessor& proc);

    void pushFrames(const dsp::ScopeFrame* frames, int count) noexcept;
    void tickVisuals() noexcept;
    void applyLanguage(state::Language lang);

    void paint(juce::Graphics& g) override;
    void resized() override;

    void mouseMove(const juce::MouseEvent& e) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;

private:
    enum class DragTarget
    {
        None,
        TargetLine,
        NoiseFloorLine
    };

    juce::Rectangle<float> getScreenBounds() const noexcept;
    float dbToScreenY(float db) const noexcept;
    float screenYToDb(float y) const noexcept;

    MonolithRiderAudioProcessor& processor;
    juce::AudioProcessorValueTreeState& apvts;

    ui::ObeliskPillButton outModeButton { "OUT", ui::colors::BrandAmber };
    ui::ObeliskPillButton diffModeButton { "DIFF", ui::colors::BrandAmber };

    bool showDiffMode = false;
    float pulsePhase = 0.0f;

    static constexpr int kHistoryLen = 180;
    std::array<dsp::ScopeFrame, kHistoryLen> history {};
    int writePos = 0;

    DragTarget currentDrag = DragTarget::None;
    DragTarget hoveredLine = DragTarget::None;
    float dragStartDb = -18.0f;
    float dragStartY = 0.0f;
};
} // namespace obelisk::rider
