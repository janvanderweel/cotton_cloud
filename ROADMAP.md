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

- [x] **0.1 Analog-style envelopes.** `Layer::adsr` and `Layer::filterAdsr` were
      `juce::ADSR`, whose segments are linear; a linear decay and release is the
      main reason a warm patch still reads as digital. Replaced by
      `AnalogEnvelope` in `Source/SynthVoice.h`: one-poles heading for a target
      past the end of each stage, keeping the part of the juce::ADSR interface
      the voice used so no call site changed.
      *Files:* `Source/SynthVoice.h`, `Source/PluginEditor.cpp`,
      `Tests/Main.cpp`.
      *Risk:* alters the feel of every preset. Accepted as a breaking change; the
      bank is rebuilt in phase 5.
      *Measured:* a 2 s release falls to 0.12 at a quarter of the way through
      and 0.014 at half (a straight line would read 0.75 and 0.5), successive
      halvings take 7812 and 7809 samples, and it finishes in 2.0006 s so the
      reported tail still holds. A note let go a tenth into a 2 s attack fades
      in 1.59 s rather than 2.

- [x] **0.2 Resonance drives the ladder.** `juce::dsp::LadderFilter` rests at 1.2
      and the code never moved it, so the filter behaved the same however it was
      played. Resonance now pushes the drive to 2.6.
      *Files:* `Source/SynthVoice.cpp`.
      *Decision, against what this item first said:* the resting drive stays at
      JUCE's 1.2. Most of the overtone stack passes through this filter, so
      saturating it at rest muddies the texture engine. Measured on the wander
      texture test, a resting drive of 1.6 cut the wander's effect on brightness
      by about a third (1.12 to 1.07) and added a level-dependent movement
      nothing asked for (1.016 to 1.022); at 1.2 both figures match the old
      engine exactly. Velocity stays out of it, because VEL FILTER is the
      player's own velocity-to-filter control and a second hidden velocity path
      would make the response harder to predict.
      *Also a correction to the review:* drive was described as sitting at
      unity, which was wrong; JUCE's constructor sets it to 1.2.

- [x] **0.3 Decorrelate the tape wobble.** In `TapeMemory::process` the wow and
      flutter displacement was computed outside the channel loop, so L and R
      wavered together and the tape sat centred. Each channel now has its own
      offset into the wow, second wow and flutter, deliberately not half a cycle
      so the channels do not simply mirror.
      *Files:* `Source/TapeMemory.h`, `Tests/Main.cpp`.
      *Measured:* with a mono signal in, the side-to-mid ratio of the returning
      loop is 0 at WOBBLE 0 and 0.32 at 0.8.

- [x] **0.4 Keep the bank playable, do not re-voice it.** The presets sound
      different after 0.1 and that is expected. All 31 stay inside the audit
      limits (rms -36..-6 dB, peak < 3 dB): the loudest is FROZEN DRONE at
      -9.5 dB rms and the quietest VOWEL DRIFT at -23.4 dB, with WAH GUITAR's
      -1.4 dB the highest peak. Nothing went silent or loud enough to need a
      repair, so none was made. Proper re-voicing happens once, in phase 5.
      *Incidental fix:* PLUCK SWEEP's ATTACK/ATTACK_B and ACID LINE's
      FILTER_ATK/FILTER_ATK_B were 0.005 s against a 0.01 s parameter floor, so
      they were clamped on load and the debug jassert in `PresetManager` fired
      76 times a run, which would have hidden a real mistake. Raised to the
      floor they were already getting. This predates the branch.

- [x] **0.5 Reorder the columns to match the printed flow.** The footer says
      `OSC + TEXTURE → FILTER → AMP → …`, but the columns ran
      osc → env → filter → texture. They now read voice, osc, texture, filter,
      env, mix, motion, wander, effects.
      *Files:* `Source/PluginEditor.cpp` (the `Column` enum and `columnWidths`).
      *Found while doing it:* the enum and the widths never leave `resized()`
      and every position derives from `columnX` through `content()`, so
      reordering the two lists in tandem carried the inter-column rules, the A/B
      divider and the two-row panel with it. A future reorder is just as cheap;
      do not hand-place anything that could derive from a column index.

