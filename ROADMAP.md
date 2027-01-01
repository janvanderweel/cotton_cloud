# Cotton Cloud — design roadmap

Work plan from the January 2026 design review. Items are ordered by payoff per
unit of work, and the phases are meant to be done in order: phase 0 changes how
the instrument sounds without touching the control surface, so it should land
before any new control is added to the panel.

Tick a box when the item is built, tested (`Cotton_Cloud_Tests`) and heard in
Logic. Leave the notes in place: they carry the trade-off that was accepted.

Conventions that apply to every item below:

- New parameters go at the end of their list, and new enum entries at the end of
  their enum, so saved projects and presets keep their sound.
- Every new control needs a hint in `Source/Hints.h` and, if it acts on a stage,
  an entry in `flowStagesFor()`.
- Anything that changes the panel has to keep the layout deriving from the
  column widths, so a width change still reflows.

## Decisions

Settled on 2 January 2026.

- **Compatibility is deliberately broken.** These are breaking changes: no
  migration path is written for the new envelopes or the partial faders, and
  older presets and projects are not expected to reload with their old sound.
  The factory bank is rebuilt from scratch once the engine work is finished
  (phase 5), so do not spend effort re-voicing presets along the way.
  This does **not** license gratuitous breakage: ordering rules (new parameters
  and enum entries at the end) still apply, because they cost nothing and keep
  the in-flight work coherent. The existing `migrateLegacyFilterEnvelope` and
  `migrateLegacyRate` paths stay as they are; nothing new joins them.
- **Voice count: 12**, unless measurement says otherwise. Phase 1.4 measures the
  worst case first and only argues for 16 if 12 actually runs out.
- **Mod wheel goes to MIX DEPTH** (phase 1.2).
- **DRIVE stays before TAPE** (phase 2.4 is resolved, see below).

---

## Phase 0 — Foundations (no new controls)

Nothing here adds a control to the panel. Items 0.1 to 0.3 are the largest
change in character available. Items 0.5 to 0.7 were originally phase 3 items
3.1 to 3.3; they were pulled ahead so that the whole panel geometry is settled
before phases 1, 2 and 4 add controls to it, and each new control is placed
once. Do the three layout items as one pass, not three, since they all reflow
the same columns.

- [ ] **0.1 Analog-style envelopes.** `Layer::adsr` and `Layer::filterAdsr` are
      `juce::ADSR`, whose segments are linear; a linear decay and release is the
      main reason a warm patch still reads as digital. Replace with an
      exponential-segment envelope (decay and release first, attack optionally
      left linear-ish).
      *Files:* `Source/SynthVoice.h`, `Source/SynthVoice.cpp`.
      *Risk:* alters the feel of every preset. Accepted as a breaking change; the
      bank is rebuilt in phase 5.
      *Done when:* a 2 s release tail measures as a decaying exponential and the
      envelope drawing in the editor matches the new curve.

- [ ] **0.2 Raise the ladder drive.** `juce::dsp::LadderFilter`'s constructor
      sets `setDrive(1.2)` and the code never changes it, so every layer runs at
      the same mild saturation regardless of how hard it is played or how much
      resonance is dialled in. Warmth in a subtractive voice lives in the filter
      non-linearity, so this is the lever: raise the resting drive, and let
      resonance and note level push it further.
      *Files:* `Source/SynthVoice.cpp`.
      *Note:* JUCE already compensates level for drive
      (`gain = drive^-2.642 * 0.6103 + 0.3903`), so raising drive does not
      simply make the layer louder, but check the overtone level compensation
      and the preset loudness audit anyway. A correction to the review: drive
      was described as sitting at unity, which was wrong; it sits at 1.2.

- [ ] **0.3 Decorrelate the tape wobble.** In `TapeMemory::process` the wow and
      flutter `motion` is computed outside the channel loop, so L and R waver
      together and the tape sits centred. Give each channel its own wow,
      second-wow and flutter phase (offset, not independent rates).
      *Files:* `Source/TapeMemory.h`.
      *Done when:* a frozen mono drone with WOBBLE up reads as wide rather than
      centred.

- [ ] **0.4 Keep the bank playable, do not re-voice it.** The presets will sound
      different after 0.1 and that is expected. Fix only a preset that becomes
      silent, deafening or obviously broken, so the bank stays usable as a test
      bed. Proper re-voicing happens once, in phase 5.
      *Files:* `Source/PresetManager.cpp`, `Tests/Main.cpp`.

