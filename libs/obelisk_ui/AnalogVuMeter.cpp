#include "AnalogVuMeter.h"
#include <algorithm>
#include <cmath>

namespace obelisk::ui
{
AnalogVuMeter::AnalogVuMeter(juce::String meterLabel)
    : label(std::move(meterLabel))
{
}

float AnalogVuMeter::dbToNormalized(float db) noexcept
{
    // Non-linear classic VU mapping from -20 dB .. +3 dB (0 dB at ~74%)
    const float c = std::clamp(db, -22.0f, 3.0f);
    if (c <= -20.0f)
        return 0.0f;
    if (c <= 0.0f)
        return 0.74f * std::pow((c + 20.0f) / 20.0f, 1.35f);
    return 0.74f + 0.26f * (c / 3.0f);
}

void AnalogVuMeter::setTargetDb(float newDb) noexcept
{
    targetDb = std::clamp(newDb, -24.0f, 3.5f);
}

void AnalogVuMeter::tickPhysics() noexcept
{
    const float alpha = (targetDb > displayedDb) ? 0.34f : 0.16f;
    const float prev = displayedDb;
    displayedDb = displayedDb + alpha * (targetDb - displayedDb);
    if (std::abs(displayedDb - prev) > 0.01f)
        repaint();
}

void AnalogVuMeter::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat().reduced(2.0f);
    const float w = bounds.getWidth();
    const float h = bounds.getHeight();
    if (w < 40.0f || h < 40.0f)
        return;

    const float archRise = h * 0.17f;
    auto buildArchPath = [&](float inset) -> juce::Path
    {
        const auto b = bounds.reduced(inset);
        const float x0 = b.getX();
        const float x1 = b.getRight();
        const float yTopSides = b.getY() + archRise;
        const float yBottom = b.getBottom();
        const float rCorner = 5.0f;

        juce::Path p;
        p.startNewSubPath(x0, yTopSides);
        p.quadraticTo(b.getCentreX(), b.getY() - archRise * 0.55f, x1, yTopSides);
        p.lineTo(x1, yBottom - rCorner);
        p.quadraticTo(x1, yBottom, x1 - rCorner, yBottom);
        p.lineTo(x0 + rCorner, yBottom);
        p.quadraticTo(x0, yBottom, x0, yBottom - rCorner);
        p.closeSubPath();
        return p;
    };

    // Drop shadow behind bezel
    g.setColour(juce::Colours::black.withAlpha(0.55f));
    {
        auto shadow = buildArchPath(0.0f);
        shadow.applyTransform(juce::AffineTransform::translation(0.0f, 2.0f));
        g.fillPath(shadow);
    }

    // Outer Royal Gold Art Deco bezel
    const auto outerPath = buildArchPath(0.0f);
    juce::ColourGradient goldGrad(colors::RoyalGoldBright, bounds.getX(), bounds.getY(),
                                  colors::RoyalGoldDim, bounds.getRight(), bounds.getBottom(), false);
    g.setGradientFill(goldGrad);
    g.fillPath(outerPath);

    // Inner Deep Teal accent trim
    const auto tealTrim = buildArchPath(2.6f);
    g.setColour(colors::DeepTeal);
    g.fillPath(tealTrim);

    // Inner thin gold lip
    const auto innerGoldLip = buildArchPath(5.0f);
    g.setColour(colors::RoyalGold.withAlpha(0.85f));
    g.fillPath(innerGoldLip);

