#include "Localization.h"
#include <algorithm>
#include <array>

namespace obelisk::state
{
namespace
{
struct TextEntry
{
    const char* en;
    const char* ptBr;
    const char* es;
    const char* zhCn;
    const char* ja;
};

constexpr std::array<TextEntry, static_cast<size_t>(TextId::Count)> kTextTable = {{
    // TooltipTarget
    {
        "TARGET (dBFS RMS): Target vocal level. Default -18 dBFS = 0 VU on an analog console. Adjust to preserve your original gain staging.",
        "TARGET (dBFS RMS): Nível alvo da voz. Padrão -18 dBFS = 0 VU na mesa analógica. Ajuste para manter a estrutura de ganho original.",
        "TARGET (dBFS RMS): Nivel objetivo de la voz. Por defecto -18 dBFS = 0 VU en consola analógica. Ajusta para mantener la estructura de ganancia original.",
        "TARGET (dBFS RMS)：人声目标电平。默认 -18 dBFS = 模拟调音台 0 VU。调节以保持原始增益结构。",
        "TARGET (dBFS RMS): ボーカルの目標レベル。初期値 -18 dBFS = アナログ卓の 0 VU。元のゲイン構成を保つよう調整します。"
    },
    // TooltipFloor
    {
        "ACTIVITY FLOOR (dBFS): Minimum active vocal level. Below this threshold the fader enters PAUSE and avoids boosting breaths or room noise.",
        "ACTIVITY FLOOR (dBFS): Nível mínimo de voz ativa. Abaixo dele o fader entra em Pausa (PAUSE) e não tenta levantar respirações ou silêncio.",
        "ACTIVITY FLOOR (dBFS): Nivel mínimo de voz activa. Por debajo de este umbral, el fader entra en PAUSE y no sube respiraciones ni silencio.",
        "ACTIVITY FLOOR (dBFS)：有效人声最低电平。低于此阈值推子进入暂停（PAUSE），避免抬高呼吸声或底噪。",
        "ACTIVITY FLOOR (dBFS): 有効なボーカルの最小レベル。これより低いとフェーダーが PAUSE になり、ブレスやノイズを持ち上げません。"
    },
    // TooltipSpeed
    {
        "SPEED (%): Hand speed on the fader. Lower = smooth phrase riding; Higher = fast syllable-by-syllable tracking.",
        "SPEED (%): Velocidade da mão no fader. Baixo = fraseado longo e suave; Alto = acompanhamento rápido palavra por palavra.",
        "SPEED (%): Velocidad de la mano en el fader. Bajo = fraseo largo y suave; Alto = seguimiento rápido palabra por palabra.",
        "SPEED (%)：推子响应速度。低值适合长句平滑跟随，高值适合逐词快速跟随。",
        "SPEED (%): フェーダーの追従速度。低いとフレーズ単位で滑らかに、高いと単語単位で素早く追従します。"
    },
    // TooltipMix
    {
        "MIX (%): Depth of the automatic Rider motion (0% = bypassed riding, 100% = full riding).",
        "MIX (%): Intensidade do movimento automático do Rider (0% = desligado, 100% = atuação completa).",
        "MIX (%): Intensidad del movimiento automático del Rider (0% = sin actuación, 100% = actuación completa).",
        "MIX (%)：自动推子动作比例（0% = 无动作，100% = 完整控制）。",
        "MIX (%): 自動フェーダー動作のかかり具合（0% = オフ、100% = フル動作）。"
    },
    // TooltipPerceptual
    {
        "EAR WEIGHT (%): Auditory weighting (1 kHz unity-compensated K-weighting). Focuses on perceived vocal presence without changing average gain.",
        "EAR WEIGHT (%): Ponderação auditiva (curva K-weighting compensada a 1 kHz). Foca na presença percebida pelo ouvido sem alterar o ganho médio.",
        "EAR WEIGHT (%): Ponderación auditiva (curva K-weighting compensada a 1 kHz). Se enfoca en la presencia percibida sin alterar la ganancia media.",
        "EAR WEIGHT (%)：听觉加权（1 kHz 单位增益补偿 K-weighting）。聚焦人耳感知的临场度而不改变平均增益。",
        "EAR WEIGHT (%): 聴覚補正（1 kHz ユニティ補償 K-weighting）。平均ゲインを変えず、耳に届く存在感に反応します。"
    },
    // TooltipSidechain
    {
        "SIDECHAIN (%): How much the Mix/Sidechain bus shifts the Target (Follow) or attenuates the track (Duck). 0% = manual Target only.",
        "SIDECHAIN (%): Quanto o volume da Mix/Sidechain controla o Target (Follow) ou atenua o canal (Duck). 0% = usa apenas o Target manual.",
        "SIDECHAIN (%): Cuánto controla el bus Mix/Sidechain al Target (Follow) o atenúa el canal (Duck). 0% = solo Target manual.",
        "SIDECHAIN (%)：混音/侧链信号控制目标电平（Follow）或闪避衰减（Duck）的比例。0% = 仅使用手动 Target。",
        "SIDECHAIN (%): 外部ミックス／サイドチェインが Target（Follow）または減衰（Duck）に作用する割合。0% = 手動 Target のみ。"
    },
    // TooltipOutput
    {
        "OUTPUT (dB): Final post-riding output gain trim.",
        "OUTPUT (dB): Ajuste de ganho final pós-riding.",
        "OUTPUT (dB): Ajuste de ganancia final posterior al riding.",
        "OUTPUT (dB)：Rider 处理后的最终输出增益微调。",
        "OUTPUT (dB): 処理後の最終出力ゲイントリム。"
    },
    // TooltipAutoLearn
    {
        "AUTO LEARN: Listens while your DAW plays, measures soft and loud vocal passages (within +/-3 dB) and calibrates Target and Activity Floor without breaking gain staging.",
        "AUTO LEARN: Escuta o áudio enquanto a DAW toca, mede os trechos baixos e altos (até +/-3 dB) e calibra Target e Activity Floor sem alterar a estrutura de ganho.",
        "AUTO LEARN: Escucha mientras suena el DAW, mide pasajes suaves y fuertes (hasta +/-3 dB) y calibra Target y Activity Floor sin alterar la estructura de ganancia.",
        "AUTO LEARN：在 DAW 播放时监听人声，测量强弱段落（+/-3 dB 内）并校准 Target 与 Activity Floor，不破坏增益结构。",
        "AUTO LEARN: DAW 再生中にボーカルの大小を計測（+/-3 dB 以内）し、ゲイン構成を保ったまま Target と Activity Floor を自動設定します。"
    },
    // TooltipLiveMode
    {
        "LIVE 0ms: True zero-latency mode for live performance or live vocal tracking.",
        "LIVE 0ms: Latência zero real para palco ou gravação monitorada.",
        "LIVE 0ms: Latencia cero real para directo o grabación monitorizada.",
        "LIVE 0ms：真正零延迟模式，适合现场演出或实时监听录音。",
        "LIVE 0ms: ライブ演奏やリアルタイム録音向けの完全ゼロレイテンシーモード。"
    },
    // TooltipStudioMode
    {
        "STUDIO: 10 ms look-ahead to anticipate vocal phrases without compressing transients.",
        "STUDIO: Look-ahead de 10 ms para antecipar frases sem comprimir transientes.",
        "STUDIO: Look-ahead de 10 ms para anticipar frases sin comprimir transientes.",
        "STUDIO：10 ms 前瞻预读，提前平滑衔接乐句而不压缩瞬态。",
        "STUDIO: 10 ms 先読み（ルックアヘッド）により、トランジェントを潰さずフレーズを先回りして追従します。"
    },
    // TooltipHelpToggle
    {
        "HELP (?): Toggles hover tooltips ON or OFF.",
        "AJUDA (?): Liga ou desliga as mensagens de dica ao passar o mouse sobre os botões e knobs.",
        "AYUDA (?): Activa o desactiva los mensajes de ayuda al pasar el ratón.",
        "帮助 (?)：开启或关闭悬停提示说明。",
        "ヘルプ (?): ボタンやノブにカーソルを合わせた時のツールチップ表示を切り替えます。"
    },
    // TooltipSettingsMenu
    {
        "SETTINGS: Choose tooltip language (EN / PT-BR / ES / ZH / JA), report a bug, copy system info, or support InSound audio.",
        "CONFIGURAÇÕES: Escolha o idioma das dicas (EN / PT-BR / ES / ZH / JA), relate um bug, copie dados do sistema ou apoie a InSound audio.",
        "AJUSTES: Elige el idioma (EN / PT-BR / ES / ZH / JA), reporta un error, copia info del sistema o apoya a InSound audio.",
        "设置：选择语言（EN / PT-BR / ES / ZH / JA）、反馈问题、复制系统信息或支持 InSound audio。",
        "設定: 言語選択（EN / PT-BR / ES / ZH / JA）、バグ報告、システム情報のコピー、InSound audio のサポート。"
    },
    // TooltipAdvDrawer
    {
        "ADV: Opens fine-tuning controls for Range Min/Max, Pause behavior, Detector filters (HP/LP), and Listen modes.",
        "ADV: Abre ajustes finos de Range Min/Max, Pausa (Pause Gain/Mode), Filtros do Detector (HP/LP) e Escuta (Listen).",
        "ADV: Abre ajustes finos de Range Min/Max, Pausa (Pause Gain/Mode), filtros del detector (HP/LP) y escucha (Listen).",
        "ADV：打开 Range Min/Max、暂停行为、检测器滤波（HP/LP）与监听模式的高级面板。",
        "ADV: Range Min/Max、ポーズ設定、ディテクターフィルター（HP/LP）、リッスン機能の詳細パネルを開きます。"
    },
    // TooltipAutoOff
    {
        "OFF: Internal engine drives the fader without reading or writing DAW automation.",
        "OFF: Motor interno controla o fader sem ler nem gravar automação na DAW.",
        "OFF: El motor interno controla el fader sin leer ni escribir automatización en el DAW.",
        "OFF：由插件内部引擎控制推子，不读取也不写入 DAW 自动化。",
        "OFF: DAW オートメーションを読み書きせず、内部エンジンでフェーダーを制御します。"
    },
    // TooltipAutoWrite
    {
        "WRITE: Records a single 'Rider Fader' automation curve calibrated so 0 dB = 85%. Works in READ mode and matches Ableton/DAW track volume faders directly.",
        "WRITE: Grava uma única curva 'Rider Fader' calibrada a 0 dB = 85%. Serve para o modo READ do plugin ou para copiar direto para o fader da track na DAW.",
        "WRITE: Graba una única curva 'Rider Fader' calibrada a 0 dB = 85%. Sirve para el modo READ o para copiarla directo al fader de volumen de la pista.",
        "WRITE：写入校准为 0 dB = 85% 的单一 'Rider Fader' 自动化曲线，可用于 READ 模式或直接复制到 DAW 音轨推子。",
        "WRITE: 0 dB = 85% に校正された単一の 'Rider Fader' オートメーションを記録します。READ モードや DAW トラックフェーダーへのコピーに対応。"
    },
    // TooltipAutoRead
    {
        "READ: Bypasses the automatic engine and accurately follows the recorded 'Rider Fader' DAW automation curve.",
        "READ: Desliga o motor automático e segue fielmente a automação gravada em 'Rider Fader' na DAW.",
        "READ: Desactiva el motor automático y sigue con precisión la automatización grabada en 'Rider Fader'.",
        "READ：关闭自动引擎，精准跟随 DAW 中录制的 'Rider Fader' 自动化曲线。",
        "READ: 自動エンジンをバイパスし、DAW に記録された 'Rider Fader' オートメーションに忠実に追従します。"
    },
    // TooltipDirBoth
    {
        "BOTH: Allows both boosting quiet phrases and cutting loud peaks.",
        "BOTH: Permite aumentar trechos baixos e abaixar trechos altos.",
        "BOTH: Permite subir pasajes suaves y bajar pasajes fuertes.",
        "BOTH：允许同时提升较弱段落与衰减较强段落。",
        "BOTH: 小さいフレーズの持ち上げと、大きいフレーズの引き下げの両方を行います。"
    },
    // TooltipDirBoost
    {
        "BOOST: Only raises quiet passages (never cuts below 0 dB).",
        "BOOST: Apenas aumenta trechos baixos (nunca reduz abaixo de 0 dB).",
        "BOOST: Solo sube pasajes suaves (nunca atenúa por debajo de 0 dB).",
        "BOOST：仅提升较弱段落（从不低于 0 dB 衰减）。",
        "BOOST: 小さいフレーズのみを持ち上げます（0 dB 以下には下げません）。"
    },
    // TooltipDirCut
    {
        "CUT: Only reduces loud passages (never boosts above 0 dB).",
        "CUT: Apenas reduz trechos altos (nunca sobe acima de 0 dB).",
        "CUT: Solo reduce pasajes fuertes (nunca sube por encima de 0 dB).",
        "CUT：仅衰减较强段落（从不高于 0 dB 提升）。",
        "CUT: 大きいフレーズのみを引き下げます（0 dB 以上には上げません）。"
    },
    // TooltipScFollow
    {
        "FOLLOW: Vocal Target automatically rides along with the overall Sidechain bus level.",
        "FOLLOW: O Target da voz acompanha o volume geral do bus Sidechain.",
        "FOLLOW: El Target de la voz sigue el nivel general del bus Sidechain.",
        "FOLLOW：人声目标电平随外部侧链总音量动态升降。",
        "FOLLOW: サイドチェインバスの全体音量に合わせてボーカルの Target を自動追従させます。"
    },
    // TooltipScDuck
    {
        "DUCK: Smoothly attenuates the main channel whenever the Sidechain signal plays.",
        "DUCK: Atenua o canal principal proporcionalmente quando o Sidechain toca.",
        "DUCK: Atenúa el canal principal proporcionalmente cuando suena el Sidechain.",
        "DUCK：当侧链信号发声时按比例平滑衰减主通道。",
        "DUCK: サイドチェイン信号が鳴っている間、メインチャンネルを滑らかに減衰させます。"
    },
    // TooltipRiderFader
    {
        "RIDER FADER: Motorized console fader. Hold to override manually or double-click the dB readout to type an exact value.",
        "RIDER FADER: Fader motorizado de mesa analógica. Segure com o mouse para assumir manualmente ou duplo clique no visor dB.",
        "RIDER FADER: Fader motorizado de consola. Mantén pulsado para control manual o haz doble clic en el valor dB.",
        "RIDER FADER：模拟控台电动推子。按住可手动接管，或双击 dB 数值框直接输入。",
        "RIDER FADER: コンソール式モーターフェーダー。ドラッグで手動上書き、dB 表示をダブルクリックで数値入力できます。"
    },
    // TooltipScopeOut
    {
        "OUT: Displays the leveled output waveform.",
        "OUT: Exibe a forma de onda de saída nivelada.",
        "OUT: Muestra la forma de onda de salida nivelada.",
        "OUT：显示电平平衡后的输出波形。",
        "OUT: 整えられた出力波形を表示します。"
    },
    // TooltipScopeDiff
    {
        "DIFF: Highlights the Boost and Cut gain curves applied by the Rider.",
        "DIFF: Destaca as curvas de Boost e Cut aplicadas pelo Rider.",
        "DIFF: Resalta las curvas de Boost y Cut aplicadas por el Rider.",
        "DIFF：高亮显示 Rider 实时施加的提升与衰减增益曲线。",
        "DIFF: Rider が適用している Boost／Cut のゲインカーブを強調表示します。"
    },
    // TooltipRangeMax
    {
        "RANGE MAX (dB): Maximum upward boost allowed on quiet vocal phrases.",
        "RANGE MAX (dB): Limite máximo que o fader pode SUBIR nos trechos mais baixos da voz.",
        "RANGE MAX (dB): Límite máximo que el fader puede SUBIR en los pasajes más suaves.",
        "RANGE MAX (dB)：轻声段落允许推子向上提升的最大幅度。",
        "RANGE MAX (dB): 小さいフレーズでフェーダーを上げられる最大値。"
    },
    // TooltipRangeMin
    {
        "RANGE MIN (dB): Maximum downward cut allowed on loud vocal phrases.",
        "RANGE MIN (dB): Limite máximo que o fader pode DESCER nos trechos mais altos da voz.",
        "RANGE MIN (dB): Límite máximo que el fader puede BAJAR en los pasajes más fuertes.",
        "RANGE MIN (dB)：响亮段落允许推子向下衰减的最大幅度。",
        "RANGE MIN (dB): 大きいフレーズでフェーダーを下げられる最大値。"
    },
    // TooltipPauseGain
    {
        "PAUSE GAIN (dB): Resting fader position during silence when RETURN is active (try -6 to -9 dB to tuck breaths).",
        "PAUSE GAIN (dB): Posição de repouso do fader quando não há voz ativa (modo RETURN). Use -6 a -9 dB para limpar respirações.",
        "PAUSE GAIN (dB): Posición de reposo del fader sin voz activa (modo RETURN). Usa -6 a -9 dB para atenuar respiraciones.",
        "PAUSE GAIN (dB)：无声期间推子的回落目标位置（RETURN 模式）。建议 -6 至 -9 dB 以压低呼吸声。",
        "PAUSE GAIN (dB): 無音時（RETURN モード）のフェーダー待機位置。-6〜-9 dB でブレスを抑えられます。"
    },
    // TooltipDetectorHp
    {
        "DET HP (Hz): Side-chain high-pass filter for the detector only (does not filter your audio). Keeps low rumble from triggering the Rider.",
        "DET HP (Hz): Corte de graves apenas na leitura do detector (não corta graves do seu áudio). Evita que bumbo/subgrave engane o Rider.",
        "DET HP (Hz): Filtro paso alto solo para el detector (no filtra tu audio). Evita que los subgraves disparen el Rider.",
        "DET HP (Hz)：仅作用于检测器的高通滤波（不改变输出音频），防止低频隆隆声误触发。",
        "DET HP (Hz): ディテクター専用のハイパスフィルター（出音は変わりません）。低域の不要な反応を防ぎます。"
    },
    // TooltipDetectorLp
    {
        "DET LP (Hz): Side-chain low-pass filter for the detector only (does not dull your audio). Keeps harsh sibilance or bleed from fooling the Rider.",
        "DET LP (Hz): Corte de agudos apenas na leitura do detector (não altera o brilho do áudio). Evita que sibilância ou pratos enganem o Rider.",
        "DET LP (Hz): Filtro paso bajo solo para el detector (no apaga tu audio). Evita que sibilancias o platos engañen al Rider.",
        "DET LP (Hz)：仅作用于检测器的低通滤波（不改变音频亮度），防止齿音或串音误触发。",
        "DET LP (Hz): ディテクター専用のローパスフィルター（出音は変わりません）。歯擦音やカブリによる誤動作を防ぎます。"
    },
    // TooltipSidechainSpeed
    {
        "SC SPEED (%): Response speed of the Sidechain bus follower. Lower tracks overall mix loudness; higher reacts fast to beats.",
        "SC SPEED (%): Velocidade da análise do sinal Sidechain. Valores baixos acompanham o volume médio da mix; altos reagem rápido a batidas.",
        "SC SPEED (%): Velocidad de respuesta del Sidechain. Valores bajos siguen el volumen medio; altos reaccionan rápido a los golpes.",
        "SC SPEED (%)：侧链信号跟随速度。较低值跟踪混音平均响度，较高值快速响应鼓点。",
        "SC SPEED (%): サイドチェイン解析の追従速度。低いとミックス全体の音量感に、高いとビートに素早く反応します。"
    },
    // TooltipIdleReturn
    {
        "RETURN: When vocals stop, the fader smoothly returns to PAUSE GAIN.",
        "RETURN: Quando a voz para, o fader volta suavemente para a posição definida em PAUSE GAIN.",
        "RETURN: Cuando la voz se detiene, el fader vuelve suavemente a PAUSE GAIN.",
        "RETURN：人声停顿时，推子平滑回到 PAUSE GAIN 指定位置。",
        "RETURN: ボーカルが止まると、フェーダーが滑らかに PAUSE GAIN 位置へ戻ります。"
    },
    // TooltipIdleHold
    {
        "HOLD: When vocals stop, the fader freezes in place without jumping during short pauses.",
        "HOLD: Quando a voz para, o fader congela onde estava sem pular para respirações entre frases.",
        "HOLD: Cuando la voz se detiene, el fader se congela en su lugar sin saltar entre frases.",
        "HOLD：人声停顿时，推子保持在当前位置不动，避免句间跳变。",
        "HOLD: ボーカルが止まると、フェーダーをその位置にホールドして句間の不自然な動きを防ぎます。"
    },
    // TooltipIdleGate
    {
        "SOFT GATE: When vocals stop, the fader gently drops at least -9 dB like a transparent silence gate.",
        "SOFT GATE: Quando a voz para, o fader desce no mínimo -9 dB como um gate suave de silêncio.",
        "SOFT GATE: Cuando la voz se detiene, el fader baja al menos -9 dB como una puerta de silencio suave.",
        "SOFT GATE：人声停顿时，推子至少柔和下降 -9 dB，起到自然降噪门的作用。",
        "SOFT GATE: ボーカルが止まると、フェーダーが最低 -9 dB まで滑らかに下がり自然なゲートとして機能します。"
    },
    // TooltipListenOff
    {
        "LISTEN OFF: Normal audio output with Rider leveling applied.",
        "LISTEN OFF: Saída normal de áudio com o nivelamento do Rider aplicado.",
        "LISTEN OFF: Salida de audio normal con el nivelado del Rider aplicado.",
        "LISTEN OFF：正常输出经过 Rider 处理后的音频。",
        "LISTEN OFF: 通常の Rider 処理済み音声を出力します。"
    },
    // TooltipListenDet
    {
        "DETECTOR (SOLO): Auditions the filtered detector signal (HP/LP + Ear Weight) used for analysis. Setup use only.",
        "DETECTOR (SOLO): Ouve exatamente o sinal filtrado (HP/LP + Ear Weight) que o detector está analisando. Use apenas para ajuste.",
        "DETECTOR (SOLO): Escucha la señal filtrada (HP/LP + Ear Weight) que analiza el detector. Solo para ajuste.",
        "DETECTOR (SOLO)：监听检测器实际分析的滤波信号（HP/LP + 听觉加权），仅用于调试。",
        "DETECTOR (SOLO): ディテクターが解析しているフィルター後の信号を試聴します（調整用）。"
    },
    // TooltipListenSc
    {
        "SIDECHAIN (SOLO): Auditions the external signal feeding the Sidechain input bus. Setup use only.",
        "SIDECHAIN (SOLO): Ouve o sinal externo que está entrando no bus de Sidechain. Use apenas para conferência.",
        "SIDECHAIN (SOLO): Escucha la señal externa que entra por el bus Sidechain. Solo para verificación.",
        "SIDECHAIN (SOLO)：监听输入侧链总线的外部音频信号，仅用于检查。",
        "SIDECHAIN (SOLO): サイドチェイン入力バスの外部信号を試聴します（確認用）。"
    },
    // TooltipCloseAdv
    {
        "Close Advanced Panel (ADV).",
        "Fechar o painel avançado (ADV).",
        "Cerrar el panel avanzado (ADV).",
        "关闭高级面板（ADV）。",
        "詳細パネル（ADV）を閉じます。"
    },
    // AdvHeadingTitle
    {
        "ADVANCED DETECTOR & PAUSE CONTROLS",
        "CONTROLES AVANÇADOS DO DETECTOR E PAUSA",
        "CONTROLES AVANZADOS DE DETECTOR Y PAUSA",
        "高级检测器与暂停控制",
        "詳細ディテクター＆ポーズ設定"
    },
    // AdvHeadingPause
    {
        "IN PAUSE (NO VOCAL)",
        "EM PAUSA (SEM VOZ)",
        "EN PAUSA (SIN VOZ)",
        "暂停时（无人声）",
        "ポーズ時（無音状態）"
    },
    // AdvHeadingListen
    {
        "AUDITION (SOLO SIGNAL)",
        "ESCUTA (SOLO DO SINAL)",
        "ESCUCHA (SEÑAL SOLO)",
        "监听（信号独奏）",
        "モニター（ソロ試聴）"
    },
    // MenuCopyAB
    {
        "Copy A -> B",
        "Copiar A -> B",
        "Copiar A -> B",
        "复制 A -> B",
        "A -> B をコピー"
    },
    // MenuUndo
    {
        "Undo",
        "Desfazer",
        "Deshacer",
        "撤销",
        "元に戻す"
    },
    // MenuRedo
    {
        "Redo",
        "Refazer",
        "Rehacer",
        "重做",
        "やり直す"
    },
    // MenuShowTooltips
    {
        "Show Tooltips (?)",
        "Mostrar Dicas (?)",
        "Mostrar Ayuda (?)",
        "显示提示 (?)",
        "ツールチップを表示 (?)"
    },
    // MenuLanguage
    {
        "Language",
        "Idioma",
        "Idioma",
        "语言 (Language)",
        "言語 (Language)"
    },
    // MenuReportBug
    {
        "Report a Bug...",
        "Relatar um Bug...",
        "Reportar un Error...",
        "报告问题 (Report Bug)...",
        "バグを報告..."
    },
    // MenuCopySystemInfo
    {
        "Copy System Info",
        "Copiar Informações do Sistema",
        "Copiar Info del Sistema",
        "复制系统信息",
        "システム情報をコピー"
    },
    // MenuSupportDonate
    {
        "Support / About InSound audio...",
        "Apoiar / Sobre InSound audio...",
        "Apoyar / Acerca de InSound audio...",
        "支持 / 关于 InSound audio...",
        "サポート / InSound audio について..."
    }
}};

juce::PropertiesFile::Options makeGlobalSettingsOptions()
{
    juce::PropertiesFile::Options opts;
    opts.applicationName = "MonolithSettings";
    opts.filenameSuffix = ".settings";
    opts.folderName = "InSoundAudio";
    opts.osxLibrarySubFolder = "Application Support";
    opts.commonToAllUsers = false;
    opts.ignoreCaseOfKeyNames = true;
    opts.doNotSave = false;
    opts.storageFormat = juce::PropertiesFile::storeAsXML;
    return opts;
}
} // namespace

const char* languageCode(Language lang) noexcept
{
    switch (lang)
    {
        case Language::PortugueseBR:      return "pt-BR";
        case Language::Spanish:           return "es";
        case Language::ChineseSimplified: return "zh-CN";
        case Language::Japanese:          return "ja";
        case Language::English:
        default:                          return "en";
    }
}

juce::String languageNativeName(Language lang)
{
    switch (lang)
    {
        case Language::PortugueseBR:      return juce::String::fromUTF8("Português (BR)");
        case Language::Spanish:           return juce::String::fromUTF8("Español");
        case Language::ChineseSimplified: return juce::String::fromUTF8("中文 (简体)");
        case Language::Japanese:          return juce::String::fromUTF8("日本語");
        case Language::English:
        default:                          return "English";
    }
}

Language parseLanguageCode(const juce::String& code) noexcept
{
    const auto normalized = code.trim().toLowerCase();
    if (normalized == "pt-br" || normalized == "pt_br" || normalized == "pt")
        return Language::PortugueseBR;
    if (normalized == "es" || normalized.startsWith("es-"))
        return Language::Spanish;
    if (normalized == "zh-cn" || normalized == "zh_cn" || normalized == "zh" || normalized.startsWith("zh-"))
        return Language::ChineseSimplified;
    if (normalized == "ja" || normalized == "jp" || normalized.startsWith("ja-"))
        return Language::Japanese;
    return Language::English;
}

bool isCjkLanguage(Language lang) noexcept
{
    return lang == Language::ChineseSimplified || lang == Language::Japanese;
}

juce::String getText(TextId id, Language lang)
{
    const auto idx = static_cast<size_t>(id);
    if (idx >= kTextTable.size())
        return {};

    const auto& entry = kTextTable[idx];
    const char* raw = entry.en;
    switch (lang)
    {
        case Language::PortugueseBR:      raw = entry.ptBr; break;
        case Language::Spanish:           raw = entry.es; break;
        case Language::ChineseSimplified: raw = entry.zhCn; break;
        case Language::Japanese:          raw = entry.ja; break;
        case Language::English:
        default:                          raw = entry.en; break;
    }

    if (raw == nullptr || *raw == '\0')
        raw = entry.en;

    return juce::String::fromUTF8(raw);
}

juce::File getGlobalSettingsFile()
{
    return makeGlobalSettingsOptions().getDefaultFile();
}

Language loadLanguagePreferenceFromFile(const juce::File& file) noexcept
{
    try
    {
        if (!file.existsAsFile())
            return Language::English;

        juce::PropertiesFile props(file, makeGlobalSettingsOptions());
        if (!props.isValidFile())
            return Language::English;

        return parseLanguageCode(props.getValue("language", "en"));
    }
    catch (...)
    {
        return Language::English;
    }
}

bool saveLanguagePreferenceToFile(const juce::File& file, Language lang) noexcept
{
    try
    {
        const auto parent = file.getParentDirectory();
        if (parent != juce::File() && !parent.exists())
        {
            if (!parent.createDirectory())
                return false;
        }

        juce::PropertiesFile props(file, makeGlobalSettingsOptions());
        props.setValue("language", juce::String(languageCode(lang)));
        return props.save();
    }
    catch (...)
    {
        return false;
    }
}

Language loadGlobalLanguagePreference() noexcept
{
    return loadLanguagePreferenceFromFile(getGlobalSettingsFile());
}

void saveGlobalLanguagePreference(Language lang) noexcept
{
    (void) saveLanguagePreferenceToFile(getGlobalSettingsFile(), lang);
}

juce::String buildSystemInfoReport(const SystemInfoContext& ctx)
{
    const juce::String version = ctx.version.isNotEmpty() ? ctx.version : juce::String("1.0.0");
    const juce::String format = ctx.formatName.isNotEmpty() ? ctx.formatName : juce::String("VST3");
    const juce::String osName = juce::SystemStats::getOperatingSystemName();
    const juce::String arch = juce::SystemStats::isOperatingSystem64Bit() ? "64-bit" : "32-bit";
    const juce::String cpu = juce::SystemStats::getCpuVendor();

    juce::String srText = "N/A";
    if (ctx.sampleRate > 0.0)
        srText = juce::String(ctx.sampleRate, 0) + " Hz";

    const juce::String bsText = (ctx.blockSize > 0) ? juce::String(ctx.blockSize) + " samples" : juce::String("N/A");

    juce::String report;
    report << "Plugin: MONOLITH RIDER v" << version << " (InSound audio)\n"
           << "Format: " << format << "\n"
           << "OS: " << osName << " (" << arch << ")\n"
           << "CPU: " << (cpu.isNotEmpty() ? cpu : juce::String("Unknown"))
           << " (" << juce::SystemStats::getNumCpus() << " cores)\n"
           << "Audio: " << srText << " / " << bsText << "\n"
           << "UI Language: " << languageCode(ctx.language);
    return report;
}

juce::URL buildBugReportUrl(const SystemInfoContext& ctx)
{
    const juce::String version = ctx.version.isNotEmpty() ? ctx.version : juce::String("1.0.0");
    const juce::String title = "[Bug] MONOLITH RIDER v" + version + ": ";

    juce::String body;
    body << "## Describe the issue\n"
         << "(Describe what happened and what DAW you were using.)\n\n"
         << "## Steps to reproduce\n"
         << "1. \n"
         << "2. \n\n"
         << "## Expected behavior\n\n\n"
         << "## System Info\n"
         << "```text\n"
         << buildSystemInfoReport(ctx) << "\n"
         << "```\n";

    return juce::URL(kBugReportBaseUrl)
        .withParameter("title", title)
        .withParameter("body", body);
}
} // namespace obelisk::state
