# Cotton Cloud

Cotton Cloud is a compact, MIDI-playable subtractive instrument for warm,
characterful tones and evolving textures. Its focus is hands-on sound shaping,
not an all-purpose synthesis or effects suite.

![Cotton Cloud with the TAPE GHOSTS preset](ui-preview.png)

## Getting started

Cotton Cloud is built from a small set of ideas: two layers, a crossfade
between them, and one LFO that moves things. Routing is fixed, so there are no
menus or patch points to learn. You can start from any preset, or from INIT, and
shape a sound in this order:

1. **Choose a waveform for each layer.** Try a different one on A and B.
2. **Set the filter and envelope.** CUTOFF and RESONANCE set the tone. ATTACK and
   RELEASE set how the note starts and ends.
3. **Blend with MIX.** At the extremes you hear one layer; in the middle you
   hear both.
4. **Add texture.** The overtone and noise controls add warmth and harmonics
   above the oscillator. Start with just the amount.
5. **Add movement.** Turn up the LFO depth so the mix drifts between the layers.
   TIDE makes the filters and brightness move with it. PITCH sweeps layer B.

Leave SHAPE, SPREAD, Random and the rate modes until you want finer control.
The defaults already work.

A few terms:

- **TIDE** moves the two layers' filters and brightness in opposite directions
  as the LFO runs, so one layer opens while the other closes.
- **SPREAD** gives each note in a chord its own point in the LFO cycle, so the
  notes move against each other.
- **SHAPE** bends the LFO from spiky through a sine to square-like.

## Sound engine

The synth combines two independently adjustable layers, A and B. Each layer has
a sine, triangle, saw, square, shark-tooth, wide pulse (1:3), or narrow pulse
(1:4) oscillator, with coarse and fine tuning; an ADSR amplitude envelope; and a
resonant filter with an envelope amount (positive or negative) and key
tracking. Each layer's filter type is chosen separately: low-pass 24 dB (the
default) or 12 dB, band-pass, high-pass or notch. The filter envelope follows the layer's ADSR. Blend the layers with the Mix control.

Each layer also has a texture section that adds harmonics above its oscillator
and a touch of filtered pink noise. Shape the harmonics with controls for
amount, brightness, odd/even balance, and partial count (one to six). The two
layers can use different waveforms, envelopes, filters, and texture settings,
so they can provide complementary parts of a sound.

## Performance and movement

Cotton Cloud responds to MIDI notes and velocity. Separate velocity controls
adjust how strongly velocity affects note level and filter brightness.

The A/B mix can be animated by a shared LFO. Set its depth and choose how its
speed is described with the BEAT / RATIO / TIME switch: BEAT picks a division
from eight bars to a thirty-second note (DIV) and a feel (FEEL: normal, dotted
or triplet); RATIO fits any number of cycles (CYCLES, 1 to 16) into a number of
bars (BARS, 1/2 to 8), for polyrhythms such as 5 cycles over 4 bars that drift
against the grid; TIME is a free rate in Hz that ignores the host tempo. SHAPE bends the wave from spiky (negative) through a sine (zero) to
square-like (positive). A Random control lets the modulation depth and rate
drift for less repetitive movement. SPREAD gives each voice its own point in
the LFO cycle, so the notes of a chord move against each other; at zero all
voices share one LFO. The same LFO drives the optional TIDE control, which
shifts the layers' filter cutoffs and overtone brightness in opposite
directions.

Each layer has a Pan control. The PITCH knob in the modulation row lets the
same LFO sweep layer B's pitch by up to 12 semitones either way, which makes
hard sync sweep.

Layer B can be hard-synced to layer A. Voice mode switches between polyphonic
and monophonic playing, where overlapping notes play legato. Glide slides from
the previous note, and Drive soft-clips the summed output.

### Ferment

