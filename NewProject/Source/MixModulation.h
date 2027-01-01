/*
  ==============================================================================

    MixModulation.h

    A tempo-synced phase drives the A/B crossfade and a bipolar signal for
    complementary per-layer timbre movement. MIX is the crossfade centre;
    DEPTH is its ceiling: each voice scales it down with its main layer's
    filter envelope, so the drift follows the shape of the note. The rate
    is a RateSetting (a beat division with a feel, a cycles-per-bars ratio,
    or a free speed in Hz); SHAPE bends the wave between spiky and square;
    RANDOM slowly drifts the shared depth and rate.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>
#include <vector>

namespace dusty {

/** How the LFO speed is described. */
enum RateMode : int { rateBeat = 0, rateRatio, rateTime, numRateModes };

inline juce::StringArray rateModeLabels() { return {"BEAT", "RATIO", "TIME"}; }

/** BEAT mode: one cycle lasts a division, bent by a feel. */
inline juce::StringArray rateDivisionLabels() {
  return {"8 BAR", "4 BAR", "2 BAR", "1 BAR", "1/2",
          "1/4",   "1/8",   "1/16",  "1/32"};
}

/** Length of each division in quarter notes, in label order. */
inline constexpr double rateDivisionBeats[9] = {32.0, 16.0, 8.0, 4.0, 2.0,
                                                1.0,  0.5,  0.25, 0.125};

inline juce::StringArray rateFeelLabels() {
  return {"NORMAL", "DOTTED", "TRIPLET"};
}

/** What a feel does to the length of a cycle: a dotted note is half again as
    long, a triplet two thirds. */
inline constexpr double rateFeelFactor[3] = {1.0, 1.5, 2.0 / 3.0};

/** RATIO mode: this many cycles fit in this many bars. */
inline constexpr int minRateCycles = 1;
inline constexpr int maxRateCycles = 16;

inline juce::StringArray rateBarsLabels() {
  return {"1/2", "1", "2", "4", "8"};
}

inline constexpr double rateBars[5] = {0.5, 1.0, 2.0, 4.0, 8.0};

/** TIME mode: free running, independent of the host tempo. */
inline constexpr float minRateHz = 0.05f;
inline constexpr float maxRateHz = 30.0f;

inline constexpr int defaultRateDivision = 4; // 1/2
inline constexpr int defaultRateCycles = 4;
inline constexpr int defaultRateBars = 1; // one bar
inline constexpr float defaultRateHz = 1.0f;

/** Everything that sets the LFO speed. Only the fields of the active mode
    are used. */
struct RateSetting {
  int mode = rateBeat;
  int division = defaultRateDivision;
  int feel = 0;
  int cycles = defaultRateCycles;
  int bars = defaultRateBars;
  double hz = defaultRateHz;
};

/** Length of one cycle in quarter notes; zero in TIME mode, which has none. */
inline double rateBeatsPerCycle(const RateSetting &rate) {
  switch (rate.mode) {
  case rateBeat:
    return rateDivisionBeats[juce::jlimit(0, 8, rate.division)] *
           rateFeelFactor[juce::jlimit(0, 2, rate.feel)];

  case rateRatio:
    return rateBars[juce::jlimit(0, 4, rate.bars)] * 4.0 /
           (double)juce::jlimit(minRateCycles, maxRateCycles, rate.cycles);

  default:
    return 0.0;
  }
}

/** Cycles per second at the given host tempo. */
inline double mixRateHz(const RateSetting &rate, double bpm) {
  const double beats = rateBeatsPerCycle(rate);
  return beats > 0.0 ? bpm / 60.0 / beats : rate.hz;
}

/** The rate parameters an old preset or project described with a single
    index, MIX_RATE, into this table. The table is frozen: it exists only to
    carry that index over to the parameters above. */
struct LegacyMixRate {
  double beatsPerCycle;
  double hz = 0.0;
};

inline const std::vector<LegacyMixRate> &legacyMixRates() {
  static const std::vector<LegacyMixRate> rates{
      {16.0},      {8.0},       {4.0},       {2.0},       {1.0},
      {0.5},       {0.25},      {1.0 / 3.0}, // 1/8 T
      {6.0},       {3.0},       {1.5},       {0.75},      {0.375}, // dotted
      {8.0 / 3.0}, {4.0 / 3.0}, {2.0 / 3.0}, {1.0 / 6.0}, // triplets
      {16.0 / 3.0}, {16.0 / 5.0}, {16.0 / 7.0}, {8.0 / 5.0}, {8.0 / 7.0},
      {4.0 / 5.0}, {4.0 / 7.0}, {4.0 / 9.0}, // polyrhythms against the bar
      {0.0, 0.05}, {0.0, 0.1},  {0.0, 0.2},  {0.0, 0.5},
      {0.0, 1.0},  {0.0, 2.0},  {0.0, 4.0},  {0.0, 8.0}, // free Hz
  };

  return rates;
}

