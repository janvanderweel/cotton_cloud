/*
  ==============================================================================

    Parameters.h

    The parameter layout and the engine limits that other code derives its
    ranges from.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

namespace dusty {

/** Longest attack, decay or release the parameters allow. The processor
    reports it as the tail length. */
inline constexpr float maxEnvelopeSeconds = 5.0f;

/** How many notes can sound at once. Raised from 8 in January 2026: a pad
    with a long release, heard through the tape, ran out. See ROADMAP.md 1.4
    for the cost measurement. */
inline constexpr int numVoices = 12;

/** Largest swing of layer B's pitch that TIDE can apply, in semitones. */
inline constexpr float maxTidePitchSemitones = 12.0f;

/** Shortest and longest time a note takes to ferment. */
inline constexpr float minFermentSeconds = 1.0f;
inline constexpr float maxFermentSeconds = 30.0f;
inline constexpr float defaultFermentSeconds = 8.0f;

/** Longest glide time. */
inline constexpr float maxGlideSeconds = 2.0f;

/** How far the output trim reaches, in decibels. Symmetric, so unity sits in
    the middle of the track and a glance says whether a preset is trimmed up or
    down. The factory bank spans about 14 dB between its quietest and loudest
    preset, so 12 either way is enough to match them with room to spare. */
inline constexpr float minMasterDecibels = -12.0f;
inline constexpr float maxMasterDecibels = 12.0f;

/** What the far end of the A/B fader means.

    BLEND is the crossfade the instrument has always had: the fader runs from
    layer A alone to layer B alone. RING runs from layer A alone to the two
    layers multiplied together, which is where the inharmonic, bell-like and
    clangorous sounds live. The fader keeps one meaning either way, "how much
    of the other layer's influence", so the LFO on the mix gains a new
    behaviour without a new control.

    The consequence of RING, accepted deliberately: layer B is never heard on
    its own there. It is only ever a modulator. New modes go on the end. */
enum MixMode : int { mixModeBlend = 0, mixModeRing, mixModeFm, numMixModes };

/** Short on purpose: three segments share the 100 px of the mix column, so
    about 33 px each. "A/B" rather than "MIX" so it does not simply repeat the
    column's own caption. */
inline juce::StringArray mixModeLabels() { return {"A/B", "RING", "FM"}; }

/** How much the ring product is lifted to sit at a comparable level to the
    blend. Two signals multiplied land far quieter than either alone. */
inline constexpr float ringMakeUp = 1.9f;

/** How far layer A can push layer B's phase in FM, in cycles. There is no
    separate depth control: the modulator is layer A after its own filter and
    envelope, so A's CUTOFF sets how bright the FM gets and A's envelope makes
    the FM depth follow it. */
inline constexpr float maxFmIndex = 0.5f;

/** THICK runs this many detuned copies either side of a layer's oscillator,
    so the layer sounds as numThickCopies * 2 + 1 oscillators in total. One
    copy each side keeps the centre pitch true and is enough for warmth; the
    JP-8000's Supersaw used three each side. */
inline constexpr int numThickCopies = 1;

/** How far the outermost copy sits from the centre pitch at full THICK, in
    cents. */
inline constexpr float maxThickCents = 25.0f;

/** How far the pitch wheel can be set to bend, in semitones either way. Two
    is what most players expect, so it stays the default. */
inline constexpr int maxBendRangeSemitones = 24;
inline constexpr int defaultBendRangeSemitones = 2;

/** Oscillator shape names, in parameter order (see
    DustyOscillator::Waveform). New shapes go at the end so saved projects
    and presets keep their sound. */
inline juce::StringArray waveformLabels() {
  return {"SINE",       "TRIANGLE",   "SAW",          "SQUARE",
          "SHARK-TOOTH", "WIDE PULSE", "NARROW PULSE"};
}

/** Filter types, in parameter order. New types go at the end so saved
    projects and presets keep their sound. */
enum FilterType : int {
  filterLowPass24 = 0,
  filterLowPass12,
  filterBandPass,
  filterHighPass,
  filterNotch,
  numFilterTypes
};

inline juce::StringArray filterTypeLabels() {
  return {"LP24", "LP12", "BP", "HP", "NOTCH"};
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

/** Before the filter had its own envelope it followed the amplitude ADSR.
    For a layer whose list or saved state has no filter envelope values,
    these copy the layer's amplitude ADSR into them, so older presets and
    projects keep their sound. A layer that sets any of them is left alone. */
void migrateLegacyFilterEnvelope(
    std::vector<std::pair<juce::String, float>> &values);
void migrateLegacyFilterEnvelope(juce::ValueTree &state);

} // namespace dusty