    // Warm Ivory backlit dial face
    const auto facePath = buildArchPath(6.4f);
    {
        juce::Graphics::ScopedSaveState state(g);
        g.reduceClipRegion(facePath);

        const auto faceBounds = bounds.reduced(6.4f);
        juce::ColourGradient ivoryBacklight(
            colors::WarmIvory.brighter(0.04f),
            faceBounds.getCentreX(), faceBounds.getCentreY() * 0.95f,
            colors::WarmIvoryEdge.darker(0.08f),
            faceBounds.getX(), faceBounds.getY(), true);
        g.setGradientFill(ivoryBacklight);
        g.fillRect(faceBounds);

        // VU scale geometry
        const float pivotX = faceBounds.getCentreX();
        const float pivotY = faceBounds.getBottom() + faceBounds.getHeight() * 0.24f;
        const float arcRadius = faceBounds.getHeight() * 0.88f;
        const float minAngle = -0.82f; // radians from straight up (-47 deg)
        const float maxAngle = 0.82f;  // radians from straight up (+47 deg)
        const float zeroNorm = dbToNormalized(0.0f);
        const float zeroAngle = minAngle + zeroNorm * (maxAngle - minAngle);

        // Normal black/charcoal scale arc (-20..0 dB)
        juce::Path normalArc;
        normalArc.addCentredArc(pivotX, pivotY, arcRadius, arcRadius, 0.0f, minAngle, zeroAngle, true);
        g.setColour(colors::Obsidian.withAlpha(0.86f));
        g.strokePath(normalArc, juce::PathStrokeType(1.6f));

        // Crimson overload arc (0..+3 dB)
        juce::Path redArc;
        redArc.addCentredArc(pivotX, pivotY, arcRadius, arcRadius, 0.0f, zeroAngle, maxAngle, true);
        g.setColour(colors::AlertCrimson);
        g.strokePath(redArc, juce::PathStrokeType(3.0f));

        // Ticks & dB numerals
        struct VuMark { float db; const char* text; bool major; };
        const VuMark marks[] = {
            { -20.0f, "-20", true },
            { -10.0f, "-10", true },
            {  -7.0f, "-7",  true },
            {  -5.0f, "-5",  true },
            {  -3.0f, "-3",  true },
            {  -1.0f, "-1",  true },
            {   0.0f, "0",   true },
            {   1.0f, "+1",  true },
            {   2.0f, "+2",  true },
            {   3.0f, "+3",  true }
        };

        g.setFont(BrandFonts::instance().uiSemiBold(std::clamp(faceBounds.getHeight() * 0.115f, 8.5f, 12.5f)));
        for (const auto& m : marks)
        {
            const float norm = dbToNormalized(m.db);
            const float a = minAngle + norm * (maxAngle - minAngle);
            const float sinA = std::sin(a);
            const float cosA = -std::cos(a);
            const bool isRed = (m.db > 0.01f);

            const float r0 = arcRadius - 5.0f;
            const float r1 = arcRadius + 4.0f;
            g.setColour(isRed ? colors::AlertCrimson : colors::Obsidian.withAlpha(0.88f));
            g.drawLine(pivotX + sinA * r0, pivotY + cosA * r0,
                       pivotX + sinA * r1, pivotY + cosA * r1,
                       1.3f);

            const float rText = arcRadius + 13.0f;
            const float tx = pivotX + sinA * rText;
            const float ty = pivotY + cosA * rText;
            g.drawText(m.text, juce::Rectangle<float>(tx - 14.0f, ty - 7.0f, 28.0f, 14.0f),
                       juce::Justification::centred, false);
        }

        // "dB" & Meter Name ("INPUT" / "OUTPUT")
        g.setColour(colors::Obsidian.withAlpha(0.75f));
        g.setFont(BrandFonts::instance().uiSemiBold(std::clamp(faceBounds.getHeight() * 0.11f, 8.5f, 11.5f)));
        g.drawText("dB",
                   juce::Rectangle<float>(pivotX - 18.0f, faceBounds.getY() + faceBounds.getHeight() * 0.44f, 36.0f, 14.0f),
                   juce::Justification::centred, false);

        g.setColour(colors::Obsidian.withAlpha(0.88f));
        g.setFont(BrandFonts::instance().uiSemiBold(std::clamp(faceBounds.getHeight() * 0.145f, 10.0f, 15.0f)));
        g.drawText(label,
                   juce::Rectangle<float>(faceBounds.getX(), faceBounds.getY() + faceBounds.getHeight() * 0.58f,
                                          faceBounds.getWidth(), 18.0f),
                   juce::Justification::centred, false);

        g.setColour(colors::Obsidian.withAlpha(0.55f));
        g.setFont(BrandFonts::instance().uiSemiBold(std::clamp(faceBounds.getHeight() * 0.082f, 7.5f, 9.5f)));
        g.drawText("0 VU = -18 dBFS",
                   juce::Rectangle<float>(faceBounds.getX(), faceBounds.getY() + faceBounds.getHeight() * 0.72f,
                                          faceBounds.getWidth(), 12.0f),
                   juce::Justification::centred, false);

        // Needle with subtle drop shadow
        const float needleNorm = dbToNormalized(displayedDb);
        const float needleAngle = minAngle + needleNorm * (maxAngle - minAngle);
        const float nSin = std::sin(needleAngle);
        const float nCos = -std::cos(needleAngle);
        const float tipR = arcRadius + 7.0f;
        const float baseR = faceBounds.getHeight() * 0.24f;

        g.setColour(juce::Colours::black.withAlpha(0.18f));
        g.drawLine(pivotX + nSin * baseR + 2.0f, pivotY + nCos * baseR + 2.0f,
                   pivotX + nSin * tipR + 2.0f, pivotY + nCos * tipR + 2.0f, 1.8f);

        g.setColour(colors::Obsidian);
        g.drawLine(pivotX + nSin * baseR, pivotY + nCos * baseR,
                   pivotX + nSin * tipR, pivotY + nCos * tipR, 1.6f);

        // Bottom pivot cap
        const float capR = 9.0f;
        g.setColour(colors::Obsidian);
        g.fillEllipse(pivotX - capR, faceBounds.getBottom() - capR * 0.45f, capR * 2.0f, capR * 2.0f);
        g.setColour(colors::RoyalGold);
        g.drawEllipse(pivotX - capR, faceBounds.getBottom() - capR * 0.45f, capR * 2.0f, capR * 2.0f, 1.1f);

        // Subtle diagonal glass highlight
        juce::Path sheen;
        sheen.startNewSubPath(faceBounds.getX(), faceBounds.getY());
        sheen.lineTo(faceBounds.getX() + faceBounds.getWidth() * 0.56f, faceBounds.getY());
        sheen.lineTo(faceBounds.getX() + faceBounds.getWidth() * 0.22f, faceBounds.getBottom());
        sheen.lineTo(faceBounds.getX(), faceBounds.getBottom());
        sheen.closeSubPath();

        juce::ColourGradient glassGrad(juce::Colours::white.withAlpha(0.16f), faceBounds.getX(), faceBounds.getY(),
                                       juce::Colours::white.withAlpha(0.0f), faceBounds.getCentreX(), faceBounds.getBottom(), false);
        g.setGradientFill(glassGrad);
        g.fillPath(sheen);

        // Inner recessed shadow along rim
        g.setColour(juce::Colours::black.withAlpha(0.28f));
        g.strokePath(facePath, juce::PathStrokeType(2.0f));
    }
}
} // namespace obelisk::ui
