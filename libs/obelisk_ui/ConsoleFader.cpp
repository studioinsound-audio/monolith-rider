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
    const auto bounds = getLocalBounds().toFloat().reduced(3.0f);
    const float x0 = bounds.getX();
    const float x1 = bounds.getRight();
    const float y0 = bounds.getY();
    const float y1 = bounds.getBottom();
    const float step = 9.0f;

    // Stepped Art Deco outer & inner frame around RIDER column
    juce::Path frame;
    frame.startNewSubPath(x0 + step, y0);
    frame.lineTo(x1 - step, y0);
    frame.lineTo(x1 - step, y0 + step);
    frame.lineTo(x1, y0 + step);
    frame.lineTo(x1, y1 - step);
    frame.lineTo(x1 - step, y1 - step);
    frame.lineTo(x1 - step, y1);
    frame.lineTo(x0 + step, y1);
    frame.lineTo(x0 + step, y1 - step);
    frame.lineTo(x0, y1 - step);
    frame.lineTo(x0, y0 + step);
    frame.lineTo(x0 + step, y0 + step);
    frame.closeSubPath();

    g.setColour(colors::ObsidianPanel.withAlpha(0.75f));
    g.fillPath(frame);
    g.setColour(colors::RoyalGold.withAlpha(0.85f));
    g.strokePath(frame, juce::PathStrokeType(1.25f));

    // Title "RIDER"
    g.setColour(colors::RoyalGold);
    g.setFont(BrandFonts::instance().uiSemiBold(14.0f));
    g.drawText("RIDER", juce::Rectangle<float>(x0, y0 + 11.0f, bounds.getWidth(), 20.0f),
               juce::Justification::centred, false);

    // Recessed fader track
    const auto tr = getTrackBounds();
    g.setColour(colors::ObsidianRecess);
    g.fillRoundedRectangle(tr, 8.0f);
    g.setColour(colors::RoyalGoldDim.withAlpha(0.45f));
    g.drawRoundedRectangle(tr, 8.0f, 1.0f);

    // Center slot groove
    const float grooveX = tr.getCentreX() - 2.0f;
    g.setColour(juce::Colours::black);
    g.fillRect(grooveX, tr.getY() + 10.0f, 4.0f, tr.getHeight() - 20.0f);

    // Dynamic boost/cut illumination from 0 dB to current fader position
    const float yZero = dbToY(0.0f);
    const float yCap = dbToY(currentGainDb);
    if (std::abs(yCap - yZero) > 1.5f)
    {
        const bool isBoost = (currentGainDb >= 0.0f);
        const float topGlow = std::min(yZero, yCap);
        const float botGlow = std::max(yZero, yCap);
        g.setColour((isBoost ? colors::EmeraldGlow : colors::CutCopper).withAlpha(0.75f));
        g.fillRoundedRectangle(grooveX - 0.5f, topGlow, 5.0f, botGlow - topGlow, 2.0f);
    }

    // Left millimeter dB scale ticks & numbers
    g.setFont(BrandFonts::instance().uiSemiBold(10.0f));
    for (int db = -12; db <= 12; ++db)
    {
        const float ty = dbToY(static_cast<float>(db));
        const bool major = (db % 6 == 0);
        const bool mid = (db % 3 == 0);
        const float tickLen = major ? 10.0f : (mid ? 7.0f : 4.0f);

        g.setColour(db == 0 ? colors::RoyalGold : colors::WarmIvory.withAlpha(major ? 0.85f : 0.45f));
        g.drawLine(tr.getX() - 4.0f - tickLen, ty, tr.getX() - 4.0f, ty, major ? 1.3f : 0.8f);

        if (major)
        {
            const juce::String txt = (db > 0 ? "+" : "") + juce::String(db);
            g.drawText(txt, juce::Rectangle<float>(x0 + 4.0f, ty - 7.0f, tr.getX() - x0 - 20.0f, 14.0f),
                       juce::Justification::centredRight, false);
        }
    }

    // Right side MAX / MIN range limit brackets & IDLE arrow
    const float yMax = dbToY(rangeMaxDb);
    const float yMin = dbToY(rangeMinDb);
    const float yIdle = dbToY(idleGainDb);
    const float rightBaseX = tr.getRight() + 5.0f;

    // Range bracket vertical line
    g.setColour(colors::RoyalGoldDim.withAlpha(0.8f));
    g.drawLine(rightBaseX + 4.0f, yMax, rightBaseX + 4.0f, yMin, 1.1f);
    g.drawLine(rightBaseX, yMax, rightBaseX + 8.0f, yMax, 1.4f);
    g.drawLine(rightBaseX, yMin, rightBaseX + 8.0f, yMin, 1.4f);

    g.setFont(BrandFonts::instance().uiSemiBold(8.5f));
    g.setColour(colors::WarmIvory.withAlpha(0.85f));
    g.drawText("MAX", juce::Rectangle<float>(rightBaseX + 10.0f, yMax - 6.0f, 28.0f, 12.0f),
               juce::Justification::centredLeft, false);
    g.drawText("MIN", juce::Rectangle<float>(rightBaseX + 10.0f, yMin - 6.0f, 28.0f, 12.0f),
               juce::Justification::centredLeft, false);

    // PAUSE arrow marker
    juce::Path idleArrow;
    idleArrow.startNewSubPath(rightBaseX + 1.0f, yIdle);
    idleArrow.lineTo(rightBaseX + 7.0f, yIdle - 4.0f);
    idleArrow.lineTo(rightBaseX + 7.0f, yIdle + 4.0f);
    idleArrow.closeSubPath();
    g.setColour(colors::RoyalGold);
    g.fillPath(idleArrow);
    g.drawText("PAUSE", juce::Rectangle<float>(rightBaseX + 10.0f, yIdle - 6.0f, 34.0f, 12.0f),
               juce::Justification::centredLeft, false);

    // Sculpted beveled console fader cap
    const float capW = 28.0f;
    const float capH = 34.0f;
    const juce::Rectangle<float> cap(tr.getCentreX() - capW * 0.5f, yCap - capH * 0.5f, capW, capH);

    g.setColour(juce::Colours::black.withAlpha(0.75f));
    g.fillRoundedRectangle(cap.translated(0.0f, 3.0f), 3.5f);

    // Brass side cheeks
    juce::ColourGradient brassSide(colors::RoyalGoldBright, cap.getX(), cap.getY(),
                                   colors::RoyalGoldDim, cap.getRight(), cap.getBottom(), false);
    g.setGradientFill(brassSide);
    g.fillRoundedRectangle(cap, 3.0f);

    // Dark beveled saddle interior
    const auto innerCap = cap.reduced(2.5f, 3.0f);
    juce::ColourGradient capShade(juce::Colour(0xff2c2c2c), innerCap.getX(), innerCap.getY(),
                                  colors::Obsidian, innerCap.getX(), innerCap.getBottom(), false);
    g.setGradientFill(capShade);
    g.fillRoundedRectangle(innerCap, 2.0f);

    // Subtle horizontal grip ridges
    g.setColour(colors::RoyalGoldDim.withAlpha(0.35f));
    for (float dy : { -8.0f, -4.5f, 4.5f, 8.0f })
        g.drawLine(innerCap.getX() + 2.0f, yCap + dy, innerCap.getRight() - 2.0f, yCap + dy, 0.8f);

    // Crisp Warm Ivory center pointer groove
    g.setColour(colors::WarmIvory);
    g.fillRect(innerCap.getX() + 1.0f, yCap - 1.1f, innerCap.getWidth() - 2.0f, 2.2f);

    // Digital readout window at bottom
    const auto rb = getReadoutBounds();
    g.setColour(colors::ObsidianRecess);
    g.fillRoundedRectangle(rb, 3.0f);
    g.setColour(colors::RoyalGoldDim.withAlpha(0.75f));
    g.drawRoundedRectangle(rb, 3.0f, 1.0f);

    if (readoutEditor == nullptr)
    {
        const juce::String dbText = (currentGainDb >= 0.05f ? "+" : "") + juce::String(currentGainDb, 1) + " dB";
        g.setColour(colors::WarmIvory);
        g.setFont(BrandFonts::instance().uiSemiBold(11.5f));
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
