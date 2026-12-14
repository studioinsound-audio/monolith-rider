#include "OscilloscopeDisplay.h"
#include <algorithm>
#include <cmath>

namespace obelisk::rider
{
namespace
{
constexpr float kScopeMinDb = -66.0f;
constexpr float kScopeMaxDb = 0.0f;
} // namespace

OscilloscopeDisplay::OscilloscopeDisplay(MonolithRiderAudioProcessor& proc)
    : processor(proc), apvts(proc.getAPVTS())
{
    autoLearnButton.setClickingTogglesState(false);
    autoLearnButton.onClick = [this]
    {
        if (processor.isAutoLearnActive())
            processor.stopAndApplyAutoLearn();
        else
            processor.startAutoLearn();
        repaint();
    };
    addAndMakeVisible(autoLearnButton);
    autoLearnButton.setTooltip("AUTO LEARN: Escuta o audio enquanto a DAW toca, mede os trechos baixos e altos (ate +/-3 dB) e calibra Target e Activity Floor sem alterar a estrutura de ganho.");

    outModeButton.setToggleState(true, juce::dontSendNotification);
    diffModeButton.setToggleState(false, juce::dontSendNotification);
    outModeButton.setTooltip("OUT: Exibe a forma de onda de saida nivelada.");
    diffModeButton.setTooltip("DIFF: Destaca as curvas de Boost (verde) e Cut (cobre) aplicadas pelo Rider.");

    outModeButton.onClick = [this]
    {
        showDiffMode = false;
        outModeButton.setToggleState(true, juce::dontSendNotification);
        diffModeButton.setToggleState(false, juce::dontSendNotification);
        repaint();
    };
    diffModeButton.onClick = [this]
    {
        showDiffMode = true;
        outModeButton.setToggleState(false, juce::dontSendNotification);
        diffModeButton.setToggleState(true, juce::dontSendNotification);
        repaint();
    };
    addAndMakeVisible(outModeButton);
    addAndMakeVisible(diffModeButton);
}

void OscilloscopeDisplay::pushFrames(const dsp::ScopeFrame* frames, int count) noexcept
{
    if (frames == nullptr || count <= 0)
        return;

    for (int i = 0; i < count; ++i)
    {
        history[static_cast<size_t>(writePos)] = frames[i];
        writePos = (writePos + 1) % kHistoryLen;
    }
    repaint();
}

void OscilloscopeDisplay::tickVisuals() noexcept
{
    if (processor.isAutoLearnActive())
    {
        pulsePhase += 0.14f;
        autoLearnButton.setButtonText("LISTENING • APPLY");
        autoLearnButton.setToggleState(true, juce::dontSendNotification);
        repaint();
    }
    else if (autoLearnButton.getToggleState())
    {
        autoLearnButton.setButtonText("AUTO LEARN");
        autoLearnButton.setToggleState(false, juce::dontSendNotification);
        repaint();
    }
    else if (processor.getSidechainDb() > -60.0f)
    {
        repaint();
    }
}

juce::Rectangle<float> OscilloscopeDisplay::getScreenBounds() const noexcept
{
    return getLocalBounds().toFloat().reduced(6.0f);
}

float OscilloscopeDisplay::dbToScreenY(float db) const noexcept
{
    const auto scr = getScreenBounds();
    const float t = (kScopeMaxDb - std::clamp(db, kScopeMinDb, kScopeMaxDb)) / (kScopeMaxDb - kScopeMinDb);
    return scr.getY() + 10.0f + t * std::max(20.0f, scr.getHeight() - 20.0f);
}

float OscilloscopeDisplay::screenYToDb(float y) const noexcept
{
    const auto scr = getScreenBounds();
    const float top = scr.getY() + 10.0f;
    const float h = std::max(20.0f, scr.getHeight() - 20.0f);
    const float t = std::clamp((y - top) / h, 0.0f, 1.0f);
    return kScopeMaxDb - t * (kScopeMaxDb - kScopeMinDb);
}

void OscilloscopeDisplay::resized()
{
    const auto scr = getScreenBounds().toNearestInt();
    const int topY = scr.getY() + 8;
    const int rightX = scr.getRight() - 10;

    diffModeButton.setBounds(rightX - 42, topY, 42, 22);
    outModeButton.setBounds(rightX - 84, topY, 42, 22);
    autoLearnButton.setBounds(rightX - 216, topY, 124, 22);
}

void OscilloscopeDisplay::paint(juce::Graphics& g)
{
    const auto outer = getLocalBounds().toFloat().reduced(2.0f);
    const auto scr = getScreenBounds();

    // Outer Royal Gold + Deep Teal bezel
    g.setColour(ui::colors::RoyalGold.withAlpha(0.85f));
    g.fillRoundedRectangle(outer, 6.0f);
    g.setColour(ui::colors::DeepTeal);
    g.fillRoundedRectangle(outer.reduced(2.0f), 5.0f);
    g.setColour(ui::colors::ObsidianRecess);
    g.fillRoundedRectangle(scr, 4.0f);

    {
        juce::Graphics::ScopedSaveState clipState(g);
        juce::Path clipPath;
        clipPath.addRoundedRectangle(scr, 4.0f);
        g.reduceClipRegion(clipPath);

        // Deep smoky-teal glass tint
        juce::ColourGradient glassBg(ui::colors::DeepTealDark.withAlpha(0.42f), scr.getCentreX(), scr.getY(),
                                     ui::colors::ObsidianRecess, scr.getCentreX(), scr.getBottom(), false);
        g.setGradientFill(glassBg);
        g.fillRect(scr);

        // Subtle Art Deco gridlines
        g.setColour(ui::colors::RoyalGold.withAlpha(0.11f));
        for (int gx = 1; gx < 10; ++gx)
        {
            const float x = scr.getX() + (scr.getWidth() * static_cast<float>(gx) / 10.0f);
            g.drawLine(x, scr.getY(), x, scr.getBottom(), 0.75f);
        }
        for (float db : { -12.0f, -24.0f, -36.0f, -48.0f, -60.0f })
        {
            const float y = dbToScreenY(db);
            g.drawLine(scr.getX(), y, scr.getRight(), y, 0.75f);
        }

        // Waveform & gain curves
        const float midY = scr.getCentreY();
        const float halfH = scr.getHeight() * 0.34f;
        const float stepX = scr.getWidth() / static_cast<float>(kHistoryLen - 1);

        juce::Path waveTop;
        juce::Path waveBot;
        juce::Path boostCurve;
        juce::Path cutCurve;

        for (int i = 0; i < kHistoryLen; ++i)
        {
            const int idx = (writePos + i) % kHistoryLen;
            const auto& f = history[static_cast<size_t>(idx)];
            const float x = scr.getX() + static_cast<float>(i) * stepX;

            const float displayDb = showDiffMode ? f.inputDb : f.outputDb;
            const float amp01 = std::clamp((displayDb - kScopeMinDb) / (kScopeMaxDb - kScopeMinDb), 0.0f, 1.0f);
            const float ampPx = std::pow(amp01, 1.6f) * halfH;

            if (i == 0)
            {
                waveTop.startNewSubPath(x, midY - ampPx);
                waveBot.startNewSubPath(x, midY + ampPx);
            }
            else
            {
                waveTop.lineTo(x, midY - ampPx);
                waveBot.lineTo(x, midY + ampPx);
            }

            const float boostPx = std::max(0.0f, f.gainDb) / 12.0f * (scr.getHeight() * 0.28f);
            const float cutPx = std::max(0.0f, -f.gainDb) / 12.0f * (scr.getHeight() * 0.28f);

            const float targetYLine = dbToScreenY(apvts.getRawParameterValue(state::params::targetDb)->load());
            const float noiseYLine = dbToScreenY(apvts.getRawParameterValue(state::params::noiseFloorDb)->load());

            if (i == 0)
            {
                boostCurve.startNewSubPath(x, targetYLine - boostPx);
                cutCurve.startNewSubPath(x, noiseYLine + cutPx);
            }
            else
            {
                boostCurve.lineTo(x, targetYLine - boostPx);
                cutCurve.lineTo(x, noiseYLine + cutPx);
            }
        }

        // Fill golden waveform envelope
        juce::Path waveFill(waveTop);
        for (int i = kHistoryLen - 1; i >= 0; --i)
        {
            const int idx = (writePos + i) % kHistoryLen;
            const auto& f = history[static_cast<size_t>(idx)];
            const float x = scr.getX() + static_cast<float>(i) * stepX;
            const float displayDb = showDiffMode ? f.inputDb : f.outputDb;
            const float amp01 = std::clamp((displayDb - kScopeMinDb) / (kScopeMaxDb - kScopeMinDb), 0.0f, 1.0f);
            const float ampPx = std::pow(amp01, 1.6f) * halfH;
            waveFill.lineTo(x, midY + ampPx);
        }
        waveFill.closeSubPath();

        g.setColour(ui::colors::RoyalGold.withAlpha(0.32f));
        g.fillPath(waveFill);
        g.setColour(ui::colors::RoyalGoldBright.withAlpha(0.85f));
        g.strokePath(waveTop, juce::PathStrokeType(1.1f));
        g.strokePath(waveBot, juce::PathStrokeType(1.1f));

        // Center hairline
        g.setColour(ui::colors::RoyalGold.withAlpha(0.38f));
        g.drawLine(scr.getX(), midY, scr.getRight(), midY, 0.8f);

        // Boost (Imperial Emerald) & Cut (Copper/Crimson) gain overlay curves
        g.setColour(ui::colors::EmeraldGlow.withAlpha(showDiffMode ? 0.95f : 0.72f));
        g.strokePath(boostCurve, juce::PathStrokeType(showDiffMode ? 2.1f : 1.5f));
        g.setColour(ui::colors::CutCopper.withAlpha(showDiffMode ? 0.95f : 0.72f));
        g.strokePath(cutCurve, juce::PathStrokeType(showDiffMode ? 2.1f : 1.5f));

        // Draggable TARGET & NOISE FLOOR horizontal lines
        const float targetDb = apvts.getRawParameterValue(state::params::targetDb)->load();
        const float noiseDb = apvts.getRawParameterValue(state::params::noiseFloorDb)->load();
        const float targetY = dbToScreenY(targetDb);
        const float noiseY = dbToScreenY(noiseDb);

        auto drawGuideLine = [&](float y, juce::Colour col, const juce::String& label, float dbVal, bool highlighted)
        {
            g.setColour(col.withAlpha(highlighted ? 1.0f : 0.82f));
            g.drawLine(scr.getX() + 12.0f, y, scr.getRight() - 12.0f, y, highlighted ? 2.2f : 1.4f);

            // Left & right brass/teal drag triangles
            juce::Path leftTri;
            leftTri.addTriangle(scr.getX() + 3.0f, y - 4.5f,
                                scr.getX() + 11.0f, y,
                                scr.getX() + 3.0f, y + 4.5f);
            g.fillPath(leftTri);

            juce::Path rightTri;
            rightTri.addTriangle(scr.getRight() - 3.0f, y - 4.5f,
                                 scr.getRight() - 11.0f, y,
                                 scr.getRight() - 3.0f, y + 4.5f);
            g.fillPath(rightTri);

            g.setFont(ui::BrandFonts::instance().uiSemiBold(10.0f));
            const juce::String text = highlighted
                                          ? (label + "  " + juce::String(dbVal, 1) + " dBFS")
                                          : label;
            g.drawText(text,
                       juce::Rectangle<float>(scr.getX() + 16.0f, y - 15.0f, 175.0f, 14.0f),
                       juce::Justification::centredLeft, false);
        };

        drawGuideLine(targetY, ui::colors::RoyalGoldBright, "TARGET", targetDb,
                      currentDrag == DragTarget::TargetLine || hoveredLine == DragTarget::TargetLine);
        drawGuideLine(noiseY, ui::colors::RoyalGoldDim.interpolatedWith(ui::colors::CutCopper, 0.35f),
                      "ACTIVITY FLOOR", noiseDb,
                      currentDrag == DragTarget::NoiseFloorLine || hoveredLine == DragTarget::NoiseFloorLine);

        // Live Sidechain Mix Reference & Effective Target lines
        const float scDb = processor.getSidechainDb();
        const float scSens = apvts.getRawParameterValue(state::params::sidechainSens)->load();
        const float effTargetDb = processor.getEffectiveTargetDb();
        if (scDb > -60.0f)
        {
            const float scY = dbToScreenY(scDb);
            const float dashLengths[2] = { 6.0f, 4.0f };
            g.setColour(ui::colors::DeepTeal.brighter(0.45f));
            g.drawDashedLine(juce::Line<float>(scr.getX() + 14.0f, scY, scr.getRight() - 14.0f, scY),
                             dashLengths, 2, 1.4f);
            g.setFont(ui::BrandFonts::instance().uiSemiBold(9.5f));
            g.drawText("MIX SC " + juce::String(scDb, 1) + " dBFS",
                       juce::Rectangle<float>(scr.getRight() - 165.0f, scY - 14.0f, 150.0f, 13.0f),
                       juce::Justification::centredRight, false);

            if (scSens > 0.5f && std::abs(effTargetDb - targetDb) > 0.25f)
            {
                const float effY = dbToScreenY(effTargetDb);
                g.setColour(ui::colors::EmeraldGlow.withAlpha(0.85f));
                g.drawDashedLine(juce::Line<float>(scr.getX() + 14.0f, effY, scr.getRight() - 14.0f, effY),
                                 dashLengths, 2, 1.3f);
                g.drawText("EFF TARGET " + juce::String(effTargetDb, 1) + " dB",
                           juce::Rectangle<float>(scr.getRight() - 175.0f, effY + 1.0f, 160.0f, 13.0f),
                           juce::Justification::centredRight, false);
            }
        }

        // Top-left live RMS structure readout
        {
            const float inRms = processor.getInputRmsDb();
            const float outRms = processor.getOutputRmsDb();
            auto fmtDb = [](float db) -> juce::String
            {
                return (db <= -90.0f) ? "-inf" : juce::String(db, 1);
            };
            juce::String rmsLine = "IN: " + fmtDb(inRms) + " dBFS  |  OUT: " + fmtDb(outRms) + " dBFS";
            if (scDb > -60.0f)
                rmsLine += "  |  SC: " + fmtDb(scDb) + " dBFS";

            const auto badge = juce::Rectangle<float>(scr.getX() + 10.0f, scr.getY() + 7.0f,
                                                      std::max(180.0f, scr.getWidth() - 238.0f), 18.0f);
            g.setColour(ui::colors::Obsidian.withAlpha(0.68f));
            g.fillRoundedRectangle(badge, 3.0f);
            g.setColour(ui::colors::WarmIvory.withAlpha(0.86f));
            g.setFont(ui::BrandFonts::instance().uiSemiBold(9.5f));
            g.drawText(rmsLine, badge.reduced(6.0f, 0.0f), juce::Justification::centredLeft, false);
        }

        // Live Auto-Learn listening status overlay
        if (processor.isAutoLearnActive())
        {
            const float glowAlpha = 0.55f + 0.35f * std::sin(pulsePhase);
            g.setColour(ui::colors::RoyalGold.withAlpha(glowAlpha));
            g.drawRoundedRectangle(scr.reduced(1.5f), 3.0f, 1.5f);

            const auto liveMin = processor.getAutoLearnLiveMinDb();
            const auto liveMid = processor.getAutoLearnLiveMidDb();
            const auto liveMax = processor.getAutoLearnLiveMaxDb();
            const juce::String status = "LISTENING...  MIN: " + juce::String(liveMin, 1)
                                      + " dB   |   MID TARGET: " + juce::String(liveMid, 1)
                                      + " dB   |   MAX: " + juce::String(liveMax, 1) + " dB";

            const auto bar = juce::Rectangle<float>(scr.getX() + 10.0f, scr.getBottom() - 22.0f,
                                                    scr.getWidth() - 20.0f, 16.0f);
            g.setColour(ui::colors::Obsidian.withAlpha(0.84f));
            g.fillRoundedRectangle(bar, 3.0f);
            g.setColour(ui::colors::RoyalGoldBright);
            g.setFont(ui::BrandFonts::instance().uiSemiBold(10.0f));
            g.drawText(status, bar, juce::Justification::centred, false);
        }

        // Subtle diagonal glass highlight
        juce::Path glass;
        glass.startNewSubPath(scr.getX(), scr.getY());
        glass.lineTo(scr.getX() + scr.getWidth() * 0.45f, scr.getY());
        glass.lineTo(scr.getX() + scr.getWidth() * 0.18f, scr.getBottom());
        glass.lineTo(scr.getX(), scr.getBottom());
        glass.closeSubPath();

        juce::ColourGradient sheen(juce::Colours::white.withAlpha(0.08f), scr.getX(), scr.getY(),
                                   juce::Colours::white.withAlpha(0.0f), scr.getCentreX(), scr.getBottom(), false);
        g.setGradientFill(sheen);
        g.fillPath(glass);
    }
}

void OscilloscopeDisplay::mouseMove(const juce::MouseEvent& e)
{
    const auto scr = getScreenBounds();
    if (!scr.contains(e.position))
    {
        if (hoveredLine != DragTarget::None)
        {
            hoveredLine = DragTarget::None;
            setMouseCursor(juce::MouseCursor::NormalCursor);
            repaint();
        }
        return;
    }

    const float targetY = dbToScreenY(apvts.getRawParameterValue(state::params::targetDb)->load());
    const float noiseY = dbToScreenY(apvts.getRawParameterValue(state::params::noiseFloorDb)->load());
    const float dTarget = std::abs(e.position.y - targetY);
    const float dNoise = std::abs(e.position.y - noiseY);

    DragTarget nextHover = DragTarget::None;
    if (dTarget < 9.0f && dTarget <= dNoise)
        nextHover = DragTarget::TargetLine;
    else if (dNoise < 9.0f)
        nextHover = DragTarget::NoiseFloorLine;

    if (nextHover != hoveredLine)
    {
        hoveredLine = nextHover;
        setMouseCursor(hoveredLine != DragTarget::None
                           ? juce::MouseCursor::UpDownResizeCursor
                           : juce::MouseCursor::NormalCursor);
        repaint();
    }
}

void OscilloscopeDisplay::mouseDown(const juce::MouseEvent& e)
{
    mouseMove(e);
    currentDrag = hoveredLine;
    if (currentDrag == DragTarget::TargetLine)
    {
        dragStartDb = apvts.getRawParameterValue(state::params::targetDb)->load();
        dragStartY = e.position.y;
        if (auto* p = apvts.getParameter(state::params::targetDb))
            p->beginChangeGesture();
    }
    else if (currentDrag == DragTarget::NoiseFloorLine)
    {
        dragStartDb = apvts.getRawParameterValue(state::params::noiseFloorDb)->load();
        dragStartY = e.position.y;
        if (auto* p = apvts.getParameter(state::params::noiseFloorDb))
            p->beginChangeGesture();
    }
}

void OscilloscopeDisplay::mouseDrag(const juce::MouseEvent& e)
{
    if (currentDrag == DragTarget::None)
        return;

    const float fineScale = e.mods.isShiftDown() ? 0.25f : 1.0f;
    const float rawTargetDb = screenYToDb(dragStartY + (e.position.y - dragStartY) * fineScale);
    const float snappedDb = std::round(rawTargetDb * 10.0f) * 0.1f;

    const char* paramId = (currentDrag == DragTarget::TargetLine)
                              ? state::params::targetDb
                              : state::params::noiseFloorDb;

    if (auto* p = apvts.getParameter(paramId))
        p->setValueNotifyingHost(p->convertTo0to1(snappedDb));
    repaint();
}

void OscilloscopeDisplay::mouseUp(const juce::MouseEvent&)
{
    if (currentDrag == DragTarget::TargetLine)
    {
        if (auto* p = apvts.getParameter(state::params::targetDb))
            p->endChangeGesture();
    }
    else if (currentDrag == DragTarget::NoiseFloorLine)
    {
        if (auto* p = apvts.getParameter(state::params::noiseFloorDb))
            p->endChangeGesture();
    }
    currentDrag = DragTarget::None;
    repaint();
}
} // namespace obelisk::rider