- [x] **0.6 Move FERMENT out of EFFECTS.** Done, then revised after looking at it.

      *First attempt:* FERMENT moved into the mix column, on the grounds that it
      acts on the voice the fader has just blended. On the panel it read as
      orphaned, and the tell was the void it left under itself.

      *Revised, and this is what shipped:* FERMENT is back at the output end,
      and what changed instead is the captions. That column now carries three,
      stacked in signal order down its length: FERMENT, then OUTPUT (drive),
      then TAPE MEMORY, with FREEZE at the foot. The column's vertical axis is
      the post-mix signal path, and it is full rather than half-empty.

      *What the original complaint got wrong:* the problem was never the
      position. FERMENT, DRIVE and TAPE are all post-mix stages, and FERMENT
      being per-voice rather than global matters for behaviour but not enough to
      earn its own column position. What misled was the single "EFFECTS"
      heading lumping a per-note ageing effect together with a global
      soft-clip. Splitting the heading fixed it without moving anything.

      *Also considered and rejected:* the filter section. FERMENT's loudest
      action is darkening, so it feels like a filter, but the filter columns are
      per-layer and occupy two rows. A single post-mix stage has no row to live
      in there, so the panel cannot say that without lying about where it sits.

      *Files:* `Source/PluginEditor.cpp`, `Source/PluginEditor.h`
      (`groupCaptionRects` is now 9 long).

- [x] **0.7 Give MIX the weight of a hub: closed as a misdiagnosis.** MIX was
      widened from 100 to 164 and then put back, because the widening bought
      nothing once FERMENT left the column again: the MIX MODE switch of 2.1
      belongs over the fader block rather than the whole column, so it gets
      100 px either way. Looking at the rendered panel, MIX is the only column
      with two full-height tracks, so it already reads as a hub on height
      rather than on width. The design width stays 1442.
      *Standing note for 2.1:* three short labels fit across 100 px at about
      33 px each. Longer ones will want the fader and the depth bar themselves
      widened, which costs 40-50 px of window and touches visuals the user
      tuned, so price it then rather than reserving space now.

## Phase 1 — Controls a player reaches for and does not find

- [x] **1.1 MASTER output level.** DRIVE was the only gain stage and it changes
      tone, while tape MIX adds level on top, so presets could not be
      loudness-matched and the instrument could not be trimmed. MASTER is now
      the last thing in the chain, after the tape, smoothed, and saved with the
      preset so a loudness match travels with the patch.
      *Placement:* the header, beside PRESETS. It is a trim on everything the
      instrument makes rather than part of the voice, and the output column has
      no room for it (measured: about 518 px of content against 464 available).
      *Range:* symmetric, 12 dB either way, so unity sits centre-track and a
      glance says whether a preset is trimmed up or down. An asymmetric
      -24..+12 was tried first and put unity at two thirds of the track. The
      bank spans about 14 dB quietest to loudest, so 12 either way is enough.
      *Implementation note:* it is a `ModKnob`, so the attachment, the hint,
      MIDI learn and the footer highlighting came for free; a horizontal slider
      like GLIDE. The footer flow line gained a MASTER stage.
      *Test coverage, and its limit:* the parameter exists, spans its range,
      rests at unity and survives a preset round trip. `applyMaster` itself is
      not unit-tested, because `PluginProcessor.cpp` is not in the test target
      (it references the editor). If that stage ever needs real coverage, the
      way in is to split the output stages out of the processor rather than to
      add the editor to the test target.
      *Still to do:* pass over the bank and match perceived loudness. Left for
      phase 5, since the bank is rebuilt there anyway.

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

