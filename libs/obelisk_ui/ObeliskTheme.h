#pragma once

#include <BinaryData.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <memory>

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
inline const juce::Colour WarmIvory        { 0xffF5F0E1 };
inline const juce::Colour WarmIvoryLight   { 0xffF8F4E8 };
inline const juce::Colour WarmIvoryAged    { 0xffE4DBBF };
inline const juce::Colour WarmIvoryEdge    { 0xffDDD4BC };
inline const juce::Colour AntiqueBrassDark { 0xff785E1B };
inline const juce::Colour BrassHighlight   { 0xffF2DC8F };
inline const juce::Colour Gunmetal         { 0xff252420 };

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

/** Creates an embedded vector Drawable from insound_logo.svg (zero external files). */
inline std::unique_ptr<juce::Drawable> createInSoundLogoDrawable()
{
    return juce::Drawable::createFromImageData(
        ObeliskFonts::insound_logo_svg,
        ObeliskFonts::insound_logo_svgSize);
}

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
 * Generates an aged, weathered, and finely scratched Warm Ivory Cream (#F5F0E1)
 * enamel faceplate with tea-stained patina borders and 4 corner hardware screws.
 */
inline juce::Image createAgedCreamFaceplate(int width, int height)
{
    const int w = std::max(64, width);
    const int h = std::max(64, height);
    juce::Image img(juce::Image::ARGB, w, h, true);

    const float fw = static_cast<float>(w);
    const float fh = static_cast<float>(h);

    {
        juce::Graphics g(img);
        // Warm aged ivory radial falloff + subtle tea-stained perimeter patina
        juce::ColourGradient baseGrad(colors::WarmIvoryLight, fw * 0.48f, fh * 0.42f,
                                      colors::WarmIvoryAged, fw * 0.02f, fh * 0.02f, true);
        baseGrad.addColour(0.55, colors::WarmIvory);
        baseGrad.addColour(0.88, colors::WarmIvoryAged.interpolatedWith(colors::WarmIvory, 0.25f));
        g.setGradientFill(baseGrad);
        g.fillAll();

        // Soft corner darkening / studio rack wear patina
        for (const auto corner : { juce::Point<float>(0.0f, 0.0f),
                                   juce::Point<float>(fw, 0.0f),
                                   juce::Point<float>(0.0f, fh),
                                   juce::Point<float>(fw, fh) })
        {
            juce::ColourGradient cornerWear(juce::Colour(0xff6B5A38).withAlpha(0.18f), corner.x, corner.y,
                                            juce::Colours::transparentBlack, fw * 0.5f, fh * 0.5f, true);
            g.setGradientFill(cornerWear);
            g.fillAll();
        }
    }

    // Fast deterministic pixel enamel grain & subtle patina speckles
    {
        juce::Image::BitmapData bd(img, juce::Image::BitmapData::readWrite);
        juce::Random rng(20261215);
        for (int y = 0; y < h; ++y)
        {
            const float rowStreak = (rng.nextFloat() - 0.5f) * 3.0f;
            for (int x = 0; x < w; ++x)
            {
                const float grain = (rng.nextFloat() - 0.5f) * 7.5f + rowStreak;
                const float speckle = (rng.nextFloat() > 0.9965f) ? -14.0f : 0.0f;
                const int delta = static_cast<int>(grain + speckle);
                if (delta != 0)
                {
                    auto px = bd.getPixelColour(x, y);
                    const auto r = static_cast<juce::uint8>(std::clamp(static_cast<int>(px.getRed()) + delta, 0, 255));
                    const auto gr = static_cast<juce::uint8>(std::clamp(static_cast<int>(px.getGreen()) + delta, 0, 255));
                    const auto bl = static_cast<juce::uint8>(std::clamp(static_cast<int>(px.getBlue()) + delta - (speckle < 0.0f ? 3 : 0), 0, 255));
                    bd.setPixelColour(x, y, juce::Colour::fromRGBA(r, gr, bl, 255));
                }
            }
        }
    }

    // Deterministic studio wear scratches & 4 corner mounting screws
    {
        juce::Graphics g(img);
        juce::Random rng(908172);
        const auto scratchDark = juce::Colour(0xff5A4F3C);
        const auto scratchLight = juce::Colour(0xffFFFDF7);

        for (int s = 0; s < 45; ++s)
        {
            // Bias slightly toward edges, corners, and lower control area
            float sx = rng.nextFloat() * fw;
            float sy = rng.nextFloat() * fh;
            if (s < 24)
            {
                const int zone = s % 4;
                if (zone == 0) sx = rng.nextFloat() * (fw * 0.16f);
                else if (zone == 1) sx = fw * 0.84f + rng.nextFloat() * (fw * 0.16f);
                else if (zone == 2) sy = fh * 0.72f + rng.nextFloat() * (fh * 0.25f);
                else sy = rng.nextFloat() * (fh * 0.18f);
            }

            const float len = 14.0f + rng.nextFloat() * 52.0f;
            const float ang = (rng.nextFloat() - 0.5f) * 1.15f + (s % 5 == 0 ? 1.57f : 0.0f);
            const float ex = sx + std::cos(ang) * len;
            const float ey = sy + std::sin(ang) * len;
            const float mx = (sx + ex) * 0.5f + (rng.nextFloat() - 0.5f) * 6.0f;
            const float my = (sy + ey) * 0.5f + (rng.nextFloat() - 0.5f) * 6.0f;

            juce::Path p;
            p.startNewSubPath(sx, sy);
            p.quadraticTo(mx, my, ex, ey);

            const float alpha = 0.09f + rng.nextFloat() * 0.10f;
            g.setColour(scratchDark.withAlpha(alpha));
            g.strokePath(p, juce::PathStrokeType(0.85f));

            juce::Path pHi(p);
            pHi.applyTransform(juce::AffineTransform::translation(0.6f, 0.8f));
            g.setColour(scratchLight.withAlpha(0.28f));
            g.strokePath(pHi, juce::PathStrokeType(0.7f));
        }

        // Edge scuffing / micro wear marks along top/bottom rim
        g.setColour(scratchDark.withAlpha(0.14f));
        g.drawRect(0.5f, 0.5f, fw - 1.0f, fh - 1.0f, 1.5f);

        // 4 miniature machined corner rivets / slotted screws
        const float inset = 9.0f;
        const std::array<juce::Point<float>, 4> screwPts = {
            juce::Point<float>(inset, inset),
            juce::Point<float>(fw - inset, inset),
            juce::Point<float>(inset, fh - inset),
            juce::Point<float>(fw - inset, fh - inset)
        };
        const float screwAngles[4] = { 0.62f, -0.48f, -0.75f, 0.42f };

        for (size_t idx = 0; idx < screwPts.size(); ++idx)
        {
            const auto pt = screwPts[idx];
            const float r = 3.2f;
            g.setColour(juce::Colours::black.withAlpha(0.32f));
            g.fillEllipse(pt.x - r + 0.8f, pt.y - r + 1.0f, r * 2.0f, r * 2.0f);

            juce::ColourGradient screwGrad(colors::BrassHighlight, pt.x - r, pt.y - r,
                                           colors::AntiqueBrassDark, pt.x + r, pt.y + r, false);
            g.setGradientFill(screwGrad);
            g.fillEllipse(pt.x - r, pt.y - r, r * 2.0f, r * 2.0f);

            g.setColour(colors::Obsidian.withAlpha(0.75f));
            g.drawEllipse(pt.x - r, pt.y - r, r * 2.0f, r * 2.0f, 0.7f);

            const float sa = screwAngles[idx];
            const float dx = std::cos(sa) * (r * 0.72f);
            const float dy = std::sin(sa) * (r * 0.72f);
            g.setColour(colors::Obsidian.withAlpha(0.85f));
            g.drawLine(pt.x - dx, pt.y - dy, pt.x + dx, pt.y + dy, 1.1f);
        }
    }

    return img;
}

/**
 * Draws the unified, mathematically mirrored 90-degree stepped double-hairline
 * Art Deco brass & teal frame for the Light Aged Vintage InSound audio faceplate.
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

    const auto brassMain = colors::RoyalGold.darker(0.14f);
    const auto brassDim = colors::AntiqueBrassDark;

    // Subtle recessed aged parchment tint in header & footer bands
    g.setColour(colors::WarmIvoryAged.withAlpha(0.45f));
    g.fillRect(x0, y0, x1 - x0, topBarY - y0);
    g.fillRect(x0, botBarY, x1 - x0, y1 - botBarY);

    // Central stepped crest fills (top & mirrored bottom) with soft cast shadow + bright ivory plate
    auto buildCrestPath = [&](bool isTop) -> juce::Path
    {
        juce::Path p;
        if (isTop)
        {
            p.startNewSubPath(crestLeft - stepOut, y0);
            p.lineTo(crestRight + stepOut, y0);
            p.lineTo(crestRight + stepOut, topBarY - 6.0f);
            p.lineTo(crestRight, topBarY - 6.0f);
            p.lineTo(crestRight, topBarY + 6.0f);
            p.lineTo(crestLeft, topBarY + 6.0f);
            p.lineTo(crestLeft, topBarY - 6.0f);
            p.lineTo(crestLeft - stepOut, topBarY - 6.0f);
        }
        else
        {
            p.startNewSubPath(crestLeft - stepOut, y1);
            p.lineTo(crestRight + stepOut, y1);
            p.lineTo(crestRight + stepOut, botBarY + 6.0f);
            p.lineTo(crestRight, botBarY + 6.0f);
            p.lineTo(crestRight, botBarY - 6.0f);
            p.lineTo(crestLeft, botBarY - 6.0f);
            p.lineTo(crestLeft, botBarY + 6.0f);
            p.lineTo(crestLeft - stepOut, botBarY + 6.0f);
        }
        p.closeSubPath();
        return p;
    };

    for (bool isTop : { true, false })
    {
        auto crestFill = buildCrestPath(isTop);
        juce::Path shadow(crestFill);
        shadow.applyTransform(juce::AffineTransform::translation(0.8f, isTop ? 1.8f : -1.2f));
        g.setColour(juce::Colours::black.withAlpha(0.14f));
        g.fillPath(shadow);

        g.setColour(colors::WarmIvoryLight);
        g.fillPath(crestFill);
    }

    // Outer continuous stepped rectangular border
    juce::Path outerBorder;
    outerBorder.addRoundedRectangle(x0, y0, x1 - x0, y1 - y0, 3.0f);
    g.setColour(brassMain.withAlpha(0.92f));
    g.strokePath(outerBorder, juce::PathStrokeType(1.5f));

    // Inner parallel border (3.5 px inset)
    juce::Path innerBorder;
    innerBorder.addRoundedRectangle(x0 + 3.5f, y0 + 3.5f, (x1 - x0) - 7.0f, (y1 - y0) - 7.0f, 2.0f);
    g.setColour(brassDim.withAlpha(0.75f));
    g.strokePath(innerBorder, juce::PathStrokeType(0.9f));

    // Unified 90-degree stepped separator + crest contour (exact X symmetry)
    auto drawMirroredBarLine = [&](float barY, float dir)
    {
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

        g.setColour(brassMain);
        g.strokePath(p, juce::PathStrokeType(1.5f, juce::PathStrokeType::mitered));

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

        g.setColour(brassDim.withAlpha(0.75f));
        g.strokePath(pInner, juce::PathStrokeType(0.95f, juce::PathStrokeType::mitered));

        // Deep Teal Art Deco accent trim strip along header/footer wings
        g.setColour(colors::DeepTeal.withAlpha(0.88f));
        g.drawLine(x0 + 4.0f, barY + dir * 2.4f, crestLeft - stepOut - 2.0f, barY + dir * 2.4f, 1.8f);
        g.drawLine(crestRight + stepOut + 2.0f, barY + dir * 2.4f, x1 - 4.0f, barY + dir * 2.4f, 1.8f);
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

        g.setColour(brassMain.withAlpha(0.85f));
        g.strokePath(c, juce::PathStrokeType(1.05f, juce::PathStrokeType::mitered));
    };

    drawCornerOrnament(x0, y0, 1.0f, 1.0f);
    drawCornerOrnament(x1, y0, -1.0f, 1.0f);
    drawCornerOrnament(x0, y1, 1.0f, -1.0f);
    drawCornerOrnament(x1, y1, -1.0f, -1.0f);

    // Subtle Deep Teal flanking accent hairlines inside top & bottom crest
    g.setColour(colors::DeepTeal.withAlpha(0.75f));
    g.drawLine(crestLeft + 10.0f, y0 + 5.5f, crestRight - 10.0f, y0 + 5.5f, 1.1f);
    g.drawLine(crestLeft + 10.0f, y1 - 5.5f, crestRight - 10.0f, y1 - 5.5f, 1.1f);

    juce::ignoreUnused(w, h);
}

/** Draws centered embedded vector InSound audio logo inside the bottom crest. */
inline void drawInSoundBrandLogo(juce::Graphics& g,
                                 juce::Rectangle<float> area,
                                 juce::Drawable* cachedDrawable = nullptr)
{
    if (cachedDrawable != nullptr)
    {
        cachedDrawable->drawWithin(g, area.reduced(6.0f, 2.5f), juce::RectanglePlacement::centred, 1.0f);
        return;
    }

    if (auto owned = createInSoundLogoDrawable())
    {
        owned->drawWithin(g, area.reduced(6.0f, 2.5f), juce::RectanglePlacement::centred, 1.0f);
        return;
    }

    // Fallback text only if SVG parsing fails unexpectedly
    g.setColour(colors::Obsidian);
    g.setFont(BrandFonts::instance().uiSemiBold(14.0f));
    g.drawText("InSound audio", area, juce::Justification::centred, false);
}

/** Legacy alias kept for compatibility. */
inline void drawObeliskBrandLogo(juce::Graphics& g, juce::Rectangle<float> area)
{
    drawInSoundBrandLogo(g, area);
}
} // namespace obelisk::ui
