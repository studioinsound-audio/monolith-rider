#pragma once

#include <BinaryData.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <algorithm>
#include <cmath>

namespace obelisk::ui
{
namespace colors
{
inline const juce::Colour Obsidian        { 0xff0D0D0D };
inline const juce::Colour ObsidianPanel   { 0xff141414 };
inline const juce::Colour ObsidianRecess  { 0xff080808 };
inline const juce::Colour DeepTeal        { 0xff1F5F5B };
inline const juce::Colour DeepTealDark    { 0xff103331 };
inline const juce::Colour ImperialEmerald { 0xff046307 };
inline const juce::Colour EmeraldGlow     { 0xff17A34A };
inline const juce::Colour RoyalGold       { 0xffD4AF37 };
inline const juce::Colour RoyalGoldDim    { 0xff8C7122 };
inline const juce::Colour RoyalGoldBright { 0xffEAD07A };
inline const juce::Colour WarmIvory       { 0xffF5F0E1 };
inline const juce::Colour WarmIvoryEdge   { 0xffDDD4BC };

// Harmonized audio alert accents (WRITE / CLIP / VU Overload / CUT curve)
inline const juce::Colour AlertCrimson    { 0xffA82828 };
inline const juce::Colour CutCopper       { 0xffB84A39 };
} // namespace colors

class BrandFonts
{
public:
    static BrandFonts& instance()
    {
        static BrandFonts f;
        return f;
    }

    juce::Font chonburi(float height) const
    {
        return juce::Font(juce::FontOptions(chonburiTypeface).withHeight(height));
    }

    juce::Font zenTokyoZoo(float height) const
    {
        return juce::Font(juce::FontOptions(zenTypeface).withHeight(height));
    }

    juce::Font uiRegular(float height) const
    {
        return juce::Font(juce::FontOptions(jostTypeface).withHeight(height));
    }

    juce::Font uiSemiBold(float height) const
    {
        return juce::Font(juce::FontOptions(poppinsSemiBoldTypeface).withHeight(height));
    }

private:
    BrandFonts()
    {
        chonburiTypeface = juce::Typeface::createSystemTypefaceFor(
            ObeliskFonts::ChonburiRegular_ttf, ObeliskFonts::ChonburiRegular_ttfSize);
        zenTypeface = juce::Typeface::createSystemTypefaceFor(
            ObeliskFonts::ZenTokyoZooRegular_ttf, ObeliskFonts::ZenTokyoZooRegular_ttfSize);
        jostTypeface = juce::Typeface::createSystemTypefaceFor(
            ObeliskFonts::JostRegular_ttf, ObeliskFonts::JostRegular_ttfSize);
        poppinsSemiBoldTypeface = juce::Typeface::createSystemTypefaceFor(
            ObeliskFonts::PoppinsSemiBold_ttf, ObeliskFonts::PoppinsSemiBold_ttfSize);
    }

