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
    const bool lightSurface = static_cast<bool>(slider.getProperties().getWithDefault("lightSurface", true));
    const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                               static_cast<float>(width), static_cast<float>(height)).reduced(2.5f, 2.0f);
    const float radius = std::min(bounds.getWidth(), bounds.getHeight()) * 0.5f - 1.5f;
    if (radius <= 10.0f)
        return;

    const auto centre = bounds.getCentre();
    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    // 1. Crisp 11 radial scale ticks outside the machined brass bezel (exact mockup match)
    constexpr int numTicks = 11;
    for (int i = 0; i < numTicks; ++i)
    {
        const float t = static_cast<float>(i) / static_cast<float>(numTicks - 1);
        const float a = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
        const float rOuter = radius;
        const float rInner = radius - 4.4f;
        const float sinA = std::sin(a);
        const float cosA = -std::cos(a);

        const juce::Colour tickCol = (t <= sliderPosProportional + 0.001f)
                                         ? (lightSurface ? juce::Colour(0xff1A534F) : colors::RoyalGoldBright)
                                         : (lightSurface ? colors::Obsidian.withAlpha(0.82f)
                                                         : colors::WarmIvory.withAlpha(0.45f));

        g.setColour(tickCol);
        g.drawLine(centre.x + sinA * rInner, centre.y + cosA * rInner,
                   centre.x + sinA * rOuter, centre.y + cosA * rOuter,
                   1.55f);
    }

    const float bodyR = radius - 7.0f;
    if (bodyR <= 6.0f)
        return;

    // 2. Soft 3-layer 2D cast drop shadow downward-right onto faceplate
    const float shadowMul = lightSurface ? 1.0f : 1.35f;
    g.setColour(juce::Colours::black.withAlpha(0.08f * shadowMul));
    g.fillEllipse(centre.x - bodyR + 3.6f, centre.y - bodyR + 5.0f, bodyR * 2.0f, bodyR * 2.0f);
    g.setColour(juce::Colours::black.withAlpha(0.16f * shadowMul));
    g.fillEllipse(centre.x - bodyR + 2.2f, centre.y - bodyR + 3.2f, bodyR * 2.0f, bodyR * 2.0f);
    g.setColour(juce::Colours::black.withAlpha(0.28f * shadowMul));
    g.fillEllipse(centre.x - bodyR + 1.0f, centre.y - bodyR + 1.7f, bodyR * 2.0f, bodyR * 2.0f);

    // 3. Outer Layer: Smooth Machined Antique Brass Ring (clean beveled perimeter, no spiky outer teeth)
    {
        juce::ColourGradient outerBrass(juce::Colour(0xffF5E29B), centre.x - bodyR, centre.y - bodyR,
                                        juce::Colour(0xff6B5114), centre.x + bodyR, centre.y + bodyR, false);
        outerBrass.addColour(0.45, juce::Colour(0xffB59130));
        g.setGradientFill(outerBrass);
        g.fillEllipse(centre.x - bodyR, centre.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);

        g.setColour(juce::Colour(0xff523E12).withAlpha(0.88f));
        g.drawEllipse(centre.x - bodyR, centre.y - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.0f);
    }

    // 4. Second Layer: Recessed Glossy Obsidian Fluted Collar nested INSIDE the smooth brass ring
    const float collarR = bodyR * 0.87f;
    {
        juce::Graphics::ScopedSaveState clipCollar(g);
        juce::Path collarClip;
        collarClip.addEllipse(centre.x - collarR, centre.y - collarR, collarR * 2.0f, collarR * 2.0f);
        g.reduceClipRegion(collarClip);

        g.setColour(juce::Colour(0xff101010));
        g.fillEllipse(centre.x - collarR, centre.y - collarR, collarR * 2.0f, collarR * 2.0f);

        // 18 subtle carved internal flutes/scallops rotating smoothly with knob angle
        constexpr int numFlutes = 18;
        const float stepA = juce::MathConstants<float>::twoPi / static_cast<float>(numFlutes);
        const float lightAng = -2.35f;
        const float fluteInner = bodyR * 0.65f;

        for (int f = 0; f < numFlutes; ++f)
        {
            const float aMid = angle + static_cast<float>(f) * stepA;
            const float a0 = aMid - stepA * 0.38f;
            const float a1 = aMid + stepA * 0.38f;
            const float lit = 0.5f + 0.5f * std::cos(aMid - lightAng);

            juce::Path scallop;
            scallop.startNewSubPath(centre.x + std::sin(a0) * fluteInner, centre.y - std::cos(a0) * fluteInner);
            scallop.lineTo(centre.x + std::sin(a0) * collarR, centre.y - std::cos(a0) * collarR);
            scallop.lineTo(centre.x + std::sin(a1) * collarR, centre.y - std::cos(a1) * collarR);
            scallop.lineTo(centre.x + std::sin(a1) * fluteInner, centre.y - std::cos(a1) * fluteInner);
            scallop.closeSubPath();

            const juce::Colour col = juce::Colour(0xff070707).interpolatedWith(juce::Colour(0xff5A4D34), lit * 0.72f);
            g.setColour(col);
            g.fillPath(scallop);
        }

        // Inner collar shadow ring
        g.setColour(juce::Colours::black.withAlpha(0.75f));
        g.drawEllipse(centre.x - collarR, centre.y - collarR, collarR * 2.0f, collarR * 2.0f, 1.4f);
    }

    // 5. Third Layer: Crisp Bright Brass Inner Bevel Lip framing central cap
    const float lipR = bodyR * 0.66f;
    {
        juce::ColourGradient lipGrad(juce::Colour(0xffF4DF92), centre.x - lipR, centre.y - lipR,
                                     juce::Colour(0xff765A16), centre.x + lipR, centre.y + lipR, false);
        g.setGradientFill(lipGrad);
        g.fillEllipse(centre.x - lipR, centre.y - lipR, lipR * 2.0f, lipR * 2.0f);
    }

    // 6. Center Cap: Silky Smooth Spun-Brass Cone with 64-wedge butterfly reflection
    const float capR = bodyR * 0.60f;
    {
        juce::Graphics::ScopedSaveState clipCap(g);
        juce::Path capClip;
        capClip.addEllipse(centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f);
        g.reduceClipRegion(capClip);

        g.setColour(juce::Colour(0xffC5A142));
        g.fillEllipse(centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f);

        const float lightAng = -2.35f;
        constexpr int wedges = 64;
        const float wStep = juce::MathConstants<float>::twoPi / static_cast<float>(wedges);
        for (int w = 0; w < wedges; ++w)
        {
            const float wa0 = static_cast<float>(w) * wStep;
            const float wa1 = wa0 + wStep + 0.01f;
            const float waMid = (wa0 + wa1) * 0.5f;
            const float c2 = std::cos(2.0f * (waMid - lightAng));
            const float butterfly = 0.5f + 0.5f * c2;

            const juce::Colour wedgeCol = (butterfly >= 0.5f)
                ? juce::Colour(0xffB99438).interpolatedWith(juce::Colour(0xffFFF6D1), (butterfly - 0.5f) * 1.95f)
                : juce::Colour(0xff785816).interpolatedWith(juce::Colour(0xffB99438), butterfly * 2.0f);

            juce::Path slice;
            slice.startNewSubPath(centre.x, centre.y);
            slice.lineTo(centre.x + std::cos(wa0) * (capR * 1.15f), centre.y + std::sin(wa0) * (capR * 1.15f));
            slice.lineTo(centre.x + std::cos(wa1) * (capR * 1.15f), centre.y + std::sin(wa1) * (capR * 1.15f));
            slice.closeSubPath();

            g.setColour(wedgeCol);
            g.fillPath(slice);
        }

        // Delicate concentric lathe micro-rings
        for (float ratio : { 0.85f, 0.67f, 0.49f, 0.31f })
        {
            const float r = capR * ratio;
            g.setColour(juce::Colour(0xff523C10).withAlpha(0.14f));
            g.drawEllipse(centre.x - r, centre.y - r, r * 2.0f, r * 2.0f, 0.65f);
        }
    }

    // Crisp dark rim & specular bevel around central spun cap
    g.setColour(juce::Colour(0xff42300C).withAlpha(0.75f));
    g.drawEllipse(centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f, 0.85f);
    if (slider.isMouseOverOrDragging())
    {
        g.setColour(colors::BrassHighlight.withAlpha(0.75f));
        g.drawEllipse(centre.x - bodyR + 0.8f, centre.y - bodyR + 0.8f, (bodyR - 0.8f) * 2.0f, (bodyR - 0.8f) * 2.0f, 1.0f);
    }

    // 7. Sculpted Dark Obsidian Pointer Bar extending cleanly across spun cap AND fluted collar
    const float pSin = std::sin(angle);
    const float pCos = -std::cos(angle);
    const float p0x = centre.x + pSin * (bodyR * 0.14f);
    const float p0y = centre.y + pCos * (bodyR * 0.14f);
    const float p1x = centre.x + pSin * (bodyR * 0.86f);
    const float p1y = centre.y + pCos * (bodyR * 0.86f);

    // Brass chamfer side catchlight beside pointer
    g.setColour(juce::Colour(0xffFFF6D1).withAlpha(0.55f));
    g.drawLine(p0x + 0.9f, p0y + 0.9f, p1x + 0.9f, p1y + 0.9f, 1.5f);

    juce::Path ptr;
    ptr.startNewSubPath(p0x, p0y);
    ptr.lineTo(p1x, p1y);
    g.setColour(colors::Obsidian);
    g.strokePath(ptr, juce::PathStrokeType(2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Crisp warm-ivory indicator tip notch at the outer collar edge (exact match to mockup!)
    const float tip0x = centre.x + pSin * (bodyR * 0.72f);
    const float tip0y = centre.y + pCos * (bodyR * 0.72f);
    const float tip1x = centre.x + pSin * (bodyR * 0.86f);
    const float tip1y = centre.y + pCos * (bodyR * 0.86f);
    g.setColour(colors::WarmIvoryLight.withAlpha(0.92f));
    g.drawLine(tip0x, tip0y, tip1x, tip1y, 1.25f);
}

void ObeliskLookAndFeel::drawButtonBackground(juce::Graphics& g,
                                              juce::Button& button,
                                              const juce::Colour& /*backgroundColour*/,
                                              bool shouldDrawButtonAsHighlighted,
                                              bool shouldDrawButtonAsDown)
{
    const auto full = button.getLocalBounds().toFloat();
    const float pressShift = shouldDrawButtonAsDown ? 0.75f : 0.0f;
    const auto baseBounds = full.withTrimmedLeft(0.8f).withTrimmedTop(0.8f).withTrimmedRight(2.4f).withTrimmedBottom(2.8f);
    const auto bounds = baseBounds.translated(pressShift, pressShift);
    const bool isOn = button.getToggleState();

    // Multi-layered 2D tactile cast shadow onto faceplate
    if (!shouldDrawButtonAsDown)
    {
        g.setColour(juce::Colours::black.withAlpha(0.08f));
        g.fillRoundedRectangle(baseBounds.translated(2.1f, 2.7f), 3.4f);
        g.setColour(juce::Colours::black.withAlpha(0.16f));
        g.fillRoundedRectangle(baseBounds.translated(1.4f, 1.9f), 3.2f);
        g.setColour(juce::Colours::black.withAlpha(0.28f));
        g.fillRoundedRectangle(baseBounds.translated(0.7f, 1.0f), 3.0f);
    }
    else
    {
        g.setColour(juce::Colours::black.withAlpha(0.22f));
        g.fillRoundedRectangle(baseBounds.translated(1.1f, 1.4f), 3.0f);
    }

    juce::Colour accent = colors::DeepTeal;
    if (auto* pill = dynamic_cast<ObeliskPillButton*>(&button))
        accent = pill->getActiveAccent();

    juce::Colour topFill = isOn ? accent.brighter(0.14f) : juce::Colour(0xff2B2925);
    juce::Colour botFill = isOn ? accent.darker(0.24f) : colors::Obsidian;
    if (shouldDrawButtonAsDown)
    {
        topFill = topFill.darker(0.06f);
        botFill = botFill.brighter(0.06f);
    }
    else if (shouldDrawButtonAsHighlighted)
    {
        topFill = topFill.brighter(0.09f);
        botFill = botFill.brighter(0.07f);
    }

    juce::ColourGradient bodyGrad(topFill, bounds.getCentreX(), bounds.getY(),
                                  botFill, bounds.getCentreX(), bounds.getBottom(), false);
    g.setGradientFill(bodyGrad);
    g.fillRoundedRectangle(bounds, 3.0f);

    const juce::Colour borderCol = isOn
                                       ? (accent == colors::RoyalGold ? colors::BrassHighlight : colors::RoyalGold.withAlpha(0.95f))
                                       : colors::AntiqueBrassDark.withAlpha(shouldDrawButtonAsHighlighted ? 0.92f : 0.65f);
    g.setColour(borderCol);
    g.drawRoundedRectangle(bounds, 3.0f, isOn ? 1.25f : 0.95f);

    // Crisp top bevel specular highlight
    g.setColour(colors::WarmIvoryLight.withAlpha(isOn ? 0.24f : 0.12f));
    g.drawLine(bounds.getX() + 3.0f, bounds.getY() + 1.3f,
               bounds.getRight() - 3.0f, bounds.getY() + 1.3f, 0.95f);
}

void ObeliskLookAndFeel::drawButtonText(juce::Graphics& g,
                                        juce::TextButton& button,
                                        bool shouldDrawButtonAsHighlighted,
                                        bool shouldDrawButtonAsDown)
{
    const bool isOn = button.getToggleState();
    juce::Colour accent = colors::DeepTeal;
    if (auto* pill = dynamic_cast<ObeliskPillButton*>(&button))
        accent = pill->getActiveAccent();

    juce::Colour textCol = colors::WarmIvoryLight.withAlpha(shouldDrawButtonAsHighlighted ? 0.96f : 0.84f);
    if (isOn)
        textCol = (accent == colors::RoyalGold) ? colors::Obsidian : colors::WarmIvoryLight;

    const int shift = shouldDrawButtonAsDown ? 1 : 0;
    auto textBounds = button.getLocalBounds().withTrimmedLeft(1).withTrimmedTop(1).withTrimmedRight(2).withTrimmedBottom(3)
                            .translated(shift, shift).reduced(3, 1);

    g.setColour(textCol);
    g.setFont(getTextButtonFont(button, textBounds.getHeight()));
    g.drawFittedText(button.getButtonText(), textBounds, juce::Justification::centred, 1);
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

    slider.getProperties().set("lightSurface", true);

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

void ObeliskKnob::setLightSurface(bool isLight)
{
    lightSurface = isLight;
    slider.getProperties().set("lightSurface", isLight);
    repaint();
}

void ObeliskKnob::resized()
{
    auto area = getLocalBounds();
    area.removeFromTop(14);
    area.removeFromBottom(17);
    slider.setBounds(area.reduced(1, 0));
    if (inlineEditor != nullptr)
        inlineEditor->setBounds(getLocalBounds().removeFromBottom(18).reduced(6, 0));
}

void ObeliskKnob::paint(juce::Graphics& g)
{
    auto full = getLocalBounds();
    auto topLabelArea = full.removeFromTop(14);
    auto readoutArea = full.removeFromBottom(17).toFloat().reduced(8.0f, 1.0f);

    // Top high-contrast title
    g.setColour(lightSurface ? colors::Obsidian.withAlpha(0.92f) : colors::WarmIvory.withAlpha(0.92f));
    g.setFont(BrandFonts::instance().uiSemiBold(9.8f));
    g.drawFittedText(title, topLabelArea, juce::Justification::centred, 1);

    // Bottom recessed digital readout pill (matches mockup)
    if (inlineEditor == nullptr)
    {
        g.setColour(juce::Colours::black.withAlpha(0.24f));
        g.fillRoundedRectangle(readoutArea.translated(0.8f, 1.2f), 2.5f);

        g.setColour(colors::ObsidianRecess);
        g.fillRoundedRectangle(readoutArea, 2.5f);

        g.setColour(slider.isMouseOverOrDragging() ? colors::RoyalGold : colors::AntiqueBrassDark.withAlpha(0.85f));
        g.drawRoundedRectangle(readoutArea, 2.5f, 0.85f);

        juce::String valStr;
        const double v = slider.getValue();
        if (suffix == "Hz")
        {
            if (v >= 1000.0)
                valStr = juce::String(v * 0.001, 1) + " kHz";
            else
                valStr = juce::String(juce::roundToInt(v)) + " Hz";
        }
        else if (suffix == "%")
        {
            valStr = juce::String(juce::roundToInt(v)) + " %";
        }
        else
        {
            valStr = (v > 0.05 ? "+" : "") + juce::String(v, 1) + " dB";
        }

        g.setColour(slider.isMouseOverOrDragging() ? colors::RoyalGoldBright : colors::WarmIvoryLight);
        g.setFont(BrandFonts::instance().uiSemiBold(9.8f));
        g.drawFittedText(valStr, readoutArea.reduced(2.0f, 0.0f).toNearestInt(), juce::Justification::centred, 1);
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
