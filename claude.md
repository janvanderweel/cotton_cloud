# 🎶 Cotton Cloud Project Context

**Purpose:** This is a compact, texture-focused subtractive synthesizer designed to create warm, characterful tones and evolving textures, rather than being a general-purpose sound design suite.

**Key Features:**
*   **Dual Layers:** Two independent synthesis layers (A and B).
*   **Oscillators:** Selectable sine, triangle, saw, or square waveforms per layer.
*   **Filtering & Envelopes:** Each layer has an amplitude ADSR and a resonant filter with its own ADSR with a per-layer type: LP24, LP12, band-pass, high-pass or notch.
*   **Overtone Shaping:** A unique texture section allows granular control over overtones (amount, brightness, odd/even balance, partial count) for richer, more complex sounds.
*   **Modulation:** MIDI velocity shapes both note level and filter brightness with independent sensitivity controls. A shared LFO (BEAT mode: division plus normal/dotted/triplet feel; RATIO mode: N cycles over M bars for polyrhythms; TIME mode: free Hz; SHAPE bends it between spiky and square; SPREAD gives each voice its own LFO phase) animates the A/B mix and can create complementary filter and overtone-brightness movement with TIDE.

**Current Status/Structure:**
*   The core project structure is in the `NewProject/` directory.
*   The project includes a UI component (`ui-preview.png`).

**Guidelines for AI Interaction:**
*   When suggesting sound designs, prioritize warmth and texture over complexity.
*   Refer to the dual-layer texture shaping and MIDI velocity response when making design suggestions.
*   Assume the goal is to refine characterful, evolving sounds.