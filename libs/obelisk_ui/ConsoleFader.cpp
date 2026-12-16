#include "ConsoleFader.h"
#include <algorithm>
#include <cmath>

namespace obelisk::ui
{
ConsoleFader::ConsoleFader() = default;

void ConsoleFader::setDisplayGainDb(float gainDb) noexcept
{
    if (draggingCap)
        return;

    const float clamped = std::clamp(gainDb, -12.0f, 12.0f);
    if (std::abs(clamped - currentGainDb) > 0.015f)
    {
        currentGainDb = clamped;
        repaint();
    }
}

void ConsoleFader::setRangeLimits(float minDb, float maxDb, float idleDb) noexcept
{
    const float lo = std::clamp(std::min(minDb, maxDb), -12.0f, 12.0f);
    const float hi = std::clamp(std::max(minDb, maxDb), -12.0f, 12.0f);
    const float idle = std::clamp(idleDb, -12.0f, 12.0f);

    if (std::abs(lo - rangeMinDb) > 0.05f || std::abs(hi - rangeMaxDb) > 0.05f || std::abs(idle - idleGainDb) > 0.05f)
    {
        rangeMinDb = lo;
        rangeMaxDb = hi;
        idleGainDb = idle;
        repaint();
    }
}

juce::Rectangle<float> ConsoleFader::getTrackBounds() const noexcept
{
    const auto b = getLocalBounds().toFloat().reduced(12.0f, 12.0f);
    const float topPad = 34.0f;
    const float botPad = 42.0f;
    return juce::Rectangle<float>(b.getCentreX() - 9.0f,
                                  b.getY() + topPad,
                                  18.0f,
                                  std::max(60.0f, b.getHeight() - topPad - botPad));
}

juce::Rectangle<float> ConsoleFader::getReadoutBounds() const noexcept
{
    const auto b = getLocalBounds().toFloat().reduced(16.0f, 14.0f);
    return juce::Rectangle<float>(b.getCentreX() - 40.0f, b.getBottom() - 28.0f, 80.0f, 22.0f);
}

float ConsoleFader::dbToY(float db) const noexcept
{
    const auto tr = getTrackBounds();
    const float usableTop = tr.getY() + 14.0f;
    const float usableBot = tr.getBottom() - 14.0f;
    const float t = (12.0f - std::clamp(db, -12.0f, 12.0f)) / 24.0f;
    return usableTop + t * (usableBot - usableTop);
}

float ConsoleFader::yToDb(float y) const noexcept
{
    const auto tr = getTrackBounds();
    const float usableTop = tr.getY() + 14.0f;
    const float usableBot = tr.getBottom() - 14.0f;
    const float t = std::clamp((y - usableTop) / std::max(1.0f, usableBot - usableTop), 0.0f, 1.0f);
    return 12.0f - t * 24.0f;
}

void ConsoleFader::resized()
{
    if (readoutEditor != nullptr)
        readoutEditor->setBounds(getReadoutBounds().toNearestInt());
}

void ConsoleFader::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat().reduced(3.0f, 2.0f);
    const float x0 = bounds.getX();

    // 1. Minimalist elevated module card
    drawElevatedCard(g, bounds, 10.0f, colors::CardElevated);

    // 2. Title "RIDER" in Urbanist Bold (#1E2024)
    g.setColour(colors::TextPrimary);
    g.setFont(BrandFonts::instance().displayBold(16.0f));
    g.drawText("RIDER", juce::Rectangle<float>(x0, bounds.getY() + 12.0f, bounds.getWidth(), 20.0f),
               juce::Justification::centred, false);

    // 3. Recessed dual-tone vertical fader track (Petrol #162B40 top / Solar Amber #F5B400 bottom)
    const auto tr = getTrackBounds();
    g.setColour(juce::Colour(0xffDBD8CF));
    g.fillRoundedRectangle(tr, 9.0f);
    g.setColour(colors::BorderTrack);
    g.drawRoundedRectangle(tr, 9.0f, 1.0f);

    const float grooveX = tr.getCentreX() - 3.2f;
    const float grooveW = 6.4f;
    const float grooveTop = tr.getY() + 10.0f;
    const float grooveBot = tr.getBottom() - 10.0f;
    const float yCap = std::clamp(dbToY(currentGainDb), grooveTop + 4.0f, grooveBot - 4.0f);

    // Upper groove segment: Azul Petroleo Escuro (#162B40)
    if (yCap > grooveTop + 1.0f)
    {
        g.setColour(colors::TechPetrol);
        g.fillRoundedRectangle(grooveX, grooveTop, grooveW, yCap - grooveTop + 3.0f, 3.0f);
    }

