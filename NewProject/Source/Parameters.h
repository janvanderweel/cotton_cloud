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

inline constexpr int numVoices = 8;

/** Largest swing of layer B's pitch that TIDE can apply, in semitones. */
inline constexpr float maxTidePitchSemitones = 12.0f;

/** Longest glide time. */
inline constexpr float maxGlideSeconds = 2.0f;

/** Oscillator shape names, in parameter order (see
    DustyOscillator::Waveform). New shapes go at the end so saved projects
    and presets keep their sound. */
inline juce::StringArray waveformLabels() {
  return {"SINE",       "TRIANGLE",   "SAW",          "SQUARE",
          "SHARK-TOOTH", "WIDE PULSE", "NARROW PULSE"};
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

} // namespace dusty
