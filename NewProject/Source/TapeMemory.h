/*
  ==============================================================================

    TapeMemory.h

    A tape loop that never stops recording. The sound is always written into
    a circular buffer, and what comes back round is aged on every pass: it
    loses highs, gets a little squashed and fades, so old passes smear into a
    soft cloud instead of piling up. There are no record or overdub states.
    FREEZE stops new sound going in and holds the loop as it is.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>

namespace dusty {

/** Longest loop the tape holds. A loop that would be longer at a slow tempo is
    shortened to fit. */
inline constexpr double maxTapeLoopSeconds = 12.0;

inline constexpr double minTapeLoopSeconds = 0.05;

inline constexpr int defaultTapeLoop = 3;

inline juce::StringArray tapeLoopLabels() {
  return {"1/8", "1/4", "1/2", "1 BAR", "2 BAR", "4 BAR"};
}

/** Length of each loop in quarter notes, in label order. */
inline constexpr double tapeLoopBeats[6] = {0.5, 1.0, 2.0, 4.0, 8.0, 16.0};

/** How far the right channel's wobble sits away from the left's, per
    component, in cycles. See the note in TapeMemory::process. */
inline constexpr double wowChannelOffset = 0.41;
inline constexpr double wow2ChannelOffset = 0.67;
inline constexpr double flutterChannelOffset = 0.23;

class TapeMemory {
public:
  /** The defaults are those of the plug-in parameters. */
  struct Settings {
    double loopSeconds = 2.0; // one bar at 120 bpm
    float age = 0.4f;         // 0 = the tape remembers, 1 = it fades fast
    float wobble = 0.25f;     // wow and flutter
    float mix = 0.0f;
    bool freeze = false;
  };

  void prepare(double newSampleRate, int numChannels) {
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
    channels = (int)juce::jlimit(1, 2, numChannels);

    const int size = (int)std::ceil(maxTapeLoopSeconds * sampleRate) +
                     (int)std::ceil(0.05 * sampleRate) + 16;

    for (auto &line : lines)
      line.assign((size_t)size, 0.0f);

    bufferSize = size;
    smoothing = 1.0f - std::exp(-1.0f / (0.02f * (float)sampleRate));
    glide = 1.0f - std::exp(-1.0f / (0.25f * (float)sampleRate));
    highPass = 1.0f - std::exp(-juce::MathConstants<float>::twoPi * 50.0f /
                               (float)sampleRate);
    fadeStep = 1.0f / (0.015f * (float)sampleRate);
    reset();
  }

  void reset() {
    clearLoop();
    writeIndex = 0;
    fade = 1.0f;
    clearing = false;
    snapToSettings = true;
  }

  /** Empties the tape. Safe to call from any thread: the next block fades
      the tape out, empties it and starts again at the current settings. */
  void requestClear() { clearRequested.store(true); }

