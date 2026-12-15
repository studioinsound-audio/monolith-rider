#include "PluginEditor.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace obelisk::rider
{
namespace
{
constexpr int kDefaultW = 1040;
constexpr int kDefaultH = 585;
constexpr float kHeaderHeight = 52.0f;
constexpr float kCrestWidth = 240.0f;
} // namespace

MonolithRiderAudioProcessorEditor::MonolithRiderAudioProcessorEditor(MonolithRiderAudioProcessor& proc)
    : AudioProcessorEditor(&proc),
      processor(proc),
      apvts(proc.getAPVTS()),
      oscilloscope(proc),
      targetKnob("TARGET", apvts, state::params::targetDb, "dB"),
      noiseKnob("FLOOR", apvts, state::params::noiseFloorDb, "dB"),
      speedKnob("SPEED", apvts, state::params::speed, "%"),
      mixKnob("MIX", apvts, state::params::mix, "%"),
      perceptualKnob("EAR WEIGHT", apvts, state::params::perceptual, "%"),
      sidechainKnob("SIDECHAIN", apvts, state::params::sidechainSens, "%"),
      outputKnob("OUTPUT", apvts, state::params::outputDb, "dB"),
      advancedDrawer(proc)
{
    setLookAndFeel(&lookAndFeel);
    brandLogoDrawable = ui::createInSoundLogoDrawable();

    // Header: Presets & A/B
    prevPresetBtn.onClick = [this]
    {
        const int n = processor.getNumPrograms();
        if (n > 0)
        {
            processor.setCurrentProgram((processor.getCurrentProgram() - 1 + n) % n);
            syncUiFromProcessorState();
        }
    };
    nextPresetBtn.onClick = [this]
    {
        const int n = processor.getNumPrograms();
        if (n > 0)
        {
            processor.setCurrentProgram((processor.getCurrentProgram() + 1) % n);
            syncUiFromProcessorState();
        }
    };
    presetNameBtn.onClick = [this] { openPresetMenu(); };

    slotABtn.onClick = [this]
    {
        processor.getABManager().selectSlot(0, apvts);
        syncUiFromProcessorState();
    };
    slotBBtn.onClick = [this]
    {
        processor.getABManager().selectSlot(1, apvts);
        syncUiFromProcessorState();
    };

    liveModeBtn.onClick   = [this] { setChoiceParameter(state::params::latencyMode, 0); };
    studioModeBtn.onClick = [this] { setChoiceParameter(state::params::latencyMode, 1); };
    tooltipToggleBtn.onClick = [this]
    {
        processor.setTooltipsEnabled(!processor.isTooltipsEnabled());
        applyTooltipPreference();
    };
    advDrawerBtn.onClick  = [this]
    {
        drawerOpen = !drawerOpen;
        advDrawerBtn.setToggleState(drawerOpen, juce::dontSendNotification);
        advancedDrawer.setVisible(drawerOpen);
        if (drawerOpen)
            advancedDrawer.syncChoiceButtons();
        repaint();
    };

    advancedDrawer.onCloseRequested = [this]
    {
        drawerOpen = false;
        advDrawerBtn.setToggleState(false, juce::dontSendNotification);
        advancedDrawer.setVisible(false);
        repaint();
    };

    for (auto* b : { &prevPresetBtn, &presetNameBtn, &nextPresetBtn, &slotABtn, &slotBBtn,
                     &liveModeBtn, &studioModeBtn, &tooltipToggleBtn, &advDrawerBtn })
        addAndMakeVisible(*b);

    addAndMakeVisible(inputVu);
    addAndMakeVisible(outputVu);
    addAndMakeVisible(oscilloscope);
    addAndMakeVisible(riderFader);

    riderFader.onManualTouch = [this](bool touched, float db)
    {
        processor.setManualFaderTouch(touched, db);
    };
    riderFader.onManualValueEntered = [this](float db)
    {
        if (auto* p = apvts.getParameter(state::params::riderGainDb))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost(p->convertTo0to1(std::clamp(db, -12.0f, 6.0f)));
            p->endChangeGesture();
        }
    };

    for (auto* k : { &targetKnob, &noiseKnob, &speedKnob, &mixKnob, &perceptualKnob, &sidechainKnob, &outputKnob })
        addAndMakeVisible(*k);

    targetKnob.setTooltipText("TARGET (dBFS RMS): Nivel alvo da voz. Padrao -18 dBFS = 0 VU na mesa analogica. Ajuste para manter a estrutura de ganho original.");
    noiseKnob.setTooltipText("ACTIVITY FLOOR (dBFS): Nivel minimo de voz ativa. Abaixo dele o fader entra em Pausa (PAUSE) e nao tenta levantar respiracoes ou silencio.");
    speedKnob.setTooltipText("SPEED (%): Velocidade da mao no fader. Baixo = fraseado longo e suave; Alto = acompanhamento rapido palavra por palavra.");
    mixKnob.setTooltipText("MIX (%): Intensidade do movimento automatico do Rider (0% = desligado, 100% = atuacao completa).");
    perceptualKnob.setTooltipText("EAR WEIGHT (%): Ponderacao auditiva (curva K-weighting compensada a 1 kHz). Foca na presenca percebida pelo ouvido sem alterar o ganho medio.");
    sidechainKnob.setTooltipText("SIDECHAIN (%): Quanto o volume da Mix/Sidechain controla o Target (Follow) ou atenua o canal (Duck). 0% = usa apenas o Target manual.");
    outputKnob.setTooltipText("OUTPUT (dB): Trim de ganho final pos-riding.");

    liveModeBtn.setTooltip("LIVE 0ms: Latencia zero real para palco ou gravacao monitorada.");
    studioModeBtn.setTooltip("STUDIO: Look-ahead de 10 ms para antecipar frases sem comprimir transientes.");
    tooltipToggleBtn.setTooltip("AJUDA (?): Liga ou desliga as mensagens de dica ao passar o mouse sobre os botoes e knobs.");
    advDrawerBtn.setTooltip("ADV: Abre ajustes finos de Range Min/Max, Pausa (Pause Gain/Mode), Filtros do Detector (HP/LP) e Listen.");
    autoOffBtn.setTooltip("OFF: Motor interno controla o fader sem ler nem gravar automacao na DAW.");
    autoWriteBtn.setTooltip("WRITE: Grava uma unica curva 'Rider Fader' calibrada a 0 dB = 85%. Serve tanto para o modo READ do plugin quanto para copiar direto para o fader de volume da track no Ableton/DAW sem queda de volume.");
    autoReadBtn.setTooltip("READ: Desliga o motor automatico e segue fielmente a automacao gravada em 'Rider Fader' na DAW.");
    dirBothBtn.setTooltip("BOTH: Permite aumentar trechos baixos e abaixar trechos altos.");
    dirBoostBtn.setTooltip("BOOST: Apenas aumenta trechos baixos (nunca reduz abaixo de 0 dB).");
    dirCutBtn.setTooltip("CUT: Apenas reduz trechos altos (nunca sobe acima de 0 dB).");
    scFollowBtn.setTooltip("FOLLOW: O Target da voz acompanha o volume geral do bus Sidechain.");
    scDuckBtn.setTooltip("DUCK: Atenua o canal principal proporcionalmente quando o Sidechain toca.");
    riderFader.setTooltip("RIDER FADER: Fader motorizado de mesa analogica. Segure com o mouse para assumir manualmente ou duplo clique no visor dB.");

    // Footer: Automation, Gain Direction, Sidechain Mode
    autoOffBtn.onClick   = [this] { setChoiceParameter(state::params::automationMode, 0); };
    autoWriteBtn.onClick = [this] { setChoiceParameter(state::params::automationMode, 1); };
    autoReadBtn.onClick  = [this] { setChoiceParameter(state::params::automationMode, 2); };

    dirBothBtn.onClick   = [this] { setChoiceParameter(state::params::gainDirection, 0); };
    dirBoostBtn.onClick  = [this] { setChoiceParameter(state::params::gainDirection, 1); };
    dirCutBtn.onClick    = [this] { setChoiceParameter(state::params::gainDirection, 2); };

    scFollowBtn.onClick  = [this] { setChoiceParameter(state::params::sidechainMode, 0); };
    scDuckBtn.onClick    = [this] { setChoiceParameter(state::params::sidechainMode, 1); };

    for (auto* b : { &autoOffBtn, &autoWriteBtn, &autoReadBtn,
                     &dirBothBtn, &dirBoostBtn, &dirCutBtn,
                     &scFollowBtn, &scDuckBtn })
        addAndMakeVisible(*b);

    addChildComponent(advancedDrawer);

    setResizable(true, true);
    getConstrainer()->setFixedAspectRatio(16.0 / 9.0);
    setResizeLimits(780, 439, 1820, 1024);
    setSize(kDefaultW, kDefaultH);

    applyTooltipPreference();

    syncUiFromProcessorState();
    startTimerHz(60);
}