/** The setting that sounds the same as an old MIX_RATE index. */
inline RateSetting rateFromLegacyIndex(int index) {
  const auto &table = legacyMixRates();
  const auto &legacy = table[(size_t)juce::jlimit(0, (int)table.size() - 1,
                                                  index)];
  RateSetting rate;

  if (legacy.hz > 0.0) {
    rate.mode = rateTime;
    rate.hz = legacy.hz;
    return rate;
  }

  auto matches = [&](const RateSetting &candidate) {
    return std::abs(rateBeatsPerCycle(candidate) - legacy.beatsPerCycle) <
           1.0e-9;
  };

  // the beat divisions come first, so a speed that is both, such as three
  // cycles in four bars (a triplet of two bars), reads as a beat
  for (int division = 0; division < 9; ++division)
    for (int feel = 0; feel < 3; ++feel) {
      RateSetting candidate;
      candidate.mode = rateBeat;
      candidate.division = division;
      candidate.feel = feel;

      if (matches(candidate))
        return candidate;
    }

  for (int cycles = minRateCycles; cycles <= maxRateCycles; ++cycles)
    for (int bars = 0; bars < 5; ++bars) {
      RateSetting candidate;
      candidate.mode = rateRatio;
      candidate.cycles = cycles;
      candidate.bars = bars;

      if (matches(candidate))
        return candidate;
    }

  jassertfalse;
  return {};
}

/** The parameter values (by ID) that make up a rate setting. */
inline std::vector<std::pair<juce::String, float>>
rateParameterValues(const RateSetting &rate) {
  return {{"RATE_MODE", (float)rate.mode},
          {"RATE_DIV", (float)rate.division},
          {"RATE_FEEL", (float)rate.feel},
          {"RATE_CYCLES", (float)rate.cycles},
          {"RATE_BARS", (float)rate.bars},
          {"RATE_HZ", (float)rate.hz}};
}

/** Replaces an old MIX_RATE entry in a list of (ID, plain value) pairs with
    the rate parameters that sound the same. A list that already has
    RATE_MODE is newer than the index, so the index is only dropped. */
inline void
migrateLegacyRate(std::vector<std::pair<juce::String, float>> &values) {
  bool hasNewRate = false;
  int legacyIndex = -1;

  for (const auto &[id, value] : values) {
    hasNewRate = hasNewRate || id == "RATE_MODE";

    if (id == "MIX_RATE")
      legacyIndex = juce::roundToInt(value);
  }

  values.erase(std::remove_if(values.begin(), values.end(),
                              [](const auto &entry) {
                                return entry.first == "MIX_RATE";
                              }),
               values.end());

  if (legacyIndex >= 0 && !hasNewRate)
    for (auto &entry : rateParameterValues(rateFromLegacyIndex(legacyIndex)))
      values.push_back(std::move(entry));
}

/** How far the mix LFO should swing, given the patch's DEPTH and where the
    mod wheel sits (0 to 1).

    The wheel interpolates from the patch's own depth up towards full rather
    than scaling it. At wheel zero a preset sounds exactly as saved, so DEPTH 0
    still means no movement at rest, and pushing the wheel opens movement on
    any patch, including a still one. Scaling the depth instead would leave the
    wheel dead on every still preset, which is the patch most worth animating.
*/
inline float depthWithModWheel(float depth, float wheel) {
  const float amount = juce::jlimit(0.0f, 1.0f, wheel);
  return depth + (1.0f - depth) * amount;
}

/** Where SWAY puts a layer, given where its PAN knob put it and how far the
    LFO has swung. The two layers are passed opposite motions, so they cross
    the stereo field in opposite directions. A layer already panned hard stops
    at the edge rather than wrapping or folding back. */
inline float swayedPan(float pan, float motion) {
  return juce::jlimit(-1.0f, 1.0f, pan + motion);
}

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
    gateNeedsSnap = true;
  }

  Frame advance(float centre, float depth, const RateSetting &rate,
                float randomAmount, float shape, double bpm, int numSamples) {
    const float safeCentre = juce::jlimit(0.0f, 1.0f, centre);
    const float safeDepth = juce::jlimit(0.0f, 1.0f, depth);
    const float safeRandom = juce::jlimit(0.0f, 1.0f, randomAmount);

    if (numSamples <= 0)
      return Frame::make(safeCentre, 0.0f, 0.0f, shape, phase, phase);

    const double dt = (double)numSamples / sampleRate;

    updateRandomDrift(safeRandom, dt);

    const double safeBpm = bpm > 1.0 ? bpm : 120.0;

    double rateHz = mixRateHz(rate, safeBpm);
    rateHz *= (double)rateMultiplier;
    rateHz = juce::jlimit(0.01, 30.0, rateHz);

    const double startPhase = phase;
    phase += rateHz * dt;
    phase -= std::floor(phase);

    const float effectiveDepth =
        juce::jlimit(0.0f, 1.0f, safeDepth * depthMultiplier);

    // DEPTH at zero means no movement at all, so the tide (filter, brightness
    // and pitch) is silenced along with the mix swing. The gate glides, so
    // sweeping the depth to zero does not step the filter or pitch.
    const float gateTarget = safeDepth > 0.0f ? 1.0f : 0.0f;

    if (gateNeedsSnap) {
      tideGate = gateTarget;
      gateNeedsSnap = false;
    } else {
      tideGate += (gateTarget - tideGate) *
                  (1.0f - std::exp(-(float)dt / tideGateSeconds));
    }

    const float tideScale = depthMultiplier * tideGate;

    const auto frame = Frame::make(safeCentre, effectiveDepth, tideScale,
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

  static constexpr float tideGateSeconds = 0.05f;

  double sampleRate = 44100.0;
  double phase = 0.0;

  float tideGate = 1.0f;
  bool gateNeedsSnap = true;

  float depthMultiplier = 1.0f;
  float rateMultiplier = 1.0f;
  float depthTarget = 1.0f;
  float rateTarget = 1.0f;
  double retargetCountdown = 0.0;

  float liveMix = 0.5f;
  juce::Random random;
};

} // namespace dusty