- [ ] **0.5 Reorder the columns to match the printed flow.** The footer says
      `OSC + TEXTURE → FILTER → AMP → …`, but the columns run
      osc → env → filter → texture. TEXTURE is a source and belongs beside OSC;
      ENV, which edits both envelopes behind the AMP/FILT switch, belongs after
      FILTER. Target order: voice, osc, texture, filter, env, mix, motion,
      wander, effects.
      *Files:* `Source/PluginEditor.cpp` (the `Column` enum and `columnWidths`).
      *Note:* the panel divider and the column rules derive from `columnX`, so
      check both rows and the A/B divider after the move. The AMP/FILT switch
      sits above the envelope sliders and has to travel with the ENV column.
      *Done when:* reading the panel left to right matches the footer flow text,
      and the layout still reflows at 75% and 200% window width.

- [ ] **0.6 Move FERMENT out of EFFECTS.** It is per-voice and pre-drive, so
      grouping it with DRIVE and the tape teaches the wrong mental model. It
      belongs nearer the voice.
      *Files:* `Source/PluginEditor.cpp`, and `flowStagesFor()` in
      `Source/Hints.h` if the stage it lights changes.
      *Note:* FERMENT and FERMENT TIME travel together. Where they land decides
      what is left in the effects column, which is where MASTER (1.1) goes, so
      settle this before 1.1.

- [ ] **0.7 Give MIX the weight of a hub.** It is the thinnest column (100 px)
      and sits mid-board, although the A/B crossfade is the central idea of the
      instrument. Widen it or mark it so it reads as the hub, not a passing
      stage.
      *Files:* `Source/PluginEditor.cpp`.
      *Note:* widening MIX takes width from its neighbours or from the 1442 px
      design width. If the design width changes, check the saved "editorWidth"
      path and the 75%–200% resize limits still behave. Phase 2.1 adds a MIX
      MODE switch to this column, so leave room for it now.

## Phase 1 — Controls a player reaches for and does not find

- [ ] **1.1 MASTER output level.** DRIVE is currently the only gain stage and it
      changes tone, while tape MIX adds level on top, so presets cannot be
      loudness-matched and the instrument cannot be trimmed. Add one knob after
      the tape, saved with the preset.
      *Files:* `Source/Parameters.cpp`, `Source/PluginProcessor.cpp`,
      `Source/PluginEditor.cpp`, `Source/Hints.h`.
      *Placement:* output end of the effects column, below TAPE MEMORY.
      *Then:* pass over the bank and match perceived loudness.

- [ ] **1.2 Mod wheel and pitch bend range.** `SynthVoice::controllerMoved` is
      empty, so the wheel does nothing, and pitch bend is hard-wired to
      ±2 semitones (`pitchBendRangeSemitones`). Wheel goes to **MIX DEPTH**, and
      the bend range becomes a parameter.
      *Files:* `Source/SynthVoice.cpp`, `Source/Parameters.cpp`.
      *Note:* smooth the wheel per block; do not let it jump on note start.
      *Design:* the wheel interpolates from the patch's own DEPTH up toward full
      depth, rather than scaling it. At wheel zero a patch sounds exactly as
      saved, so DEPTH 0 still means no movement at rest; pushing the wheel opens
      movement on any patch, including a still one. Scaling DEPTH instead would
      leave the wheel dead on every still preset, which is exactly the patch a
      player most wants to animate. Print the destination on the panel or in the
      hint.

- [ ] **1.3 Poly glide.** GLIDE currently applies in MONO only, although
      `Layer::glideOffsetSemitones` and `glideSamplesLeft` already run per layer
      per voice. Let a poly note glide from the note it replaced.
      *Files:* `Source/SynthVoice.cpp`.
      *Note:* decide the source note for a voice with no predecessor (no glide
      is the safe answer).

- [ ] **1.4 More voices, and unison.** `dusty::numVoices` is 8; a long-release
      pad through the tape runs out. Raise it to **12**, then give MONO a
      voices-per-note count with a detune so leads can be thick.
      *Files:* `Source/Parameters.h`, `Source/SynthVoice.cpp`,
      `Source/PluginEditor.cpp` (VOICE column), header text ("8 VOICE").
      *Done when:* CPU with the worst case (a 5 s release pad, full texture,
      WANDER and tape) is measured and written down here. Only argue for 16 if
      12 demonstrably runs out of voices in normal playing.

## Phase 2 — Broader possibilities, still no mod matrix