void MonolithRiderAudioProcessorEditor::applyTooltipPreference()
{
    const bool enabled = processor.isTooltipsEnabled();
    tooltipToggleBtn.setToggleState(enabled, juce::dontSendNotification);
    if (enabled)
    {
        if (tooltipWindow == nullptr)
            tooltipWindow = std::make_unique<juce::TooltipWindow>(this, 450);
    }
    else
    {
        tooltipWindow.reset();
    }
}

MonolithRiderAudioProcessorEditor::~MonolithRiderAudioProcessorEditor()
{
    stopTimer();
    tooltipWindow.reset();
    setLookAndFeel(nullptr);
}

void MonolithRiderAudioProcessorEditor::setChoiceParameter(const char* paramId, int index)
{
    if (auto* p = apvts.getParameter(paramId))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost(p->convertTo0to1(static_cast<float>(index)));
        p->endChangeGesture();
    }
    syncUiFromProcessorState();
}

void MonolithRiderAudioProcessorEditor::openPresetMenu()
{
    juce::PopupMenu menu;
    const int count = processor.getNumPrograms();
    const int current = processor.getCurrentProgram();
    for (int i = 0; i < count; ++i)
        menu.addItem(i + 1, processor.getProgramName(i), true, i == current);

    menu.addSeparator();
    menu.addItem(1001, "Copy A -> B");
    menu.addItem(1002, "Undo", processor.getUndoManager().canUndo());
    menu.addItem(1003, "Redo", processor.getUndoManager().canRedo());

    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&presetNameBtn),
                       [this](int chosen)
                       {
                           if (chosen >= 1 && chosen <= processor.getNumPrograms())
                           {
                               processor.setCurrentProgram(chosen - 1);
                               syncUiFromProcessorState();
                           }
                           else if (chosen == 1001)
                           {
                               processor.getABManager().copyActiveToOther(apvts);
                           }
                           else if (chosen == 1002)
                           {
                               processor.getUndoManager().undo();
                               syncUiFromProcessorState();
                           }
                           else if (chosen == 1003)
                           {
                               processor.getUndoManager().redo();
                               syncUiFromProcessorState();
                           }
                       });
}

