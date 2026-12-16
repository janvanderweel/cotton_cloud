/*
  ==============================================================================

    MixModulation.h

    A tempo-synced phase drives the A/B crossfade and a bipolar signal for
    complementary per-layer timbre movement. MIX is the crossfade centre;
    DEPTH is its swing; RATE chooses a division, polyrhythm or free speed;
    SHAPE bends the wave between spiky and square; RANDOM slowly drifts the
    shared depth and rate.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <array>
#include <cmath>
#include <vector>

namespace dusty {

/** One choice of LFO rate. A tempo-synced entry gives beatsPerCycle (in quarter
    notes); a free entry gives hz instead and ignores the host tempo. */
struct MixRate {
  const char *label;
  double beatsPerCycle;
  double hz = 0.0;
};

/** The rate table. Presets store an index into it, so the first eight
    entries must keep their places and every new entry is appended. */
inline const std::vector<MixRate> &mixRates() {
  static const std::vector<MixRate> rates{
      // straight divisions and one triplet
      {"4 BAR", 16.0},
      {"2 BAR", 8.0},
      {"1 BAR", 4.0},
      {"1/2", 2.0},
      {"1/4", 1.0},
      {"1/8", 0.5},
      {"1/16", 0.25},
      {"1/8 T", 1.0 / 3.0},

      // dotted: three quarters of the straight rate
      {"1 BAR D", 6.0},
      {"1/2 D", 3.0},
      {"1/4 D", 1.5},
      {"1/8 D", 0.75},
      {"1/16 D", 0.375},

      // more triplets: three cycles where two straight ones would fit
      {"1 BAR T", 8.0 / 3.0},
      {"1/2 T", 4.0 / 3.0},
      {"1/4 T", 2.0 / 3.0},
      {"1/16 T", 1.0 / 6.0},

      // polyrhythms against the bar, read as "cycles : bars"; the odd
      // counts never line up with the straight grid
      {"3:4 BAR", 16.0 / 3.0},
      {"5:4 BAR", 16.0 / 5.0},
      {"7:4 BAR", 16.0 / 7.0},
      {"5:2 BAR", 8.0 / 5.0},
      {"7:2 BAR", 8.0 / 7.0},
      {"5:1 BAR", 4.0 / 5.0},
      {"7:1 BAR", 4.0 / 7.0},
      {"9:1 BAR", 4.0 / 9.0},

      // free running, independent of the host tempo
      {"0.05 Hz", 0.0, 0.05},
      {"0.1 Hz", 0.0, 0.1},
      {"0.2 Hz", 0.0, 0.2},
      {"0.5 Hz", 0.0, 0.5},
      {"1 Hz", 0.0, 1.0},
      {"2 Hz", 0.0, 2.0},
      {"4 Hz", 0.0, 4.0},
      {"8 Hz", 0.0, 8.0},
  };

  return rates;
}

/** Cycles per second of a rate entry at the given host tempo. */
inline double mixRateHz(const MixRate &rate, double bpm) {
  return rate.hz > 0.0 ? rate.hz : bpm / 60.0 / rate.beatsPerCycle;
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

/** Bends the LFO phase so the motion lingers at the swing extremes (shape
    above 0, toward a square) or at the centre (shape below 0, toward a
    spike). Zero returns the phase unchanged. The slope stays at or above
    zero, so the cycle never runs backwards. */
inline double warpPhase(double phase, float shape) {
  return phase + (double)juce::jlimit(-1.0f, 1.0f, shape) *
                     std::sin(4.0 * juce::MathConstants<double>::pi * phase) /
                     (4.0 * juce::MathConstants<double>::pi);
}

/** Advances the shared crossfade and timbre modulation for the current block. */
class MixModulator {
public:
  struct Frame {
    float startMix = 0.5f;
    float endMix = 0.5f;
    float startTide = 0.0f;
    float endTide = 0.0f;

    // what the values above were made from, so a voice can read the same
    // LFO from a different point in its cycle
    float centre = 0.5f;
    float depth = 0.0f;           // swing of the mix, drift included
    float depthMultiplier = 1.0f; // drift alone, which scales the tide
    float shape = 0.0f;
    double startPhase = 0.0;
    double endPhase = 0.0;

    /** The same block as read by an LFO running offset cycles ahead. */
    Frame withPhaseOffset(double offset) const {
      return make(centre, depth, depthMultiplier, shape, startPhase + offset,
                  endPhase + offset);
    }

    static Frame make(float centreIn, float depthIn, float multiplierIn,
                      float shapeIn, double start, double end) {
      const float startLfo = lfoValue(start, shapeIn);
      const float endLfo = lfoValue(end, shapeIn);

      Frame frame;
      frame.startMix =
          juce::jlimit(0.0f, 1.0f, centreIn + depthIn * startLfo);
      frame.endMix = juce::jlimit(0.0f, 1.0f, centreIn + depthIn * endLfo);
      frame.startTide = startLfo * multiplierIn;
      frame.endTide = endLfo * multiplierIn;
      frame.centre = centreIn;
      frame.depth = depthIn;
      frame.depthMultiplier = multiplierIn;
      frame.shape = shapeIn;
      frame.startPhase = start;
      frame.endPhase = end;
      return frame;
    }

    static float lfoValue(double phase, float shapeIn) {
      return std::sin((float)(juce::MathConstants<double>::twoPi *
                              warpPhase(phase, shapeIn)));
    }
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
                float shape, double bpm, int numSamples) {
    const float safeCentre = juce::jlimit(0.0f, 1.0f, centre);
    const float safeDepth = juce::jlimit(0.0f, 1.0f, depth);
    const float safeRandom = juce::jlimit(0.0f, 1.0f, randomAmount);

    if (numSamples <= 0)
      return Frame::make(safeCentre, 0.0f, 0.0f, shape, phase, phase);

    const double dt = (double)numSamples / sampleRate;

    updateRandomDrift(safeRandom, dt);

    const auto &rates = mixRates();
    const int safeRateIndex =
        juce::jlimit(0, (int)rates.size() - 1, rateIndex);
    const double safeBpm = bpm > 1.0 ? bpm : 120.0;

    double rateHz = mixRateHz(rates[(size_t)safeRateIndex], safeBpm);
    rateHz *= (double)rateMultiplier;
    rateHz = juce::jlimit(0.01, 30.0, rateHz);

    const double startPhase = phase;
    phase += rateHz * dt;
    phase -= std::floor(phase);

    const float effectiveDepth =
        juce::jlimit(0.0f, 1.0f, safeDepth * depthMultiplier);

    const auto frame = Frame::make(safeCentre, effectiveDepth, depthMultiplier,
                                   shape, startPhase, phase);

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