  /** Runs the tape over the buffer, adding the loop to what is there. */
  void process(juce::AudioBuffer<float> &buffer, const Settings &settings) {
    if (bufferSize == 0)
      return;

    const int numChannels = juce::jmin(channels, buffer.getNumChannels());
    const int numSamples = buffer.getNumSamples();

    const double maxDelay = maxTapeLoopSeconds * sampleRate;
    const double minDelay = minTapeLoopSeconds * sampleRate;

    // a frozen loop keeps its length, so a tempo change cannot bend it
    if (!settings.freeze || snapToSettings)
      targetDelay = std::round(juce::jlimit(
          minDelay, maxDelay, settings.loopSeconds * sampleRate));

    const float age = juce::jlimit(0.0f, 1.0f, settings.age);
    const float feedbackTarget = 0.92f + (0.5f - 0.92f) * age;
    const float cutoff = 12000.0f * std::pow(1800.0f / 12000.0f, age);
    const float lowTarget =
        1.0f - std::exp(-juce::MathConstants<float>::twoPi * cutoff /
                        (float)sampleRate);
    const float squash = 1.0f + 1.5f * age;
    const float frozenTarget = settings.freeze ? 1.0f : 0.0f;
    const float wobbleTarget = juce::jlimit(0.0f, 1.0f, settings.wobble);
    const float mixTarget = juce::jlimit(0.0f, 1.0f, settings.mix);

    // the tape starts at the settings, with no glide
    auto snap = [&] {
      delay = targetDelay;
      mix = mixTarget;
      wobble = wobbleTarget;
      feedback = feedbackTarget;
      lowPass = lowTarget;
      frozenAmount = frozenTarget;
    };

    if (snapToSettings) {
      snap();
      snapToSettings = false;
    }

    if (clearRequested.exchange(false))
      clearing = true;

    // the wobble, in samples at full depth: slow wow plus a little flutter
    const double wowDepth = 0.004 * sampleRate;
    const double flutterDepth = 0.0002 * sampleRate;
    const double twoPi = juce::MathConstants<double>::twoPi;

    // The tape keeps recording even at a mix of zero, so that raising the mix
    // brings back what was just played. The cost is two reads, a tanh and a
    // few one-pole filters per channel and sample, and it is never zero.
    for (int i = 0; i < numSamples; ++i) {
      // a clear first fades the playback out, so it cannot click
      fade = clearing ? juce::jmax(0.0f, fade - fadeStep)
                      : juce::jmin(1.0f, fade + fadeStep);

      if (clearing && fade <= 0.0f) {
        // silent now: empty the loop and carry on at the current settings,
        // with the playback fading back in
        clearLoop();
        snap();
        clearing = false;
      }

      mix += (mixTarget - mix) * smoothing;
      wobble += (wobbleTarget - wobble) * smoothing;
      feedback += (feedbackTarget - feedback) * smoothing;
      lowPass += (lowTarget - lowPass) * smoothing;
      frozenAmount += (frozenTarget - frozenAmount) * smoothing;

      // a new loop length moves the read head, like changing the tape speed
      delay += (targetDelay - delay) * (double)glide;

      if (std::abs(targetDelay - delay) < 0.5)
        delay = targetDelay;

      wowPhase += 0.53 / sampleRate;
      wowPhase2 += 1.37 / sampleRate;
      flutterPhase += 6.3 / sampleRate;
      wowPhase -= std::floor(wowPhase);
      wowPhase2 -= std::floor(wowPhase2);
      flutterPhase -= std::floor(flutterPhase);

      // Each channel reads the loop at its own point in the wobble. Sharing
      // one phase, which is what this did before, wavered both channels
      // together and kept the tape sitting in the centre of the image; a real
      // machine's two tracks never drift in step. The offsets are deliberately
      // not half a cycle, because exact antiphase mirrors the channels and
      // reads as a stereo effect rather than as tape.
      for (int channel = 0; channel < numChannels; ++channel) {
        const double shift = channel == 0 ? 0.0 : 1.0;

        motion[(size_t)channel] =
            (double)wobble *
            (wowDepth *
                 (0.7 * std::sin(twoPi * (wowPhase + shift * wowChannelOffset)) +
                  0.3 * std::sin(twoPi *
                                 (wowPhase2 + shift * wow2ChannelOffset))) +
             flutterDepth *
                 std::sin(twoPi *
                          (flutterPhase + shift * flutterChannelOffset)));
      }

      const float held = frozenAmount;
      const float inputGain = std::sqrt(1.0f - feedback * feedback) *
                              (1.0f - held);
      const float loopGain = feedback + (1.0f - feedback) * held;

      for (int channel = 0; channel < numChannels; ++channel) {
        auto &line = lines[(size_t)channel];
        float *data = buffer.getWritePointer(channel);
        const float dry = data[i];

        // what comes round again, aged. Frozen, the ageing is bypassed.
        const float returning = readAt(line, delay);
        auto &low = loopLow[(size_t)channel];
        auto &high = loopHigh[(size_t)channel];

        low += lowPass * (returning - low);
        const float darkened = low + (returning - low) * held;

        high += highPass * (darkened - high);
        const float cleaned = darkened - high * (1.0f - held);

        const float squashed = std::tanh(squash * cleaned) / squash;
        const float aged = squashed + (cleaned - squashed) * held;

        // the sound that plays back is read a little off the loop's own
        // position, which is what makes the pitch waver
        const float wet = readAt(line, delay + motion[(size_t)channel]);

        line[(size_t)writeIndex] = dry * inputGain + aged * loopGain;
        data[i] = dry + mix * fade * wet;
      }

      if (++writeIndex >= bufferSize)
        writeIndex = 0;
    }
  }

private:
  void clearLoop() {
    for (auto &line : lines)
      std::fill(line.begin(), line.end(), 0.0f);

    for (auto &state : loopLow)
      state = 0.0f;

    for (auto &state : loopHigh)
      state = 0.0f;
  }

  float readAt(const std::vector<float> &line, double delaySamples) const {
    // The delay is at least minTapeLoopSeconds and the wobble only a few
    // milliseconds, so this clamp never acts today. It keeps the read inside
    // the buffer, which the single wrap below relies on, should either change.
    delaySamples = juce::jlimit(1.0, (double)(bufferSize - 2), delaySamples);

    double position = (double)writeIndex - delaySamples;

    if (position < 0.0)
      position += (double)bufferSize;

    const int first = (int)position;
    const float fraction = (float)(position - (double)first);
    const int second = first + 1 >= bufferSize ? 0 : first + 1;

    return line[(size_t)first] +
           fraction * (line[(size_t)second] - line[(size_t)first]);
  }

  double sampleRate = 44100.0;
  int channels = 2;
  int bufferSize = 0;
  int writeIndex = 0;
  std::array<std::vector<float>, 2> lines;

  double delay = 0.0;
  double targetDelay = 0.0;

  float mix = 0.0f;
  float wobble = 0.0f;
  float feedback = 0.7f;
  float lowPass = 0.5f;
  float frozenAmount = 0.0f;
  std::array<float, 2> loopLow{};
  std::array<float, 2> loopHigh{};

  double wowPhase = 0.0;
  double wowPhase2 = 0.3;
  double flutterPhase = 0.6;

  // the wobble's displacement per channel, filled in once per sample
  std::array<double, 2> motion{};

  float smoothing = 0.01f;
  float glide = 0.0001f;
  float highPass = 0.01f;
  bool snapToSettings = true;

  std::atomic<bool> clearRequested{false};
  bool clearing = false;
  float fade = 1.0f;
  float fadeStep = 0.001f;
};

} // namespace dusty
