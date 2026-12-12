/*
  ==============================================================================

    SynthVoice.cpp
    Created: 28 Nov 2025
    Author:  Antigravity

  ==============================================================================
*/

#include "SynthVoice.h"

#include <cmath>

namespace {

constexpr float preFilterOvertoneShare = 0.85f;
constexpr float postFilterOvertoneShare = 0.15f;
constexpr float overtoneSmoothingCoefficient = 0.0025f;
constexpr float parameterChangeTolerance = 1.0e-6f;

bool parametersDiffer(float a, float b) {
  return std::abs(a - b) > parameterChangeTolerance;
}

} // namespace

//==============================================================================
void DustyOscillator::prepare(double newSampleRate) {
  sampleRate = newSampleRate;
  phase = 0.0;
  increment = 0.0;
}

void DustyOscillator::setFrequency(double frequencyHz) {
  increment = juce::jlimit(0.0, 0.5, frequencyHz / sampleRate);
}

float DustyOscillator::polyBlep(float t, float dt) {
  if (dt <= 0.0f)
    return 0.0f;

  if (t < dt) {
    t /= dt;
    return t + t - t * t - 1.0f;
  }

  if (t > 1.0f - dt) {
    t = (t - 1.0f) / dt;
    return t * t + t + t + 1.0f;
  }

  return 0.0f;
}

float DustyOscillator::getNextSample() {
  const auto t = (float)phase;
  const auto dt = (float)increment;
  float value = 0.0f;

  switch (waveform) {
  case sine:
    value = std::sin(t * juce::MathConstants<float>::twoPi);
    break;

  case triangle:
    value = 4.0f * std::abs(t - 0.5f) - 1.0f;
    break;

  case saw:
    value = 2.0f * t - 1.0f - polyBlep(t, dt);
    break;

  case square:
    value = (t < 0.5f ? 1.0f : -1.0f) + polyBlep(t, dt) -
            polyBlep(std::fmod(t + 0.5f, 1.0f), dt);
    break;

  default:
    break;
  }

  phase += increment;
  if (phase >= 1.0)
    phase -= 1.0;

  return value;
}

float DustyOscillator::getNominalRms() const {
  switch (waveform) {
  case sine:
    return 0.70710678f;
  case triangle:
  case saw:
    return 0.57735027f;
  case square:
    return 1.0f;
  default:
    return 0.70710678f;
  }
}

//==============================================================================
void OvertoneGenerator::prepare(double newSampleRate) {
  sampleRate = newSampleRate;
  nyquistFade.fill(1.0f);
  reset();
}

void OvertoneGenerator::reset() {
  phases.fill(0.0);
  currentAmount = 0.0f;
  currentGains = targetGains;
}

void OvertoneGenerator::setFrequency(double fundamentalHz) {
  // a hair of detune per partial keeps the stack from sounding sterile
  static constexpr double detune[numPartials] = {1.0,     0.9987, 1.0013,
                                                 0.9991,  1.0009, 0.9977};

  const double nyquistLimit = sampleRate * 0.45;

  for (int i = 0; i < numPartials; ++i) {
    const double frequency = fundamentalHz * (i + 2) * detune[i];
    increments[(size_t)i] =
        juce::jlimit(0.0, 0.5, frequency / sampleRate);

    // fade each partial out as it approaches Nyquist
    nyquistFade[(size_t)i] = (float)juce::jlimit(
        0.0, 1.0, (nyquistLimit - frequency) / (sampleRate * 0.08));
  }

  updateGains();
}

void OvertoneGenerator::setAmount(float newAmount) {
  targetAmount = juce::jlimit(0.0f, 1.0f, newAmount);
}

void OvertoneGenerator::setBrightness(float newBrightness) {
  const auto value = juce::jlimit(0.0f, 1.0f, newBrightness);
  if (!parametersDiffer(value, brightness))
    return;

  brightness = value;
  updateGains();
}

void OvertoneGenerator::setBalance(float newBalance) {
  const auto value = juce::jlimit(0.0f, 1.0f, newBalance);
  if (!parametersDiffer(value, balance))
    return;

  balance = value;
  updateGains();
}

void OvertoneGenerator::setCount(int newCount) {
  const auto value = juce::jlimit(1, numPartials, newCount);
  if (value == count)
    return;

  count = value;
  updateGains();
}