    // Lower groove segment: Ambar Solar (#F5B400) with Ocre border (#C98A00)
    if (grooveBot > yCap + 1.0f)
    {
        g.setColour(colors::BrandAmber);
        g.fillRoundedRectangle(grooveX, yCap - 2.0f, grooveW, grooveBot - yCap + 2.0f, 3.0f);
        g.setColour(colors::BrandAmberDark.withAlpha(0.65f));
        g.drawRoundedRectangle(grooveX, yCap - 2.0f, grooveW, grooveBot - yCap + 2.0f, 3.0f, 0.8f);
    }

    // 4. Left millimeter dB scale ticks & numerals
    g.setFont(BrandFonts::instance().numericMedium(10.5f));
    for (int db = -12; db <= 12; ++db)
    {
        const float ty = dbToY(static_cast<float>(db));
        const bool major = (db % 6 == 0);
        const bool mid = (db % 3 == 0);
        const float tickLen = major ? 9.0f : (mid ? 6.0f : 3.5f);

        g.setColour(major ? colors::TextSecondary : colors::BorderTrack.darker(0.15f));
        g.drawLine(tr.getX() - 4.0f - tickLen, ty, tr.getX() - 4.0f, ty, major ? 1.25f : 0.8f);

        if (major)
        {
            const juce::String txt = (db > 0 ? "+" : "") + juce::String(db);
            g.setColour(colors::TextPrimary);
            g.drawText(txt, juce::Rectangle<float>(x0 + 2.0f, ty - 7.0f, tr.getX() - x0 - 17.0f, 14.0f),
                       juce::Justification::centredRight, false);
        }
    }

    // 5. Right side MAX / MIN range limits & PAUSE arrow in Cinza Ardosia (#686B73)
    const float yMax = dbToY(rangeMaxDb);
    const float yMin = dbToY(rangeMinDb);
    const float yIdle = dbToY(idleGainDb);
    const float rightBaseX = tr.getRight() + 5.0f;

    g.setColour(colors::BorderTrack);
    g.drawLine(rightBaseX + 3.0f, yMax, rightBaseX + 3.0f, yMin, 1.0f);
    g.setColour(colors::TextSecondary);
    g.drawLine(rightBaseX, yMax, rightBaseX + 6.0f, yMax, 1.2f);
    g.drawLine(rightBaseX, yMin, rightBaseX + 6.0f, yMin, 1.2f);

    g.setFont(BrandFonts::instance().labelSemiBold(8.8f));
    g.setColour(colors::TextSecondary);
    g.drawText("MAX", juce::Rectangle<float>(rightBaseX + 9.0f, yMax - 6.0f, 28.0f, 12.0f),
               juce::Justification::centredLeft, false);
    g.drawText("MIN", juce::Rectangle<float>(rightBaseX + 9.0f, yMin - 6.0f, 28.0f, 12.0f),
               juce::Justification::centredLeft, false);

    juce::Path idleArrow;
    idleArrow.startNewSubPath(rightBaseX + 1.0f, yIdle);
    idleArrow.lineTo(rightBaseX + 6.0f, yIdle - 3.5f);
    idleArrow.lineTo(rightBaseX + 6.0f, yIdle + 3.5f);
    idleArrow.closeSubPath();
    g.fillPath(idleArrow);
    g.drawText("PAUSE", juce::Rectangle<float>(rightBaseX + 9.0f, yIdle - 6.0f, 36.0f, 12.0f),
               juce::Justification::centredLeft, false);

    // 6. Sculpted Off-White matte fader cap with Solar Amber center bar
    const float capW = 32.0f;
    const float capH = 44.0f;
    const juce::Rectangle<float> cap(tr.getCentreX() - capW * 0.5f, yCap - capH * 0.5f, capW, capH);

    for (const auto& pass : { std::pair<float, float>{ 5.0f, 0.08f },
                              std::pair<float, float>{ 2.8f, 0.14f },
                              std::pair<float, float>{ 1.2f, 0.22f } })
    {
        g.setColour(juce::Colours::black.withAlpha(pass.second));
        g.fillRoundedRectangle(cap.translated(0.0f, pass.first), 4.5f);
    }

    juce::ColourGradient capGrad(colors::ButtonIdle, cap.getX(), cap.getY(),
                                 juce::Colour(0xffDFDDD5), cap.getX(), cap.getBottom(), false);
    g.setGradientFill(capGrad);
    g.fillRoundedRectangle(cap, 4.0f);

