/*
  ==============================================================================

    MixModulation.h

    A tempo-synced phase drives the A/B crossfade and a bipolar signal for
    complementary per-layer timbre movement. MIX is the crossfade centre;
    DEPTH is its swing; RATE chooses a musical division; RANDOM slowly drifts
    the shared depth and rate.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <array>
#include <cmath>

namespace dusty {

struct MixRate {
  const char *label;
  double beatsPerCycle;
};

inline const std::array<MixRate, 8> &mixRates() {
  static const std::array<MixRate, 8> rates{{
      {"4 BAR", 16.0},
      {"2 BAR", 8.0},
      {"1 BAR", 4.0},
      {"1/2", 2.0},
      {"1/4", 1.0},
      {"1/8", 0.5},
      {"1/16", 0.25},
      {"1/8 T", 1.0 / 3.0},
  }};

  return rates;
}

inline juce::StringArray mixRateLabels() {
  juce::StringArray labels;

  for (const auto &rate : mixRates())
    labels.add(rate.label);

  return labels;
}

inline constexpr int defaultMixRateIndex = 3; // 1/2

// How far RANDOM can push the depth and rate at its maximum setting.
inline constexpr float randomDepthSwing = 0.4f;
inline constexpr float randomRateSwing = 0.3f;

/** Advances the shared crossfade and timbre modulation for the current block. */
class MixModulator {
public:
  struct Frame {
    float startMix = 0.5f;
    float endMix = 0.5f;
    float startTide = 0.0f;
    float endTide = 0.0f;
  };

  void prepare(double newSampleRate) {
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
    phase = 0.0;
    depthTarget = depthMultiplier = 1.0f;
    rateTarget = rateMultiplier = 1.0f;
    retargetCountdown = 0.0;
    liveMix = 0.5f;
  }

  Frame advance(float centre, float depth, int rateIndex, float randomAmount,
                double bpm, int numSamples) {
    const float safeCentre = juce::jlimit(0.0f, 1.0f, centre);
    const float safeDepth = juce::jlimit(0.0f, 1.0f, depth);
    const float safeRandom = juce::jlimit(0.0f, 1.0f, randomAmount);

    if (numSamples <= 0)
      return {safeCentre, safeCentre, 0.0f, 0.0f};

    const double dt = (double)numSamples / sampleRate;

    updateRandomDrift(safeRandom, dt);

    const auto &rates = mixRates();
    const int safeRateIndex =
        juce::jlimit(0, (int)rates.size() - 1, rateIndex);
    const double safeBpm = bpm > 1.0 ? bpm : 120.0;

    double rateHz =
        safeBpm / 60.0 / rates[(size_t)safeRateIndex].beatsPerCycle;
    rateHz *= (double)rateMultiplier;
    rateHz = juce::jlimit(0.01, 30.0, rateHz);

    const double startPhase = phase;
    phase += rateHz * dt;
    phase -= std::floor(phase);

    const float effectiveDepth =
        juce::jlimit(0.0f, 1.0f, safeDepth * depthMultiplier);

    const float startLfo =
        std::sin((float)(juce::MathConstants<double>::twoPi * startPhase));
    const float endLfo =
        std::sin((float)(juce::MathConstants<double>::twoPi * phase));

    Frame frame;
    frame.startMix =
        juce::jlimit(0.0f, 1.0f, safeCentre + effectiveDepth * startLfo);
    frame.endMix =
        juce::jlimit(0.0f, 1.0f, safeCentre + effectiveDepth * endLfo);
    frame.startTide = startLfo * depthMultiplier;
    frame.endTide = endLfo * depthMultiplier;

    liveMix = 0.5f * (frame.startMix + frame.endMix);

    return frame;
  }

  float getLiveMix() const { return liveMix; }

  /** The swing currently applied to the centre, for display purposes. */
  float getCurrentDepthMultiplier() const { return depthMultiplier; }

private:
  void updateRandomDrift(float randomAmount, double dt) {
    if (randomAmount <= 0.0001f) {
      depthMultiplier = depthTarget = 1.0f;
      rateMultiplier = rateTarget = 1.0f;
      retargetCountdown = 0.0;
      return;
    }

    retargetCountdown -= dt;

    if (retargetCountdown <= 0.0) {
      retargetCountdown += 0.45;

      // the targets stay inside a bounded band; the amount scales both
      depthTarget = 1.0f + (random.nextFloat() * 2.0f - 1.0f) *
                               randomDepthSwing * randomAmount;
      rateTarget = 1.0f + (random.nextFloat() * 2.0f - 1.0f) *
                              randomRateSwing * randomAmount;
    }

    // a gentle one-pole keeps rate changes from jumping the phase
    const float coeff =
        1.0f - std::exp(-(float)dt / 0.35f);

    depthMultiplier += (depthTarget - depthMultiplier) * coeff;
    rateMultiplier += (rateTarget - rateMultiplier) * coeff;
  }

  double sampleRate = 44100.0;
  double phase = 0.0;

  float depthMultiplier = 1.0f;
  float rateMultiplier = 1.0f;
  float depthTarget = 1.0f;
  float rateTarget = 1.0f;
  double retargetCountdown = 0.0;

  float liveMix = 0.5f;
  juce::Random random;
};

} // namespace dusty
