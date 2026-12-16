# MONOLITH RIDER — InSound audio

Transparent, real-time **automatic vocal & gain rider** plugin (VST3 / AU / LV2), open-source under **GNU AGPLv3**.

Built in C++20 with **JUCE 8** using 100% pure 2D vector graphics and lock-free real-time DSP — zero compressors, zero transient pumping, zero gain-staging guesswork.

---

## Principais Recursos / Key Features

- **Pure Fader-Hand Riding (Not a Compressor):** True RMS loudness leveling (`110–220 ms` window) with smooth analog fader ballistics (`16–48 dB/s`), preserving natural vocal transients and tone.
- **Unity Gain Structure (`0 VU = -18 dBFS`):** Default settings never add artificial makeup boost (`Ear Weight` is gain-compensated at `1 kHz`).
- **One-Click Continuous `AUTO LEARN`:** Listens to your track while the DAW plays, analyzes the vocal dynamic range + sidechain mix reference, and sets balanced `TARGET`, `ACTIVITY FLOOR`, and gentle `RANGE` (`±3 dB` cap for normal takes).
- **Sidechain Mix Reference (`FOLLOW` & `DUCK`):** Route your instrumental/mix bus into the sidechain to have `TARGET` automatically ride relative to the mix, or duck competing elements cleanly.
- **Single-Curve DAW Automation (`Rider Fader`):**
  - `WRITE` records a single `Rider Fader` curve calibrated so **`0.0 dB = 85%` (`0.85`)**.
  - Switch to **`READ`** to replay inside the plugin, OR copy the `Rider Fader` automation curve straight onto Ableton Live's Track Volume Fader and remove the plugin with exact unity volume!
- **Minimalist Light Vector UI (`1040×585` `AffineTransform`):** Scales proportionally across any DAW window size (`720×405` to `2080×1170`) with crisp typography and zero PNG assets.

---

## Instalação / Installation

Download the latest `.zip` for your OS from the **Releases** page:

### Windows (`x64` — `VST3`)
1. Close Ableton Live / UA LUNA / your DAW.
2. Copy `MONOLITH RIDER.vst3` into `C:\Program Files\Common Files\VST3\` (or run `.\install_vst3.ps1` in Administrator PowerShell).
3. Rescan plugins in your DAW.

### macOS (`Universal Apple Silicon + Intel` — `AU` & `VST3`)
1. Copy `MONOLITH RIDER.vst3` to `/Library/Audio/Plug-Ins/VST3/`
2. Copy `MONOLITH RIDER.component` to `/Library/Audio/Plug-Ins/Components/`
3. *(Unsigned open-source build)* If macOS Gatekeeper blocks loading on first run, remove the quarantine attribute in Terminal:
   ```bash
   sudo xattr -cr "/Library/Audio/Plug-Ins/VST3/MONOLITH RIDER.vst3"
   sudo xattr -cr "/Library/Audio/Plug-Ins/Components/MONOLITH RIDER.component"
   ```

### Linux (`x64` — `VST3` & `LV2`)
- Copy `MONOLITH RIDER.vst3` to `~/.vst3/`
- Copy `MONOLITH RIDER.lv2` to `~/.lv2/`

---

## Compilando do Código-Fonte / Building from Source

```bash
git clone https://github.com/<your-user>/VocalRider.git
cd VocalRider
git clone --depth 1 --branch 8.0.18-security https://github.com/juce-framework/JUCE.git third_party/JUCE

cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

---

## Licença & Apoio / License & Donations

- **License:** Licensed under the **GNU Affero General Public License v3.0 (AGPLv3)** — see [LICENSE](LICENSE).
- **Support InSound audio:** If **MONOLITH RIDER** helps your mixes, consider supporting future open-source plugins in the `MONOLITH` series.
