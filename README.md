# Cotton Cloud

Cotton Cloud is a compact, MIDI-playable subtractive instrument for warm,
characterful tones and evolving textures. Its focus is hands-on sound shaping,
not an all-purpose synthesis or effects suite.

![Cotton Cloud with the TWIN MOONS preset](ui-preview.png)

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

## Presets

The factory bank includes 89 presets (INIT plus 88 in eleven groups), named by feeling and
use: Sunrise (bright, hopeful), Dreamy (soft pads), Tender (intimate keys and
plucks), Voices (choirs and vowels), Drift (slow ambience), Ghosts (eerie and
lo-fi), Nightfall (dark and heavy), Heartbeat (rhythmic motion), Groove (punchy
chords), Ground (basses) and Spotlight (leads). The Heartbeat group is built
around the two layers: tempo-synced crossfades that pan between channels,
hard-sync sweeps driven by the Tide pitch control, and wobbling or gated
timbres that follow the host tempo. Many presets place the layers left and right, so the crossfade also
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