void OvertoneGenerator::updateGains() {
  // 0 -> 1/h^2.6 (dark), 1 -> 1/h^0.6 (bright)
  const float tilt = 2.6f - 2.0f * brightness;

  // 0 -> even emphasis, 1 -> odd emphasis
  const float oddness = (balance - 0.5f) * 2.0f;

  std::array<float, numPartials> raw{};
  float sum = 0.0f;

  for (int i = 0; i < numPartials; ++i) {
    if (i >= count)
      continue;

    const int harmonic = i + 2;
    float gain = std::pow((float)harmonic, -tilt);

    // a soft tilt rather than a hard mute, so no setting can go silent
    gain *= (harmonic % 2 == 0) ? (1.0f - 0.9f * oddness)
                                : (1.0f + 0.9f * oddness);

    raw[(size_t)i] = gain;
    sum += gain;
  }

  const float normalise = sum > 0.0f ? 1.0f / sum : 0.0f;

  for (int i = 0; i < numPartials; ++i)
    targetGains[(size_t)i] =
        raw[(size_t)i] * normalise * nyquistFade[(size_t)i];
}

float OvertoneGenerator::getNextSample() {
  currentAmount +=
      (targetAmount - currentAmount) * overtoneSmoothingCoefficient;

  const bool audible = currentAmount > 0.0001f;
  float sum = 0.0f;

  for (int i = 0; i < numPartials; ++i) {
    currentGains[(size_t)i] +=
        (targetGains[(size_t)i] - currentGains[(size_t)i]) *
        overtoneSmoothingCoefficient;

    if (audible)
      sum += currentGains[(size_t)i] *
             std::sin((float)phases[(size_t)i] *
                      juce::MathConstants<float>::twoPi);

    phases[(size_t)i] += increments[(size_t)i];
    if (phases[(size_t)i] >= 1.0)
      phases[(size_t)i] -= 1.0;
  }

  return audible ? sum * currentAmount : 0.0f;
}

float OvertoneGenerator::getLevelCompensation(float baseRms) const {
  const float basePower = baseRms * baseRms;
  float overtonePower = 0.0f;

  for (const auto gain : targetGains)
    overtonePower += gain * gain;

  overtonePower *= 0.5f * targetAmount * targetAmount;

  const float combinedPower = basePower + overtonePower;
  return combinedPower > 0.0f
             ? std::sqrt(basePower / combinedPower)
             : 1.0f;
}

//==============================================================================
void NoiseGenerator::prepare(double newSampleRate) {
  sampleRate = newSampleRate;
  hpCoeff = (float)std::exp(-juce::MathConstants<double>::twoPi * 40.0 /
                            sampleRate);
  levelSmooth = 1.0f - (float)std::exp(-1.0 / (0.012 * sampleRate));
  reset();
}

void NoiseGenerator::reset() {
  pink0 = pink1 = pink2 = 0.0f;
  hpPrevIn = hpPrevOut = 0.0f;
  currentAmount = 0.0f;
}

void NoiseGenerator::setSeed(juce::uint32 newSeed) {
  state = newSeed != 0 ? newSeed : 0x9e3779b9u;
}

void NoiseGenerator::setAmount(float newAmount) {
  targetAmount = juce::jlimit(0.0f, 1.0f, newAmount);
}

float NoiseGenerator::nextWhite() {
  state ^= state << 13;
  state ^= state >> 17;
  state ^= state << 5;

  return (float)(juce::int32)state * (1.0f / 2147483648.0f);
}

float NoiseGenerator::getNextSample() {
  currentAmount += (targetAmount - currentAmount) * levelSmooth;

  // a linear level keeps small amounts audible as a fine dust layer
  const float level = currentAmount;

  if (level < 1.0e-6f)
    return 0.0f;

  const float white = nextWhite();

  // a three-octave pink filter gives noise that sounds natural rather than
  // like a hissy test signal
  pink0 = 0.99765f * pink0 + white * 0.0990460f;
  pink1 = 0.96300f * pink1 + white * 0.2965164f;
  pink2 = 0.57000f * pink2 + white * 1.0526913f;

  const float pink = (pink0 + pink1 + pink2 + white * 0.1848f) * 0.16f;

  // remove the low-frequency energy so the noise cannot muddy the mix
  const float highpassed = pink - hpPrevIn + hpCoeff * hpPrevOut;
  hpPrevIn = pink;
  hpPrevOut = highpassed;

  return juce::jlimit(-1.0f, 1.0f, highpassed) * level;
}

//==============================================================================
SynthVoice::SynthVoice() {
  // the default juce::Random seed is 1 for every instance, which would make
  // all voices drift and hiss in lockstep
  random.setSeedRandomly();

  const auto noiseSeed = (juce::uint32)random.nextInt64();
  layers[0].noise.setSeed(noiseSeed);
  layers[1].noise.setSeed(noiseSeed ^ 0x85ebca6bu);
}

