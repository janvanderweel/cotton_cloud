/*
  ==============================================================================

    Parameters.cpp

  ==============================================================================
*/

#include "Parameters.h"
#include "MixModulation.h"
#include "TapeMemory.h"
#include "Wander.h"

#include <algorithm>

namespace dusty {

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout() {
  std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

  const auto waveChoices = waveformLabels();

  params.push_back(std::make_unique<juce::AudioParameterChoice>(
      "WAVE_A", "Wave A", waveChoices, 2)); // SAW
  params.push_back(std::make_unique<juce::AudioParameterChoice>(
      "WAVE_B", "Wave B", waveChoices, 0)); // SINE

  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "ATTACK", "Attack", 0.01f, maxEnvelopeSeconds, 0.1f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "DECAY", "Decay", 0.01f, maxEnvelopeSeconds, 0.1f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "SUSTAIN", "Sustain", 0.0f, 1.0f, 1.0f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "RELEASE", "Release", 0.01f, maxEnvelopeSeconds, 0.4f));

  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "CUTOFF", "Cutoff", 20.0f, 20000.0f, 2000.0f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "RESONANCE", "Resonance", 0.0f, 1.0f, 0.1f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "OVERTONE", "Overtone", 0.0f, 1.0f, 0.0f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "OVERTONE_BRIGHT", "Overtone Bright", 0.0f, 1.0f, 0.5f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "NOISE", "Noise", 0.0f, 1.0f, 0.0f));

  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "FILTER_ATK", "Filter Attack", 0.01f, maxEnvelopeSeconds, 0.1f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "FILTER_DCY", "Filter Decay", 0.01f, maxEnvelopeSeconds, 0.1f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "FILTER_SUS", "Filter Sustain", 0.0f, 1.0f, 1.0f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "FILTER_REL", "Filter Release", 0.01f, maxEnvelopeSeconds, 0.4f));

  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "ATTACK_B", "Attack B", 0.01f, maxEnvelopeSeconds, 0.1f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "DECAY_B", "Decay B", 0.01f, maxEnvelopeSeconds, 0.1f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "SUSTAIN_B", "Sustain B", 0.0f, 1.0f, 1.0f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "RELEASE_B", "Release B", 0.01f, maxEnvelopeSeconds, 0.4f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "FILTER_ATK_B", "Filter Attack B", 0.01f, maxEnvelopeSeconds, 0.1f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "FILTER_DCY_B", "Filter Decay B", 0.01f, maxEnvelopeSeconds, 0.1f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "FILTER_SUS_B", "Filter Sustain B", 0.0f, 1.0f, 1.0f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "FILTER_REL_B", "Filter Release B", 0.01f, maxEnvelopeSeconds, 0.4f));

  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "CUTOFF_B", "Cutoff B", 20.0f, 20000.0f, 2000.0f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "RESONANCE_B", "Resonance B", 0.0f, 1.0f, 0.1f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "OVERTONE_B", "Overtone B", 0.0f, 1.0f, 0.0f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "OVERTONE_BRIGHT_B", "Overtone Bright B", 0.0f, 1.0f, 0.5f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "NOISE_B", "Noise B", 0.0f, 1.0f, 0.0f));

  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "MIX", "Mix", 0.0f, 1.0f, 0.5f));

  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "MIX_DEPTH", "Mix Depth", 0.0f, 1.0f, 0.0f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "MIX_RANDOM", "Mix Random", 0.0f, 1.0f, 0.0f));

  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "VEL_AMP", "Velocity Amp", 0.0f, 1.0f, 1.0f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "VEL_FILTER", "Velocity Filter", 0.0f, 1.0f, 0.25f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "TIDE", "Tide", 0.0f, 1.0f, 0.0f));

  // Added after the first release: appended so the existing order is kept.
  for (const juce::String suffix : {"", "_B"}) {
    const juce::String name = suffix.isEmpty() ? "" : " B";

    params.push_back(std::make_unique<juce::AudioParameterInt>(
        "TUNE" + suffix, "Tune" + name, -24, 24, 0));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "FINE" + suffix, "Fine" + name,
        juce::NormalisableRange<float>(-100.0f, 100.0f), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "FILTER_ENV" + suffix, "Filter Env" + name,
        juce::NormalisableRange<float>(-1.0f, 1.0f), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "KEY_TRACK" + suffix, "Key Track" + name, 0.0f, 1.0f, 0.0f));
  }

  params.push_back(std::make_unique<juce::AudioParameterChoice>(
      "SYNC", "Sync", juce::StringArray{"FREE", "SYNC"}, 0));
  params.push_back(std::make_unique<juce::AudioParameterChoice>(
      "VOICE_MODE", "Voice Mode", juce::StringArray{"POLY", "MONO"}, 0));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "GLIDE", "Glide",
      juce::NormalisableRange<float>(0.0f, maxGlideSeconds, 0.0f, 0.4f),
      0.0f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "DRIVE", "Drive", 0.0f, 1.0f, 0.0f));

  // Appended later still: per-layer stereo position, and how far TIDE sweeps
  // layer B's pitch (in semitones, which is what makes hard sync move).
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "PAN", "Pan", juce::NormalisableRange<float>(-1.0f, 1.0f), 0.0f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "PAN_B", "Pan B", juce::NormalisableRange<float>(-1.0f, 1.0f), 0.0f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "TIDE_PITCH", "Tide Pitch",
      juce::NormalisableRange<float>(-maxTidePitchSemitones,
                                     maxTidePitchSemitones),
      0.0f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "MIX_SHAPE", "Mix Shape", juce::NormalisableRange<float>(-1.0f, 1.0f),
      0.0f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "MIX_SPREAD", "Mix Spread", 0.0f, 1.0f, 0.0f));

  // Appended last: each layer's filter type (LP24 is the original sound).
  params.push_back(std::make_unique<juce::AudioParameterChoice>(
      "FILTER_TYPE", "Filter Type", filterTypeLabels(), filterLowPass24));
  params.push_back(std::make_unique<juce::AudioParameterChoice>(
      "FILTER_TYPE_B", "Filter Type B", filterTypeLabels(), filterLowPass24));

  // The LFO speed. It used to be one MIX_RATE index into a list of beat
  // divisions, polyrhythms and free rates; presets and projects that still
  // carry it are converted on load (see migrateLegacyRate).
  params.push_back(std::make_unique<juce::AudioParameterChoice>(
      "RATE_MODE", "Rate Mode", rateModeLabels(), rateBeat));
  params.push_back(std::make_unique<juce::AudioParameterChoice>(
      "RATE_DIV", "Rate Division", rateDivisionLabels(),
      defaultRateDivision));
  params.push_back(std::make_unique<juce::AudioParameterChoice>(
      "RATE_FEEL", "Rate Feel", rateFeelLabels(), 0));
  params.push_back(std::make_unique<juce::AudioParameterInt>(
      "RATE_CYCLES", "Rate Cycles", minRateCycles, maxRateCycles,
      defaultRateCycles));
  params.push_back(std::make_unique<juce::AudioParameterChoice>(
      "RATE_BARS", "Rate Bars", rateBarsLabels(), defaultRateBars));

  juce::NormalisableRange<float> hzRange(minRateHz, maxRateHz);
  hzRange.setSkewForCentre(1.0f);
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "RATE_HZ", "Rate Hz", hzRange, defaultRateHz));

  // The tape memory: the last stage of the chain, off at a mix of zero.
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "TAPE_MIX", "Tape Mix", 0.0f, 1.0f, 0.0f));
  params.push_back(std::make_unique<juce::AudioParameterChoice>(
      "TAPE_LOOP", "Tape Loop", tapeLoopLabels(), defaultTapeLoop));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "TAPE_AGE", "Tape Age", 0.0f, 1.0f, 0.4f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "TAPE_WOBBLE", "Tape Wobble", 0.0f, 1.0f, 0.25f));
  params.push_back(std::make_unique<juce::AudioParameterChoice>(
      "TAPE_FREEZE", "Tape Freeze", juce::StringArray{"OFF", "FREEZE"}, 0));

  // Ferment: each note gets coarser and duller the longer it sounds.
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "FERMENT", "Ferment", 0.0f, 1.0f, 0.0f));

  juce::NormalisableRange<float> fermentRange(minFermentSeconds,
                                              maxFermentSeconds);
  fermentRange.setSkewForCentre(8.0f);
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "FERMENT_TIME", "Ferment Time", fermentRange, defaultFermentSeconds));

  // Wander: a slow random drift, separate from the LFO. Each voice and layer
  // wanders on its own, and three switches pick what it moves.
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "WANDER", "Wander", 0.0f, 1.0f, 0.0f));

  juce::NormalisableRange<float> wanderRange(minWanderSeconds,
                                             maxWanderSeconds);
  wanderRange.setSkewForCentre(12.0f);
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "WANDER_TIME", "Wander Time", wanderRange, defaultWanderSeconds));
  params.push_back(std::make_unique<juce::AudioParameterBool>(
      "WANDER_CUTOFF", "Wander Cutoff", true));
  params.push_back(std::make_unique<juce::AudioParameterBool>(
      "WANDER_TEXTURE", "Wander Texture", false));
  params.push_back(std::make_unique<juce::AudioParameterBool>(
      "WANDER_ENV", "Wander Filter Env", false));

  // Appended last: the output trim, after the tape. DRIVE is a tone control
  // and the tape's MIX adds level on top of it, so without this there is no
  // way to match one preset's loudness to another's or to trim the
  // instrument. Unity is the default and the middle of its range, so a preset
  // that says nothing about it is unchanged.
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "MASTER", "Master",
      juce::NormalisableRange<float>(minMasterDecibels, maxMasterDecibels),
      0.0f));

  // The overtone stack's six partial levels, per layer. These replace the old
  // OVERTONE_BALANCE and OVERTONE_COUNT, which were both only ever particular
  // fader shapes: odd/even balance and "how many sound" are things the faders
  // say directly. OVERTONE_BRIGHT stays, as a tilt over whatever shape the
  // faders set, so one knob still sweeps the whole stack.
  for (int layer = 0; layer < 2; ++layer)
    for (int partial = 0; partial < 6; ++partial) {
      const juce::String suffix = layer == 1 ? "_B" : "";
      const juce::String number(partial + 1);
      params.push_back(std::make_unique<juce::AudioParameterFloat>(
          "PARTIAL_" + number + suffix,
          "Partial " + number + (layer == 1 ? " B" : ""), 0.0f, 1.0f, 1.0f));
    }

  // MIX_MODE: what the far end of the A/B fader means.
  params.push_back(std::make_unique<juce::AudioParameterChoice>(
      "MIX_MODE", "Mix Mode", mixModeLabels(), mixModeBlend));

  // SUB: a sine an octave below each layer. The overtone stack only reaches
  // upward (harmonics 2-7), so without this there is nothing anywhere in the
  // instrument below the fundamental.
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "SUB", "Sub", 0.0f, 1.0f, 0.0f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "SUB_B", "Sub B", 0.0f, 1.0f, 0.0f));

  // SWAY: the LFO to the layers' stereo positions, in opposite directions,
  // following the same pattern as TIDE and TIDE_PITCH: one destination, one
  // depth, inverted between A and B.
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "SWAY", "Sway", 0.0f, 1.0f, 0.0f));

  // THICK: detuned copies of each layer's oscillator, for warmth without
  // spending the other layer on a detune. Appended here, so a patch that says
  // nothing about it sounds exactly as it did.
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "THICK", "Thick", 0.0f, 1.0f, 0.0f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "THICK_B", "Thick B", 0.0f, 1.0f, 0.0f));

  // How far the pitch wheel bends. Fixed at two semitones until now, which
  // is what most players expect and so remains the default.
  params.push_back(std::make_unique<juce::AudioParameterInt>(
      "BEND_RANGE", "Bend Range", 1, maxBendRangeSemitones,
      defaultBendRangeSemitones));

  return {params.begin(), params.end()};
}