void MonolithRiderAudioProcessorEditor::syncUiFromProcessorState()
{
    presetNameBtn.setButtonText(processor.getProgramName(processor.getCurrentProgram()));

    const int abSlot = processor.getABManager().getActiveSlot();
    slotABtn.setToggleState(abSlot == 0, juce::dontSendNotification);
    slotBBtn.setToggleState(abSlot == 1, juce::dontSendNotification);

    const int latIdx = static_cast<int>(std::round(apvts.getRawParameterValue(state::params::latencyMode)->load()));
    liveModeBtn.setToggleState(latIdx == 0, juce::dontSendNotification);
    studioModeBtn.setToggleState(latIdx == 1, juce::dontSendNotification);

    const int autoIdx = static_cast<int>(std::round(apvts.getRawParameterValue(state::params::automationMode)->load()));
    autoOffBtn.setToggleState(autoIdx == 0, juce::dontSendNotification);
    autoWriteBtn.setToggleState(autoIdx == 1, juce::dontSendNotification);
    autoReadBtn.setToggleState(autoIdx == 2, juce::dontSendNotification);

    const int dirIdx = static_cast<int>(std::round(apvts.getRawParameterValue(state::params::gainDirection)->load()));
    dirBothBtn.setToggleState(dirIdx == 0, juce::dontSendNotification);
    dirBoostBtn.setToggleState(dirIdx == 1, juce::dontSendNotification);
    dirCutBtn.setToggleState(dirIdx == 2, juce::dontSendNotification);

    const int scIdx = static_cast<int>(std::round(apvts.getRawParameterValue(state::params::sidechainMode)->load()));
    scFollowBtn.setToggleState(scIdx == 0, juce::dontSendNotification);
    scDuckBtn.setToggleState(scIdx == 1, juce::dontSendNotification);

    const float minDb = apvts.getRawParameterValue(state::params::rangeMinDb)->load();
    const float maxDb = apvts.getRawParameterValue(state::params::rangeMaxDb)->load();
    const float idleDb = apvts.getRawParameterValue(state::params::idleGainDb)->load();
    riderFader.setRangeLimits(minDb, maxDb, idleDb);

    applyTooltipPreference();

    if (drawerOpen)
        advancedDrawer.syncChoiceButtons();
}

