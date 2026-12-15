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

    const float archRise = h * 0.19f;
    auto buildArchPath = [&](float inset) -> juce::Path
    {
        const auto b = bounds.reduced(inset);
        const float x0 = b.getX();
        const float x1 = b.getRight();
        const float yTopSides = b.getY() + archRise;
        const float yBottom = b.getBottom();
        const float rCorner = 7.0f;

        juce::Path p;
        p.startNewSubPath(x0, yTopSides);
        p.quadraticTo(b.getCentreX(), b.getY() - archRise * 0.60f, x1, yTopSides);
        p.lineTo(x1, yBottom - rCorner);
        p.quadraticTo(x1, yBottom, x1 - rCorner, yBottom);
        p.lineTo(x0 + rCorner, yBottom);
        p.quadraticTo(x0, yBottom, x0, yBottom - rCorner);
        p.closeSubPath();
        return p;
    };

    // 1. Multi-layered 2D cast drop shadow onto light aged cream faceplate
    for (const auto& pass : { std::pair<float, float>{ 4.8f, 0.08f },
                              std::pair<float, float>{ 3.0f, 0.16f },
                              std::pair<float, float>{ 1.6f, 0.28f } })
    {
        g.setColour(juce::Colours::black.withAlpha(pass.second));
        auto shadow = buildArchPath(0.0f);
        shadow.applyTransform(juce::AffineTransform::translation(pass.first * 0.55f, pass.first));
        g.fillPath(shadow);
    }

    // 2. Bold Outer Antique Brass Bevel Frame (~4.5 px thick with crisp dark bronze rim)
    const auto outerPath = buildArchPath(0.0f);
    {
        juce::ColourGradient goldGrad(colors::BrassHighlight, bounds.getX(), bounds.getY(),
                                      colors::AntiqueBrassDark, bounds.getRight(), bounds.getBottom(), false);
        goldGrad.addColour(0.42, colors::RoyalGold);
        goldGrad.addColour(0.75, colors::RoyalGoldDim);
        g.setGradientFill(goldGrad);
        g.fillPath(outerPath);

        g.setColour(juce::Colour(0xff3E3012).withAlpha(0.90f));
        g.strokePath(outerPath, juce::PathStrokeType(1.1f));
    }

    // 3. Thick Bold Matte Obsidian Recessed Bezel (~8.5 px frame matching mockup weight)
    const auto obsidianBezel = buildArchPath(4.5f);
    {
        juce::ColourGradient bezGrad(juce::Colour(0xff1F1E1C), bounds.getCentreX(), bounds.getY(),
                                     colors::ObsidianRecess, bounds.getCentreX(), bounds.getBottom(), false);
        g.setGradientFill(bezGrad);
        g.fillPath(obsidianBezel);

        g.setColour(colors::BrassHighlight.withAlpha(0.55f));
        g.strokePath(obsidianBezel, juce::PathStrokeType(0.9f));
    }

    // Subtle dark bezel inner lip highlight
    const auto bezelInnerEdge = buildArchPath(11.8f);
    g.setColour(juce::Colour(0xff3E3A32).withAlpha(0.70f));
    g.strokePath(bezelInnerEdge, juce::PathStrokeType(0.8f));

    // 4. Warm Aged Ivory Backlit Dial Face with Deep Recessed Inner Shadow
    const float faceInset = 13.0f;
    const auto facePath = buildArchPath(faceInset);
    {
        juce::Graphics::ScopedSaveState state(g);
        g.reduceClipRegion(facePath);

        const auto faceBounds = bounds.reduced(faceInset);
        juce::ColourGradient ivoryBacklight(
            colors::WarmIvoryLight,
            faceBounds.getCentreX(), faceBounds.getCentreY() * 0.90f,
            colors::WarmIvoryAged.darker(0.08f),
            faceBounds.getX(), faceBounds.getY(), true);
        g.setGradientFill(ivoryBacklight);
        g.fillRect(faceBounds);

        // VU scale geometry (wide studio VU sweep matching approved mockup proportions)
        const float pivotX = faceBounds.getCentreX();
        const float pivotY = faceBounds.getBottom() + faceBounds.getHeight() * 0.64f;
        const float arcRadius = faceBounds.getHeight() * 1.24f;
        const float minAngle = -0.82f; // -47.0 deg
        const float maxAngle = 0.82f;  // +47.0 deg
        const float zeroNorm = dbToNormalized(0.0f);
        const float zeroAngle = minAngle + zeroNorm * (maxAngle - minAngle);

        // Classic black scale arc (-20..0 dB)
        juce::Path normalArc;
        normalArc.addCentredArc(pivotX, pivotY, arcRadius, arcRadius, 0.0f, minAngle, zeroAngle, true);
        g.setColour(colors::Obsidian.withAlpha(0.90f));
        g.strokePath(normalArc, juce::PathStrokeType(1.8f));

        // Thick bold crimson overload bar (0..+3 dB, matching mockup)
        const float redArcR = arcRadius - 2.0f;
        juce::Path redArc;
        redArc.addCentredArc(pivotX, pivotY, redArcR, redArcR, 0.0f, zeroAngle, maxAngle, true);
        g.setColour(colors::AlertCrimson);
        g.strokePath(redArc, juce::PathStrokeType(6.5f, juce::PathStrokeType::mitered, juce::PathStrokeType::butt));

        // Minor intermediate subdivisions
        for (float minorDb : { -9.0f, -8.0f, -6.0f, -4.0f, -2.0f })
        {
            const float a = minAngle + dbToNormalized(minorDb) * (maxAngle - minAngle);
            const float sinA = std::sin(a);
            const float cosA = -std::cos(a);
            const float r0 = arcRadius;
            const float r1 = arcRadius + 5.5f;
            g.setColour(colors::Obsidian.withAlpha(0.75f));
            g.drawLine(pivotX + sinA * r0, pivotY + cosA * r0,
                       pivotX + sinA * r1, pivotY + cosA * r1, 1.1f);
        }

        // Major Ticks & Proportional Bold dB Numerals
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

        const float numFontSize = std::clamp(faceBounds.getHeight() * 0.138f, 10.5f, 15.5f);
        g.setFont(BrandFonts::instance().uiSemiBold(numFontSize));
        for (const auto& m : marks)
        {
            const float norm = dbToNormalized(m.db);
            const float a = minAngle + norm * (maxAngle - minAngle);
            const float sinA = std::sin(a);
            const float cosA = -std::cos(a);
            const bool isRed = (m.db > 0.01f);

            const float r0 = isRed ? (arcRadius - 5.0f) : (arcRadius - 3.5f);
            const float r1 = arcRadius + 8.0f;
            g.setColour(isRed ? colors::AlertCrimson : colors::Obsidian.withAlpha(0.92f));
            g.drawLine(pivotX + sinA * r0, pivotY + cosA * r0,
                       pivotX + sinA * r1, pivotY + cosA * r1,
                       1.75f);

            const float rText = arcRadius + std::clamp(faceBounds.getHeight() * 0.145f, 15.0f, 22.0f);
            const float tx = pivotX + sinA * rText;
            const float ty = pivotY + cosA * rText;
            g.drawText(m.text, juce::Rectangle<float>(tx - 18.0f, ty - 9.0f, 36.0f, 18.0f),
                       juce::Justification::centred, false);
        }

        // "dB" tucked cleanly below the "0" mark (classic studio VU layout)
        {
            const float rDb = arcRadius - std::clamp(faceBounds.getHeight() * 0.14f, 14.0f, 19.0f);
            const float dbX = pivotX + std::sin(zeroAngle) * rDb;
            const float dbY = pivotY - std::cos(zeroAngle) * rDb;
            g.setColour(colors::Obsidian.withAlpha(0.85f));
            g.setFont(BrandFonts::instance().uiSemiBold(std::clamp(faceBounds.getHeight() * 0.115f, 9.5f, 13.0f)));
            g.drawText("dB", juce::Rectangle<float>(dbX - 16.0f, dbY - 8.0f, 32.0f, 16.0f),
                       juce::Justification::centred, false);
        }

        // Bold Centered Meter Name ("INPUT" / "OUTPUT")
        g.setColour(colors::Obsidian.withAlpha(0.92f));
        g.setFont(BrandFonts::instance().uiSemiBold(std::clamp(faceBounds.getHeight() * 0.165f, 12.5f, 19.0f)));
        g.drawText(label,
                   juce::Rectangle<float>(faceBounds.getX(), faceBounds.getY() + faceBounds.getHeight() * 0.61f,
                                          faceBounds.getWidth(), 22.0f),
                   juce::Justification::centred, false);

        // Tapered Bold Needle with Soft Offset Cast Shadow
        const float needleNorm = dbToNormalized(displayedDb);
        const float needleAngle = minAngle + needleNorm * (maxAngle - minAngle);
        const float nSin = std::sin(needleAngle);
        const float nCos = -std::cos(needleAngle);
        const float perpX = nCos;
        const float perpY = -nSin;
        const float tipR = arcRadius + 9.0f;
        const float baseR = faceBounds.getHeight() * 0.60f;

        auto makeNeedle = [&](float ox, float oy) -> juce::Path
        {
            const float bx = pivotX + nSin * baseR + ox;
            const float by = pivotY + nCos * baseR + oy;
            const float tx = pivotX + nSin * tipR + ox;
            const float ty = pivotY + nCos * tipR + oy;
            juce::Path np;
            np.startNewSubPath(bx - perpX * 1.4f, by - perpY * 1.4f);
            np.lineTo(tx - perpX * 0.55f, ty - perpY * 0.55f);
            np.lineTo(tx + perpX * 0.55f, ty + perpY * 0.55f);
            np.lineTo(bx + perpX * 1.4f, by + perpY * 1.4f);
            np.closeSubPath();
            return np;
        };

        g.setColour(juce::Colours::black.withAlpha(0.20f));
        g.fillPath(makeNeedle(2.4f, 2.0f));
        g.setColour(colors::Obsidian);
        g.fillPath(makeNeedle(0.0f, 0.0f));

        // Wide Classic Matte-Obsidian Arched Pivot Hood at bottom center
        const float hoodW = faceBounds.getWidth() * 0.34f;
        const float hoodH = faceBounds.getHeight() * 0.17f;
        juce::Path hood;
        hood.startNewSubPath(pivotX - hoodW * 0.5f, faceBounds.getBottom() + 2.0f);
        hood.quadraticTo(pivotX, faceBounds.getBottom() - hoodH * 1.65f,
                         pivotX + hoodW * 0.5f, faceBounds.getBottom() + 2.0f);
        hood.closeSubPath();

        juce::ColourGradient hoodGrad(juce::Colour(0xff2B2A28), pivotX, faceBounds.getBottom() - hoodH,
                                      colors::ObsidianRecess, pivotX, faceBounds.getBottom(), false);
        g.setGradientFill(hoodGrad);
        g.fillPath(hood);
        g.setColour(juce::Colour(0xff4A453B).withAlpha(0.65f));
        g.strokePath(hood, juce::PathStrokeType(1.0f));

        // Soft feathered inner bezel shadow inside dial glass
        g.setColour(juce::Colours::black.withAlpha(0.06f));
        g.strokePath(facePath, juce::PathStrokeType(9.0f));
        g.setColour(juce::Colours::black.withAlpha(0.14f));
        g.strokePath(facePath, juce::PathStrokeType(5.0f));
        g.setColour(juce::Colours::black.withAlpha(0.32f));
        g.strokePath(facePath, juce::PathStrokeType(2.2f));

        // Subtle diagonal glass reflection
        juce::Path sheen;
        sheen.startNewSubPath(faceBounds.getX(), faceBounds.getY());
        sheen.lineTo(faceBounds.getX() + faceBounds.getWidth() * 0.58f, faceBounds.getY());
        sheen.lineTo(faceBounds.getX() + faceBounds.getWidth() * 0.24f, faceBounds.getBottom());
        sheen.lineTo(faceBounds.getX(), faceBounds.getBottom());
        sheen.closeSubPath();

        juce::ColourGradient glassGrad(juce::Colours::white.withAlpha(0.16f), faceBounds.getX(), faceBounds.getY(),
                                       juce::Colours::white.withAlpha(0.0f), faceBounds.getCentreX(), faceBounds.getBottom(), false);
        g.setGradientFill(glassGrad);
        g.fillPath(sheen);
    }
}
} // namespace obelisk::ui
