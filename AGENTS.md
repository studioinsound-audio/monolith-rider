# InSound audio — Engineering & Brand Standards

Always-on workspace rules for all **InSound audio** plugins (**MONOLITH** family: `MONOLITH RIDER`, `MONOLITH EQ`, `MONOLITH COMP`, etc.).

---

## 1. Brand & Visual Identity (`libs/obelisk_ui/`)

- **Brand Name:** `InSound audio` — official embedded vector mark (`libs/obelisk_ui/assets/insound_logo.svg`, sourced from `logo_1.svg` via JUCE `BinaryData`), colored in harmonized Deep Art Déco Teal (`#1A534F`) alongside `MONOLITH <TYPE>` in the top crest on a continuous `#F5F0E1` aged faceplate.
- **Plugin Family:** `MONOLITH <TYPE>` (e.g., `MONOLITH RIDER`), always ALL CAPS, centered in the top stepped Art Déco crest, vertically mirrored by the centered `InSound audio` crest at the bottom.
- **Official 5-Color Palette (Light Aged Vintage Edition):**
  - `#F5F0E1` — Aged Warm Ivory Cream (primary weathered/scratched enamel faceplate, backlit VU dial faces, bright highlights)
  - `#0D0D0D` — Matte Obsidian Noir (high-contrast engraved labels, knob recesses, fader cap, oscilloscope/fader recesses, 2D cast shadows, `InSound audio` mark)
  - `#1F5F5B` — Deep Art Déco Teal / Jade (oscilloscope glass tint, Art Déco trim bars, active toggle buttons, active knob arcs)
  - `#046307` — Imperial Emerald (active boost curve, `RIDE` LED, upward fader glow)
  - `#D4AF37` — Royal Antique Brass Gold (stepped frames, machined metallic knob faces/bezels, VU outer trim, `TARGET`, `AUTO LEARN`, `PAUSE` LED)
  - *(Harmonized deep crimson/copper reserved strictly for audio alerts: `WRITE`, `CLIP`, VU overload zone, and `CUT` curve.)*
- **Pure 2D Vector & Procedural Code Policy:** Zero external raster PNGs in plugin UI. Draw all Art Déco 90-degree stepped frames, VUs, machined metallic knobs, motorized faders, oscilloscope waveforms, subtle procedural aged/scratched cream enamel grain, and the embedded `InSound audio` vector logo mathematically in JUCE C++ using exact mirrored coordinates (`x` / `width - x`, `y` / `height - y`).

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
Prevent context drift ("Lost in the Middle") by enforcing strict folder boundaries across every `MONOLITH` plugin:
- `src/dsp/` — Pure C++ DSP engine & business logic (no `juce_gui_basics` or UI includes; runs headless).
- `src/state/` — Parameters (`APVTS`), A/B state, presets, and DAW automation bridge.
- `src/ui/` — Plugin-specific UI views, meters, oscilloscope, and layout wiring.
- `libs/obelisk_ui/` — Shared OBELISK DSP theme, palette, embedded fonts, LookAndFeel, VUs, knobs, and fader reused across all `MONOLITH` plugins.
- `tests/` — Automated integration tests.
- **Change discipline:** Never mix refactoring and bug fixing in the same change or commit.

### Pillar 5 — Integration Tests & Vibe Coding Discipline
- Write human-readable end-to-end integration tests exercising the real `AudioProcessor` (DSP + state + concurrency + `NaN`/host fuzzing + `AUTO LEARN` + idempotency + automation gestures).
- Validate compiled plugins externally with Tracktion `pluginval` (strictness level >= 5).
- **GOLDEN RULE:** NEVER delete, skip, weaken, or relax a failing test to make a build pass. Fix the underlying implementation instead.
- Never commit experimental work directly to `main`; develop on dedicated feature/fix/refactor branches and merge only when build + all tests are green.