void MonolithRiderAudioProcessorEditor::timerCallback()
{
    inputVu.setTargetDb(processor.getInputVuDb());
    outputVu.setTargetDb(processor.getOutputVuDb());
    inputVu.tickPhysics();
    outputVu.tickPhysics();

    const int autoIdx = static_cast<int>(std::round(apvts.getRawParameterValue(state::params::automationMode)->load()));
    const float faderDb = (autoIdx == static_cast<int>(dsp::AutomationMode::Read))
                              ? apvts.getRawParameterValue(state::params::riderGainDb)->load()
                              : processor.getRiderGainDb();
    riderFader.setDisplayGainDb(faderDb);

    const float minDb = apvts.getRawParameterValue(state::params::rangeMinDb)->load();
    const float maxDb = apvts.getRawParameterValue(state::params::rangeMaxDb)->load();
    const float idleDb = apvts.getRawParameterValue(state::params::idleGainDb)->load();
    riderFader.setRangeLimits(minDb, maxDb, idleDb);

    std::array<dsp::ScopeFrame, 32> batch {};
    const int pulled = processor.getScopeFifo().popAll(batch.data(), static_cast<int>(batch.size()));
    if (pulled > 0)
        oscilloscope.pushFrames(batch.data(), pulled);

    oscilloscope.tickVisuals();
    syncUiFromProcessorState();

    const bool nextRide = processor.isRidingActive();
    const bool nextClip = processor.isClipLatched();
    const float nextScGlow = processor.getSidechainActivity01();

    if (nextRide != rideLedOn || nextClip != clipLedOn || std::abs(nextScGlow - scLedGlow) > 0.03f)
    {
        rideLedOn = nextRide;
        clipLedOn = nextClip;
        scLedGlow = nextScGlow;
        repaint();
    }
}

void MonolithRiderAudioProcessorEditor::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    // Light Aged & Scratched Warm Ivory Cream (#F5F0E1) faceplate
    if (agedFaceplate.isValid())
        g.drawImageAt(agedFaceplate, 0, 0);
    else
        g.fillAll(ui::colors::WarmIvory);

    // Unified mirrored 90-degree stepped Art Deco brass & teal frame
    ui::drawUnifiedArtDecoFrame(g, bounds, kHeaderHeight, kCrestWidth);

    // Top Crest: "MONOLITH RIDER" in Deep Art Deco Teal (#1A534F) matching InSound audio logo
    const juce::Rectangle<float> topCrestArea(bounds.getCentreX() - kCrestWidth * 0.5f,
                                              bounds.getY() + 10.0f,
                                              kCrestWidth,
                                              kHeaderHeight - 10.0f);
    g.setFont(ui::BrandFonts::instance().uiSemiBold(20.0f));
    g.setColour(ui::colors::WarmIvoryLight.withAlpha(0.70f));
    g.drawText("MONOLITH RIDER", topCrestArea.translated(0.0f, 0.8f), juce::Justification::centred, false);
    g.setColour(juce::Colour(0xff1A534F));
    g.drawText("MONOLITH RIDER", topCrestArea, juce::Justification::centred, false);

    // Mirrored Bottom Crest: Embedded vector "InSound audio" logo (Deep Art Deco Teal)
    const juce::Rectangle<float> botCrestArea(bounds.getCentreX() - kCrestWidth * 0.5f,
                                              bounds.getBottom() - kHeaderHeight + 3.0f,
                                              kCrestWidth,
                                              kHeaderHeight - 13.0f);
    ui::drawInSoundBrandLogo(g, botCrestArea, brandLogoDrawable.get());

    // Sidechain & Clip & Ride/Pause Jewel LEDs with 2D cast shadow + metallic brass bezel
    auto drawJewelLed = [&](juce::Rectangle<float> r, juce::Colour onCol, bool active, float strength = 1.0f)
    {
        g.setColour(juce::Colours::black.withAlpha(0.28f));
        g.fillEllipse(r.expanded(1.4f).translated(0.7f, 1.1f));

        g.setColour(ui::colors::ObsidianPanel);
        g.fillEllipse(r.expanded(1.5f));
        g.setColour(ui::colors::AntiqueBrassDark);
        g.drawEllipse(r.expanded(1.5f), 1.0f);

        if (active && strength > 0.02f)
        {
            g.setColour(onCol.withAlpha(0.32f * strength));
            g.fillEllipse(r.expanded(3.8f));
            g.setColour(onCol.interpolatedWith(ui::colors::WarmIvoryLight, 0.30f * strength));
            g.fillEllipse(r);
        }
        else
        {
            g.setColour(onCol.darker(0.45f).withAlpha(0.45f));
            g.fillEllipse(r);
        }
    };

    // Sidechain activity LED above Sidechain knob
    drawJewelLed(scLedBounds, ui::colors::EmeraldGlow, scLedGlow > 0.02f, scLedGlow);

    // Output Clip LED + label
    drawJewelLed(clipLedBounds, ui::colors::AlertCrimson, clipLedOn, 1.0f);
    g.setColour(clipLedOn ? ui::colors::AlertCrimson : ui::colors::Obsidian.withAlpha(0.78f));
    g.setFont(ui::BrandFonts::instance().uiSemiBold(8.5f));
    g.drawText("CLIP", clipLedBounds.translated(-7.0f, 11.0f).withWidth(22.0f).withHeight(11.0f),
               juce::Justification::centred, false);

    // Bottom-right RIDE / PAUSE jewel LEDs
    drawJewelLed(rideLedBounds, ui::colors::EmeraldGlow, rideLedOn, 1.0f);
    g.setColour(ui::colors::Obsidian.withAlpha(rideLedOn ? 0.95f : 0.65f));
    g.setFont(ui::BrandFonts::instance().uiSemiBold(10.0f));
    g.drawText("RIDE", rideLedBounds.translated(14.0f, -2.0f).withWidth(38.0f).withHeight(14.0f),
               juce::Justification::centredLeft, false);

    drawJewelLed(idleLedBounds, ui::colors::RoyalGold, !rideLedOn, 0.85f);
    g.setColour(ui::colors::Obsidian.withAlpha(!rideLedOn ? 0.95f : 0.65f));
    g.drawText("PAUSE", idleLedBounds.translated(14.0f, -2.0f).withWidth(46.0f).withHeight(14.0f),
               juce::Justification::centredLeft, false);
}