bool SynthVoice::canPlaySound(juce::SynthesiserSound *sound) {
  return dynamic_cast<SynthSound *>(sound) != nullptr;
}

void SynthVoice::startNote(int midiNoteNumber, float velocity,
                           juce::SynthesiserSound *sound,
                           int currentPitchWheelPosition) {
  juce::ignoreUnused(sound, currentPitchWheelPosition);
  noteVelocity = juce::jlimit(0.0f, 1.0f, velocity);

  const auto frequency =
      juce::MidiMessage::getMidiNoteInHertz(midiNoteNumber);

  for (auto &layer : layers) {
    // a touch of per-note drift keeps the two layers from sounding sterile
    const auto drift =
        1.0f + (random.nextFloat() - 0.5f) * 0.006f;

    layer.oscillator.setFrequency(frequency * drift);
    layer.oscillator.reset();
    layer.overtones.setFrequency(frequency * drift);
    layer.overtones.reset();
    layer.currentLevelCompensation = 1.0f;
    layer.noise.reset();
    layer.filter.reset();
    updateFilterCutoff(layer);
    layer.adsr.reset();
    layer.adsr.noteOn();
  }
}

void SynthVoice::stopNote(float velocity, bool allowTailOff) {
  juce::ignoreUnused(velocity);

  for (auto &layer : layers)
    layer.adsr.noteOff();

  if (!allowTailOff) {
    for (auto &layer : layers)
      layer.adsr.reset();
    clearCurrentNote();
  }
}

void SynthVoice::controllerMoved(int controllerNumber, int newControllerValue) {
  juce::ignoreUnused(controllerNumber, newControllerValue);
}

void SynthVoice::pitchWheelMoved(int newPitchWheelValue) {
  juce::ignoreUnused(newPitchWheelValue);
}

void SynthVoice::prepareToPlay(double sampleRate, int samplesPerBlock,
                               int outputChannels) {
  juce::dsp::ProcessSpec spec;
  spec.maximumBlockSize = (juce::uint32)samplesPerBlock;
  spec.sampleRate = sampleRate;
  spec.numChannels = (juce::uint32)outputChannels;

  for (auto &layer : layers) {
    layer.oscillator.prepare(sampleRate);
    layer.oscillator.setWaveform(DustyOscillator::saw);

    layer.overtones.prepare(sampleRate);
    layer.noise.prepare(sampleRate);

    layer.filter.prepare(spec);
    layer.filter.setMode(juce::dsp::LadderFilterMode::LPF24);
    layer.filter.setCutoffFrequencyHz(2000.0f);
    layer.filter.setResonance(0.1f);
    layer.appliedFilterCutoff = -1.0f;
    updateFilterCutoff(layer);

    layer.adsr.setSampleRate(sampleRate);
    layer.adsrParams = {0.1f, 0.1f, 1.0f, 0.4f};
    layer.adsr.setParameters(layer.adsrParams);
  }

  synthBuffer.setSize(outputChannels, samplesPerBlock, false, false, true);
  layerBuffer.setSize(outputChannels, samplesPerBlock, false, false, true);
  postFilterOvertoneBuffer.setSize(outputChannels, samplesPerBlock, false,
                                   false, true);

  isPrepared = true;
}

