/*
  ==============================================================================

    Wander.h
    A slow random wander: a value that glides between random targets and never
    repeats. Each voice and layer owns one, so notes drift apart from each
    other. It is not tied to the LFO or the song tempo.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

namespace dusty {

/** Longest and shortest time one move takes, in seconds. */
inline constexpr float minWanderSeconds = 2.0f;
inline constexpr float maxWanderSeconds = 60.0f;
inline constexpr float defaultWanderSeconds = 12.0f;

/** A value between -1 and 1 that glides from one random target to the next.
    Each glide follows a smoothstep curve, so the value is continuous and the
    speed is zero at every target. */
class WanderSource {
public:
  /** Starts at a random place on a random leg, so two sources never begin
      together. */
  void reseed(juce::Random &random) {
    from = randomTarget(random);
    to = randomTarget(random);
    position = random.nextFloat();
    legScale = randomLegScale(random);
  }

  /** Moves on by `seconds`. One move takes about `moveSeconds`, give or take
      a random 40 %, so the targets do not arrive on a beat. The time is read
      on every call, so turning the knob takes effect straight away. Returns
      the new value. */
  float advance(double seconds, float moveSeconds, juce::Random &random) {
    const double safeMove = juce::jmax(0.1f, moveSeconds);
    position += (float)(seconds / (safeMove * (double)legScale));

    while (position >= 1.0f) {
      position -= 1.0f;
      from = to;
      to = randomTarget(random);
      legScale = randomLegScale(random);
    }

    return value();
  }

  float value() const {
    const float t = juce::jlimit(0.0f, 1.0f, position);
    return from + (to - from) * (t * t * (3.0f - 2.0f * t));
  }

private:
  static float randomTarget(juce::Random &random) {
    return random.nextFloat() * 2.0f - 1.0f;
  }

  static float randomLegScale(juce::Random &random) {
    return 0.6f + 0.8f * random.nextFloat();
  }

  float from = 0.0f;
  float to = 0.0f;
  float position = 0.0f;
  float legScale = 1.0f;
};

} // namespace dusty
