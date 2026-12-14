#include "ObeliskLookAndFeel.h"
#include <cmath>

namespace obelisk::ui
{
ObeliskLookAndFeel::ObeliskLookAndFeel()
{
    setColour(juce::TextButton::buttonColourId, colors::ObsidianPanel);
    setColour(juce::TextButton::buttonOnColourId, colors::DeepTeal);
    setColour(juce::TextButton::textColourOffId, colors::WarmIvory.withAlpha(0.72f));
    setColour(juce::TextButton::textColourOnId, colors::WarmIvory);
    setColour(juce::PopupMenu::backgroundColourId, colors::ObsidianPanel);
    setColour(juce::PopupMenu::textColourId, colors::WarmIvory);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, colors::DeepTeal);
    setColour(juce::PopupMenu::highlightedTextColourId, colors::RoyalGoldBright);
    setColour(juce::TooltipWindow::backgroundColourId, colors::ObsidianPanel);
    setColour(juce::TooltipWindow::textColourId, colors::WarmIvory);
    setColour(juce::TooltipWindow::outlineColourId, colors::RoyalGold);
}

void ObeliskLookAndFeel::drawRotarySlider(juce::Graphics& g,
                                          int x, int y, int width, int height,
                                          float sliderPosProportional,
                                          float rotaryStartAngle,
                                          float rotaryEndAngle,
                                          juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                               static_cast<float>(width), static_cast<float>(height)).reduced(3.0f);
    const float radius = std::min(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    // Subtle radial scale ticks around the outside
    const int numTicks = 13;
    for (int i = 0; i < numTicks; ++i)
    {
        const float t = static_cast<float>(i) / static_cast<float>(numTicks - 1);
        const float a = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
        const bool isMajor = (i == 0 || i == numTicks / 2 || i == numTicks - 1);
        const float rOuter = radius;
        const float rInner = radius - (isMajor ? 4.5f : 2.8f);
        const float sinA = std::sin(a);
        const float cosA = -std::cos(a);

        g.setColour(t <= sliderPosProportional ? colors::RoyalGold : colors::WarmIvory.withAlpha(0.32f));
        g.drawLine(centre.x + sinA * rInner, centre.y + cosA * rInner,
                   centre.x + sinA * rOuter, centre.y + cosA * rOuter,
                   isMajor ? 1.3f : 0.9f);
    }

    const float bodyR = radius - 6.0f;
    if (bodyR <= 4.0f)
        return;

    // Outer recessed drop shadow
    g.setColour(juce::Colours::black.withAlpha(0.65f));
    g.fillEllipse(centre.x - bodyR + 1.0f, centre.y - bodyR + 2.2f, bodyR * 2.0f, bodyR * 2.0f);

    // Brass outer chamfer ring
    juce::ColourGradient goldRingGrad(colors::RoyalGoldBright, centre.x - bodyR, centre.y - bodyR,
                                      colors::RoyalGoldDim, centre.x + bodyR, centre.y + bodyR, false);
    g.setGradientFill(goldRingGrad);
    g.fillEllipse(centre.x - bodyR, centre.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);

    // Knurled dark obsidian collar
    const float capR = bodyR * 0.85f;
    juce::ColourGradient capGrad(juce::Colour(0xff232323), centre.x - capR * 0.6f, centre.y - capR * 0.6f,
                                 colors::ObsidianRecess, centre.x + capR * 0.7f, centre.y + capR * 0.7f, false);
    g.setGradientFill(capGrad);
    g.fillEllipse(centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f);

    // Concentric vinyl-groove metallic sheen rings
    for (float ratio : { 0.74f, 0.58f, 0.42f })
    {
        const float r = capR * ratio;
        g.setColour(colors::RoyalGold.withAlpha(0.14f));
        g.drawEllipse(centre.x - r, centre.y - r, r * 2.0f, r * 2.0f, 0.75f);
    }

    // Fine gold inner ring
    g.setColour(colors::RoyalGold.withAlpha(slider.isMouseOverOrDragging() ? 0.95f : 0.65f));
    g.drawEllipse(centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f, 1.0f);

    // Pointer indicator line
    const float pSin = std::sin(angle);
    const float pCos = -std::cos(angle);
    g.setColour(colors::RoyalGoldBright);
    g.drawLine(centre.x + pSin * (capR * 0.25f), centre.y + pCos * (capR * 0.25f),
               centre.x + pSin * (capR * 0.92f), centre.y + pCos * (capR * 0.92f),
               2.1f);
}

