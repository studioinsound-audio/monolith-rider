#include "ObeliskLookAndFeel.h"
#include <cmath>

namespace obelisk::ui
{
ObeliskLookAndFeel::ObeliskLookAndFeel()
{
    setColour(juce::TextButton::buttonColourId, colors::ButtonIdle);
    setColour(juce::TextButton::buttonOnColourId, colors::BrandAmber);
    setColour(juce::TextButton::textColourOffId, colors::TextPrimary);
    setColour(juce::TextButton::textColourOnId, colors::TextPrimary);
    setColour(juce::PopupMenu::backgroundColourId, colors::ButtonIdle);
    setColour(juce::PopupMenu::textColourId, colors::TextPrimary);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, colors::BrandAmber);
    setColour(juce::PopupMenu::highlightedTextColourId, colors::TextPrimary);
    setColour(juce::TooltipWindow::backgroundColourId, colors::TechPetrol);
    setColour(juce::TooltipWindow::textColourId, colors::ButtonIdle);
    setColour(juce::TooltipWindow::outlineColourId, colors::BrandAmber);
}

void ObeliskLookAndFeel::drawRotarySlider(juce::Graphics& g,
                                          int x, int y, int width, int height,
                                          float sliderPosProportional,
                                          float rotaryStartAngle,
                                          float rotaryEndAngle,
                                          juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                               static_cast<float>(width), static_cast<float>(height)).reduced(2.0f, 1.5f);
    const float radius = std::min(bounds.getWidth(), bounds.getHeight()) * 0.5f - 2.0f;
    if (radius <= 10.0f)
        return;

    const auto centre = bounds.getCentre();
    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);
    const float arcRadius = radius - 1.5f;

    // 1. Inactive outer progress track (#D0CDC4)
    {
        juce::Path trackArc;
        trackArc.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour(colors::BorderTrack);
        g.strokePath(trackArc, juce::PathStrokeType(3.1f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // 2. Active Solar Amber (#F5B400) progress arc
    if (sliderPosProportional > 0.005f)
    {
        juce::Path activeArc;
        activeArc.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.0f, rotaryStartAngle, angle, true);
        g.setColour(slider.isMouseOverOrDragging() ? colors::BrandAmberBright : colors::BrandAmber);
        g.strokePath(activeArc, juce::PathStrokeType(3.3f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    const float bodyR = arcRadius - 4.6f;
    if (bodyR <= 6.0f)
        return;

    // 3. Soft 3-pass downward drop shadow beneath tactile matte knob body
    for (const auto& pass : { std::pair<float, float>{ 4.2f, 0.055f },
                              std::pair<float, float>{ 2.5f, 0.095f },
                              std::pair<float, float>{ 1.2f, 0.145f } })
    {
        g.setColour(juce::Colours::black.withAlpha(pass.second));
        g.fillEllipse(centre.x - bodyR, centre.y - bodyR + pass.first, bodyR * 2.0f, bodyR * 2.0f);
    }

    // 4. Matte elevated Off-White knob body (#FAF9F6 -> #E2DFD6)
    {
        juce::ColourGradient capGrad(colors::ButtonIdle, centre.x - bodyR * 0.35f, centre.y - bodyR * 0.75f,
                                     juce::Colour(0xffDFDCD4), centre.x + bodyR * 0.35f, centre.y + bodyR * 0.85f, false);
        g.setGradientFill(capGrad);
        g.fillEllipse(centre.x - bodyR, centre.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);

        g.setColour(colors::BorderTrack.darker(0.08f));
        g.drawEllipse(centre.x - bodyR, centre.y - bodyR, bodyR * 2.0f, bodyR * 2.0f, 0.9f);
    }

    // Subtle recessed top cap ring inside knob body
    const float innerR = bodyR * 0.79f;
    g.setColour(colors::BorderTrack.withAlpha(0.60f));
    g.drawEllipse(centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f, 0.8f);
    g.setColour(juce::Colours::white.withAlpha(0.55f));
    g.drawEllipse(centre.x - innerR + 0.7f, centre.y - innerR + 0.7f, (innerR - 0.7f) * 2.0f, (innerR - 0.7f) * 2.0f, 0.75f);

    // 5. Crisp Grafite Profundo (#1E2024) pointer indicator bar
    const float pSin = std::sin(angle);
    const float pCos = -std::cos(angle);
    juce::Path ptr;
    ptr.startNewSubPath(centre.x + pSin * (bodyR * 0.16f), centre.y + pCos * (bodyR * 0.16f));
    ptr.lineTo(centre.x + pSin * (bodyR * 0.82f), centre.y + pCos * (bodyR * 0.82f));
    g.setColour(colors::TextPrimary);
    g.strokePath(ptr, juce::PathStrokeType(2.3f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

static juce::Path buildSegmentedButtonPath(juce::Rectangle<float> bounds,
                                           float cornerRadius,
                                           ObeliskPillButton::SegmentEdge edge)
{
    const bool roundLeft = (edge == ObeliskPillButton::SegmentEdge::Standalone || edge == ObeliskPillButton::SegmentEdge::Left);
    const bool roundRight = (edge == ObeliskPillButton::SegmentEdge::Standalone || edge == ObeliskPillButton::SegmentEdge::Right);

    juce::Path p;
    p.addRoundedRectangle(bounds.getX(), bounds.getY(), bounds.getWidth(), bounds.getHeight(),
                          cornerRadius, cornerRadius,
                          roundLeft, roundRight, roundLeft, roundRight);
    return p;
}

void ObeliskLookAndFeel::drawButtonBackground(juce::Graphics& g,
                                              juce::Button& button,
                                              const juce::Colour& /*backgroundColour*/,
                                              bool shouldDrawButtonAsHighlighted,
                                              bool shouldDrawButtonAsDown)
{
    auto style = ObeliskPillButton::ButtonStyle::StandardLight;
    auto edge = ObeliskPillButton::SegmentEdge::Standalone;
    juce::Colour accent = colors::BrandAmber;

    if (auto* pill = dynamic_cast<ObeliskPillButton*>(&button))
    {
        style = pill->getButtonStyle();
        edge = pill->getSegmentEdge();
        accent = pill->getActiveAccent();
    }

    const auto full = button.getLocalBounds().toFloat();
    const bool isOn = button.getToggleState();

    if (style == ObeliskPillButton::ButtonStyle::DarkAutoLearn)
    {
        const auto b = full.reduced(0.8f);
        const float r = b.getHeight() * 0.5f;

        // Soft cast shadow on yellow header bar
        g.setColour(juce::Colours::black.withAlpha(0.18f));
        g.fillRoundedRectangle(b.translated(0.0f, 1.5f), r);

        juce::Colour bg = colors::TechPetrol;
        if (shouldDrawButtonAsDown)
            bg = bg.darker(0.15f);
        else if (shouldDrawButtonAsHighlighted)
            bg = bg.brighter(0.10f);

        g.setColour(bg);
        g.fillRoundedRectangle(b, r);

        g.setColour(isOn ? colors::BrandAmberBright : colors::TextPrimary.withAlpha(0.65f));
        g.drawRoundedRectangle(b, r, isOn ? 1.5f : 1.0f);

        // Luminous amber indicator dot on left side
        const float dotR = 3.8f;
        const float dotX = b.getX() + 13.0f;
        const float dotY = b.getCentreY();
        if (isOn)
        {
            g.setColour(colors::BrandAmberBright.withAlpha(0.40f));
            g.fillEllipse(dotX - dotR * 1.9f, dotY - dotR * 1.9f, dotR * 3.8f, dotR * 3.8f);
        }
        g.setColour(isOn ? colors::BrandAmberBright : colors::BrandAmber);
        g.fillEllipse(dotX - dotR, dotY - dotR, dotR * 2.0f, dotR * 2.0f);
        return;
    }

    if (style == ObeliskPillButton::ButtonStyle::HeaderAmber)
    {
        const auto b = full.reduced(0.25f, 0.8f);
        const float corner = 4.5f;
        const auto shape = buildSegmentedButtonPath(b, corner, edge);

        juce::Colour fill = isOn ? juce::Colour(0xffFCE07D) : juce::Colour(0xffE5A300);
        if (shouldDrawButtonAsDown)
            fill = fill.darker(0.06f);
        else if (shouldDrawButtonAsHighlighted)
            fill = fill.brighter(0.08f);

        g.setColour(fill);
        g.fillPath(shape);

        g.setColour(colors::BrandAmberDark.withAlpha(0.82f));
        g.strokePath(shape, juce::PathStrokeType(1.0f));
        return;
    }

    // StandardLight (off-white #FAF9F6 idle; active accent fill; crisp #D0CDC4 border)
    const auto b = full.reduced(0.2f, 0.8f);
    const float corner = 4.5f;
    const auto shape = buildSegmentedButtonPath(b, corner, edge);

    if (edge == ObeliskPillButton::SegmentEdge::Standalone)
    {
        g.setColour(juce::Colours::black.withAlpha(0.07f));
        g.fillPath(buildSegmentedButtonPath(b.translated(0.0f, 1.2f), corner, edge));
    }

    juce::Colour fill = isOn ? accent : colors::ButtonIdle;
    if (shouldDrawButtonAsDown)
        fill = fill.darker(0.05f);
    else if (shouldDrawButtonAsHighlighted)
        fill = (isOn && accent == colors::BrandAmber) ? colors::BrandAmberBright : fill.darker(0.03f);

    g.setColour(fill);
    g.fillPath(shape);

    g.setColour(isOn ? accent.darker(0.18f) : colors::BorderTrack);
    g.strokePath(shape, juce::PathStrokeType(1.0f));
}

void ObeliskLookAndFeel::drawButtonText(juce::Graphics& g,
                                        juce::TextButton& button,
                                        bool /*shouldDrawButtonAsHighlighted*/,
                                        bool /*shouldDrawButtonAsDown*/)
{
    auto style = ObeliskPillButton::ButtonStyle::StandardLight;
    juce::Colour accent = colors::BrandAmber;
    if (auto* pill = dynamic_cast<ObeliskPillButton*>(&button))
    {
        style = pill->getButtonStyle();
        accent = pill->getActiveAccent();
    }

    const bool isOn = button.getToggleState();

    if (style == ObeliskPillButton::ButtonStyle::DarkAutoLearn)
    {
        g.setColour(isOn ? colors::BrandAmberBright : colors::BrandAmber);
        g.setFont(BrandFonts::instance().labelSemiBold(10.8f));
        auto textBounds = button.getLocalBounds().withTrimmedLeft(18).reduced(4, 1);
        g.drawFittedText(button.getButtonText(), textBounds, juce::Justification::centred, 1);
        return;
    }

    juce::Colour textCol = colors::TextPrimary;
    if (style == ObeliskPillButton::ButtonStyle::HeaderAmber)
        textCol = isOn ? colors::TextPrimary : juce::Colour(0xff382A04);
    else if (isOn && (accent == colors::ClipRed || accent == colors::FloorTerracotta || accent == colors::TechPetrol))
        textCol = colors::ButtonIdle;

    if (button.getProperties().getWithDefault("icon", juce::String()).toString() == "gear")
    {
        const auto area = button.getLocalBounds().toFloat();
        const float cx = area.getCentreX();
        const float cy = area.getCentreY();
        const float outerR = std::min(area.getWidth(), area.getHeight()) * 0.31f;
        const float innerR = outerR * 0.68f;
        const float holeR = outerR * 0.30f;

        juce::Path gear;
        constexpr int kTeeth = 8;
        const float step = juce::MathConstants<float>::twoPi / static_cast<float>(kTeeth);
        for (int i = 0; i < kTeeth; ++i)
        {
            const float a0 = static_cast<float>(i) * step - step * 0.24f;
            const float a1 = a0 + step * 0.14f;
            const float a2 = a0 + step * 0.34f;
            const float a3 = a0 + step * 0.48f;
            const float a4 = static_cast<float>(i + 1) * step - step * 0.24f;

            auto pt = [cx, cy](float r, float a)
            {
                return juce::Point<float>(cx + r * std::cos(a), cy + r * std::sin(a));
            };

            if (i == 0)
                gear.startNewSubPath(pt(innerR, a0));
            else
                gear.lineTo(pt(innerR, a0));

            gear.lineTo(pt(outerR, a1));
            gear.lineTo(pt(outerR, a2));
            gear.lineTo(pt(innerR, a3));
            gear.lineTo(pt(innerR, a4));
        }
        gear.closeSubPath();

        g.setColour(textCol);
        g.fillPath(gear);

        // Clean center bore matching button fill
        const juce::Colour boreCol = (style == ObeliskPillButton::ButtonStyle::HeaderAmber)
                                         ? (isOn ? juce::Colour(0xffFCE07D) : juce::Colour(0xffE5A300))
                                         : (isOn ? accent : colors::ButtonIdle);
        g.setColour(boreCol);
        g.fillEllipse(cx - holeR, cy - holeR, holeR * 2.0f, holeR * 2.0f);
        g.setColour(textCol);
        g.drawEllipse(cx - holeR, cy - holeR, holeR * 2.0f, holeR * 2.0f, 0.9f);
        return;
    }

    auto textBounds = button.getLocalBounds().reduced(4, 1);
    g.setColour(textCol);
    g.setFont(getTextButtonFont(button, textBounds.getHeight()));
    g.drawFittedText(button.getButtonText(), textBounds, juce::Justification::centred, 1);
}

juce::Font ObeliskLookAndFeel::getTextButtonFont(juce::TextButton&, int buttonHeight)
{
    const float h = std::clamp(static_cast<float>(buttonHeight) * 0.56f, 9.5f, 12.0f);
    return BrandFonts::instance().labelSemiBold(h);
}

juce::Font ObeliskLookAndFeel::getLabelFont(juce::Label& l)
{
    const float h = std::clamp(static_cast<float>(l.getHeight()) * 0.72f, 10.0f, 14.0f);
    return BrandFonts::instance().labelSemiBold(h);
}

juce::Font ObeliskLookAndFeel::getPopupMenuFont()
{
    if (preferSystemUiFont)
        return juce::Font(juce::FontOptions(14.0f));
    return BrandFonts::instance().numericMedium(13.5f);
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
    area.removeFromBottom(18);
    slider.setBounds(area.reduced(2, 1));
    if (inlineEditor != nullptr)
        inlineEditor->setBounds(getLocalBounds().removeFromBottom(18).reduced(8, 0));
}

void ObeliskKnob::paint(juce::Graphics& g)
{
    auto full = getLocalBounds();
    auto topLabelArea = full.removeFromTop(14);
    auto readoutArea = full.removeFromBottom(18).toFloat().reduced(9.0f, 1.0f);

    // Top uppercase label (Montserrat SemiBold, #1E2024)
    g.setColour(colors::TextPrimary);
    g.setFont(BrandFonts::instance().labelSemiBold(10.0f));
    g.drawFittedText(title, topLabelArea, juce::Justification::centred, 1);

    // Bottom light stone value readout pill (#E7E5DF, #D0CDC4 border, Poppins Medium)
    if (inlineEditor == nullptr)
    {
        g.setColour(colors::ModuleSurface);
        g.fillRoundedRectangle(readoutArea, 4.0f);

        g.setColour(slider.isMouseOverOrDragging() ? colors::BrandAmberDark : colors::BorderTrack);
        g.drawRoundedRectangle(readoutArea, 4.0f, 1.0f);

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

        g.setColour(colors::TextPrimary);
        g.setFont(BrandFonts::instance().numericMedium(10.0f));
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
    inlineEditor->setColour(juce::TextEditor::backgroundColourId, colors::ButtonIdle);
    inlineEditor->setColour(juce::TextEditor::textColourId, colors::TextPrimary);
    inlineEditor->setColour(juce::TextEditor::outlineColourId, colors::BrandAmber);
    inlineEditor->setColour(juce::TextEditor::focusedOutlineColourId, colors::BrandAmberDark);
    inlineEditor->setJustification(juce::Justification::centred);
    inlineEditor->setFont(BrandFonts::instance().numericMedium(10.5f));
    inlineEditor->setText(juce::String(slider.getValue(), 1), false);
    inlineEditor->selectAll();
    inlineEditor->setBounds(getLocalBounds().removeFromBottom(18).reduced(6, 0));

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

void ObeliskPillButton::setButtonStyle(ButtonStyle s)
{
    buttonStyle = s;
    repaint();
}

void ObeliskPillButton::setSegmentEdge(SegmentEdge e)
{
    segmentEdge = e;
    repaint();
}
} // namespace obelisk::ui
