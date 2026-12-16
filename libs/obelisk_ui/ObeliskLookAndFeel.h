#pragma once

#include "ObeliskTheme.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include <memory>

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
    juce::Font getPopupMenuFont() override;

    void setPreferSystemUiFont(bool useSystemFont) noexcept { preferSystemUiFont = useSystemFont; }
    bool isPreferSystemUiFont() const noexcept { return preferSystemUiFont; }

private:
    bool preferSystemUiFont = false;
};

/**
 * Minimalist rotary knob with Solar Amber progress arc, soft tactile matte body,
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

/** Styled minimalist hardware pushbutton with segmented edge & theme variant support. */
class ObeliskPillButton : public juce::TextButton
{
public:
    enum class ButtonStyle
    {
        StandardLight,
        HeaderAmber,
        DarkAutoLearn
    };

    enum class SegmentEdge
    {
        Standalone,
        Left,
        Middle,
        Right
    };

    explicit ObeliskPillButton(const juce::String& text, juce::Colour activeAccent = colors::BrandAmber);

    void setActiveAccent(juce::Colour c);
    juce::Colour getActiveAccent() const noexcept { return accent; }

    void setButtonStyle(ButtonStyle s);
    ButtonStyle getButtonStyle() const noexcept { return buttonStyle; }

    void setSegmentEdge(SegmentEdge e);
    SegmentEdge getSegmentEdge() const noexcept { return segmentEdge; }

private:
    juce::Colour accent;
    ButtonStyle buttonStyle = ButtonStyle::StandardLight;
    SegmentEdge segmentEdge = SegmentEdge::Standalone;
};
} // namespace obelisk::ui