- [x] **1.3 Poly glide: closed, it already worked.** `SynthVoice::startNote`
      calls `startGlide` from the shared `GlideContext::lastFrequency`
      whatever the voice mode, so a poly note has always glided from the note
      played before it. Measured: with GLIDE at 0.4 s, a note after A3 starts at
      240 Hz where A4 alone would be 440. A test now records that, so it cannot
      quietly regress.

      The review was wrong to call glide mono-only, and so was this item.
      README was right: it says "Glide slides from the previous note" without
      restricting that to mono.

      *The real design question, looked at and left alone:* the glide source is
      one shared last-frequency, not one per voice. In a chord, each note
      therefore glides from the previous note of that chord rather than from
      what its own voice played before. Moving the memory into the voice would
      clean up chords but make melodies worse: with 12 voices each note lands on
      a different one, so it would glide from whatever that voice played several
      notes ago. Shared gives intuitive melodic glide and odd chords; per-voice
      gives clean chords and stale melodic glide. For an instrument that aims to
      be predictable, melodic glide matters more, and glide with a chord is rare
      (only ACID LINE and MINI LEAD use glide, and both are mono). Revisit only
      if someone complains about chords swooping.

- [x] **1.4a Twelve voices.** `dusty::numVoices` was 8, and a pad with a long
      release heard through the tape ran out. Now 12, with the header label
      derived from the constant rather than spelled "8 VOICE" in two places.
      *Measured, as this item required before accepting the number:* twelve
      voices all held, every layer at full texture, noise, resonance, a filter
      envelope, WANDER on everything and FERMENT on, renders 4 s of audio in
      0.211 s in a Release build. That is **18.9x realtime**, about 5% of one
      core. A Debug build reaches 2.0x, which is why the test's assertion is
      only "keeps up" and the log carries the real figure.
      *On 16:* affordable at this cost (it would be about 14x), but this item
      said to argue for it only if 12 demonstrably runs out in normal playing,
      and it has not. Revisit if it does.

- [x] **1.4b THICK: unison inside the oscillator, not the voice allocator.**
      Each layer's oscillator now runs detuned copies either side of it, faded
      in by a THICK knob per layer. Off at zero, where a layer is sample-for-
      sample what it was before.

      *Why not the classic version this item described.* There are two families.
      Voice-stacking unison assigns N physical voices to one note, so polyphony
      drops to total/N: Jupiter-8, Prophet-5, Prophet-6, Rev2, where the
      selectable unison count is also the only reason note-priority settings
      exist. Oscillator-level unison puts the copies inside one oscillator and
      leaves polyphony alone: the JP-8000 Supersaw is seven saws, a centre one
      plus six detuned, and Serum, Vital and Pigments all work this way.

      The second suits this instrument far better. It touches no voice
      allocation, so `heldNotes`, `findKeyDownVoice` and glide grouping are
      untouched, which was this item's whole structural difficulty. It stays
      polyphonic, and Cotton Cloud is a pad instrument before it is a lead one,
      so mono-only unison would have served the minority of its presets. And it
      fits: a layer already owns one oscillator plus a phase-locked overtone
      stack, so copies are a local change.

      *How it behaves.* One copy each side, so three oscillators per layer, and
      the centre pitch stays true. THICK rises as the square of the knob, which
      puts the resolution at the low end where the beating is slow enough to
      hear as movement rather than as a wash; full travel is 25 cents out. The
      copies start spread around the cycle so the attack is not comb-filtered,
      at fixed offsets rather than random ones, because a predictable attack is
      worth more here than an unpredictable one. The sum is divided by the root
      of the copy count, which holds the level.

      *A hard-synced layer ignores THICK.* Sync resets layer B's phase from
      layer A every cycle, which would drag the copies back into step and leave
      only a level change. A test pins that: with sync on, THICK at 0 and at 1
      render identically.

      *Cost:* the worst-case benchmark with THICK on every layer runs at 18.1x
      realtime against 19.3x without, so about 6%.

      *A latent bug it uncovered.* `envelopeStage()`, `formatKnobValue()` and
      `isShown()` all tested `kind >= kFilterEnvFirst`, meaning "anything from
      16 up is a filter-envelope slider". THICK is the first knob ever appended
      after that block, so it was hidden behind the AMP/FILT switch and read its
      value as a cutoff. The tests are now bounded at both ends
      (`isFilterEnvKind`). Any knob appended after 19 would have hit this.

      *Not done, and deliberately:* no stereo spread of the copies. It would
      overlap with per-layer PAN and with SWAY (2.3), and it is one control too
      many for what it adds.

