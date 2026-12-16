# InSound audio — Engineering & Brand Standards

Always-on workspace rules for all **InSound audio** plugins across the **4 official product lines**:
- **`MONOLITH`** — Surgical, transparent, clean processing (vocal/gain riders, digital EQs, transparent limiters, utilities). Signature accent: `#F5B400` Âmbar Solar.
- **`MAGMA`** — Warmth, harmonic saturation, tape/tube drive, and distortion.
- **`BASALT`** — Classic hardware emulations, analog character, colored compressors and EQs.
- **`AETHER`** — Ambience, reverbs, delays, spatial modulation, and depth.

All 4 lines share the **InSound audio** industrial-light design architecture, embedded typography, `1040×585` proportional vector scaling, multi-language system (`InSoundAudio/MonolithSettings.settings`, EN default + PT-BR, ES, ZH-CN, JA), `⚙` settings/bug-report menu, and the **5 OBELISK DSP Engineering Pillars**. When creating a new product line (`MAGMA`, `BASALT`, `AETHER`), preserve the **75% Neutrals / 15% Dark / 10% Accent** discipline while customizing the 10% family accent color.

---

## 1. Brand & Visual Identity (`libs/obelisk_ui/`)

- **Brand Name:** `InSound audio` — official embedded vector mark (`libs/obelisk_ui/assets/insound_logo.svg`, sourced from `logo.svg` via JUCE `BinaryData`), letters in Grafite Profundo (`#1E2024`) with waveform pulse accent in Ocre Queimado (`#C98A00`).
- **Plugin Naming:** `<LINE> <TYPE>` (e.g., `MONOLITH RIDER`, `MAGMA DRIVE`, `BASALT COMP`, `AETHER VERB`), always ALL CAPS, centered in the 10% family-accent header bar, balanced by the centered `InSound audio` mark in the footer.
- **Typography:** Embedded Google Fonts (`Urbanist-Bold` & `Urbanist-SemiBold` for display titles/headers; `Montserrat-SemiBold` for uppercase control labels, buttons & VU scale; `Poppins-Medium` & `Poppins-SemiBold` for numeric readouts & tooltips).
- **Official Minimalist Industrial Light Palette (75% Neutrals / 15% Dark / 10% Brand Amber):**
  - `#F4F3EF` — Off-White Quente (base plugin chassis)
  - `#E7E5DF` / `#ECEAE4` — Cinza Pedra Claro (VU/Oscilloscope/Fader modules & numeric readout boxes)
  - `#D0CDC4` — Cinza Médio Suave (borders, dividers, inactive knob tracks, dB ticks)
  - `#FAF9F6` — Off-White Elevado (inactive buttons & matte knob caps)
  - `#F5B400` — Âmbar Solar (top header bar, active toggle fills, active knob arcs, `TARGET` line, waveform, fader fill)
  - `#FFCA28` — Amarelo Ouro Vivo (hover highlights, active `AUTO LEARN` dot)
  - `#C98A00` — Ocre Queimado (fader track edge/shadow, `InSound audio` pulse accent)
  - `#162B40` — Azul Petróleo Escuro (upper fader track contrast & `AUTO LEARN` pill background)
  - `#1E2024` — Grafite Profundo (primary typography, knob/VU pointers, `InSound audio` lettering)
  - `#686B73` — Cinza Ardósia (secondary labels: `MAX`, `PAUSE`, `MIN`, `dB`, `EAR WEIGHT`)
  - `#D96B43` — Terracota / Coral Suave (`ACTIVITY FLOOR` threshold & cut accents)
  - `#D9383A` — Vermelho Sinal (`CLIP` indicator & overload alerts)
- **Pure 2D Vector & Proportional Scaling Policy:** Zero external raster PNGs in plugin UI. All UI elements live inside a fixed `1040 × 585` (16:9) virtual vector canvas scaled proportionally via a single `AffineTransform` on resize so proportions remain identical at every DAW window size.

---

## 2. The 5 OBELISK DSP Engineering Pillars

### Pillar 1 — Race Conditions (Lock-Free Audio, Zero Overengineering)
- **Strict Real-Time Audio Safety:** Zero heap allocations, zero `std::mutex`/locks, zero file/network I/O, and zero UI calls inside `processBlock()`.
- Communicate Audio → UI and UI → Audio strictly via `std::atomic` values and lock-free ring buffers (`juce::AbstractFifo`). Keep concurrency simple and standard.

### Pillar 2 — Idempotency
- `prepareToPlay()`, `reset()`, `setStateInformation()`, preset switching, `AUTO LEARN` start/stop/apply, and DAW automation mode transitions (`OFF` / `WRITE` / `READ`) MUST be 100% idempotent.
- Calling any lifecycle or state-transition method twice in a row must produce the exact same clean state without leaking buffers, duplicating latency compensation, or leaving stuck DAW automation gestures (`beginChangeGesture` / `endChangeGesture`).

### Pillar 3 — Never Trust the Client / Host
- Treat the DAW host, incoming audio, sidechain bus, and saved preset XML as untrusted inputs:
  - Always use `juce::ScopedNoDenormals` in `processBlock()`.
  - Sanitize all incoming and outgoing samples (`NaN`/`Inf` → `0.0f`) and enforce safe gain/output clamping inside the DSP engine (never rely on UI slider limits alone).
  - Tolerate arbitrary host `blockSize` (including `1` sample or sudden size spikes), variable sample rates, disconnected/mono/stereo sidechain layouts, and malformed/partial preset XML.
  - Never commit API keys, secrets, local user paths, or copyrighted third-party manuals/binaries.

### Pillar 4 — Separation of Responsibilities ("Gavetas")
Prevent context drift ("Lost in the Middle") by enforcing strict folder boundaries across every **InSound audio** plugin:
- `src/dsp/` — Pure C++ DSP engine & business logic (no `juce_gui_basics` or UI includes; runs headless).
- `src/state/` — Parameters (`APVTS`), A/B state, presets, and DAW automation bridge.
- `src/ui/` — Plugin-specific UI views, meters, oscilloscope, and layout wiring.
- `libs/obelisk_ui/` — Shared InSound audio / OBELISK DSP theme, palette, embedded fonts, LookAndFeel, VUs, knobs, and fader reused across all 4 plugin lines (`MONOLITH`, `MAGMA`, `BASALT`, `AETHER`).
- `tests/` — Automated integration tests.
- **Change discipline:** Never mix refactoring and bug fixing in the same change or commit.

### Pillar 5 — Integration Tests & Vibe Coding Discipline
- Write human-readable end-to-end integration tests exercising the real `AudioProcessor` (DSP + state + concurrency + `NaN`/host fuzzing + `AUTO LEARN` + idempotency + automation gestures).
- Validate compiled plugins externally with Tracktion `pluginval` (strictness level >= 5).
- **GOLDEN RULE:** NEVER delete, skip, weaken, or relax a failing test to make a build pass. Fix the underlying implementation instead.
- Never commit experimental work directly to `main`; develop on dedicated feature/fix/refactor branches and merge only when build + all tests are green.
