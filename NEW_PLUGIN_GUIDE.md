# Guia Rápido — Linhas de Plugins InSound audio & Manutenção

A casa oficial de todos os plugins da marca fica em `E:\Antigravity_Proj\InSound_audio\`, dividida pelas **4 linhas oficiais** e mantendo o kit compartilhado da marca na raiz.

---

## 1. As 4 Linhas Oficiais da Marca (`InSound audio`)

| Linha / Pasta | Foco Sonoro | Exemplos de Plugins |
| --- | --- | --- |
| **`MONOLITH/`** | Processamento cirúrgico, transparente e limpo *(acento oficial: `#F5B400` Âmbar Solar)* | **`VocalRider` (`MONOLITH RIDER`)**, EQs digitais, limiters transparentes |
| **`MAGMA/`** | Calor, saturação harmônica, *tape/tube drive* e distorção | Saturadores de fita/válvula, *wavefolders*, *exciters* |
| **`BASALT/`** | Emulações de hardware clássico, caráter analógico e coloração | Compressores FET/Opto/VCA, EQs estilo Pultec/Neve/API |
| **`AETHER/`** | Ambiência, *reverbs*, *delays*, modulações espaciais e profundidade | Reverb plate/hall, tape delay, chorus/shimmer espacial |

Todas as 4 linhas herdam o chassi industrial claro (`75% Neutros / 15% Grafite e Azul Escuro / 10% Acento da Linha`), fontes `Urbanist` + `Montserrat` + `Poppins`, logo vetorial `InSound audio`, escala proporcional `1040×585`, suporte a **5 idiomas** (EN/PT-BR/ES/ZH-CN/JA), menu **`⚙`** com `Report a Bug` e os **5 Pilares de Engenharia OBELISK DSP** em [AGENTS.md](file:///e:/Antigravity_Proj/InSound_audio/AGENTS.md).

---

## 2. Como Criar a Pasta de um Novo Plugin (1 Comando)

No PowerShell dentro de `E:\Antigravity_Proj\InSound_audio\`, rode o comando correspondente à linha desejada:

```powershell
# Exemplo — linha MAGMA:
powershell -ExecutionPolicy Bypass -File E:\Antigravity_Proj\InSound_audio\scripts\export_insound_kit.ps1 -TargetDir "E:\Antigravity_Proj\InSound_audio\MAGMA\MagmaDrive" -Line MAGMA

# Exemplo — linha BASALT:
powershell -ExecutionPolicy Bypass -File E:\Antigravity_Proj\InSound_audio\scripts\export_insound_kit.ps1 -TargetDir "E:\Antigravity_Proj\InSound_audio\BASALT\BasaltComp" -Line BASALT

# Exemplo — linha AETHER:
powershell -ExecutionPolicy Bypass -File E:\Antigravity_Proj\InSound_audio\scripts\export_insound_kit.ps1 -TargetDir "E:\Antigravity_Proj\InSound_audio\AETHER\AetherVerb" -Line AETHER

# Exemplo — outro plugin da linha MONOLITH:
powershell -ExecutionPolicy Bypass -File E:\Antigravity_Proj\InSound_audio\scripts\export_insound_kit.ps1 -TargetDir "E:\Antigravity_Proj\InSound_audio\MONOLITH\MonolithEQ" -Line MONOLITH
```

Esse script copia **somente** o kit visual e as regras da marca (`AGENTS.md`, `libs/obelisk_ui/`, `logo.svg`, `.gitignore`), sem levar nada do código do `MONOLITH RIDER`.

### Dica para economizar 100 MB de JUCE em cada projeto
Em vez de baixar o JUCE 8 de novo em cada pasta, você pode compartilhar a mesma pasta `third_party\JUCE` no Windows com um link simbólico (ou deixar o GitHub Actions baixar o JUCE `8.0.18-security` automaticamente na nuvem):

```powershell
New-Item -ItemType Directory -Force "E:\Antigravity_Proj\InSound_audio\MAGMA\MagmaDrive\third_party" | Out-Null
cmd /c mklink /J "E:\Antigravity_Proj\InSound_audio\MAGMA\MagmaDrive\third_party\JUCE" "E:\Antigravity_Proj\InSound_audio\MONOLITH\VocalRider\third_party\JUCE"
```

Depois disso, basta **abrir a nova pasta no Antigravity** em uma conversa limpa e começar o novo plugin!

---

## 3. Como Manter o `MONOLITH RIDER` Gastando Poucos Créditos

1. **Bug novo no `MONOLITH RIDER`?** Abra uma **conversa novinha** apontando para `E:\Antigravity_Proj\InSound_audio\MONOLITH\VocalRider`.
   - O Antigravity lê `AGENTS.md` automaticamente e consulta `ARCHITECTURE.md` em 1 passo para ir direto ao arquivo exato sem carregar todo o histórico antigo.
2. **Se preferir continuar uma conversa longa:** digite o comando `/compact` para resumir o histórico e liberar contexto.
3. **Instalar/Atualizar o `.vst3` no Windows (Ableton / LUNA):** rode `powershell -ExecutionPolicy Bypass -File .\install_vst3.ps1` como Administrador dentro da pasta do `VocalRider` (funciona mesmo sem a pasta `build/`, usando o binário salvo em `dist/`).