Each of these gives an existing element another meaning rather than adding a
routing path.

- [ ] **2.1 MIX MODE: blend / ring / FM.** Two full layers can only crossfade or
      hard-sync today. Add a mode where the fader's far end changes, so the
      fader keeps meaning one thing ("how much interaction") and the existing
      LFO-on-mix destination gains a new behaviour for free. RING is a multiply
      in `renderChunk`; FM is A phase-modulating B.
      *Files:* `Source/SynthVoice.cpp`, `Source/MixModulation.h` (meaning of the
      mix curve), `Source/Parameters.cpp`, `Source/PluginEditor.cpp`.
      *Design note:* settle what MIX 0 and MIX 1 mean in each mode before
      coding, and keep DEPTH 0 meaning no movement of any kind.

- [ ] **2.2 SUB per layer.** `OvertoneGenerator` only covers harmonics 2–7, so
      the texture section is top-heavy and there is no sub anywhere. A sub
      octave is the highest warmth-per-control ratio in this format and makes
      the section symmetric.
      *Files:* `Source/SynthVoice.h`, `Source/SynthVoice.cpp`,
      `Source/Parameters.cpp`, `Source/PluginEditor.cpp` (TEXTURE column).
      *Note:* pre-filter, and mind the level compensation and the 40 Hz region.

- [ ] **2.3 SWAY: the LFO to pan.** TIDE and PITCH each follow the pattern "one
      destination, one depth, inverted between A and B". SWAY follows it exactly
      and, with SPREAD, turns a static stereo image into a moving one.
      *Files:* `Source/MixModulation.h`, `Source/SynthVoice.cpp`,
      `Source/Parameters.cpp`, `Source/PluginEditor.cpp` (motion column, beside
      TIDE and PITCH).
      *Note:* gate it with the same depth gate as TIDE.

- [x] **2.4 DRIVE and TAPE order: resolved, no change.** DRIVE stays before the
      tape, so what goes onto the tape is already driven and the tape's own
      ageing is the last thing in the chain. The consequence accepted here is
      that the tape cannot be driven on its own; its `tanh` squash, which rises
      with AGE, is the only saturation on the loop. The footer flow text is
      already correct.

## Phase 3 — Player workflow

- [ ] **3.1 A/B compare and a constrained DICE.** For an instrument whose thesis
      is unpredictable, evolving movement, a randomizer that shuffles only the
      texture and motion sections (leaving the filter and envelopes alone) is
      the one feature that opens the engine to players who do not sound-design.
      Pair it with an A/B compare so a shuffle is never destructive.
      *Files:* `Source/PluginEditor.cpp`, `Source/PresetManager.cpp`.
      *Note:* randomize within musical bounds, not the full parameter range. The
      set of parameters it is allowed to touch has to include whatever phases 1,
      2 and 4 added, so this stays late on purpose.

## Phase 4 — The ambitious one

- [ ] **4.1 Partial faders instead of COUNT.** Replace AMOUNT's companions
      BRIGHT, BALANCE and COUNT with six level faders, one per partial. Fewer
      concepts, far more spectra, drawbars inside a subtractive synth, and a
      panel element nobody else has.
      *Files:* `Source/SynthVoice.cpp` (`OvertoneGenerator`),
      `Source/Parameters.cpp`, `Source/PluginEditor.cpp`,
      `Source/PresetManager.cpp`.
      *Risk:* breaks the texture section of every preset. Accepted: no migration
      is written, and the bank is rebuilt in phase 5. Keep AMOUNT as the single
      "how much texture" control above the faders.

## Phase 5 — A new factory bank

The engine it describes does not exist until phases 0–4 land, so this is last.

- [ ] **5.1 Rebuild the factory bank.** Write a fresh set of presets against the
      finished engine rather than repairing the old ones. Keep the principle
      that earned the current bank its shape: every preset is playable as it is,
      each one shows one feature of the engine clearly, and they are grouped by
      the part they play in a track. The new engine adds features that want
      their own presets: MIX MODE ring and FM, SUB, SWAY, unison, and the
      partial faders.
      *Files:* `Source/PresetManager.cpp`, `Tests/Main.cpp`, the preset table in
      `README.md`.

- [ ] **5.2 Update the documentation.** `README.md` and `claude.md` both describe
      the current engine in detail, including the signal chain, the modulation
      summary and the preset table. Bring them in line once the engine settles,
      and refresh `ui-preview.png` (it already predates WANDER and the AMP/FILT
      switch).
