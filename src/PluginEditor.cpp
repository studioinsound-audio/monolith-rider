#include "PluginEditor.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace obelisk::rider
{
namespace
{
constexpr int kDesignW = 1040;
constexpr int kDesignH = 585;
constexpr float kHeaderH = 74.0f;
constexpr float kFooterH = 50.0f;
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

    addAndMakeVisible(content);

    // Header styling & segmented groupings
    prevPresetBtn.setButtonStyle(ui::ObeliskPillButton::ButtonStyle::HeaderAmber);
    prevPresetBtn.setSegmentEdge(ui::ObeliskPillButton::SegmentEdge::Left);
    presetNameBtn.setButtonStyle(ui::ObeliskPillButton::ButtonStyle::HeaderAmber);
    presetNameBtn.setSegmentEdge(ui::ObeliskPillButton::SegmentEdge::Middle);
    nextPresetBtn.setButtonStyle(ui::ObeliskPillButton::ButtonStyle::HeaderAmber);
    nextPresetBtn.setSegmentEdge(ui::ObeliskPillButton::SegmentEdge::Right);

    slotABtn.setButtonStyle(ui::ObeliskPillButton::ButtonStyle::HeaderAmber);
    slotABtn.setSegmentEdge(ui::ObeliskPillButton::SegmentEdge::Left);
    slotBBtn.setButtonStyle(ui::ObeliskPillButton::ButtonStyle::HeaderAmber);
    slotBBtn.setSegmentEdge(ui::ObeliskPillButton::SegmentEdge::Right);

    autoLearnBtn.setButtonStyle(ui::ObeliskPillButton::ButtonStyle::DarkAutoLearn);
    autoLearnBtn.setClickingTogglesState(false);

    liveModeBtn.setButtonStyle(ui::ObeliskPillButton::ButtonStyle::HeaderAmber);
    liveModeBtn.setSegmentEdge(ui::ObeliskPillButton::SegmentEdge::Left);
    studioModeBtn.setButtonStyle(ui::ObeliskPillButton::ButtonStyle::HeaderAmber);
    studioModeBtn.setSegmentEdge(ui::ObeliskPillButton::SegmentEdge::Right);
    tooltipToggleBtn.setButtonStyle(ui::ObeliskPillButton::ButtonStyle::HeaderAmber);
    advDrawerBtn.setButtonStyle(ui::ObeliskPillButton::ButtonStyle::HeaderAmber);

    // Footer segmented groupings
    autoOffBtn.setSegmentEdge(ui::ObeliskPillButton::SegmentEdge::Left);
    autoWriteBtn.setSegmentEdge(ui::ObeliskPillButton::SegmentEdge::Middle);
    autoReadBtn.setSegmentEdge(ui::ObeliskPillButton::SegmentEdge::Right);

    dirBothBtn.setSegmentEdge(ui::ObeliskPillButton::SegmentEdge::Left);
    dirBoostBtn.setSegmentEdge(ui::ObeliskPillButton::SegmentEdge::Middle);
    dirCutBtn.setSegmentEdge(ui::ObeliskPillButton::SegmentEdge::Right);

    scFollowBtn.setSegmentEdge(ui::ObeliskPillButton::SegmentEdge::Left);
    scDuckBtn.setSegmentEdge(ui::ObeliskPillButton::SegmentEdge::Right);

    // Header actions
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

    autoLearnBtn.onClick = [this]
    {
        if (processor.isAutoLearnActive())
            processor.stopAndApplyAutoLearn();
        else
            processor.startAutoLearn();
        syncUiFromProcessorState();
        content.repaint();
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
        content.repaint();
    };

    advancedDrawer.onCloseRequested = [this]
    {
        drawerOpen = false;
        advDrawerBtn.setToggleState(false, juce::dontSendNotification);
        advancedDrawer.setVisible(false);
        content.repaint();
    };

    for (auto* b : { &prevPresetBtn, &presetNameBtn, &nextPresetBtn, &slotABtn, &slotBBtn,
                     &autoLearnBtn, &liveModeBtn, &studioModeBtn, &tooltipToggleBtn, &advDrawerBtn })
        content.addAndMakeVisible(*b);

    content.addAndMakeVisible(inputVu);
    content.addAndMakeVisible(outputVu);
    content.addAndMakeVisible(oscilloscope);
    content.addAndMakeVisible(riderFader);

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
        content.addAndMakeVisible(*k);

    targetKnob.setTooltipText("TARGET (dBFS RMS): Nivel alvo da voz. Padrao -18 dBFS = 0 VU na mesa analogica. Ajuste para manter a estrutura de ganho original.");
    noiseKnob.setTooltipText("ACTIVITY FLOOR (dBFS): Nivel minimo de voz ativa. Abaixo dele o fader entra em Pausa (PAUSE) e nao tenta levantar respiracoes ou silencio.");
    speedKnob.setTooltipText("SPEED (%): Velocidade da mao no fader. Baixo = fraseado longo e suave; Alto = acompanhamento rapido palavra por palavra.");
    mixKnob.setTooltipText("MIX (%): Intensidade do movimento automatico do Rider (0% = desligado, 100% = atuacao completa).");
    perceptualKnob.setTooltipText("EAR WEIGHT (%): Ponderacao auditiva (curva K-weighting compensada a 1 kHz). Foca na presenca percebida pelo ouvido sem alterar o ganho medio.");
    sidechainKnob.setTooltipText("SIDECHAIN (%): Quanto o volume da Mix/Sidechain controla o Target (Follow) ou atenua o canal (Duck). 0% = usa apenas o Target manual.");
    outputKnob.setTooltipText("OUTPUT (dB): Trim de ganho final pos-riding.");

    autoLearnBtn.setTooltip("AUTO LEARN: Escuta o audio enquanto a DAW toca, mede os trechos baixos e altos (ate +/-3 dB) e calibra Target e Activity Floor sem alterar a estrutura de ganho.");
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

    // Footer actions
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
        content.addAndMakeVisible(*b);

    content.addChildComponent(advancedDrawer);

    layoutFixedCanvas();
    applyTooltipPreference();
    syncUiFromProcessorState();

    setResizable(true, true);
    getConstrainer()->setFixedAspectRatio(16.0 / 9.0);
    setResizeLimits(720, 405, 2080, 1170);
    setSize(kDesignW, kDesignH);

    startTimerHz(60);
}

MonolithRiderAudioProcessorEditor::~MonolithRiderAudioProcessorEditor()
{
    stopTimer();
    tooltipWindow.reset();
    setLookAndFeel(nullptr);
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

    const bool learnActive = processor.isAutoLearnActive();
    autoLearnBtn.setToggleState(learnActive, juce::dontSendNotification);
    autoLearnBtn.setButtonText(learnActive ? "APPLY LEARN" : "AUTO LEARN");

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
        content.repaint();
    }
}

