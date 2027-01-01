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
4. **Add texture.** THICK makes a layer sound like several detuned copies of
   itself. The overtone and noise controls add warmth and harmonics above the
   oscillator; start with just the amount.
5. **Add movement.** Turn up the LFO depth so the mix drifts between the layers.
   TIDE makes the filters and brightness move with it. PITCH sweeps layer B.

Leave SHAPE, SPREAD, Random, BEND and the rate modes until you want finer
control. The defaults already work. MASTER, in the header, is the overall
level; leave it alone until you want to match one sound's loudness to
another's.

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
resonant filter with its own ADSR, an envelope amount (positive or negative)
and key tracking. The envelopes are exponential rather than straight lines, so
a decay falls away quickly and then trails, the way an analogue envelope does.
Resonance also drives the filter, so a resonant sweep growls rather than
whistling politely. Each layer's filter type is chosen separately: low-pass
24 dB (the default) or 12 dB, band-pass, high-pass or notch. The AMP / FILT switch
above each layer's envelope picks which of the two envelopes its sliders edit;
a dot on FILT means the filter envelope differs from the amp one. Blend the
layers with the Mix control.

Each layer also has a texture section. THICK adds slightly detuned copies of
the layer's own oscillator, so one note sounds like several playing together;
it is off at zero, and the low end of its travel is where the beating is slow
enough to hear as movement rather than as a wash. A layer hard-synced to the
other ignores THICK, because sync pulls the copies back into step. Above the oscillator
the section adds harmonics and a touch of filtered pink noise. The harmonics
have their own group: AMOUNT is how much of the stack you hear, six faders set
its shape one partial at a time, and BRIGHT tilts that whole shape up or down
the spectrum. With AMOUNT at zero the faders fade, because they are shaping
something nobody hears. The two layers can use different waveforms, envelopes, filters, and
texture settings, so they can provide complementary parts of a sound.

## Performance and movement

Cotton Cloud plays twelve notes at once and responds to velocity, the pitch
wheel and the modulation wheel. Separate velocity controls adjust how strongly
velocity affects note level and filter brightness. BEND sets how far the pitch
wheel bends, from one to twenty-four semitones. The modulation wheel opens the
A/B movement: it runs from wherever the preset set DEPTH up towards full, so a
patch sounds exactly as saved with the wheel down, and the wheel brings
movement to any sound, including a still one. If you map the wheel to a control
of your own with MIDI learn, it stops doing this and does only what you mapped
it to.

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
the previous note in either mode, and Drive soft-clips the summed output.

MASTER, in the header, is the overall level. It is the last thing in the chain,
after the tape, and it is saved with the preset, so it is what you use to make
one sound sit at the same level as another.

### Wander

WANDER is a second, slower modulator, separate from the LFO. It glides between
random targets and never repeats, so a held sound keeps changing. Every note
starts its wander from a place of its own, and layers A and B wander
independently, so the notes of a chord drift apart. It ignores the song tempo.

- **AMOUNT** sets how far it moves. At zero nothing moves, and the switches
  below fade to show they have no effect.
- **TIME** is about how long one move takes, from 2 seconds to a minute (each
  move varies a little, so it never falls on a beat). Turn right for slower.
- **MOVES** picks what it moves, any combination of: **CUTOFF** (up to an
  octave either way), **TEXTURE** (the overtone brightness) and **FILTER ENV**
  (how deep the filter envelope sweeps; it only gets shallower than set, and
  needs an ENV amount above zero).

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
- **WOBBLE** adds slow pitch drift and flutter, like worn tape. The two
  channels waver out of step with each other, so the loop spreads across the
  stereo image instead of drifting as one block.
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
- **WANDER, a second modulator.** Slow and random, one per note and per
  layer, not tied to the tempo. Switches send it to the cutoff, the overtone
  brightness and the filter envelope depth.
- **Velocity, two destinations.** One control sets how much velocity affects
  note level, another how much it affects filter brightness.
- **The modulation wheel, one destination.** It opens the A/B movement, from
  the preset's own DEPTH up towards full.
