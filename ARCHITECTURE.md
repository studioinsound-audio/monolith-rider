# MONOLITH RIDER — Architecture & Maintenance Guide

Compact technical map for **InSound audio — MONOLITH RIDER** (`JUCE 8.0.18-security`, C++20, GNU AGPLv3). Designed so future debugging sessions can locate files, invariants, and build quirks immediately.

---

## 1. Folder Responsibilities ("Gavetas")

| Path | Responsibility | Constraints |
| --- | --- | --- |
| `src/dsp/` | Pure C++ DSP engine (`RiderEngine`, `AutoLearnEngine`, `PerceptualDetector`) | Headless (no `juce_gui_basics`), zero locks/allocs/I/O in `processBlock()` |
| `src/state/` | APVTS parameters (`ParameterIds.h`, `PluginState`), A/B slots, DAW `AutomationBridge`, i18n & bug report (`Localization`) | Message thread / UI only; no UI widget dependencies |
| `src/ui/` | Plugin-specific views (`OscilloscopeDisplay`, `AdvancedDrawer`, `PluginEditorFactory`) | Uses `#include "obelisk_ui/..."` |
| `libs/obelisk_ui/` | Shared InSound audio design system (`ObeliskTheme`, `ObeliskLookAndFeel`, `AnalogVuMeter`, `ConsoleFader`, `assets/fonts/`, `assets/insound_logo.svg`) | Pure 2D vector, 12-token light palette, `1040×585` virtual scale |
| `src/` | `PluginProcessor.*` (DSP/state/telemetry) & `PluginEditor.*` (`ContentCanvas` + `AffineTransform`) | Bridges `AudioProcessor` atomics/FIFOs and fixed-aspect UI |
| `tests/` | `MonolithRiderTests.cpp` (15 headless E2E tests) & `MonolithRiderEditorSmokeTest.cpp` (UI + logo + scaling + i18n) | Never weaken/skip tests; fix underlying code instead |
| `.github/workflows/` | `build-and-release.yml` — Windows VST3, macOS Universal AU/VST3, Linux VST3/LV2 + auto Release on `v*` tags | `CMAKE_POSITION_INDEPENDENT_CODE ON` required for Linux `.so` |

---

## 2. Parameters & DAW Automation Contract

- **Primary knobs (`PluginState.cpp`):** `targetDb` (`-42..0 dBFS`, default `-18` = 0 VU), `noiseFloorDb` (`-72..-6 dBFS`), `speed` (`0..100%`), `mix` (`0..100%`), `perceptual` (`0..100%`), `sidechainSens` (`0..100%`), `outputDb` (`-12..+12 dB`).
- **Advanced (`AdvancedDrawer`):** `rangeMaxDb`, `rangeMinDb`, `idleGainDb` (`Pause Gain`), `detectorHpHz`, `detectorLpHz`, `sidechainSpeed`, `latencyMode` (`0=Live 0ms`, `1=Studio 10ms`), `gainDirection`, `sidechainMode`, `idleMode` (`0=Return`, `1=Hold`, `2=Soft Gate`), `listenMode`.
- **Single-Curve DAW Automation (`riderGainDb` / `Rider Fader`):** Linear `-34.0..+6.0 dB` (`0.0 dB = 0.85` normalized, matching Ableton Live's Track Volume Fader). `automationMode` and `listenMode` have `.withAutomatable(false)` so DAW Write never overwrites them.
- **State & Global Preferences:**
  - Per-instance XML state persists `schemaVersion`, `programIndex`, `showTooltips`.
  - Cross-instance InSound audio language preference (`en`, `pt-BR`, `es`, `zh-CN`, `ja`) is stored in `InSoundAudio/MonolithSettings.settings` (`juce::PropertiesFile`, defaults to `en`; CJK locales switch menus/headers to OS fallback fonts).

---

## 3. Build, Test & Install (Windows MSVC + Ninja)

**CRITICAL (Portuguese Windows Ninja Bug):** `build/CMakeFiles/rules.ninja` has CP850-garbled `msvc_deps_prefix`, so Ninja does **NOT** track `.h` edits! Whenever you modify any `.h` file, delete project `.obj` files before building:

```powershell
# Clear stale .obj files after any .h edit:
Get-ChildItem -Path build/CMakeFiles -Recurse -Filter "*.obj" | Where-Object { $_.FullName -match 'MonolithRider|ObeliskFonts' } | Remove-Item -Force

# Configure & build Tests + VST3:
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --target MonolithRiderTests MonolithRiderUiSmokeTest MonolithRider_VST3 --parallel

# Run all automated tests:
.\build\MonolithRiderTests_artefacts\Release\MonolithRiderTests.exe
.\build\MonolithRiderUiSmokeTest_artefacts\Release\MonolithRiderUiSmokeTest.exe
ctest --test-dir build --output-on-failure

# Install Windows VST3 (run as Administrator):
.\install_vst3.ps1
```

**Releasing multi-platform builds (`v*` tag):**
1. Merge verified feature branch into `main` (`git merge --no-ff <branch>`).
2. Push `main` and push tag `git tag vX.Y.Z; git push origin vX.Y.Z` → GitHub Actions builds all 3 OS targets and creates the Release `.zip` assets.

---

## 4. Known Pitfalls (Do Not Reintroduce)

1. **C++20 UTF-8 literals:** Never use `u8"..."` (produces `const char8_t*` in C++20) and never pass non-ASCII directly to `juce::String(const char*)` (triggers ASCII `jassert`). Always use plain UTF-8 `"..."` + `juce::String::fromUTF8(...)`.
2. **Fonts vs Icons:** Embedded `Montserrat-SemiBold.ttf` only covers Latin glyphs — draw icons (e.g. header gear) as pure 2D `juce::Path` vectors, not Unicode symbols.
3. **`insound_logo.svg`:** Keep explicit inline `fill="#..."` on every `<path>` with no `<defs><style>`.
4. **Headless UI screenshots:** Pass `juce::SoftwareImageType()` to `juce::Image` and set `editor->setVisible(true)` before `paintEntireComponent()`.
5. **`JucePlugin_VersionString`:** Guard with `#ifdef JucePlugin_VersionString` in `PluginEditor.cpp` so console test targets (`MonolithRiderUiSmokeTest`) compile cleanly.
6. **Sandbox notes:** MSVC `/Zi` in `vst3_helper` (`C1902`) and `.git` lock writes require `BypassSandbox: true` on Windows if sandboxed attempts fail.