    g.setColour(colors::BorderTrack.darker(0.08f));
    g.drawRoundedRectangle(cap, 4.0f, 1.0f);
    g.setColour(juce::Colours::white.withAlpha(0.70f));
    g.drawLine(cap.getX() + 3.0f, cap.getY() + 1.2f, cap.getRight() - 3.0f, cap.getY() + 1.2f, 1.0f);

    // Tactile grip grooves above and below center line
    g.setColour(colors::BorderTrack);
    for (float dy : { -12.0f, -8.0f, 8.0f, 12.0f })
        g.drawLine(cap.getX() + 3.0f, yCap + dy, cap.getRight() - 3.0f, yCap + dy, 0.9f);

    // Crisp Solar Amber center pointer line
    g.setColour(colors::BrandAmber);
    g.fillRect(cap.getX() + 1.5f, yCap - 1.5f, cap.getWidth() - 3.0f, 3.0f);

    // 7. Light stone digital readout window at bottom
    const auto rb = getReadoutBounds();
    g.setColour(colors::ModuleSurface);
    g.fillRoundedRectangle(rb, 4.5f);
    g.setColour(colors::BorderTrack);
    g.drawRoundedRectangle(rb, 4.5f, 1.0f);

    if (readoutEditor == nullptr)
    {
        const juce::String dbText = (currentGainDb >= 0.05f ? "+" : "") + juce::String(currentGainDb, 1) + " dB";
        g.setColour(colors::TextPrimary);
        g.setFont(BrandFonts::instance().numericSemiBold(12.0f));
        g.drawText(dbText, rb, juce::Justification::centred, false);
    }
}

void ConsoleFader::mouseDown(const juce::MouseEvent& e)
{
    const auto tr = getTrackBounds().expanded(12.0f, 8.0f);
    if (tr.contains(e.position))
    {
        draggingCap = true;
        currentGainDb = yToDb(e.position.y);
        if (onManualTouch)
            onManualTouch(true, currentGainDb);
        repaint();
    }
}

void ConsoleFader::mouseDrag(const juce::MouseEvent& e)
{
    if (!draggingCap)
        return;

    const float mult = e.mods.isShiftDown() ? 0.25f : 1.0f;
    const float rawDb = yToDb(e.position.y);
    currentGainDb = std::clamp(currentGainDb + (rawDb - currentGainDb) * mult, -12.0f, 12.0f);
    if (onManualTouch)
        onManualTouch(true, currentGainDb);
    repaint();
}

void ConsoleFader::mouseUp(const juce::MouseEvent&)
{
    if (draggingCap)
    {
        draggingCap = false;
        if (onManualTouch)
            onManualTouch(false, currentGainDb);
        repaint();
    }
}

void ConsoleFader::mouseDoubleClick(const juce::MouseEvent& e)
{
    if (getReadoutBounds().expanded(4.0f).contains(e.position))
        openReadoutEditor();
}

void ConsoleFader::openReadoutEditor()
{
    if (readoutEditor != nullptr)
        return;

    readoutEditor = std::make_unique<juce::TextEditor>();
    readoutEditor->setColour(juce::TextEditor::backgroundColourId, colors::ObsidianRecess);
    readoutEditor->setColour(juce::TextEditor::textColourId, colors::RoyalGoldBright);
    readoutEditor->setColour(juce::TextEditor::outlineColourId, colors::RoyalGold);
    readoutEditor->setJustification(juce::Justification::centred);
    readoutEditor->setFont(BrandFonts::instance().uiSemiBold(11.5f));
    readoutEditor->setText(juce::String(currentGainDb, 1), false);
    readoutEditor->selectAll();
    readoutEditor->setBounds(getReadoutBounds().toNearestInt());

    readoutEditor->onReturnKey = [this] { commitReadoutEditor(); };
    readoutEditor->onEscapeKey = [this] { closeReadoutEditor(); };
    readoutEditor->onFocusLost = [this] { commitReadoutEditor(); };

    addAndMakeVisible(*readoutEditor);
    readoutEditor->grabKeyboardFocus();
}

void ConsoleFader::commitReadoutEditor()
{
    if (readoutEditor == nullptr)
        return;

    const juce::String txt = readoutEditor->getText().trim().upToFirstOccurrenceOf(" ", false, false);
    if (txt.isNotEmpty())
    {
        const float parsed = std::clamp(static_cast<float>(txt.getDoubleValue()), -12.0f, 12.0f);
        currentGainDb = parsed;
        if (onManualValueEntered)
            onManualValueEntered(parsed);
    }
    closeReadoutEditor();
}

void ConsoleFader::closeReadoutEditor()
{
    if (readoutEditor != nullptr)
    {
        removeChildComponent(readoutEditor.get());
        readoutEditor.reset();
        repaint();
    }
}
} // namespace obelisk::ui