- **Envelopes.** Each layer has two ADSRs: one for its amplitude and one for
  its filter, scaled by the filter envelope amount (positive or negative). The
  two share one set of sliders behind the AMP / FILT switch, so a note can hold
  while its filter plucks shut, or start at full level and brighten slowly.
  Their segments are exponential rather than straight, so a release falls away
  quickly and then trails, and a note let go during its attack fades faster
  than the release time. A project saved before the filter had an envelope of
  its own loads with the filter envelope copied from the amp one.
- **Not included:** envelope-to-pitch, wander-to-pitch, a modulation matrix,
  and LFO retrigger.
  The LFO is free-running and never restarts on a note, so textures keep
  moving.

## Presets

The factory bank has 37 presets: INIT plus six in each of six groups, sorted
by the part they play in a track. Every preset is built to be played as it is,
and each one shows one feature of the engine clearly.

| Group | Preset | Shows |
|---|---|---|
| PADS | Velvet Nebula | the A/B crossfade and TIDE |
|  | Wool Strings | LP12 strings, SPREAD and WANDER across a chord |
|  | Halo Choir | high-pass filter and noise air |
|  | Vowel Drift | band-pass formants moving with TIDE |
|  | Wide Sway | SWAY walking the layers across the stereo picture |
|  | Thick Haze | THICK on both layers, for one note that sounds like many |
| KEYS & PLUCKS | Warm Keys | velocity response |
|  | Tonewheel | the partial faders used as drawbars |
|  | Glass Bell | odd partials only |
|  | Wood Pluck | band-pass pluck |
|  | Pluck Sweep | the note holds while the filter envelope plucks |
|  | Ring Bell | MIX MODE on RING, where the two layers multiply |
| BASS | Dusty Bass | overtones on a round bass |
|  | Acid Line | mono, glide, a filter envelope that snaps shut |
|  | Wobble Bass | shark-tooth wave, dotted-eighth LFO |
|  | Sync Growl | hard sync swept by TIDE PITCH |
|  | Cotton Sub | SUB for weight under a clean bass |
|  | FM Bass | MIX MODE on FM, layer A shaping layer B |
| LEADS | Mini Lead | drive and glide |
|  | Sync Lead | hard sync |
|  | Reed Lead | pulse widths |
|  | Dream Lead | TIDE PITCH on a soft lead |
|  | Dub Lead | a quarter-note tape echo |
|  | Bend Lead | a twelve-semitone pitch bend range |
| PULSE | Triplet Rain | triplet feel |
|  | Breathing Gate | a square-ish SHAPE as a gate |
|  | Sync Sweep | a tempo-synced sync sweep |
|  | Wah Guitar | velocity to the filter |
|  | Five Over Four | RATIO: five crossfades per bar against four beats |
|  | Metal Pulse | RING with a rhythmic crossfade |
| ATMOSPHERE | Tape Ghosts | FERMENT and tape |
|  | Attic Dust | free-Hz rate (TIME), notch filter |
|  | Weightless | RATIO rate, tape, a slow WANDER on cutoff and texture |
|  | Static Rain | a negative filter envelope |
|  | Frozen Drone | made for FREEZE: play a chord, freeze it, play over it |
|  | Bell Mist | FM aged through the tape |

The tape is used where it is part of the sound (pads, atmospheres, the Dub
Lead) and left off the basses and rhythmic presets. WANDER works the same way:
most pads and atmospheres and the Dream Lead wander a little, the basses,
plucks and rhythmic presets stay still. No preset loads frozen, because the
loop is emptied on every preset change. MASTER is set on many of them, which is
what keeps one preset from jumping out against the next.

Between them the presets use every waveform, every filter type, all three LFO
rate modes, all three mix modes, and each of the engine's movers. A test checks
that, so a feature cannot quietly end up with nothing to show it off.

Save and recall your own presets from the synth; user presets are stored in the
user's application support folder.

## Building and testing

Cotton Cloud builds with CMake against a JUCE checkout. JUCE is expected in
`/Applications/JUCE`; point `JUCE_DIR` elsewhere on other machines:

    cmake -S NewProject -B build -DJUCE_DIR=/path/to/JUCE
    cmake --build build --target Cotton_Cloud_Standalone

Building the AU or VST3 target copies the plugin into the system plugin
folders. Build and run the unit tests with:

    cmake --build build --target Cotton_Cloud_Tests
    build/Cotton_Cloud_Tests_artefacts/Release/Cotton_Cloud_Tests