void MonolithRiderAudioProcessorEditor::paintCanvas(juce::Graphics& g)
{
    const auto bounds = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(kDesignW), static_cast<float>(kDesignH));

    // 1. Base Off-White Quente Chassis (#F4F3EF)
    g.fillAll(ui::colors::ChassisBase);

    // 2. Top Solar Amber Header Band (#F5B400) + crisp bottom accent divider (#C98A00)
    const auto headerRect = bounds.withHeight(kHeaderH);
    g.setColour(ui::colors::BrandAmber);
    g.fillRect(headerRect);
    g.setColour(ui::colors::BrandAmberDark.withAlpha(0.75f));
    g.drawLine(0.0f, kHeaderH - 0.5f, bounds.getRight(), kHeaderH - 0.5f, 1.0f);

    // Header Title: "MONOLITH RIDER" in Urbanist Bold (#1E2024)
    g.setColour(ui::colors::TextPrimary);
    g.setFont(ui::BrandFonts::instance().displayBold(21.5f));
    g.drawText("MONOLITH RIDER",
               juce::Rectangle<float>(0.0f, 6.0f, bounds.getWidth(), 28.0f),
               juce::Justification::centred, false);

    // 3. Bottom Footer Band (#ECEAE4) + crisp 1 px #D0CDC4 top divider
    const float footerY = bounds.getBottom() - kFooterH;
    g.setColour(ui::colors::CardElevated);
    g.fillRect(0.0f, footerY, bounds.getWidth(), kFooterH);
    g.setColour(ui::colors::BorderTrack);
    g.drawLine(0.0f, footerY, bounds.getRight(), footerY, 1.0f);

    // Centered embedded vector InSound audio logo
    const juce::Rectangle<float> botLogoArea(bounds.getCentreX() - 90.0f,
                                              footerY + 6.0f,
                                              180.0f,
                                              kFooterH - 12.0f);
    ui::drawInSoundBrandLogo(g, botLogoArea, brandLogoDrawable.get());

    // 4. Minimalist Flat/Tactile Status LEDs (CLIP, SIDECHAIN, RIDE, PAUSE)
    auto drawStatusLed = [&](juce::Rectangle<float> r, juce::Colour onCol, bool active, float strength = 1.0f)
    {
        if (active && strength > 0.02f)
        {
            g.setColour(onCol.withAlpha(0.28f * strength));
            g.fillEllipse(r.expanded(2.5f));
            g.setColour(onCol);
            g.fillEllipse(r);
            g.setColour(onCol.darker(0.25f));
            g.drawEllipse(r, 1.0f);
        }
        else
        {
            g.setColour(ui::colors::ModuleSurface);
            g.fillEllipse(r);
            g.setColour(ui::colors::TextSecondary.withAlpha(0.75f));
            g.drawEllipse(r, 1.1f);
        }
    };

    // Subtle Sidechain activity dot beside SIDECHAIN knob
    drawStatusLed(scLedBounds, ui::colors::BrandAmber, scLedGlow > 0.04f, scLedGlow);

    // CLIP LED + Cinza Ardosia label beside OUTPUT knob
    drawStatusLed(clipLedBounds, ui::colors::ClipRed, clipLedOn, 1.0f);
    g.setColour(clipLedOn ? ui::colors::ClipRed : ui::colors::TextSecondary);
    g.setFont(ui::BrandFonts::instance().labelSemiBold(9.0f));
    g.drawText("CLIP", clipLedBounds.translated(-7.0f, 11.0f).withWidth(22.0f).withHeight(12.0f),
               juce::Justification::centred, false);

    // Footer RIDE & PAUSE status indicators
    drawStatusLed(rideLedBounds, ui::colors::BrandAmber, rideLedOn, 1.0f);
    g.setColour(ui::colors::TextPrimary.withAlpha(rideLedOn ? 1.0f : 0.70f));
    g.setFont(ui::BrandFonts::instance().labelSemiBold(10.5f));
    g.drawText("RIDE", rideLedBounds.translated(16.0f, -2.0f).withWidth(42.0f).withHeight(15.0f),
               juce::Justification::centredLeft, false);

    drawStatusLed(idleLedBounds, ui::colors::BrandAmberDark, !rideLedOn, 0.85f);
    g.setColour(ui::colors::TextPrimary.withAlpha(!rideLedOn ? 1.0f : 0.70f));
    g.drawText("PAUSE", idleLedBounds.translated(16.0f, -2.0f).withWidth(48.0f).withHeight(15.0f),
               juce::Justification::centredLeft, false);
}

