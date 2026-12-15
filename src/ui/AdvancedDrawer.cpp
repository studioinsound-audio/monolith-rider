#include "AdvancedDrawer.h"
#include <cmath>

namespace obelisk::rider
{
AdvancedDrawer::AdvancedDrawer(MonolithRiderAudioProcessor& proc)
    : apvts(proc.getAPVTS()),
      rangeMaxKnob("RANGE MAX", apvts, state::params::rangeMaxDb, "dB"),
      rangeMinKnob("RANGE MIN", apvts, state::params::rangeMinDb, "dB"),
      idleGainKnob("PAUSE GAIN", apvts, state::params::idleGainDb, "dB"),
      detectorHpKnob("DET HP", apvts, state::params::detectorHpHz, "Hz"),
      detectorLpKnob("DET LP", apvts, state::params::detectorLpHz, "Hz"),
      scSpeedKnob("SC SPEED", apvts, state::params::sidechainSpeed, "%")
{
    for (auto* k : { &rangeMaxKnob, &rangeMinKnob, &idleGainKnob, &detectorHpKnob, &detectorLpKnob, &scSpeedKnob })
    {
        k->setLightSurface(false);
        addAndMakeVisible(*k);
    }

    rangeMaxKnob.setTooltipText("RANGE MAX (dB): Limite maximo que o fader pode SUBIR nos trechos mais baixos da voz.");
    rangeMinKnob.setTooltipText("RANGE MIN (dB): Limite maximo que o fader pode DESCER nos trechos mais altos da voz.");
    idleGainKnob.setTooltipText("PAUSE GAIN (dB): Posicao de repouso do fader quando nao ha voz ativa (modo RETURN). Use -6 a -9 dB para limpar respiracoes.");
    detectorHpKnob.setTooltipText("DET HP (Hz): Corte de graves apenas na leitura do detector (nao corta graves do seu audio). Evita que bumbo/subgrave engane o Rider.");
    detectorLpKnob.setTooltipText("DET LP (Hz): Corte de agudos apenas na leitura do detector (nao altera o brilho do audio). Evita que sibilancia excessiva ou pratos enganem o Rider.");
    scSpeedKnob.setTooltipText("SC SPEED (%): Velocidade da analise do sinal Sidechain. Valores baixos acompanham o volume medio da mix; altos reagem rapido a batidas.");

    idleReturnBtn.onClick = [this] { setChoiceParam(state::params::idleMode, 0); };
    idleHoldBtn.onClick   = [this] { setChoiceParam(state::params::idleMode, 1); };
    idleGateBtn.onClick   = [this] { setChoiceParam(state::params::idleMode, 2); };

    listenOffBtn.onClick  = [this] { setChoiceParam(state::params::listenMode, 0); };
    listenDetBtn.onClick  = [this] { setChoiceParam(state::params::listenMode, 1); };
    listenScBtn.onClick   = [this] { setChoiceParam(state::params::listenMode, 2); };

    closeBtn.onClick = [this]
    {
        if (onCloseRequested)
            onCloseRequested();
    };

    idleReturnBtn.setTooltip("RETURN: Quando a voz para, o fader volta suavemente para a posicao definida em PAUSE GAIN.");
    idleHoldBtn.setTooltip("HOLD: Quando a voz para, o fader congela onde estava sem pular para respiracoes entre frases.");
    idleGateBtn.setTooltip("SOFT GATE: Quando a voz para, o fader desce no minimo -9 dB (ou menos) como um gate suave de silencio.");
    listenOffBtn.setTooltip("LISTEN OFF: Saida normal de audio com o nivelamento do Rider aplicado.");
    listenDetBtn.setTooltip("DETECTOR (SOLO): Ouve exatamente o sinal filtrado (HP/LP + Ear Weight) que o detector esta analisando. Use apenas para ajuste.");
    listenScBtn.setTooltip("SIDECHAIN (SOLO): Ouve o sinal externo que esta entrando no bus de Sidechain. Use apenas para conferencia.");
    closeBtn.setTooltip("Fechar o painel avancado (ADV).");

    for (auto* b : { &idleReturnBtn, &idleHoldBtn, &idleGateBtn, &listenOffBtn, &listenDetBtn, &listenScBtn, &closeBtn })
        addAndMakeVisible(*b);

    syncChoiceButtons();
}

AdvancedDrawer::~AdvancedDrawer() = default;

void AdvancedDrawer::setChoiceParam(const char* paramId, int idx)
{
    if (auto* p = apvts.getParameter(paramId))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost(p->convertTo0to1(static_cast<float>(idx)));
        p->endChangeGesture();
    }
    syncChoiceButtons();
}