void MonolithRiderAudioProcessorEditor::resized()
{
    const auto b = getLocalBounds();
    if (!agedFaceplate.isValid() || agedFaceplate.getWidth() != b.getWidth() || agedFaceplate.getHeight() != b.getHeight())
        agedFaceplate = ui::createAgedCreamFaceplate(b.getWidth(), b.getHeight());
    const int marginX = 24;
    const int topY = 14;
    const int headerH = static_cast<int>(kHeaderHeight) - 16;
    const int crestHalf = static_cast<int>(kCrestWidth * 0.5f) + 20;
    const int cx = b.getCentreX();

    // Top-left header controls
    {
        auto leftHdr = juce::Rectangle<int>(marginX, topY + 5, (cx - crestHalf) - marginX - 10, headerH - 6);
        prevPresetBtn.setBounds(leftHdr.removeFromLeft(24).reduced(1));
        nextPresetBtn.setBounds(leftHdr.removeFromLeft(160).removeFromRight(24).reduced(1)); // temp layout below
        // Redo cleanly:
        leftHdr = juce::Rectangle<int>(marginX, topY + 6, (cx - crestHalf) - marginX - 8, headerH - 8);
        prevPresetBtn.setBounds(leftHdr.removeFromLeft(24).reduced(1));
        slotBBtn.setBounds(leftHdr.removeFromRight(26).reduced(1));
        slotABtn.setBounds(leftHdr.removeFromRight(26).reduced(1));
        leftHdr.removeFromRight(6);
        nextPresetBtn.setBounds(leftHdr.removeFromRight(24).reduced(1));
        presetNameBtn.setBounds(leftHdr.reduced(2, 1));
    }

    // Top-right header controls
    {
        auto rightHdr = juce::Rectangle<int>(cx + crestHalf + 8, topY + 6,
                                             b.getRight() - marginX - (cx + crestHalf + 8), headerH - 8);
        advDrawerBtn.setBounds(rightHdr.removeFromRight(46).reduced(1));
        rightHdr.removeFromRight(4);
        tooltipToggleBtn.setBounds(rightHdr.removeFromRight(24).reduced(1));
        rightHdr.removeFromRight(6);
        studioModeBtn.setBounds(rightHdr.removeFromRight(68).reduced(1));
        liveModeBtn.setBounds(rightHdr.removeFromRight(74).reduced(1));
    }

    // Bottom footer controls (mirrored symmetry)
    const int botY = b.getBottom() - static_cast<int>(kHeaderHeight) + 6;
    const int footH = static_cast<int>(kHeaderHeight) - 22;
    {
        auto leftFoot = juce::Rectangle<int>(marginX, botY + 2, (cx - crestHalf) - marginX - 8, footH);
        autoOffBtn.setBounds(leftFoot.removeFromLeft(44).reduced(1));
        autoWriteBtn.setBounds(leftFoot.removeFromLeft(52).reduced(1));
        autoReadBtn.setBounds(leftFoot.removeFromLeft(48).reduced(1));
        leftFoot.removeFromLeft(12);
        dirBothBtn.setBounds(leftFoot.removeFromLeft(48).reduced(1));
        dirBoostBtn.setBounds(leftFoot.removeFromLeft(52).reduced(1));
        dirCutBtn.setBounds(leftFoot.removeFromLeft(44).reduced(1));
    }

    {
        auto rightFoot = juce::Rectangle<int>(cx + crestHalf + 8, botY + 2,
                                              b.getRight() - marginX - (cx + crestHalf + 8), footH);
        scFollowBtn.setBounds(rightFoot.removeFromLeft(62).reduced(1));
        scDuckBtn.setBounds(rightFoot.removeFromLeft(52).reduced(1));

        const float ledY = static_cast<float>(botY + footH / 2) - 3.0f;
        rideLedBounds = juce::Rectangle<float>(static_cast<float>(rightFoot.getX() + 22), ledY, 10.0f, 10.0f);
        idleLedBounds = juce::Rectangle<float>(static_cast<float>(rightFoot.getX() + 86), ledY, 10.0f, 10.0f);
    }

    // Main interior body
    auto body = b.reduced(22, 0);
    body.removeFromTop(static_cast<int>(kHeaderHeight) + 8);
    body.removeFromBottom(static_cast<int>(kHeaderHeight) + 8);

    // Right Hero Fader Column (~21% width)
    const int faderColW = std::clamp(body.getWidth() / 5, 168, 225);
    auto faderCol = body.removeFromRight(faderColW);
    riderFader.setBounds(faderCol);

    body.removeFromRight(12);

    // Lower 7-knob bank on left side (Top title + machined metallic knob + bottom dark readout)
    const int knobRowH = std::clamp(body.getHeight() / 4 + 10, 96, 118);
    auto knobRow = body.removeFromBottom(knobRowH);
    const int kw = knobRow.getWidth() / 7;
    targetKnob.setBounds(knobRow.removeFromLeft(kw));
    noiseKnob.setBounds(knobRow.removeFromLeft(kw));
    speedKnob.setBounds(knobRow.removeFromLeft(kw));
    mixKnob.setBounds(knobRow.removeFromLeft(kw));
    perceptualKnob.setBounds(knobRow.removeFromLeft(kw));
    sidechainKnob.setBounds(knobRow.removeFromLeft(kw));
    outputKnob.setBounds(knobRow);

    scLedBounds = juce::Rectangle<float>(static_cast<float>(sidechainKnob.getRight() - 16),
                                         static_cast<float>(sidechainKnob.getY() + 18), 7.5f, 7.5f);
    clipLedBounds = juce::Rectangle<float>(static_cast<float>(outputKnob.getRight() - 16),
                                           static_cast<float>(outputKnob.getY() + 18), 8.0f, 8.0f);

    body.removeFromBottom(8);

    // Top Twin VUs (~48% of remaining left area) + Oscilloscope (~52%)
    auto vuRow = body.removeFromTop(static_cast<int>(body.getHeight() * 0.48f));
    const int vuGap = 12;
    const int vuW = (vuRow.getWidth() - vuGap) / 2;
    inputVu.setBounds(vuRow.removeFromLeft(vuW));
    vuRow.removeFromLeft(vuGap);
    outputVu.setBounds(vuRow);

    body.removeFromTop(8);
    oscilloscope.setBounds(body);

    // Advanced drawer overlay cleanly centered over the oscilloscope/VU junction
    const int drawerW = std::min(680, body.getWidth());
    const int drawerH = 190;
    advancedDrawer.setBounds(body.getX() + (body.getWidth() - drawerW) / 2,
                             static_cast<int>(kHeaderHeight) + 14,
                             drawerW, drawerH);
}

void MonolithRiderAudioProcessorEditor::mouseDown(const juce::MouseEvent& e)
{
    if (clipLedBounds.expanded(8.0f).contains(e.position))
    {
        processor.clearClipLatch();
        clipLedOn = false;
        repaint();
    }
}
} // namespace obelisk::rider