void SynthVoice::renderNextBlock(juce::AudioBuffer<float> &outputBuffer,
                                 int startSample, int numSamples) {
  if (!isPrepared || !isVoiceActive())
    return;

  const int numOutputChannels = outputBuffer.getNumChannels();

  synthBuffer.setSize(numOutputChannels, numSamples, false, false, true);
  synthBuffer.clear();
  layerBuffer.setSize(numOutputChannels, numSamples, false, false, true);
  postFilterOvertoneBuffer.setSize(numOutputChannels, numSamples, false, false,
                                   true);

  bool anyEnvelopeActive = false;

  for (int layerIndex = 0; layerIndex < numLayers; ++layerIndex) {
    auto &layer = layers[(size_t)layerIndex];

    if (!layer.adsr.isActive())
      continue;

    anyEnvelopeActive = true;

    layerBuffer.clear();
    postFilterOvertoneBuffer.clear();

    for (int sample = 0; sample < numSamples; ++sample) {
      const auto overtone = layer.overtones.getNextSample();
      const auto value = layer.oscillator.getNextSample() +
                         preFilterOvertoneShare * overtone +
                         layer.noise.getNextSample();
      for (int channel = 0; channel < numOutputChannels; ++channel) {
        layerBuffer.setSample(channel, sample, value);
        postFilterOvertoneBuffer.setSample(
            channel, sample, postFilterOvertoneShare * overtone);
      }
    }

    juce::dsp::AudioBlock<float> layerBlock(layerBuffer);
    layer.filter.process(
        juce::dsp::ProcessContextReplacing<float>(layerBlock));

    for (int channel = 0; channel < numOutputChannels; ++channel)
      layerBuffer.addFrom(
          channel, 0, postFilterOvertoneBuffer.getReadPointer(channel),
          numSamples);

    layer.adsr.applyEnvelopeToBuffer(layerBuffer, 0, numSamples);
    const float velocityGain =
        1.0f - velocityAmplitudeSensitivity * (1.0f - noteVelocity);
    layerBuffer.applyGain(velocityGain);

    const float compensationStart = layer.currentLevelCompensation;
    const float compensationTarget = layer.overtones.getLevelCompensation(
        layer.oscillator.getNominalRms());
    const float compensationEnd =
        compensationTarget +
        (compensationStart - compensationTarget) *
            std::pow(1.0f - overtoneSmoothingCoefficient,
                     (float)numSamples);

    for (int channel = 0; channel < numOutputChannels; ++channel)
      layerBuffer.applyGainRamp(channel, 0, numSamples, compensationStart,
                                compensationEnd);

    layer.currentLevelCompensation = compensationEnd;

    const auto gainStart = (layerIndex == 0) ? 1.0f - mixStart : mixStart;
    const auto gainEnd = (layerIndex == 0) ? 1.0f - mixEnd : mixEnd;

    for (int channel = 0; channel < numOutputChannels; ++channel)
      synthBuffer.addFromWithRamp(channel, 0,
                                  layerBuffer.getReadPointer(channel),
                                  numSamples, gainStart, gainEnd);
  }

  if (!anyEnvelopeActive) {
    clearCurrentNote();
    return;
  }

  for (int channel = 0; channel < numOutputChannels; ++channel)
    outputBuffer.addFrom(channel, startSample, synthBuffer, channel, 0,
                         numSamples);
}

void SynthVoice::updateLayer(int layerIndex, const LayerSettings &settings) {
  if (layerIndex < 0 || layerIndex >= numLayers)
    return;

  auto &layer = layers[(size_t)layerIndex];

  if (parametersDiffer(layer.cutoff, settings.cutoff)) {
    layer.cutoff = settings.cutoff;
    updateFilterCutoff(layer);
  }

  if (layer.waveform != settings.waveform) {
    layer.waveform = settings.waveform;
    layer.oscillator.setWaveform(settings.waveform);
  }

  layer.overtones.setAmount(settings.overtone);
  layer.overtones.setBrightness(settings.overtoneBright);
  layer.overtones.setBalance(settings.overtoneBalance);
  layer.overtones.setCount(settings.overtoneCount);
  layer.noise.setAmount(settings.noise);

  if (parametersDiffer(layer.adsrParams.attack, settings.attack) ||
      parametersDiffer(layer.adsrParams.decay, settings.decay) ||
      parametersDiffer(layer.adsrParams.sustain, settings.sustain) ||
      parametersDiffer(layer.adsrParams.release, settings.release)) {
    layer.adsrParams.attack = settings.attack;
    layer.adsrParams.decay = settings.decay;
    layer.adsrParams.sustain = settings.sustain;
    layer.adsrParams.release = settings.release;
    layer.adsr.setParameters(layer.adsrParams);
  }

  if (parametersDiffer(layer.resonance, settings.resonance)) {
    layer.resonance = settings.resonance;
    layer.filter.setResonance(settings.resonance);
  }
}

void SynthVoice::setVelocitySensitivity(float amplitude, float filter) {
  const auto newAmplitude = juce::jlimit(0.0f, 1.0f, amplitude);
  const auto newFilter = juce::jlimit(0.0f, 1.0f, filter);
  if (!parametersDiffer(newAmplitude, velocityAmplitudeSensitivity) &&
      !parametersDiffer(newFilter, velocityFilterSensitivity))
    return;

  velocityAmplitudeSensitivity = newAmplitude;
  velocityFilterSensitivity = newFilter;

  for (auto &layer : layers)
    updateFilterCutoff(layer);
}

void SynthVoice::updateFilterCutoff(Layer &layer) {
  const float offsetOctaves =
      (noteVelocity - 0.5f) * 4.0f * velocityFilterSensitivity;
  const float cutoff =
      juce::jlimit(20.0f, 20000.0f, layer.cutoff * std::exp2(offsetOctaves));
  if (parametersDiffer(cutoff, layer.appliedFilterCutoff)) {
    layer.filter.setCutoffFrequencyHz(cutoff);
    layer.appliedFilterCutoff = cutoff;
  }
}
