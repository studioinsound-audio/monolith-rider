#pragma once

#include <BinaryData.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <utility>

namespace obelisk::ui
{
namespace colors
{
// Primary Minimalist Surfaces & Structure (75%)
inline const juce::Colour ChassisBase      { 0xffF4F3EF }; // Off-White Quente
inline const juce::Colour ModuleSurface    { 0xffE7E5DF }; // Cinza Pedra Claro
inline const juce::Colour CardElevated     { 0xffECEAE4 }; // Card / Painel Elevado
inline const juce::Colour BorderTrack      { 0xffD0CDC4 }; // Cinza Médio Suave
inline const juce::Colour ButtonIdle       { 0xffFAF9F6 }; // Off-White Elevado

// Brand & Technical Accents (10% Amber + 15% Dark/Petrol)
inline const juce::Colour BrandAmber       { 0xffF5B400 }; // Âmbar Solar
inline const juce::Colour BrandAmberBright { 0xffFFCA28 }; // Amarelo Ouro Vivo
inline const juce::Colour BrandAmberDark   { 0xffC98A00 }; // Ocre Queimado
inline const juce::Colour TechPetrol       { 0xff162B40 }; // Azul Petróleo Escuro

// Typography & Alert States
inline const juce::Colour TextPrimary      { 0xff1E2024 }; // Grafite Profundo
inline const juce::Colour TextSecondary    { 0xff686B73 }; // Cinza Ardósia
inline const juce::Colour FloorTerracotta  { 0xffD96B43 }; // Terracota / Coral Suave
inline const juce::Colour ClipRed          { 0xffD9383A }; // Vermelho Sinal

// Clean backward-compatible semantic aliases
inline const juce::Colour Obsidian         = TextPrimary;
inline const juce::Colour ObsidianPanel    = TechPetrol;
inline const juce::Colour ObsidianRecess   = TechPetrol;
inline const juce::Colour DeepTeal         = TechPetrol;
inline const juce::Colour DeepTealDark     = TechPetrol;
inline const juce::Colour ImperialEmerald  = BrandAmber;
inline const juce::Colour EmeraldGlow      = BrandAmber;
inline const juce::Colour RoyalGold        = BrandAmber;
inline const juce::Colour RoyalGoldDim     = BrandAmberDark;
inline const juce::Colour RoyalGoldBright  = BrandAmberBright;
inline const juce::Colour WarmIvory        = ChassisBase;
inline const juce::Colour WarmIvoryLight   = ButtonIdle;
inline const juce::Colour AntiqueBrassDark = BrandAmberDark;
inline const juce::Colour AlertCrimson     = ClipRed;
inline const juce::Colour CutCopper        = FloorTerracotta;
} // namespace colors

/** Embedded Google Fonts stack: Urbanist (display), Montserrat (labels), Poppins (numeric). */
class BrandFonts
{
public:
    static BrandFonts& instance()
    {
        static BrandFonts f;
        return f;
    }

    juce::Font displayBold(float height) const
    {
        return juce::Font(juce::FontOptions(urbanistBoldTypeface).withHeight(height));
    }

    juce::Font displaySemiBold(float height) const
    {
        return juce::Font(juce::FontOptions(urbanistSemiBoldTypeface).withHeight(height));
    }

    juce::Font labelSemiBold(float height) const
    {
        return juce::Font(juce::FontOptions(montserratSemiBoldTypeface).withHeight(height));
    }

    juce::Font numericMedium(float height) const
    {
        return juce::Font(juce::FontOptions(poppinsMediumTypeface).withHeight(height));
    }

    juce::Font numericSemiBold(float height) const
    {
        return juce::Font(juce::FontOptions(poppinsSemiBoldTypeface).withHeight(height));
    }

    // Legacy compatibility helpers
    juce::Font uiSemiBold(float height) const { return labelSemiBold(height); }
    juce::Font uiRegular(float height) const { return numericMedium(height); }

private:
    BrandFonts()
    {
        urbanistBoldTypeface = juce::Typeface::createSystemTypefaceFor(
            ObeliskFonts::UrbanistBold_ttf, ObeliskFonts::UrbanistBold_ttfSize);
        urbanistSemiBoldTypeface = juce::Typeface::createSystemTypefaceFor(
            ObeliskFonts::UrbanistSemiBold_ttf, ObeliskFonts::UrbanistSemiBold_ttfSize);
        montserratSemiBoldTypeface = juce::Typeface::createSystemTypefaceFor(
            ObeliskFonts::MontserratSemiBold_ttf, ObeliskFonts::MontserratSemiBold_ttfSize);
        poppinsMediumTypeface = juce::Typeface::createSystemTypefaceFor(
            ObeliskFonts::PoppinsMedium_ttf, ObeliskFonts::PoppinsMedium_ttfSize);
        poppinsSemiBoldTypeface = juce::Typeface::createSystemTypefaceFor(
            ObeliskFonts::PoppinsSemiBold_ttf, ObeliskFonts::PoppinsSemiBold_ttfSize);
    }

    juce::Typeface::Ptr urbanistBoldTypeface;
    juce::Typeface::Ptr urbanistSemiBoldTypeface;
    juce::Typeface::Ptr montserratSemiBoldTypeface;
    juce::Typeface::Ptr poppinsMediumTypeface;
    juce::Typeface::Ptr poppinsSemiBoldTypeface;
};

/** Draws a minimalist elevated hardware module card with soft diffused drop shadow. */
inline void drawElevatedCard(juce::Graphics& g,
                             juce::Rectangle<float> bounds,
                             float radius = 10.0f,
                             juce::Colour fill = colors::CardElevated)
{
    for (const auto& pass : { std::pair<float, float>{ 5.5f, 0.035f },
                              std::pair<float, float>{ 3.2f, 0.065f },
                              std::pair<float, float>{ 1.5f, 0.105f } })
    {
        g.setColour(juce::Colours::black.withAlpha(pass.second));
        g.fillRoundedRectangle(bounds.translated(0.0f, pass.first), radius + 0.5f);
    }

    g.setColour(fill);
    g.fillRoundedRectangle(bounds, radius);

    // Subtle crisp top catchlight + outer border
    g.setColour(juce::Colours::white.withAlpha(0.55f));
    g.drawLine(bounds.getX() + radius, bounds.getY() + 0.9f,
               bounds.getRight() - radius, bounds.getY() + 0.9f, 1.0f);

    g.setColour(colors::BorderTrack);
    g.drawRoundedRectangle(bounds, radius, 1.0f);
}

/** Creates an embedded vector Drawable from insound_logo.svg (zero external files). */
inline std::unique_ptr<juce::Drawable> createInSoundLogoDrawable()
{
    return juce::Drawable::createFromImageData(
        ObeliskFonts::insound_logo_svg,
        ObeliskFonts::insound_logo_svgSize);
}

/** Draws centered embedded vector InSound audio logo inside the footer area. */
inline void drawInSoundBrandLogo(juce::Graphics& g,
                                 juce::Rectangle<float> area,
                                 juce::Drawable* cachedDrawable = nullptr)
{
    if (cachedDrawable != nullptr)
    {
        cachedDrawable->drawWithin(g, area, juce::RectanglePlacement::centred, 1.0f);
        return;
    }

    if (auto owned = createInSoundLogoDrawable())
    {
        owned->drawWithin(g, area, juce::RectanglePlacement::centred, 1.0f);
        return;
    }

    g.setColour(colors::TextPrimary);
    g.setFont(BrandFonts::instance().displayBold(14.0f));
    g.drawText("InSound audio", area, juce::Justification::centred, false);
}
} // namespace obelisk::ui
