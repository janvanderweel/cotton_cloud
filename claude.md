# 🎶 Cotton Cloud Project Context

**Purpose:** A compact, texture-focused subtractive synthesizer for warm,
characterful tones and evolving textures, rather than a general-purpose sound
design suite. Twelve voices, two layers.

## Key features

*   **Dual layers:** two independently adjustable layers, A and B, blended by an
    A/B mix fader.
*   **Oscillators:** seven waveforms per layer — sine, triangle, saw, square,
    shark-tooth, wide pulse (1:3) and narrow pulse (1:4) — with coarse TUNE
    (±24 semitones) and FINE (±100 cents) trim. Layer B can be hard-synced to A.
*   **THICK:** detuned copies of a layer's own oscillator, one either side, so a
    layer sounds as three oscillators. Off at zero; a synced layer ignores it,
    because sync pulls the copies back into step.
*   **Filtering and envelopes:** per layer, an amplitude ADSR and a resonant
    filter with its own ADSR, a bipolar envelope amount and key tracking.
    Per-layer type: LP24, LP12, band-pass, high-pass or notch. The envelopes
    have exponential segments, not straight lines, and resonance drives the
    ladder filter.
*   **Overtone shaping:** a phase-locked partial stack (harmonics 2–7) under
    its own OVERTONES group: AMOUNT is the master, six faders set the shape one
    partial at a time, and BRIGHT tilts the whole shape. The faders fade when
    AMOUNT is zero. Plus per-layer filtered pink NOISE.
*   **Modulation:** velocity shapes note level and filter brightness with
    independent sensitivity controls. A shared LFO animates the A/B mix (BEAT,
    RATIO or TIME rate modes, SHAPE, RANDOM, SPREAD), and TIDE moves the two
    layers' filters and overtone brightness in opposite directions, with
    TIDE_PITCH sweeping layer B for hard-sync effects.
*   **WANDER:** a slow random drift, per voice and per layer, routable to each
    layer's cutoff, overtone brightness and filter-envelope depth.
*   **FERMENT:** notes fall apart as they sound, darkening, crumbling and
    pitch-wavering over a set time.
*   **Tape memory:** a final, always-recording tape loop that smears and ages
    the sound. Its two channels waver out of step, so the loop spreads across
    the stereo image.
*   **Performance:** POLY/MONO with legato GLIDE (glide works in both modes),
    per-layer PAN, a global soft-clip DRIVE, a settable pitch BEND range, and a
    modulation wheel that opens the A/B movement from the preset's own DEPTH
    towards full.
*   **MASTER:** an output trim in the header, after the tape, saved with the
    preset, for matching one preset's loudness to another's.

## Signal chain

Per layer: oscillator (+ THICK copies) + overtones (85% pre-filter / 15%
post-filter) + noise → filter → amp envelope → velocity → pan, then A/B mix →
FERMENT → DRIVE → TAPE → MASTER.

## Structure

*   The project is in `NewProject/` (CMake + JUCE). `NewProject/Source/` holds
    the engine and UI; `NewProject/Tests/Main.cpp` is the unit-test suite (the
    `Cotton_Cloud_Tests` target).
*   Engine pieces: `SynthVoice.*` (oscillators, filters, envelopes, ferment),
    `MixModulation.h` (the LFO), `TapeMemory.h`, `Wander.h`, `Parameters.*`.
*   Presets: factory plus user presets via `PresetManager`; MIDI CC learn via
    `MidiLearn` (mappings live in project state, not presets).
*   The UI is a fixed 1506×648 design scaled to the window, laid out as columns
    that follow the signal path.
*   `ROADMAP.md` carries the agreed plan of work and the reasoning behind each
    decision. Read it before proposing changes.
*   `scripts/make_installer.sh` builds and packages the macOS AU + VST3
    installer.

## Guidelines for AI interaction

*   When suggesting sound designs, prioritize warmth and texture over
    complexity.
*   Refer to the dual-layer texture shaping, MIDI velocity response, WANDER and
    FERMENT when making design suggestions.
*   Assume the goal is to refine characterful, evolving sounds.
*   Routing is fixed on purpose: there is no modulation matrix, and new
    features should give existing elements another meaning rather than adding
    routing.