## Phase 2 — Broader possibilities, still no mod matrix

Each of these gives an existing element another meaning rather than adding a
routing path.

- [x] **2.1 MIX MODE, ring half done.** BLEND is the crossfade it always was,
      A alone to B alone. RING runs from A alone to the two layers multiplied.
      The fader keeps one meaning in both, so the LFO on the mix gained a new
      behaviour without a new control. In RING layer B is never heard alone; it
      is only ever a modulator, which was the accepted trade.
      *What it needed structurally:* layer A's finished signal kept while B is
      mixed, which the per-layer accumulation did not hold. `masterSignal`
      stores it, after the envelope but before pan and blend. One mono copy
      suffices, since a layer's channels carry the same signal until pan.
      *Level:* `ringMakeUp` was tuned by measurement, not guessed. At 2.6 the
      ring came out 1.35x louder than the blend; at 1.9 the two sit within 1%.
      A test holds them within 3 dB so switching mode is not a jump.
      *Measured:* two sines a fifth apart. Blended, B's pitch is at 0.156 with
      no difference tone (0.0005). Ringed, B's pitch largely goes (0.011) and a
      difference tone appears at 0.065. The fader's near end is
      sample-identical in both modes.
      *Two UI bugs the render caught and the tests did not:* the switch
      overlapped the DEPTH label, still pinned to the row the switch now uses,
      and the first mode was labelled MIX, duplicating the column caption. With
      two modes each segment is 50 px, so BLEND fits.

- [x] **2.1b FM, on a sine carrier that the panel admits to.** In FM, layer B
      is a sine whose phase layer A pushes about. A sine has no discontinuity,
      so the PolyBLEP question that held this up does not arise; offsetting the
      phase of a saw or a pulse would have placed the BLEP correction against
      the unmodulated phase and broken the anti-aliasing exactly where FM makes
      the most high harmonics.
      *The honesty problem, and the answer.* A sine carrier means layer B's
      waveform selector is not in charge. Rather than hide that, the selector
      fades in FM mode, reusing the gesture the MOVES switches already use when
      WANDER is at zero: this control is doing nothing, and here is the visible
      reason. A hidden sine behind the selected waveform was considered and
      rejected, because the panel would then be showing a waveform nobody
      hears.
      *No depth control, on purpose.* The modulator is layer A taken after its
      own filter and envelope, the same point RING uses, so A's CUTOFF sets how
      bright the FM gets and A's envelope makes the FM depth follow it. That is
      both the brightness control FM needs and a safety valve on aliasing, and
      it is one knob that did not have to be added.
      *Measured:* two layers on A3, so carrier and modulator are both 220 Hz.
      The third harmonic sits at 0.005 blended and 0.072 with FM. A second test
      pins that layer B renders identically whether its selector says sine or
      saw, which is the engine half of the dimming.
      *Labels:* three segments share the mix column's 100 px, about 33 px each,
      so the first mode is "A/B" rather than "BLEND", which no longer fits, and
      rather than "MIX", which would repeat the column's own caption.