void MonolithRiderAudioProcessorEditor::layoutFixedCanvas()
{
    content.setBounds(0, 0, kDesignW, kDesignH);

    // Header lower row (y = 38..64 inside #F5B400 header)
    {
        const int rowY = 39;
        const int rowH = 25;

        prevPresetBtn.setBounds(24, rowY, 24, rowH);
        presetNameBtn.setBounds(48, rowY, 210, rowH);
        nextPresetBtn.setBounds(258, rowY, 24, rowH);

        slotABtn.setBounds(294, rowY, 28, rowH);
        slotBBtn.setBounds(322, rowY, 28, rowH);

        autoLearnBtn.setBounds(kDesignW / 2 - 64, rowY - 1, 128, rowH + 2);

        liveModeBtn.setBounds(748, rowY, 72, rowH);
        studioModeBtn.setBounds(820, rowY, 68, rowH);
        tooltipToggleBtn.setBounds(900, rowY, 26, rowH);
        advDrawerBtn.setBounds(936, rowY, 50, rowH);
    }

    // Footer row (y = 535..585)
    {
        const int footY = kDesignH - static_cast<int>(kFooterH) + 12;
        const int footH = 26;

        autoOffBtn.setBounds(26, footY, 44, footH);
        autoWriteBtn.setBounds(70, footY, 52, footH);
        autoReadBtn.setBounds(122, footY, 48, footH);

        dirBothBtn.setBounds(186, footY, 48, footH);
        dirBoostBtn.setBounds(234, footY, 52, footH);
        dirCutBtn.setBounds(286, footY, 44, footH);

        scFollowBtn.setBounds(696, footY, 64, footH);
        scDuckBtn.setBounds(760, footY, 52, footH);

        const float ledY = static_cast<float>(footY) + 7.5f;
        rideLedBounds = juce::Rectangle<float>(842.0f, ledY, 11.0f, 11.0f);
        idleLedBounds = juce::Rectangle<float>(914.0f, ledY, 11.0f, 11.0f);
    }

    // Main interior body (y = 84..526, left margin 22, right margin 22)
    auto body = juce::Rectangle<int>(22, static_cast<int>(kHeaderH) + 10, kDesignW - 44,
                                     kDesignH - static_cast<int>(kHeaderH) - static_cast<int>(kFooterH) - 18);

    // Right Hero Fader Column (218 px wide)
    riderFader.setBounds(body.removeFromRight(218));
    body.removeFromRight(12);

    // Lower 7-knob bank on left side (106 px tall)
    auto knobRow = body.removeFromBottom(106);
    const int kw = knobRow.getWidth() / 7;
    targetKnob.setBounds(knobRow.removeFromLeft(kw));
    noiseKnob.setBounds(knobRow.removeFromLeft(kw));
    speedKnob.setBounds(knobRow.removeFromLeft(kw));
    mixKnob.setBounds(knobRow.removeFromLeft(kw));
    perceptualKnob.setBounds(knobRow.removeFromLeft(kw));
    sidechainKnob.setBounds(knobRow.removeFromLeft(kw));
    outputKnob.setBounds(knobRow);

    scLedBounds = juce::Rectangle<float>(static_cast<float>(sidechainKnob.getRight() - 10),
                                         static_cast<float>(sidechainKnob.getY() + 24), 7.5f, 7.5f);
    clipLedBounds = juce::Rectangle<float>(static_cast<float>(outputKnob.getRight() - 10),
                                           static_cast<float>(outputKnob.getY() + 24), 8.5f, 8.5f);

    body.removeFromBottom(10);

    // Top Twin VUs (162 px tall) + Oscilloscope (remaining ~154 px)
    auto vuRow = body.removeFromTop(162);
    const int vuGap = 12;
    const int vuW = (vuRow.getWidth() - vuGap) / 2;
    inputVu.setBounds(vuRow.removeFromLeft(vuW));
    vuRow.removeFromLeft(vuGap);
    outputVu.setBounds(vuRow);

    body.removeFromTop(10);
    oscilloscope.setBounds(body);

    // Advanced drawer overlay centered neatly inside body
    const int drawerW = 680;
    const int drawerH = 198;
    advancedDrawer.setBounds(22 + (766 - drawerW) / 2,
                             static_cast<int>(kHeaderH) + 18,
                             drawerW, drawerH);
}

void MonolithRiderAudioProcessorEditor::resized()
{
    if (getWidth() <= 0)
        return;

    content.setBounds(0, 0, kDesignW, kDesignH);
    const float scale = static_cast<float>(getWidth()) / static_cast<float>(kDesignW);
    content.setTransform(juce::AffineTransform::scale(scale));
}

void MonolithRiderAudioProcessorEditor::mouseDownCanvas(const juce::MouseEvent& e)
{
    if (clipLedBounds.expanded(10.0f).contains(e.position))
    {
        processor.clearClipLatch();
        clipLedOn = false;
        content.repaint();
    }
}
} // namespace obelisk::rider