void ObeliskLookAndFeel::drawButtonBackground(juce::Graphics& g,
                                              juce::Button& button,
                                              const juce::Colour& /*backgroundColour*/,
                                              bool shouldDrawButtonAsHighlighted,
                                              bool shouldDrawButtonAsDown)
{
    const auto bounds = button.getLocalBounds().toFloat().reduced(0.75f);
    const bool isOn = button.getToggleState();

    juce::Colour accent = colors::DeepTeal;
    if (auto* pill = dynamic_cast<ObeliskPillButton*>(&button))
        accent = pill->getActiveAccent();

    juce::Colour fill = isOn ? accent : colors::ObsidianPanel;
    if (shouldDrawButtonAsDown)
        fill = fill.brighter(0.14f);
    else if (shouldDrawButtonAsHighlighted)
        fill = fill.brighter(0.08f);

    g.setColour(fill);
    g.fillRoundedRectangle(bounds, 3.0f);

    const juce::Colour borderCol = isOn
                                       ? (accent == colors::RoyalGold ? colors::RoyalGoldBright : colors::RoyalGold.withAlpha(0.92f))
                                       : colors::RoyalGoldDim.withAlpha(shouldDrawButtonAsHighlighted ? 0.85f : 0.50f);
    g.setColour(borderCol);
    g.drawRoundedRectangle(bounds, 3.0f, isOn ? 1.25f : 0.9f);

    if (isOn)
    {
        // Subtle top bevel highlight
        g.setColour(colors::WarmIvory.withAlpha(0.14f));
        g.drawLine(bounds.getX() + 3.0f, bounds.getY() + 1.5f,
                   bounds.getRight() - 3.0f, bounds.getY() + 1.5f, 1.0f);
    }
}

void ObeliskLookAndFeel::drawButtonText(juce::Graphics& g,
                                        juce::TextButton& button,
                                        bool shouldDrawButtonAsHighlighted,
                                        bool /*shouldDrawButtonAsDown*/)
{
    const bool isOn = button.getToggleState();
    juce::Colour accent = colors::DeepTeal;
    if (auto* pill = dynamic_cast<ObeliskPillButton*>(&button))
        accent = pill->getActiveAccent();

    juce::Colour textCol = colors::WarmIvory.withAlpha(shouldDrawButtonAsHighlighted ? 0.92f : 0.72f);
    if (isOn)
        textCol = (accent == colors::RoyalGold) ? colors::Obsidian : colors::WarmIvory;

    g.setColour(textCol);
    g.setFont(getTextButtonFont(button, button.getHeight()));
    g.drawFittedText(button.getButtonText(),
                     button.getLocalBounds().reduced(4, 1),
                     juce::Justification::centred, 1);
}

juce::Font ObeliskLookAndFeel::getTextButtonFont(juce::TextButton&, int buttonHeight)
{
    const float h = std::clamp(static_cast<float>(buttonHeight) * 0.56f, 9.5f, 13.0f);
    return BrandFonts::instance().uiSemiBold(h);
}

juce::Font ObeliskLookAndFeel::getLabelFont(juce::Label& l)
{
    const float h = std::clamp(static_cast<float>(l.getHeight()) * 0.72f, 10.0f, 14.0f);
    return BrandFonts::instance().uiSemiBold(h);
}

ObeliskKnob::ObeliskKnob(const juce::String& labelText,
                         juce::AudioProcessorValueTreeState& apvts,
                         const juce::String& paramId,
                         const juce::String& suffixText)
    : title(labelText), suffix(suffixText)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    slider.setVelocityBasedMode(false);
    slider.setMouseDragSensitivity(160);
    slider.setSliderSnapsToMousePosition(false);

    if (auto* p = apvts.getParameter(paramId))
    {
        const float defPlain = p->convertFrom0to1(p->getDefaultValue());
        slider.setDoubleClickReturnValue(false, defPlain);
    }

    slider.onDoubleClickEdit = [this] { openInlineEditor(); };
    slider.onValueChange = [this] { repaint(); };
    slider.onHoverChanged = [this] { repaint(); };
    addAndMakeVisible(slider);

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, paramId, slider);
}