    juce::Typeface::Ptr chonburiTypeface;
    juce::Typeface::Ptr zenTypeface;
    juce::Typeface::Ptr jostTypeface;
    juce::Typeface::Ptr poppinsSemiBoldTypeface;
};

/** Generates a subtle procedural dark brushed-metal tile cached once in memory (zero PNGs). */
inline juce::Image createBrushedMetalTile(int width = 192, int height = 192)
{
    juce::Image img(juce::Image::ARGB, width, height, true);
    juce::Random rng(20261213);

    for (int y = 0; y < height; ++y)
    {
        const float streak = (rng.nextFloat() - 0.5f) * 7.0f;
        for (int x = 0; x < width; ++x)
        {
            const float grain = (rng.nextFloat() - 0.5f) * 4.5f;
            const int v = std::clamp(static_cast<int>(16.0f + streak + grain), 8, 28);
            img.setPixelAt(x, y, juce::Colour::fromRGBA(static_cast<juce::uint8>(v),
                                                        static_cast<juce::uint8>(v),
                                                        static_cast<juce::uint8>(v),
                                                        255));
        }
    }
    return img;
}

/**
 * Draws the unified, mathematically mirrored 90-degree stepped double-hairline
 * Art Deco gold frame for any OBELISK DSP / MONOLITH plugin window.
 */
inline void drawUnifiedArtDecoFrame(juce::Graphics& g,
                                    juce::Rectangle<float> bounds,
                                    float headerH,
                                    float crestWidth)
{
    const float w = bounds.getWidth();
    const float h = bounds.getHeight();
    const float x0 = bounds.getX() + 10.0f;
    const float x1 = bounds.getRight() - 10.0f;
    const float y0 = bounds.getY() + 10.0f;
    const float y1 = bounds.getBottom() - 10.0f;
    const float cx = bounds.getCentreX();

    const float halfCrest = std::min(crestWidth * 0.5f, (x1 - x0) * 0.24f);
    const float crestLeft = cx - halfCrest;
    const float crestRight = cx + halfCrest;
    const float stepOut = 14.0f;
    const float topBarY = bounds.getY() + headerH;
    const float botBarY = bounds.getBottom() - headerH;
    const float cornerStep = 14.0f;

    // Header & footer recessed dark-teal inlay bands
    g.setColour(colors::DeepTealDark.withAlpha(0.32f));
    g.fillRect(x0, y0, x1 - x0, topBarY - y0);
    g.fillRect(x0, botBarY, x1 - x0, y1 - botBarY);

    // Central stepped crest fills (top & mirrored bottom)
    juce::Path topCrestFill;
    topCrestFill.startNewSubPath(crestLeft - stepOut, y0);
    topCrestFill.lineTo(crestRight + stepOut, y0);
    topCrestFill.lineTo(crestRight + stepOut, topBarY - 6.0f);
    topCrestFill.lineTo(crestRight, topBarY - 6.0f);
    topCrestFill.lineTo(crestRight, topBarY + 6.0f);
    topCrestFill.lineTo(crestLeft, topBarY + 6.0f);
    topCrestFill.lineTo(crestLeft, topBarY - 6.0f);
    topCrestFill.lineTo(crestLeft - stepOut, topBarY - 6.0f);
    topCrestFill.closeSubPath();

    g.setColour(colors::ObsidianPanel);
    g.fillPath(topCrestFill);

    juce::Path botCrestFill;
    botCrestFill.startNewSubPath(crestLeft - stepOut, y1);
    botCrestFill.lineTo(crestRight + stepOut, y1);
    botCrestFill.lineTo(crestRight + stepOut, botBarY + 6.0f);
    botCrestFill.lineTo(crestRight, botBarY + 6.0f);
    botCrestFill.lineTo(crestRight, botBarY - 6.0f);
    botCrestFill.lineTo(crestLeft, botBarY - 6.0f);
    botCrestFill.lineTo(crestLeft, botBarY + 6.0f);
    botCrestFill.lineTo(crestLeft - stepOut, botBarY + 6.0f);
    botCrestFill.closeSubPath();

    g.setColour(colors::ObsidianPanel);
    g.fillPath(botCrestFill);

    // Outer continuous stepped rectangular border
    juce::Path outerBorder;
    outerBorder.addRoundedRectangle(x0, y0, x1 - x0, y1 - y0, 3.0f);
    g.setColour(colors::RoyalGold.withAlpha(0.85f));
    g.strokePath(outerBorder, juce::PathStrokeType(1.5f));

    // Inner parallel border (3.5 px inset)
    juce::Path innerBorder;
    innerBorder.addRoundedRectangle(x0 + 3.5f, y0 + 3.5f, (x1 - x0) - 7.0f, (y1 - y0) - 7.0f, 2.0f);
    g.setColour(colors::RoyalGoldDim.withAlpha(0.65f));
    g.strokePath(innerBorder, juce::PathStrokeType(0.9f));

    // Unified 90-degree stepped top separator + crest contour (exact X symmetry)
    auto drawMirroredBarLine = [&](float barY, float dir)
    {
        // dir = +1 for top crest (steps downward), -1 for bottom crest (steps upward)
        juce::Path p;
        p.startNewSubPath(x0, barY);
        p.lineTo(crestLeft - stepOut, barY);
        p.lineTo(crestLeft - stepOut, barY - dir * 6.0f);
        p.lineTo(crestLeft, barY - dir * 6.0f);
        p.lineTo(crestLeft, barY + dir * 6.0f);
        p.lineTo(crestRight, barY + dir * 6.0f);
        p.lineTo(crestRight, barY - dir * 6.0f);
        p.lineTo(crestRight + stepOut, barY - dir * 6.0f);
        p.lineTo(crestRight + stepOut, barY);
        p.lineTo(x1, barY);

        g.setColour(colors::RoyalGold.withAlpha(0.88f));
        g.strokePath(p, juce::PathStrokeType(1.4f, juce::PathStrokeType::mitered));

        // Inner parallel crest hairline
        juce::Path pInner;
        const float iy = barY - dir * 3.5f;
        pInner.startNewSubPath(x0 + 3.5f, iy);
        pInner.lineTo(crestLeft - stepOut + 3.5f, iy);
        pInner.lineTo(crestLeft - stepOut + 3.5f, iy - dir * 6.0f);
        pInner.lineTo(crestLeft - 3.5f, iy - dir * 6.0f);
        pInner.lineTo(crestLeft - 3.5f, barY + dir * 2.5f);
        pInner.lineTo(crestRight + 3.5f, barY + dir * 2.5f);
        pInner.lineTo(crestRight + 3.5f, iy - dir * 6.0f);
        pInner.lineTo(crestRight + stepOut - 3.5f, iy - dir * 6.0f);
        pInner.lineTo(crestRight + stepOut - 3.5f, iy);
        pInner.lineTo(x1 - 3.5f, iy);

        g.setColour(colors::RoyalGoldDim.withAlpha(0.65f));
        g.strokePath(pInner, juce::PathStrokeType(0.9f, juce::PathStrokeType::mitered));
    };

    drawMirroredBarLine(topBarY, 1.0f);
    drawMirroredBarLine(botBarY, -1.0f);

    // 4 identical mathematically mirrored 90-degree stepped Art Deco corner ornaments
    auto drawCornerOrnament = [&](float cxCorner, float cyCorner, float sx, float sy)
    {
        juce::Path c;
        c.startNewSubPath(cxCorner + sx * (cornerStep + 10.0f), cyCorner + sy * 7.0f);
        c.lineTo(cxCorner + sx * 7.0f, cyCorner + sy * 7.0f);
        c.lineTo(cxCorner + sx * 7.0f, cyCorner + sy * (cornerStep + 10.0f));
        c.startNewSubPath(cxCorner + sx * (cornerStep + 4.0f), cyCorner + sy * 11.0f);
        c.lineTo(cxCorner + sx * 11.0f, cyCorner + sy * 11.0f);
        c.lineTo(cxCorner + sx * 11.0f, cyCorner + sy * (cornerStep + 4.0f));

        g.setColour(colors::RoyalGold.withAlpha(0.75f));
        g.strokePath(c, juce::PathStrokeType(1.0f, juce::PathStrokeType::mitered));
    };

    drawCornerOrnament(x0, y0, 1.0f, 1.0f);
    drawCornerOrnament(x1, y0, -1.0f, 1.0f);
    drawCornerOrnament(x0, y1, 1.0f, -1.0f);
    drawCornerOrnament(x1, y1, -1.0f, -1.0f);

    // Subtle dark-teal flanking accent lines inside top & bottom crest
    g.setColour(colors::DeepTeal.withAlpha(0.75f));
    g.drawLine(crestLeft + 10.0f, y0 + 6.0f, crestRight - 10.0f, y0 + 6.0f, 1.0f);
    g.drawLine(crestLeft + 10.0f, y1 - 6.0f, crestRight - 10.0f, y1 - 6.0f, 1.0f);

    juce::ignoreUnused(w, h);
}

/** Draws centered symmetrical OBELISK DSP crest typography using Chonburi + Zen Tokyo Zoo. */
inline void drawObeliskBrandLogo(juce::Graphics& g, juce::Rectangle<float> area)
{
    const float fontH = std::clamp(area.getHeight() * 0.62f, 14.0f, 26.0f);
    const auto obeliskFont = BrandFonts::instance().chonburi(fontH);
    const auto dspFont = BrandFonts::instance().zenTokyoZoo(fontH * 1.02f);

    juce::GlyphArrangement obGlyphs;
    obGlyphs.addLineOfText(obeliskFont, "OBELISK", 0.0f, 0.0f);
    const float obW = obGlyphs.getBoundingBox(0, -1, true).getWidth();

    juce::GlyphArrangement dspGlyphs;
    dspGlyphs.addLineOfText(dspFont, "DSP", 0.0f, 0.0f);
    const float dspW = dspGlyphs.getBoundingBox(0, -1, true).getWidth();

    const float gap = fontH * 0.34f;
    const float totalW = obW + gap + dspW;
    const float startX = area.getCentreX() - totalW * 0.5f;

    g.setColour(colors::RoyalGold);
    g.setFont(obeliskFont);
    g.drawText("OBELISK",
               juce::Rectangle<float>(startX, area.getY(), obW + 4.0f, area.getHeight()),
               juce::Justification::centredLeft, false);

    g.setColour(colors::RoyalGoldBright);
    g.setFont(dspFont);
    g.drawText("DSP",
               juce::Rectangle<float>(startX + obW + gap, area.getY(), dspW + 4.0f, area.getHeight()),
               juce::Justification::centredLeft, false);
}
} // namespace obelisk::ui
