#pragma once

#include "ObeliskTheme.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

namespace obelisk::ui
{
class ObeliskLookAndFeel : public juce::LookAndFeel_V4
{
public:
    ObeliskLookAndFeel();

    void drawRotarySlider(juce::Graphics& g,
                          int x, int y, int width, int height,
                          float sliderPosProportional,
                          float rotaryStartAngle,
                          float rotaryEndAngle,
                          juce::Slider& slider) override;

    void drawButtonBackground(juce::Graphics& g,
                              juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override;

    void drawButtonText(juce::Graphics& g,
                        juce::TextButton& button,
                        bool shouldDrawButtonAsHighlighted,
                        bool shouldDrawButtonAsDown) override;

    juce::Font getTextButtonFont(juce::TextButton&, int buttonHeight) override;
    juce::Font getLabelFont(juce::Label&) override;
};

/**
 * Precision rotary knob with concentric vinyl-groove hardware look,
 * Shift+drag fine adjustment, Ctrl+click reset, and double-click exact numeric entry.
 */
class ObeliskKnob : public juce::Component
{
public:
    ObeliskKnob(const juce::String& labelText,
                juce::AudioProcessorValueTreeState& apvts,
                const juce::String& paramId,
                const juce::String& suffixText = {});

    ~ObeliskKnob() override;

    void resized() override;
    void paint(juce::Graphics& g) override;
    void mouseDoubleClick(const juce::MouseEvent& e) override;

    void setTooltipText(const juce::String& text) { slider.setTooltip(text); }
    void setLightSurface(bool isLight);
    juce::Slider& getSlider() noexcept { return slider; }

private:
    class PrecisionSlider : public juce::Slider
    {
    public:
        std::function<void()> onDoubleClickEdit;
        std::function<void()> onHoverChanged;

        void mouseDoubleClick(const juce::MouseEvent& e) override
        {
            if (e.mods.isCtrlDown() || e.mods.isCommandDown())
            {
                juce::Slider::mouseDoubleClick(e);
                return;
            }
            if (onDoubleClickEdit)
                onDoubleClickEdit();
        }

        void mouseDown(const juce::MouseEvent& e) override
        {
            if (e.mods.isCtrlDown() || e.mods.isCommandDown())
            {
                setValue(getDoubleClickReturnValue(), juce::sendNotificationSync);
                return;
            }
            juce::Slider::mouseDown(e);
        }

        void mouseEnter(const juce::MouseEvent& e) override
        {
            juce::Slider::mouseEnter(e);
            if (onHoverChanged)
                onHoverChanged();
        }

        void mouseExit(const juce::MouseEvent& e) override
        {
            juce::Slider::mouseExit(e);
            if (onHoverChanged)
                onHoverChanged();
        }
    };

    void openInlineEditor();
    void commitInlineEdit();
    void closeInlineEditor();

    PrecisionSlider slider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    std::unique_ptr<juce::TextEditor> inlineEditor;
    juce::String title;
    juce::String suffix;
    bool lightSurface = true;
};

/** Styled hardware pushbutton with customizable active accent color (Teal, Gold, Emerald, Crimson). */
class ObeliskPillButton : public juce::TextButton
{
public:
    explicit ObeliskPillButton(const juce::String& text, juce::Colour activeAccent = colors::DeepTeal);

    void setActiveAccent(juce::Colour c);
    juce::Colour getActiveAccent() const noexcept { return accent; }

private:
    juce::Colour accent;
};
} // namespace obelisk::ui
