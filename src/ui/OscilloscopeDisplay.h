#pragma once

#include "../PluginProcessor.h"
#include "../libs/obelisk_ui/ObeliskLookAndFeel.h"
#include "../libs/obelisk_ui/ObeliskTheme.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>

namespace obelisk::rider
{
/**
 * Recessed Art Deco oscilloscope display with scrolling waveform, emerald/copper
 * gain curves, OUT | DIFF toggle, continuous AUTO LEARN calibration button + live
 * MIN/MID/MAX feedback, and directly draggable TARGET / NOISE FLOOR guide lines.
 */
class OscilloscopeDisplay : public juce::Component
{
public:
    explicit OscilloscopeDisplay(MonolithRiderAudioProcessor& proc);

    void pushFrames(const dsp::ScopeFrame* frames, int count) noexcept;
    void tickVisuals() noexcept;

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

    ui::ObeliskPillButton autoLearnButton { "AUTO LEARN", ui::colors::RoyalGold };
    ui::ObeliskPillButton outModeButton { "OUT", ui::colors::DeepTeal };
    ui::ObeliskPillButton diffModeButton { "DIFF", ui::colors::DeepTeal };

    bool showDiffMode = false;
    float pulsePhase = 0.0f;

    static constexpr int kHistoryLen = 180;
    std::array<dsp::ScopeFrame, kHistoryLen> history {};
    int writePos = 0;

    DragTarget currentDrag = DragTarget::None;
    DragTarget hoveredLine = DragTarget::None;
    float dragStartDb = -21.0f;
    float dragStartY = 0.0f;
};
} // namespace obelisk::rider