- [x] **2.2 SUB per layer.** A sine an octave below each layer, before the
      filter like everything else in the layer, so the cutoff and the envelope
      shape it the same way. Always a sine whatever the layer's waveform: it is
      weight underneath, not harmonics of its own. It took the free fourth cell
      in TEXTURE's second row, so no layout change was needed.
      *Measured:* on an A3, a plain sine has 0.001 at 110 Hz against 0.246 at
      its fundamental; full SUB puts 0.204 there.
      *Known and accepted:* SUB sits outside the layer's level compensation, so
      turning it up makes the layer louder rather than rebalancing it. That is
      what a sub should do, and MASTER trims the result, but a bass patch at
      full SUB wants watching.

- [x] **2.3 SWAY: the LFO to pan.** Follows the TIDE and TIDE_PITCH pattern
      exactly: one destination, one depth, inverted between A and B, with its
      own amount so it works at TIDE zero. With SPREAD up each voice reads the
      LFO from its own point in the cycle, so a chord smears across the image
      rather than swinging as one block. It took the free fourth cell in
      MOTION's second row, beside RND, TIDE and PITCH.
      *Testable by design:* the calculation is a pure function in
      `MixModulation.h` (`swayedPan`), so the tests cover that the layers stay
      symmetrical, that no motion leaves a layer where PAN put it, and that a
      layer already panned hard stops at the edge rather than folding back.

- [x] **2.4 DRIVE and TAPE order: resolved, no change.** DRIVE stays before the
      tape, so what goes onto the tape is already driven and the tape's own
      ageing is the last thing in the chain. The consequence accepted here is
      that the tape cannot be driven on its own; its `tanh` squash, which rises
      with AGE, is the only saturation on the loop. The footer flow text is
      already correct.

## Phase 3 — Player workflow

- [x] **3.1 COMPARE and the constrained DICE.** Both in `PresetManager`, which
      keeps them inside the test target; `PluginProcessor.cpp` is excluded from
      it because it references the editor.

      **COMPARE** flips between what you have now and the preset as it was
      saved, swapping rather than restoring so neither side is lost. The held
      state is taken when a preset loads, not when the button is first pressed,
      so what you compare against is always the preset as saved, and loading a
      different preset never lets a comparison reach back to an older one.

      **DICE** moves texture and motion towards a random, musically bounded
      target and holds the previous settings first, so COMPARE undoes a roll.
      The amount is how far it travels: 0 changes nothing, 1 goes the whole way.
      Measured, a tenth moves two sample parameters 0.049 and full moves them
      0.471. A switch cannot move half way, so the amount is its chance of
      changing at all.

      *What it touches:* THICK, the overtone stack, NOISE and SUB per layer;
      DEPTH, SHAPE, SPREAD, RND, TIDE, PITCH, SWAY, WANDER, WANDER TIME, the
      rate knobs and the three MOVES switches.
      *What it leaves, and why each:* the filter and envelopes, because they
      are the patch's identity and shuffling them gives a different sound rather
      than a variation of yours; waveforms and tuning, because pitch
      relationships are compositional; MIX and MIX MODE, because RING and FM are
      a different instrument; the tape and FERMENT, because they are the most
      destructive, and they can be let in later if the dice proves too timid.
      A test asserts all 28 of those stay put across a full-strength roll, and
      another asserts the bounds hold over 50 consecutive rolls.

      *The bug this found:* `applyValues()` is a whole-state apply that sends
      anything unlisted back to its default, which is right for loading a preset
      and wrong for a partial change. The first dice reset the filter and the
      envelopes to INIT. `applySomeValues()` now writes only what it is given,
      and the "nothing else moved" test is what caught it.

      *The amount is not a parameter.* It is a tool setting rather than part of
      the sound, so it has no business in a preset or in automation; it lives in
      the editor state beside the window width.

## Phase 4 — The ambitious one

