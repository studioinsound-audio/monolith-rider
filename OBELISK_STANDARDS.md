# OBELISK DSP — Padrões de Engenharia & Ficha Técnica do MONOLITH RIDER v1

Documento de referência permanente para todos os plugins da marca **OBELISK DSP** (família **MONOLITH**).

---

## 1. Identidade da Marca & Design System (`OBELISK DSP`)

* **Nome da Marca:** `OBELISK DSP` (sempre em caixa alta, composição simétrica).
  * `OBELISK`: Fonte **Chonburi** (Google Fonts, embutida em `.ttf`).
  * `DSP`: Fonte **Zen Tokyo Zoo** (Google Fonts, embutida em `.ttf`).
* **Família de Produtos:** `MONOLITH <TIPO>` (`MONOLITH RIDER`, `MONOLITH EQ`, `MONOLITH COMP`, etc.).
* **Paleta Oficial (5 Cores):**
  * `#0D0D0D` — Preto Ônix Fosco (chassi principal, ranhuras e sombras)
  * `#1F5F5B` — Verde-Teal Art Déco (subpainéis, vidro do osciloscópio e estados ativos secundários)
  * `#046307` — Verde Esmeralda Imperial (curva de boost, LED `RIDE` ativo, brilho positivo do fader)
  * `#D4AF37` — Ouro Latão Antigo (molduras Art Déco em 90°, aros de VUs/knobs, linha `TARGET`, `AUTO LEARN`, títulos)
  * `#F5F0E1` — Marfim Quente (mostradores iluminados dos VUs, textos legíveis, leituras em dB e friso do fader)
  * *(Acento complementar harmônico em carmesim/cobre reservado apenas para alertas universais de áudio: botão `WRITE`, LED `CLIP`, zona vermelha dos VUs e curva de atenuação `CUT`.)*
* **Estética 100% Código Puro (Zero PNG / Zero SVG):**
  * Toda a interface — molduras escalonadas Art Déco em 90° espelhadas matematicamente, VUs analógicos, knobs concêntricos, fader motorizado e osciloscópio — é desenhada em código vetorial C++/JUCE puro a 60fps, mantendo o plugin leve e nítido em telas 4K/Retina.

---

## 2. Os 5 Fundamentos de Engenharia OBELISK DSP

Baseado nos 5 pilares essenciais de software robusto adaptados para áudio em tempo real:

1. **Race Condition (Áudio *Lock-Free*, sem *overengineering*):**
   * Zero alocação de memória, zero travas (`mutex`) e zero I/O na *thread* de áudio (`processBlock`).
   * Comunicação Áudio ↔ Interface somente via `std::atomic` e buffer circular sem travas (`AbstractFifo`).
2. **Idempotência:**
   * `prepareToPlay()`, `reset()`, carga de presets, ativação/aplicação do `AUTO LEARN` e trocas de automação (`OFF` / `WRITE` / `READ`) devem sempre gerar exatamente o mesmo estado limpo mesmo se chamados repetidamente pela DAW.
3. **Nunca Confiar no Cliente / Host (DAW):**
   * Sanitização contra `NaN`/`Inf`, proteção contra *denormals*, limites rígidos aplicados dentro do motor DSP (nunca só na tela), tolerância a mudanças bruscas de tamanho de buffer, sidechain desconectado e XML inválido.
   * Nunca subir segredos, caminhos locais ou arquivos de terceiros com direitos autorais para o repositório.
4. **Separação de Responsabilidades em "Gavetas":**
   * `src/dsp/` — Motor de áudio puro (funciona sem interface gráfica).
   * `src/state/` — Parâmetros (`APVTS`), presets, comparação `A | B` e ponte de automação com a DAW.
   * `src/ui/` — Telas e controles específicos do plugin.
   * `libs/obelisk_ui/` — Biblioteca visual compartilhada da marca **OBELISK DSP**.
   * `tests/` — Testes automatizados de integração.
   * *Regra:* Nunca misturar refatoração estrutural com correção de bug na mesma alteração.
5. **Testes de Integração & Disciplina de Branches:**
   * Testes automatizados de ponta a ponta exercitando o `AudioProcessor` real + validação externa com `pluginval`.
   * **Regra de ouro:** **NUNCA** apagar, pular ou afrouxar um teste para fazê-lo passar.
   * Trabalhar sempre em branches dedicadas (`feat/...`, `fix/...`), nunca direto na `main`.