Ferment lets each note fall apart as it sounds. A note starts clean and, over
the FERMENT TIME (1 to 30 seconds), its highs fade (down to about 900 Hz), its
level starts to crumble into small dips and, later, short dropouts, and its
pitch begins to waver slowly. FERMENT sets how far it goes; at zero notes stay
fresh. It adds no new tones: the sound only loses things as it ages. Every new note starts clean, so in a held
chord a newly added note sounds fresh next to the older ones. It acts on each
voice, after the A/B mix and before Drive, and the tape records the fermented
sound.

### Tape memory

The last stage of the chain, after Drive, is a tape loop that is always
recording. What you play comes back one loop later and is aged on every pass: it
loses highs, softens and fades, so old passes smear into a cloud instead of
piling up. There are no record or overdub buttons.

- **LOOP** sets the loop length in note lengths of the song tempo (1/8 to 4
  bars). Loops longer than 12 seconds are shortened to fit.
- **AGE** sets how quickly old passes fade and darken.
- **WOBBLE** adds slow pitch drift and flutter, like worn tape.
- **MIX** is how much tape you hear. At zero the tape is off, but it keeps
  listening, so raising MIX brings back what was just played.
- **FREEZE** stops new sound going onto the tape and holds the loop as it is.
  A frozen loop keeps its length when the tempo or LOOP changes. WOBBLE still
  drifts the pitch of a frozen loop, so a held drone keeps wavering; turn it
  down for a perfectly still hold.

The loop is not saved with presets or projects. It is emptied when the plug-in
is prepared to play and whenever you load a preset (after a 15 ms fade-out, so
there is no click), so one preset's echoes never carry into the next.

### Modulation at a glance

Routing is fixed; there is no modulation matrix. This keeps the instrument
compact and its behaviour easy to predict.

- **One LFO, three destinations, each with its own depth.** MIX is the
  crossfade centre and DEPTH its swing. TIDE sets how far the filter cutoffs and
  overtone brightness move. PITCH sets how far layer B's pitch sweeps. All three
  run at once from the same LFO, and any of them can be set to zero.
- **Velocity, two destinations.** One control sets how much velocity affects
  note level, another how much it affects filter brightness.
- **Envelopes.** Each layer has one ADSR that shapes both its amplitude and its
  filter, scaled by the filter envelope amount (positive or negative). This is
  deliberate: a separate filter envelope would add a second set of controls per
  layer. Because the two layers have their own envelopes, one can sweep slowly
  while the other stays short.
- **Not included:** envelope-to-pitch, a modulation matrix, and LFO retrigger.
  The LFO is free-running and never restarts on a note, so textures keep
  moving.

## Presets

The factory bank includes 102 presets (INIT plus 101 in twelve groups), named by feeling and
use: Sunrise (bright, hopeful), Dreamy (soft pads), Tender (intimate keys and
plucks), Steady (the A/B mix stays still; the life comes from envelopes, filters and tape), Voices (choirs and vowels), Drift (slow ambience), Ghosts (eerie and
lo-fi), Nightfall (dark and heavy), Heartbeat (rhythmic motion), Groove (punchy
chords), Ground (basses) and Spotlight (leads). The Heartbeat group is built
around the two layers: tempo-synced crossfades that pan between channels,
hard-sync sweeps driven by the Tide pitch control, and wobbling or gated
timbres that follow the host tempo. About twenty presets use the tape memory,
chosen for slow or sparse sounds; the basses and rhythmic presets leave it off,
and the Dub Lead in Spotlight shows a quarter-note tape echo. Many presets place the layers left and right, so the crossfade also
moves the sound across the stereo field. Save and recall your own presets
from the synth; user presets are stored in the user's application support
folder.

## Building and testing

Cotton Cloud builds with CMake against a JUCE checkout. JUCE is expected in
`/Applications/JUCE`; point `JUCE_DIR` elsewhere on other machines:

    cmake -S NewProject -B build -DJUCE_DIR=/path/to/JUCE
    cmake --build build --target Cotton_Cloud_Standalone

Building the AU or VST3 target copies the plugin into the system plugin
folders. Build and run the unit tests with:

    cmake --build build --target Cotton_Cloud_Tests
    build/Cotton_Cloud_Tests_artefacts/Release/Cotton_Cloud_Tests
