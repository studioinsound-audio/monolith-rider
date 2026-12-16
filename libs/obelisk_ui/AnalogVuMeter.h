#pragma once

#include "ObeliskTheme.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace obelisk::ui
{
/**
 * Gracefully arched Art Deco analog VU meter with backlit Warm Ivory face,
 * crimson overload arc (0..+3 dB), needle ballistics & cast shadow, and glass sheen.
 */
class AnalogVuMeter : public juce::Component
{
public:
    explicit AnalogVuMeter(juce::String meterLabel);

    void setTargetDb(float newDb) noexcept;
    void tickPhysics() noexcept;
    void paint(juce::Graphics& g) override;

private:
    juce::String label;
    float targetDb = -24.0f;
    float displayedDb = -24.0f;

    static float dbToNormalized(float db) noexcept;
};
} // namespace obelisk::ui
