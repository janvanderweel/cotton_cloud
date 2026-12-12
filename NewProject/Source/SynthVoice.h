/*
  ==============================================================================

    SynthVoice.h
    Created: 28 Nov 2025
    Author:  Antigravity

  ==============================================================================
*/

#pragma once

#include "SynthSound.h"
#include <JuceHeader.h>

#include <array>

/** Simple free-running oscillator with a selectable waveform and PolyBLEP
    anti-aliasing on the discontinuous shapes. */
class DustyOscillator {
public:
  enum Waveform { sine = 0, triangle, saw, square, numWaveforms };

  void prepare(double newSampleRate);
  void reset() { phase = 0.0; }

  void setFrequency(double frequencyHz);
  void setWaveform(int newWaveform) { waveform = newWaveform; }

  float getNextSample();
  float getNominalRms() const;

private:
  static float polyBlep(float t, float dt);

  double phase = 0.0;
  double increment = 0.0;
  double sampleRate = 44100.0;
  int waveform = saw;
};

/** Adds a phase-locked stack of upper partials (harmonics 2-7) to the
    oscillator. Most of the stack passes through the ladder filter, with a
    small parallel portion added after it to preserve some brightness. */
class OvertoneGenerator {
public:
  static constexpr int numPartials = 6; // harmonics 2..7

  void prepare(double newSampleRate);
  void reset();

  void setFrequency(double fundamentalHz);
  void setAmount(float newAmount);

  /** 0 = dark (fast roll-off), 1 = bright (near-equal partials). */
  void setBrightness(float newBrightness);

  /** 0 = even harmonics only, 0.5 = balanced, 1 = odd harmonics only. */
  void setBalance(float newBalance);

  /** How many partials sound, 1..6 (harmonics 2..count+1). */
  void setCount(int newCount);

  float getNextSample();
  float getLevelCompensation(float baseRms) const;

private:
  void updateGains();

  std::array<double, numPartials> phases{};
  std::array<double, numPartials> increments{};
  std::array<float, numPartials> targetGains{};
  std::array<float, numPartials> currentGains{};
  std::array<float, numPartials> nyquistFade{};
  double sampleRate = 44100.0;
  float currentAmount = 0.0f;
  float targetAmount = 0.0f;
  float brightness = 0.5f;
  float balance = 0.5f;
  int count = numPartials;
};

/** A small pink-ish noise source that adds air and dust to a layer. It sits
    next to the oscillator, before the ladder filter, so the envelope and
    cutoff shape it exactly like the oscillators. */
class NoiseGenerator {
public:
  void prepare(double newSampleRate);
  void reset();

  /** A different seed per voice and layer keeps the voices from correlating. */
  void setSeed(juce::uint32 newSeed);

  /** 0 = silent, 1 = a clearly audible bed of noise. */
  void setAmount(float newAmount);

  float getNextSample();

private:
  float nextWhite();

  double sampleRate = 44100.0;
  juce::uint32 state = 0x9e3779b9u;

  // three-octave pink filter (Paul Kellet's economy version)
  float pink0 = 0.0f, pink1 = 0.0f, pink2 = 0.0f;

  // 40 Hz DC blocker, so the noise does not add rumble
  float hpPrevIn = 0.0f, hpPrevOut = 0.0f;
  float hpCoeff = 0.994f;

  float currentAmount = 0.0f;
  float targetAmount = 0.0f;
  float levelSmooth = 0.0025f;
};

/** Everything the processor sends a voice once per block. */
struct LayerSettings {
  int waveform = DustyOscillator::saw;
  float attack = 0.1f;
  float decay = 0.1f;
  float sustain = 1.0f;
  float release = 0.4f;
  float cutoff = 2000.0f;
  float resonance = 0.1f;
  float overtone = 0.0f;
  float overtoneBright = 0.5f;
  float overtoneBalance = 0.5f;
  int overtoneCount = OvertoneGenerator::numPartials;
  float noise = 0.0f;
};

class SynthVoice : public juce::SynthesiserVoice {
public:
  static constexpr int numLayers = 2;

  SynthVoice();

  bool canPlaySound(juce::SynthesiserSound *sound) override;
  void startNote(int midiNoteNumber, float velocity,
                 juce::SynthesiserSound *sound,
                 int currentPitchWheelPosition) override;
  void stopNote(float velocity, bool allowTailOff) override;
  void controllerMoved(int controllerNumber, int newControllerValue) override;
  void pitchWheelMoved(int newPitchWheelValue) override;
  void prepareToPlay(double sampleRate, int samplesPerBlock,
                     int outputChannels);
  void renderNextBlock(juce::AudioBuffer<float> &outputBuffer, int startSample,
                       int numSamples) override;

  void updateLayer(int layerIndex, const LayerSettings &settings);
  void setVelocitySensitivity(float amplitude, float filter);
  void setMixRamp(float startMix, float endMix) {
    mixStart = juce::jlimit(0.0f, 1.0f, startMix);
    mixEnd = juce::jlimit(0.0f, 1.0f, endMix);
  }

private:
  struct Layer {
    DustyOscillator oscillator;
    OvertoneGenerator overtones;
    NoiseGenerator noise;
    juce::dsp::LadderFilter<float> filter;
    juce::ADSR adsr;
    juce::ADSR::Parameters adsrParams;
    int waveform = DustyOscillator::saw;
    float cutoff = 2000.0f;
    float resonance = 0.1f;
    float appliedFilterCutoff = -1.0f;
    float currentLevelCompensation = 1.0f;
  };

  void updateFilterCutoff(Layer &layer);

  std::array<Layer, numLayers> layers;

  juce::AudioBuffer<float> synthBuffer;
  juce::AudioBuffer<float> layerBuffer;
  juce::AudioBuffer<float> postFilterOvertoneBuffer;

  float mixStart = 0.5f;
  float mixEnd = 0.5f;
  float noteVelocity = 1.0f;
  float velocityAmplitudeSensitivity = 1.0f;
  float velocityFilterSensitivity = 0.25f;
  juce::Random random;

  bool isPrepared = false;
};