namespace {

struct EnvelopeLink {
  const char *amp;
  const char *filter;
};

// the four stages of each layer's envelopes: amplitude ID, filter ID
constexpr EnvelopeLink envelopeLinks[2][4] = {
    {{"ATTACK", "FILTER_ATK"},
     {"DECAY", "FILTER_DCY"},
     {"SUSTAIN", "FILTER_SUS"},
     {"RELEASE", "FILTER_REL"}},
    {{"ATTACK_B", "FILTER_ATK_B"},
     {"DECAY_B", "FILTER_DCY_B"},
     {"SUSTAIN_B", "FILTER_SUS_B"},
     {"RELEASE_B", "FILTER_REL_B"}}};

} // namespace

void migrateLegacyFilterEnvelope(
    std::vector<std::pair<juce::String, float>> &values) {
  const auto find = [&values](const char *id) {
    return std::find_if(values.begin(), values.end(),
                        [id](const auto &entry) { return entry.first == id; });
  };

  for (const auto &layer : envelopeLinks) {
    const bool hasFilterEnvelope =
        std::any_of(std::begin(layer), std::end(layer),
                    [&find, &values](const EnvelopeLink &link) {
                      return find(link.filter) != values.end();
                    });

    if (hasFilterEnvelope)
      continue;

    for (const auto &link : layer) {
      const auto amp = find(link.amp);

      if (amp != values.end())
        values.emplace_back(link.filter, amp->second);
    }
  }
}

void migrateLegacyFilterEnvelope(juce::ValueTree &state) {
  for (const auto &layer : envelopeLinks) {
    bool hasFilterEnvelope = false;

    for (const auto &link : layer)
      hasFilterEnvelope =
          hasFilterEnvelope ||
          state.getChildWithProperty("id", link.filter).isValid();

    if (hasFilterEnvelope)
      continue;

    for (const auto &link : layer) {
      const auto amp = state.getChildWithProperty("id", link.amp);

      if (!amp.isValid())
        continue;

      juce::ValueTree param("PARAM");
      param.setProperty("id", link.filter, nullptr);
      param.setProperty("value", amp.getProperty("value"), nullptr);
      state.appendChild(param, nullptr);
    }
  }
}

} // namespace dusty