---

## 3. Ficha Técnica Finalizada — `MONOLITH RIDER v1`

### Visão Geral & Layout Simétrico
* **Topo:** Seletor de Presets + `A | B` (esquerda) · Brasão **`MONOLITH RIDER`** (centro) · Chave `LIVE 0ms | STUDIO` + `ADV` (direita).
* **Centro Superior (Par de VUs Analógicos):**
  * **VU `INPUT`:** mostra o sinal real entrando antes do processamento.
  * **VU `OUTPUT`:** mostra o sinal já nivelado pós-riding.
* **Centro Inferior (Visor Osciloscópio):**
  * Mostra forma de onda em tempo real + curvas de ganho (`Boost` em `#046307` e `Cut` em carmesim/cobre) com chave `OUT | DIFF`.
  * Linhas horizontais interativas de **`TARGET`** e **`NOISE FLOOR`** arrastáveis direto sobre a onda.
* **Coluna Direita (Fader Motorizado `RIDER`):**
  * Fader físico estilo mesa analógica (`-12` a `+12 dB`) com travas visuais de **`MAX` / `MIN`**, marcador **`IDLE`**, leitura numérica em dB e possibilidade de segurar manualmente com o mouse (retoma o automático ao soltar).
* **Banco Inferior de 7 Knobs:**
  * `TARGET`, `NOISE`, `SPEED`, `MIX`, `PERCEPTUAL`, `SIDECHAIN`, `OUTPUT` (+ LED `CLIP`).
* **Rodapé Espelhado:**
  * Automação DAW `OFF | WRITE | READ` + Direção `BOTH | BOOST | CUT` (esquerda) · Brasão **`OBELISK DSP`** (centro) · Sidechain `FOLLOW | DUCK` + LEDs `RIDE` / `IDLE` (direita).

### Destaque Funcional: `AUTO LEARN` Contínuo + Ajuste Manual Simples e Preciso
1. **Escuta Contínua (`AUTO LEARN`):**
   * O usuário clica em **`AUTO LEARN`** e dá Play na DAW pelo tempo que quiser (um verso, um refrão ou a música inteira).
   * Enquanto escuta, o algoritmo analisa continuamente a distribuição de energia útil vs. pausas/ruído de fundo, identificando o **nível máximo útil**, o **piso mínimo da voz** e traçando automaticamente o **meio-termo ideal** (`TARGET`, `NOISE FLOOR` e `RANGE MIN/MAX` equilibrados).
   * Ao clicar novamente para aplicar (ou finalizar a captura), a calibração é aplicada em um passo atômico/reversível (`Undo`).
2. **Edição Manual Simples e Precisa após a Calibração:**
   * **Direto no visor:** arrastar as linhas de `TARGET` e `NOISE FLOOR` direto sobre a forma de onda para ajuste visual instantâneo.
   * **Nos knobs e faders:**
     * Arraste normal para ajustes rápidos;
     * **`Shift + arraste`** para ajuste fino milimétrico (`0.1 dB`);
     * **Duplo clique** em qualquer knob/valor para **digitar o valor exato** em dB ou % pelo teclado;
     * **`Ctrl + clique`** para resetar ao valor padrão (ou desfazer/comparar com `A | B`).

### Modos Avançados (`ADV` — Gaveta Compacta)
* **`LIVE 0ms | STUDIO`:** Latência zero real ao vivo vs. *Look-Ahead* com *Peak-Hold* em estúdio.
* **Detector `PERCEPTUAL` + Filtros HP/LP:** Ponderação perceptual de loudness + filtros corta-grave/corta-agudo no detector com botão **`Listen`**.
* **Idle Mode:** Comportamento nas pausas entre palavras — **`Return`** (volta à marca `IDLE`), **`Hold`** (congela o último ganho) ou **`Soft Gate`**.
* **Sidechain (`FOLLOW / DUCK` + `BOTH / BOOST / CUT`):** Acompanhamento dinâmico pelo bus instrumental, com velocidade própria do sidechain e botão **`Listen SC`**.