void AdvancedDrawer::syncChoiceButtons()
{
    const int idleIdx = static_cast<int>(std::round(apvts.getRawParameterValue(state::params::idleMode)->load()));
    idleReturnBtn.setToggleState(idleIdx == 0, juce::dontSendNotification);
    idleHoldBtn.setToggleState(idleIdx == 1, juce::dontSendNotification);
    idleGateBtn.setToggleState(idleIdx == 2, juce::dontSendNotification);

    const int listenIdx = static_cast<int>(std::round(apvts.getRawParameterValue(state::params::listenMode)->load()));
    listenOffBtn.setToggleState(listenIdx == 0, juce::dontSendNotification);
    listenDetBtn.setToggleState(listenIdx == 1, juce::dontSendNotification);
    listenScBtn.setToggleState(listenIdx == 2, juce::dontSendNotification);
}

void AdvancedDrawer::paint(juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat().reduced(2.0f);
    g.setColour(ui::colors::Obsidian.withAlpha(0.95f));
    g.fillRoundedRectangle(b, 6.0f);

    g.setColour(ui::colors::RoyalGold.withAlpha(0.88f));
    g.drawRoundedRectangle(b, 6.0f, 1.5f);
    g.setColour(ui::colors::DeepTeal.withAlpha(0.75f));
    g.drawRoundedRectangle(b.reduced(3.5f), 4.0f, 1.0f);

    g.setColour(ui::colors::RoyalGold);
    g.setFont(ui::BrandFonts::instance().uiSemiBold(11.5f));
    g.drawText("CONTROLES AVANCADOS DO DETECTOR E PAUSA",
               juce::Rectangle<float>(b.getX() + 14.0f, b.getY() + 8.0f, b.getWidth() - 54.0f, 18.0f),
               juce::Justification::centredLeft, false);

    g.setColour(ui::colors::WarmIvory.withAlpha(0.70f));
    g.setFont(ui::BrandFonts::instance().uiSemiBold(9.5f));
    g.drawText("EM PAUSA (SEM VOZ)",
               juce::Rectangle<float>(b.getX() + 14.0f, b.getBottom() - 62.0f, 220.0f, 14.0f),
               juce::Justification::centredLeft, false);
    g.drawText("ESCUTA (SOLO DO SINAL)",
               juce::Rectangle<float>(b.getCentreX() + 8.0f, b.getBottom() - 62.0f, b.getWidth() * 0.45f, 14.0f),
               juce::Justification::centredLeft, false);
}

void AdvancedDrawer::resized()
{
    closeBtn.setBounds(getWidth() - 36, 9, 24, 18);

    auto area = getLocalBounds().reduced(14, 10);
    area.removeFromTop(22);

    auto bottomArea = area.removeFromBottom(48);
    auto knobRow = area.reduced(0, 4);
    const int kw = knobRow.getWidth() / 6;

    rangeMaxKnob.setBounds(knobRow.removeFromLeft(kw));
    rangeMinKnob.setBounds(knobRow.removeFromLeft(kw));
    idleGainKnob.setBounds(knobRow.removeFromLeft(kw));
    detectorHpKnob.setBounds(knobRow.removeFromLeft(kw));
    detectorLpKnob.setBounds(knobRow.removeFromLeft(kw));
    scSpeedKnob.setBounds(knobRow);

    bottomArea.removeFromTop(16);
    auto leftBtns = bottomArea.removeFromLeft(bottomArea.getWidth() / 2 - 8);
    const int lw = leftBtns.getWidth() / 3;
    idleReturnBtn.setBounds(leftBtns.removeFromLeft(lw).reduced(2));
    idleHoldBtn.setBounds(leftBtns.removeFromLeft(lw).reduced(2));
    idleGateBtn.setBounds(leftBtns.reduced(2));

    bottomArea.removeFromLeft(16);
    const int rw = bottomArea.getWidth() / 3;
    listenOffBtn.setBounds(bottomArea.removeFromLeft(rw).reduced(2));
    listenDetBtn.setBounds(bottomArea.removeFromLeft(rw).reduced(2));
    listenScBtn.setBounds(bottomArea.reduced(2));
}
} // namespace obelisk::rider