ObeliskKnob::~ObeliskKnob()
{
    attachment.reset();
}

void ObeliskKnob::resized()
{
    auto area = getLocalBounds();
    area.removeFromBottom(16);
    slider.setBounds(area.reduced(2, 1));
    if (inlineEditor != nullptr)
        inlineEditor->setBounds(getLocalBounds().removeFromBottom(18).reduced(4, 0));
}

void ObeliskKnob::paint(juce::Graphics& g)
{
    auto labelArea = getLocalBounds().removeFromBottom(16).toFloat();
    const bool showVal = slider.isMouseOverOrDragging();

    if (showVal)
    {
        juce::String valStr;
        const double v = slider.getValue();
        if (suffix == "Hz")
        {
            if (v >= 1000.0)
                valStr = juce::String(v * 0.001, 2) + " kHz";
            else
                valStr = juce::String(juce::roundToInt(v)) + " Hz";
        }
        else if (suffix == "%")
        {
            valStr = juce::String(juce::roundToInt(v)) + "%";
        }
        else
        {
            valStr = (v > 0.05 ? "+" : "") + juce::String(v, 1) + " dB";
        }

        g.setColour(colors::RoyalGoldBright);
        g.setFont(BrandFonts::instance().uiSemiBold(10.5f));
        g.drawFittedText(valStr, labelArea.toNearestInt(), juce::Justification::centred, 1);
    }
    else
    {
        g.setColour(colors::WarmIvory.withAlpha(0.88f));
        g.setFont(BrandFonts::instance().uiSemiBold(10.0f));
        g.drawFittedText(title, labelArea.toNearestInt(), juce::Justification::centred, 1);
    }
}

void ObeliskKnob::mouseDoubleClick(const juce::MouseEvent& e)
{
    if (!e.mods.isCtrlDown() && !e.mods.isCommandDown())
        openInlineEditor();
}

void ObeliskKnob::openInlineEditor()
{
    if (inlineEditor != nullptr)
        return;

    inlineEditor = std::make_unique<juce::TextEditor>();
    inlineEditor->setColour(juce::TextEditor::backgroundColourId, colors::ObsidianRecess);
    inlineEditor->setColour(juce::TextEditor::textColourId, colors::RoyalGoldBright);
    inlineEditor->setColour(juce::TextEditor::outlineColourId, colors::RoyalGold);
    inlineEditor->setColour(juce::TextEditor::focusedOutlineColourId, colors::RoyalGoldBright);
    inlineEditor->setJustification(juce::Justification::centred);
    inlineEditor->setFont(BrandFonts::instance().uiSemiBold(11.0f));
    inlineEditor->setText(juce::String(slider.getValue(), 1), false);
    inlineEditor->selectAll();
    inlineEditor->setBounds(getLocalBounds().removeFromBottom(18).reduced(2, 0));

    inlineEditor->onReturnKey = [this] { commitInlineEdit(); };
    inlineEditor->onEscapeKey = [this] { closeInlineEditor(); };
    inlineEditor->onFocusLost = [this] { commitInlineEdit(); };

    addAndMakeVisible(*inlineEditor);
    inlineEditor->grabKeyboardFocus();
}

void ObeliskKnob::commitInlineEdit()
{
    if (inlineEditor == nullptr)
        return;

    const juce::String txt = inlineEditor->getText().trim().upToFirstOccurrenceOf(" ", false, false);
    if (txt.isNotEmpty())
    {
        const double parsed = txt.getDoubleValue();
        slider.setValue(std::clamp(parsed, slider.getMinimum(), slider.getMaximum()), juce::sendNotificationSync);
    }
    closeInlineEditor();
}

void ObeliskKnob::closeInlineEditor()
{
    if (inlineEditor != nullptr)
    {
        removeChildComponent(inlineEditor.get());
        inlineEditor.reset();
        repaint();
    }
}

ObeliskPillButton::ObeliskPillButton(const juce::String& text, juce::Colour activeAccent)
    : juce::TextButton(text), accent(activeAccent)
{
}

void ObeliskPillButton::setActiveAccent(juce::Colour c)
{
    accent = c;
    repaint();
}
} // namespace obelisk::ui
