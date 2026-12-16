#pragma once

#include "ObeliskTheme.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>

namespace obelisk::ui
{
/**
 * Motorized analog console fader (+12 to -12 dB) with stepped Art Deco gold framing,
 * MAX/MIN range limit brackets, IDLE marker, live emerald/copper track glow,
 * digital dB readout (double-click to type), and touch-override callback.
 */
class ConsoleFader : public juce::Component,
                     public juce::SettableTooltipClient
{
public:
    ConsoleFader();

    void setDisplayGainDb(float gainDb) noexcept;
    void setRangeLimits(float minDb, float maxDb, float idleDb) noexcept;

    std::function<void(bool touched, float manualGainDb)> onManualTouch;
    std::function<void(float typedGainDb)> onManualValueEntered;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseDoubleClick(const juce::MouseEvent& e) override;

private:
    juce::Rectangle<float> getTrackBounds() const noexcept;
    juce::Rectangle<float> getReadoutBounds() const noexcept;
    float dbToY(float db) const noexcept;
    float yToDb(float y) const noexcept;

    void openReadoutEditor();
    void commitReadoutEditor();
    void closeReadoutEditor();

    float currentGainDb = 0.0f;
    float rangeMinDb = -6.0f;
    float rangeMaxDb = 6.0f;
    float idleGainDb = 0.0f;
    bool draggingCap = false;

    std::unique_ptr<juce::TextEditor> readoutEditor;
};
} // namespace obelisk::ui
