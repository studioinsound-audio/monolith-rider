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
    // Classic non-linear VU scale from -20 dB .. +3 dB (0 dB at 74%)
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
    const auto bounds = getLocalBounds().toFloat().reduced(3.0f, 2.0f);
    if (bounds.getWidth() < 40.0f || bounds.getHeight() < 40.0f)
        return;

    // 1. Minimalist rounded elevated hardware module card
    drawElevatedCard(g, bounds, 10.0f, colors::CardElevated);

    // 2. Inset light VU dial face
    const auto faceBounds = bounds.reduced(11.0f, 10.0f);
    juce::Path faceClip;
    faceClip.addRoundedRectangle(faceBounds, 6.0f);

    {
        juce::Graphics::ScopedSaveState state(g);
        g.reduceClipRegion(faceClip);

        // Clean warm stone-ivory dial background with subtle warm bottom backlight glow
        g.setColour(juce::Colour(0xffF3F2EC));
        g.fillRect(faceBounds);

        juce::ColourGradient warmGlow(colors::BrandAmberBright.withAlpha(0.18f),
                                      faceBounds.getCentreX(), faceBounds.getBottom(),
                                      juce::Colours::transparentBlack,
                                      faceBounds.getCentreX(), faceBounds.getY(), true);
        g.setGradientFill(warmGlow);
        g.fillRect(faceBounds);

        // VU scale arc geometry (wide modern studio sweep)
        const float pivotX = faceBounds.getCentreX();
        const float pivotY = faceBounds.getBottom() + faceBounds.getHeight() * 0.52f;
        const float arcRadius = faceBounds.getHeight() * 1.12f;
        const float minAngle = -0.80f;
        const float maxAngle = 0.80f;
        const float zeroNorm = dbToNormalized(0.0f);
        const float zeroAngle = minAngle + zeroNorm * (maxAngle - minAngle);

        // Primary arc (-20..0 dB) in Grafite Profundo
        juce::Path normalArc;
        normalArc.addCentredArc(pivotX, pivotY, arcRadius, arcRadius, 0.0f, minAngle, zeroAngle, true);
        g.setColour(colors::TextPrimary);
        g.strokePath(normalArc, juce::PathStrokeType(1.6f));

        // Overload arc (0..+3 dB) in Ambar Solar
        const float redArcR = arcRadius - 1.5f;
        juce::Path redArc;
        redArc.addCentredArc(pivotX, pivotY, redArcR, redArcR, 0.0f, zeroAngle, maxAngle, true);
        g.setColour(colors::BrandAmber);
        g.strokePath(redArc, juce::PathStrokeType(5.5f, juce::PathStrokeType::mitered, juce::PathStrokeType::butt));

        // Minor ticks
        for (float minorDb : { -9.0f, -8.0f, -6.0f, -4.0f, -2.0f })
        {
            const float a = minAngle + dbToNormalized(minorDb) * (maxAngle - minAngle);
            const float sinA = std::sin(a);
            const float cosA = -std::cos(a);
            g.setColour(colors::TextSecondary.withAlpha(0.75f));
            g.drawLine(pivotX + sinA * arcRadius, pivotY + cosA * arcRadius,
                       pivotX + sinA * (arcRadius + 5.0f), pivotY + cosA * (arcRadius + 5.0f), 1.0f);
        }

        // Major ticks & Montserrat SemiBold numerals
        struct VuMark { float db; const char* text; };
        const VuMark marks[] = {
            { -20.0f, "-20" },
            { -10.0f, "-10" },
            {  -7.0f, "-7"  },
            {  -5.0f, "-5"  },
            {  -3.0f, "-3"  },
            {  -1.0f, "-1"  },
            {   0.0f, "0"   },
            {   1.0f, "+1"  },
            {   2.0f, "+2"  },
            {   3.0f, "+3"  }
        };

        g.setFont(BrandFonts::instance().labelSemiBold(12.2f));
        for (const auto& m : marks)
        {
            const float norm = dbToNormalized(m.db);
            const float a = minAngle + norm * (maxAngle - minAngle);
            const float sinA = std::sin(a);
            const float cosA = -std::cos(a);
            const bool isOver = (m.db > 0.01f);

            g.setColour(isOver ? colors::BrandAmberDark : colors::TextPrimary);
            g.drawLine(pivotX + sinA * (arcRadius - 3.5f), pivotY + cosA * (arcRadius - 3.5f),
                       pivotX + sinA * (arcRadius + 7.5f), pivotY + cosA * (arcRadius + 7.5f),
                       1.5f);

            const float rText = arcRadius + 18.0f;
            const float tx = pivotX + sinA * rText;
            const float ty = pivotY + cosA * rText;
            g.setColour(colors::TextPrimary);
            g.drawText(m.text, juce::Rectangle<float>(tx - 16.0f, ty - 8.0f, 32.0f, 16.0f),
                       juce::Justification::centred, false);
        }

        // "dB" tucked below "0" mark
        {
            const float rDb = arcRadius - 14.0f;
            const float dbX = pivotX + std::sin(zeroAngle) * rDb;
            const float dbY = pivotY - std::cos(zeroAngle) * rDb;
            g.setColour(colors::TextSecondary);
            g.setFont(BrandFonts::instance().labelSemiBold(10.5f));
            g.drawText("dB", juce::Rectangle<float>(dbX - 14.0f, dbY - 7.0f, 28.0f, 14.0f),
                       juce::Justification::centred, false);
        }

        // Meter Name ("INPUT" / "OUTPUT") in Urbanist Bold
        g.setColour(colors::TextPrimary);
        g.setFont(BrandFonts::instance().displayBold(16.0f));
        g.drawText(label,
                   juce::Rectangle<float>(faceBounds.getX(), faceBounds.getY() + faceBounds.getHeight() * 0.62f,
                                          faceBounds.getWidth(), 22.0f),
                   juce::Justification::centred, false);

        // Sleek tapered dark needle with soft shadow rising cleanly from bottom edge
        const float needleNorm = dbToNormalized(displayedDb);
        const float needleAngle = minAngle + needleNorm * (maxAngle - minAngle);
        const float nSin = std::sin(needleAngle);
        const float nCos = -std::cos(needleAngle);
        const float perpX = nCos;
        const float perpY = -nSin;
        const float tipR = arcRadius + 8.5f;
        const float baseR = faceBounds.getHeight() * 0.45f;

        auto makeNeedle = [&](float ox, float oy) -> juce::Path
        {
            const float bx = pivotX + nSin * baseR + ox;
            const float by = pivotY + nCos * baseR + oy;
            const float tx = pivotX + nSin * tipR + ox;
            const float ty = pivotY + nCos * tipR + oy;
            juce::Path np;
            np.startNewSubPath(bx - perpX * 1.4f, by - perpY * 1.4f);
            np.lineTo(tx - perpX * 0.45f, ty - perpY * 0.45f);
            np.lineTo(tx + perpX * 0.45f, ty + perpY * 0.45f);
            np.lineTo(bx + perpX * 1.4f, by + perpY * 1.4f);
            np.closeSubPath();
            return np;
        };

        g.setColour(juce::Colours::black.withAlpha(0.12f));
        g.fillPath(makeNeedle(2.0f, 1.8f));
        g.setColour(colors::TextPrimary);
        g.fillPath(makeNeedle(0.0f, 0.0f));

        // Subtle inner recess shadow along top/edges of glass
        g.setColour(juce::Colours::black.withAlpha(0.08f));
        g.strokePath(faceClip, juce::PathStrokeType(3.0f));
        g.setColour(colors::BorderTrack);
        g.strokePath(faceClip, juce::PathStrokeType(1.0f));
    }
}
} // namespace obelisk::ui
