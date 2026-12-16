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
    outModeButton.setButtonStyle(ui::ObeliskPillButton::ButtonStyle::StandardLight);
    outModeButton.setSegmentEdge(ui::ObeliskPillButton::SegmentEdge::Left);
    diffModeButton.setButtonStyle(ui::ObeliskPillButton::ButtonStyle::StandardLight);
    diffModeButton.setSegmentEdge(ui::ObeliskPillButton::SegmentEdge::Right);

    outModeButton.setToggleState(true, juce::dontSendNotification);
    diffModeButton.setToggleState(false, juce::dontSendNotification);
    applyLanguage(state::Language::English);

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

void OscilloscopeDisplay::applyLanguage(state::Language lang)
{
    outModeButton.setTooltip(state::getText(state::TextId::TooltipScopeOut, lang));
    diffModeButton.setTooltip(state::getText(state::TextId::TooltipScopeDiff, lang));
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
        repaint();
    }
    else if (processor.getSidechainDb() > -60.0f)
    {
        repaint();
    }
}

juce::Rectangle<float> OscilloscopeDisplay::getScreenBounds() const noexcept
{
    return getLocalBounds().toFloat().reduced(23.0f, 10.0f);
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
}

void OscilloscopeDisplay::paint(juce::Graphics& g)
{
    const auto outer = getLocalBounds().toFloat().reduced(3.0f, 2.0f);
    const auto scr = getScreenBounds();

    // Outer elevated light module card (#ECEAE4)
    ui::drawElevatedCard(g, outer, 10.0f, ui::colors::CardElevated);

    // Inner recessed screen (#E7E5DF Cinza Pedra Claro)
    g.setColour(ui::colors::ModuleSurface);
    g.fillRoundedRectangle(scr, 5.0f);

    {
        juce::Graphics::ScopedSaveState clipState(g);
        juce::Path clipPath;
        clipPath.addRoundedRectangle(scr, 5.0f);
        g.reduceClipRegion(clipPath);

        // Subtle gridlines (#D0CDC4)
        g.setColour(ui::colors::BorderTrack.withAlpha(0.45f));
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

        const float targetDb = apvts.getRawParameterValue(state::params::targetDb)->load();
        const float noiseDb = apvts.getRawParameterValue(state::params::noiseFloorDb)->load();
        const float targetYLine = dbToScreenY(targetDb);
        const float noiseYLine = dbToScreenY(noiseDb);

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

            const float boostPx = std::max(0.0f, f.gainDb) / 12.0f * (scr.getHeight() * 0.25f);
            const float cutPx = std::max(0.0f, -f.gainDb) / 12.0f * (scr.getHeight() * 0.25f);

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

        // Warm Solar Amber waveform envelope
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

        g.setColour(ui::colors::BrandAmber.withAlpha(0.55f));
        g.fillPath(waveFill);
        g.setColour(ui::colors::BrandAmberDark.withAlpha(0.85f));
        g.strokePath(waveTop, juce::PathStrokeType(1.0f));
        g.strokePath(waveBot, juce::PathStrokeType(1.0f));

        // Center baseline
        g.setColour(ui::colors::BrandAmberDark.withAlpha(0.35f));
        g.drawLine(scr.getX(), midY, scr.getRight(), midY, 0.85f);

        // Diff mode boost/cut curves
        if (showDiffMode)
        {
            g.setColour(ui::colors::BrandAmberDark.withAlpha(0.95f));
            g.strokePath(boostCurve, juce::PathStrokeType(2.0f));
            g.setColour(ui::colors::FloorTerracotta.withAlpha(0.95f));
            g.strokePath(cutCurve, juce::PathStrokeType(2.0f));
        }

        // Horizontal guide lines inside screen
        auto drawGuideLine = [&](float y, juce::Colour col, const juce::String& label, float dbVal, bool highlighted, bool labelBelow)
        {
            g.setColour(col.withAlpha(highlighted ? 1.0f : 0.82f));
            g.drawLine(scr.getX(), y, scr.getRight(), y, highlighted ? 2.0f : 1.3f);

            g.setFont(ui::BrandFonts::instance().labelSemiBold(10.0f));
            const juce::String text = highlighted
                                          ? (label + "  " + juce::String(dbVal, 1) + " dBFS")
                                          : label;
            const float labelY = labelBelow ? (y + 2.0f) : (y - 15.0f);
            g.drawText(text,
                       juce::Rectangle<float>(scr.getX() + 10.0f, labelY, 185.0f, 14.0f),
                       juce::Justification::centredLeft, false);
        };

        drawGuideLine(targetYLine, ui::colors::BrandAmberDark, "TARGET", targetDb,
                      currentDrag == DragTarget::TargetLine || hoveredLine == DragTarget::TargetLine, false);
        drawGuideLine(noiseYLine, ui::colors::FloorTerracotta, "ACTIVITY FLOOR", noiseDb,
                      currentDrag == DragTarget::NoiseFloorLine || hoveredLine == DragTarget::NoiseFloorLine, true);

        // Live Sidechain Mix Reference & Effective Target lines
        const float scDb = processor.getSidechainDb();
        const float scSens = apvts.getRawParameterValue(state::params::sidechainSens)->load();
        const float effTargetDb = processor.getEffectiveTargetDb();
        if (scDb > -60.0f)
        {
            const float scY = dbToScreenY(scDb);
            const float dashLengths[2] = { 6.0f, 4.0f };
            g.setColour(ui::colors::TechPetrol.withAlpha(0.65f));
            g.drawDashedLine(juce::Line<float>(scr.getX() + 8.0f, scY, scr.getRight() - 8.0f, scY),
                             dashLengths, 2, 1.3f);
            g.setFont(ui::BrandFonts::instance().labelSemiBold(9.5f));
            g.drawText("MIX SC " + juce::String(scDb, 1) + " dBFS",
                       juce::Rectangle<float>(scr.getRight() - 160.0f, scY - 14.0f, 150.0f, 13.0f),
                       juce::Justification::centredRight, false);

            if (scSens > 0.5f && std::abs(effTargetDb - targetDb) > 0.25f)
            {
                const float effY = dbToScreenY(effTargetDb);
                g.setColour(ui::colors::TechPetrol.withAlpha(0.85f));
                g.drawDashedLine(juce::Line<float>(scr.getX() + 8.0f, effY, scr.getRight() - 8.0f, effY),
                                 dashLengths, 2, 1.3f);
                g.drawText("EFF TARGET " + juce::String(effTargetDb, 1) + " dB",
                           juce::Rectangle<float>(scr.getRight() - 170.0f, effY + 1.0f, 160.0f, 13.0f),
                           juce::Justification::centredRight, false);
            }
        }

        // Live Auto-Learn listening feedback bar (only while active)
        if (processor.isAutoLearnActive())
        {
            const float glowAlpha = 0.55f + 0.35f * std::sin(pulsePhase);
            g.setColour(ui::colors::BrandAmber.withAlpha(glowAlpha));
            g.drawRoundedRectangle(scr.reduced(1.0f), 4.0f, 1.8f);

            const auto liveMin = processor.getAutoLearnLiveMinDb();
            const auto liveMid = processor.getAutoLearnLiveMidDb();
            const auto liveMax = processor.getAutoLearnLiveMaxDb();
            const juce::String status = "LISTENING...  MIN: " + juce::String(liveMin, 1)
                                      + " dB   |   MID TARGET: " + juce::String(liveMid, 1)
                                      + " dB   |   MAX: " + juce::String(liveMax, 1) + " dB";

            const auto bar = juce::Rectangle<float>(scr.getX() + 10.0f, scr.getBottom() - 22.0f,
                                                    scr.getWidth() - 20.0f, 16.0f);
            g.setColour(ui::colors::TechPetrol.withAlpha(0.92f));
            g.fillRoundedRectangle(bar, 4.0f);
            g.setColour(ui::colors::BrandAmberBright);
            g.setFont(ui::BrandFonts::instance().numericMedium(10.0f));
            g.drawText(status, bar, juce::Justification::centred, false);
        }
    }

    // Screen border
    g.setColour(ui::colors::BorderTrack);
    g.drawRoundedRectangle(scr, 5.0f, 1.0f);

    // Clean outline side-margin drag triangles matching mockup_plugin.jpeg
    const float targetDb = apvts.getRawParameterValue(state::params::targetDb)->load();
    const float noiseDb = apvts.getRawParameterValue(state::params::noiseFloorDb)->load();

    auto drawMarginTriangles = [&](float y, bool highlighted, juce::Colour activeCol)
    {
        const float lx = scr.getX() - 4.0f;
        const float rx = scr.getRight() + 4.0f;

        juce::Path leftTri;
        leftTri.addTriangle(lx - 8.5f, y - 4.8f, lx, y, lx - 8.5f, y + 4.8f);

        juce::Path rightTri;
        rightTri.addTriangle(rx + 8.5f, y - 4.8f, rx, y, rx + 8.5f, y + 4.8f);

        if (highlighted)
        {
            g.setColour(activeCol);
            g.fillPath(leftTri);
            g.fillPath(rightTri);
        }
        else
        {
            g.setColour(ui::colors::TextSecondary);
            g.strokePath(leftTri, juce::PathStrokeType(1.3f));
            g.strokePath(rightTri, juce::PathStrokeType(1.3f));
        }
    };

    drawMarginTriangles(dbToScreenY(targetDb),
                        currentDrag == DragTarget::TargetLine || hoveredLine == DragTarget::TargetLine,
                        ui::colors::BrandAmber);
    drawMarginTriangles(dbToScreenY(noiseDb),
                        currentDrag == DragTarget::NoiseFloorLine || hoveredLine == DragTarget::NoiseFloorLine,
                        ui::colors::FloorTerracotta);
}

void OscilloscopeDisplay::mouseMove(const juce::MouseEvent& e)
{
    const auto hitArea = getLocalBounds().toFloat().reduced(4.0f, 8.0f);
    if (!hitArea.contains(e.position))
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
