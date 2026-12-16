# Guia Rápido — Linhas de Plugins InSound audio & Manutenção

Este projeto (`e:\Antigravity_Proj\VocalRider`) fica **exclusivo para o `MONOLITH RIDER`** (código, bugs e atualizações). Cada novo plugin nasce em sua própria pasta e em uma **nova conversa** do Antigravity.

---

## 1. As 4 Linhas Oficiais da Marca (`InSound audio`)

| Linha | Foco Sonoro | Exemplos de Plugins |
| --- | --- | --- |
| **`MONOLITH`** | Processamento cirúrgico, transparente e limpo *(acento oficial: `#F5B400` Âmbar Solar)* | Vocal/Gain Rider, EQs digitais, limiters transparentes, utilitários |
| **`MAGMA`** | Calor, saturação harmônica, *tape/tube drive* e distorção | Saturadores de fita/válvula, *wavefolders*, *exciters* |
| **`BASALT`** | Emulações de hardware clássico, caráter analógico e coloração | Compressores FET/Opto/VCA, EQs estilo Pultec/Neve/API |
| **`AETHER`** | Ambiência, *reverbs*, *delays*, modulações espaciais e profundidade | Reverb plate/hall, tape delay, chorus/shimmer espacial |

Todas as 4 linhas herdam o chassi industrial claro (`75% Neutros / 15% Grafite e Azul Escuro / 10% Acento da Linha`), fontes `Urbanist` + `Montserrat` + `Poppins`, logo vetorial `InSound audio`, escala proporcional `1040×585`, suporte a **5 idiomas** (EN/PT-BR/ES/ZH-CN/JA), menu **`⚙`** com `Report a Bug` e os **5 Pilares de Engenharia OBELISK DSP** em [AGENTS.md](file:///e:/Antigravity_Proj/VocalRider/AGENTS.md).

---

## 2. Como Criar a Pasta de um Novo Plugin (1 Comando)

No PowerShell dentro de `e:\Antigravity_Proj\VocalRider`, rode o comando correspondente à linha desejada:

```powershell
# Exemplo — linha MAGMA:
powershell -ExecutionPolicy Bypass -File .\scripts\export_insound_kit.ps1 -TargetDir "e:\Antigravity_Proj\MagmaDrive" -Line MAGMA

# Exemplo — linha BASALT:
powershell -ExecutionPolicy Bypass -File .\scripts\export_insound_kit.ps1 -TargetDir "e:\Antigravity_Proj\BasaltComp" -Line BASALT

# Exemplo — linha AETHER:
powershell -ExecutionPolicy Bypass -File .\scripts\export_insound_kit.ps1 -TargetDir "e:\Antigravity_Proj\AetherVerb" -Line AETHER

# Exemplo — outro plugin da linha MONOLITH:
powershell -ExecutionPolicy Bypass -File .\scripts\export_insound_kit.ps1 -TargetDir "e:\Antigravity_Proj\MonolithEQ" -Line MONOLITH
```

Esse script copia **somente** o kit visual e as regras da marca (`AGENTS.md`, `libs/obelisk_ui/`, `logo.svg`, `.gitignore`), sem levar nada do código do `MONOLITH RIDER`.

### Dica para economizar 100 MB de JUCE em cada projeto
Em vez de baixar o JUCE 8 de novo em cada pasta, você pode compartilhar a mesma pasta `third_party\JUCE` no Windows com um link simbólico (ou deixar o GitHub Actions baixar o JUCE `8.0.18-security` automaticamente na nuvem):

```powershell
New-Item -ItemType Directory -Force "e:\Antigravity_Proj\MagmaDrive\third_party" | Out-Null
cmd /c mklink /J "e:\Antigravity_Proj\MagmaDrive\third_party\JUCE" "e:\Antigravity_Proj\VocalRider\third_party\JUCE"
```

Depois disso, basta **abrir a nova pasta no Antigravity** em uma conversa limpa e começar o novo plugin!

---

## 3. Como Manter o `MONOLITH RIDER` Gastando Poucos Créditos

1. **Bug novo no `MONOLITH RIDER`?** Abra uma **conversa novinha** apontando para `e:\Antigravity_Proj\VocalRider`.
   - O Antigravity lê [AGENTS.md](file:///e:/Antigravity_Proj/VocalRider/AGENTS.md) automaticamente e consulta [ARCHITECTURE.md](file:///e:/Antigravity_Proj/VocalRider/ARCHITECTURE.md) em 1 passo para ir direto ao arquivo exato sem carregar todo o histórico antigo.
2. **Se preferir continuar uma conversa longa:** digite o comando `/compact` para resumir o histórico e liberar contexto.
3. **Instalar/Atualizar o `.vst3` no Windows (Ableton / LUNA):** rode `powershell -ExecutionPolicy Bypass -File .\install_vst3.ps1` como Administrador (funciona mesmo sem a pasta `build/`, usando o binário salvo em `dist/`).