- [x] **4.1 Partial faders, with BRIGHT kept as a tilt.** BALANCE and COUNT are
      gone: odd/even balance and "how many sound" are both just fader shapes,
      which the faders now say directly. BRIGHT stayed, as a tilt applied over
      whatever shape the faders set, so one knob still sweeps the whole stack.
      That was the user's call and the right one: BRIGHT and BALANCE were
      *gestures*, and six faders alone would have traded speed for reach.

      *The hierarchy, which was the user's idea.* The column now has two tiers.
      The top row holds the plain amounts, ordered by where they sit against the
      fundamental: SUB below it, THICK at it, NOISE across everything. Below
      them, under an OVERTONES sub-caption of its own, the stack: AMOUNT as its
      master and BRIGHT as its tilt, then a hairline, then the six faders. At
      AMOUNT zero the faders fade, the same 0.45 the MOVES switches use when
      WANDER is at zero.
      *Labelled 1 to 6*, not by harmonic number, at the user's preference.

      *Two traps this hit.* The faders reuse kinds 8 and 9, the old BALANCE and
      COUNT slots, with the other four appended, hidden behind `kPartialKind()`.
      And `dimmedProperty` could not carry the fade, because it already means
      "the layer you are not working on"; `setAlpha` is what the MOVES switches
      use and what this uses now. The fade also has to be initialised at
      construction, not only on change, or a patch that loads with AMOUNT at
      zero shows crisp faders.

      *Breakage, as accepted:* OVERTONE_BALANCE and OVERTONE_COUNT are removed
      outright, from the parameter layout, the factory table, the shuffle table
      and the tests. No migration. The bank is re-voiced in phase 5; for now the
      presets all sound, and the audit still passes (-23.9 to -9.x dB rms, worst
      peak -2.0 dB).

## Phase 5 — A new factory bank

The engine it describes does not exist until phases 0–4 land, so this is last.

- [x] **5.1 Rebuild the factory bank: a first pass.** 37 presets, INIT plus six
      in each of the six groups, written against the finished engine rather
      than repaired from the old ones.
      *New presets for the new features:* WIDE SWAY and THICK HAZE (pads),
      RING BELL, FM BASS, METAL PULSE and BELL MIST (the two new mix modes),
      BEND LEAD, and re-voiced TONEWHEEL and GLASS BELL, which now use the
      partial faders as drawbars and as odd-harmonics-only rather than the
      BALANCE and COUNT knobs that no longer exist. COTTON SUB uses SUB.
      *Coverage is asserted, not hoped for:* the feature test now also requires
      a preset for SWAY, THICK, SUB, the MASTER trim, each of the three mix
      modes, the partial faders and a widened bend range. A feature cannot
      quietly end up with nothing to show it off.
      *Loudness:* MASTER is set on eighteen presets, which narrowed the bank's
      rms spread from 13.6 dB to 11.5 dB with the worst peak at -1.0 dB. That
      is the job MASTER was added for in 1.1.
      *The table also stopped using the legacy MIX_RATE index* and sets the
      RATE_* parameters directly. `migrateLegacyRate()` stays for user presets
      and saved projects.
      *Explicitly a first pass.* The user said the presets are not holy, asked
      for a shot at them, and will edit them by hand next. The values are
      reasoned rather than auditioned: they load, they sound, they stay in the
      audit, and each demonstrates what its comment claims, but none has been
      judged by ear.

- [x] **5.2 Update the documentation.** Done early, in phase 1, rather than
      waiting: four user-facing features had landed without the docs following
      (MASTER, the mod wheel and BEND, twelve voices, THICK), which is more
      drift than is comfortable to carry.
      README gained THICK, the exponential envelopes, resonance driving the
      filter, twelve voices, the wheel and bend range, the tape's stereo
      wobble, and MASTER. `claude.md` had drifted much further — it still
      described four waveforms and knew nothing of WANDER, FERMENT, the tape or
      the performance controls — so it was rewritten against the current
      engine. `ui-preview.png` regenerated at the new 1506 px design width.
      *One claim was wrong and is now fixed:* the README said presets written
      before the filter had its own envelope "sound as they did". The migration
      still copies the amp envelope across, but since the segments became
      exponential they do not sound as they did.
      *Still outstanding for phase 5:* the preset table, which phase 5.1
      rewrites along with the bank itself.
