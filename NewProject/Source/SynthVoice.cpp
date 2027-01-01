/*
  ==============================================================================

    SynthVoice.cpp
    Created: 28 Nov 2025
    Author:  Antigravity

  ==============================================================================
*/

#include "SynthVoice.h"
#include "MixModulation.h"

#include <cmath>

namespace {

/** Maps the 14-bit wheel position (8192 = centre) to semitones. */
float pitchBendFromWheel(int wheelPosition, float rangeSemitones) {
  return ((float)wheelPosition - 8192.0f) / 8192.0f * rangeSemitones;
}

constexpr float preFilterOvertoneShare = 0.85f;
constexpr float postFilterOvertoneShare = 0.15f;
constexpr float overtoneSmoothingCoefficient = 0.0025f;
constexpr float parameterChangeTolerance = 1.0e-6f;

// The ladder's saturation. juce::dsp::LadderFilter rests at 1.2 and the code
// never moved it, so the filter behaved the same however it was played: a
// resonant sweep whistled politely instead of growling.
//
// Resonance now drives it, and the resting figure is left where JUCE puts it.
// That split is deliberate. Most of the overtone stack (see
// preFilterOvertoneShare) goes through this filter, so saturating it at rest
// muddies the texture engine, which is the instrument's own voice: measured
// on the wander texture test, a resting drive of 1.6 cut the wander's effect
// on brightness by about a third and added a level-dependent movement that
// nothing asked for. Resonance, by contrast, is the player asking for exactly
// this, so it is free to push hard.
//
// JUCE compensates level for drive (gain = drive^-2.642 * 0.6103 + 0.3903),
// so none of this makes a layer louder.
//
// Velocity deliberately stays out of it: VEL FILTER is the player's own
// velocity-to-filter control, and a second, hidden velocity path would make
// the filter's response harder to predict.
constexpr float restingLadderDrive = 1.2f;
constexpr float resonanceLadderDrive = 1.4f;

float ladderDriveFor(float resonance) {
  return restingLadderDrive +
         resonanceLadderDrive * juce::jlimit(0.0f, 1.0f, resonance);
}

// where the shark-tooth peaks: 0.5 is a triangle, 1.0 a saw
constexpr float sharkToothPeak = 0.75f;
constexpr float widePulseWidth = 1.0f / 3.0f;
constexpr float narrowPulseWidth = 0.25f;

// how far the filter envelope can sweep the cutoff at full amount
constexpr float filterEnvelopeOctaves = 5.0f;

// how far the wander moves things at its full amount
constexpr float wanderCutoffOctaves = 1.0f;  // either way
constexpr float wanderBrightnessRange = 0.5f; // either way
constexpr float wanderEnvelopeShrink = 0.8f; // down from the set amount

// the filter envelope and cutoff are updated this often
constexpr int controlStep = 16;
// glide steps are this long; overtone gains are recomputed at each one
constexpr int glideStep = 32;

// the ladder and notch filters trade places over this many samples
constexpr float notchFadeSamples = 512.0f;

// the layer fades out and in over this many samples around a ladder mode change
constexpr float modeChangeFadeSamples = 128.0f;

// Level trim per filter type, so changing type does not change the loudness
// much. Measured on a saw with the default cutoff, relative to LP24.
constexpr std::array<float, dusty::numFilterTypes> filterTypeGain{
    {1.0f, 1.0f, 2.2f, 3.0f, 0.75f}};

// TIDE sweeps the pitch of this layer, which is what moves a hard sync
constexpr size_t tidePitchLayer = 1;

/** Equal-power pan with unity gain at the centre, so a centred layer is as
    loud as before panning existed. */
std::array<float, 2> panGains(float pan) {
  const float angle =
      (juce::jlimit(-1.0f, 1.0f, pan) + 1.0f) * juce::MathConstants<float>::pi *
      0.25f;
  const float scale = juce::MathConstants<float>::sqrt2;
  return {{scale * std::cos(angle), scale * std::sin(angle)}};
}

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

float DustyOscillator::pulse(float t, float dt, float width) {
  const float shifted = std::fmod(t + 1.0f - width, 1.0f);
  const float value = (t < width ? 1.0f : -1.0f) + polyBlep(t, dt) -
                      polyBlep(shifted, dt);

  // remove the DC offset a narrow pulse carries
  return value - (2.0f * width - 1.0f);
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
    value = pulse(t, dt, 0.5f);
    break;

  case sharkTooth:
    value = t < sharkToothPeak
                ? -1.0f + 2.0f * t / sharkToothPeak
                : 1.0f - 2.0f * (t - sharkToothPeak) / (1.0f - sharkToothPeak);
    break;

  case widePulse:
    value = pulse(t, dt, widePulseWidth);
    break;

  case narrowPulse:
    value = pulse(t, dt, narrowPulseWidth);
    break;

  default:
    break;
  }

  phase += increment;
  wrapped = phase >= 1.0;
  if (wrapped)
    phase -= 1.0;

  return value;
}

float DustyOscillator::getNextPhaseModulatedSine(double offsetCycles) {
  const auto value = (float)std::sin((phase + offsetCycles) *
                                     juce::MathConstants<double>::twoPi);

  phase += increment;
  wrapped = phase >= 1.0;
  if (wrapped)
    phase -= 1.0;

  return value;
}

float DustyOscillator::getNominalRms() const {
  switch (waveform) {
  case sine:
    return 0.70710678f;
  case triangle:
  case saw:
  case sharkTooth:
    return 0.57735027f;
  case square:
    return 1.0f;
  case widePulse: // sqrt(1 - (2w - 1)^2) once the DC offset is removed
    return 0.94280904f;
  case narrowPulse:
    return 0.86602540f;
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

void OvertoneGenerator::setPartialLevel(int index, float level) {
  if (index < 0 || index >= numPartials)
    return;

  const auto wanted = juce::jlimit(0.0f, 1.0f, level);

  if (std::abs(partialLevels[(size_t)index] - wanted) < 1.0e-6f)
    return;

  partialLevels[(size_t)index] = wanted;
  updateGains();
}

void OvertoneGenerator::updateGains() {
  // The faders say what shape the stack has; BRIGHT tilts that shape up or
  // down the spectrum, so one knob still sweeps the whole thing the way it
  // always did while the faders reach each partial on their own.
  // 0 -> 1/h^2.6 (dark), 1 -> 1/h^0.6 (bright)
  const float tilt = 2.6f - 2.0f * brightness;

  std::array<float, numPartials> raw{};
  float sum = 0.0f;

  for (int i = 0; i < numPartials; ++i) {
    const int harmonic = i + 2;
    const float gain =
        partialLevels[(size_t)i] * std::pow((float)harmonic, -tilt);

    raw[(size_t)i] = gain;
    sum += gain;
  }

  // the stack keeps one overall loudness however the faders are set, so
  // AMOUNT stays the only thing that decides how much of it is heard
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

void OvertoneGenerator::lockToFundamental(double fundamentalPhase) {
  for (int i = 0; i < numPartials; ++i) {
    const double phase = fundamentalPhase * (double)(i + 2);
    phases[(size_t)i] = phase - std::floor(phase);
  }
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
  seedFromRandom();
}

void SynthVoice::setBendRange(float semitones) {
  if (std::abs(semitones - bendRange) < 1.0e-4f)
    return;

  bendRange = semitones;
  bendRatio = std::exp2(
      (double)pitchBendFromWheel(lastWheelPosition, bendRange) / 12.0);

  if (isVoiceActive())
    applyFrequencies();
}

void SynthVoice::setRandomSeed(juce::int64 newSeed) {
  random.setSeed(newSeed);
  seedFromRandom();
}

void SynthVoice::seedFromRandom() {
  lfoOffset = random.nextFloat();

  for (auto &source : wanderSources)
    source.reseed(random);

  const auto noiseSeed = (juce::uint32)random.nextInt64();
  layers[0].noise.setSeed(noiseSeed);
  layers[1].noise.setSeed(noiseSeed ^ 0x85ebca6bu);
}

bool SynthVoice::canPlaySound(juce::SynthesiserSound *sound) {
  return dynamic_cast<SynthSound *>(sound) != nullptr;
}

void SynthVoice::finishNote() {
  clearCurrentNote();
  lfoOffset = random.nextFloat();
}

void SynthVoice::startNote(int midiNoteNumber, float velocity,
                           juce::SynthesiserSound *sound,
                           int currentPitchWheelPosition) {
  juce::ignoreUnused(sound);
  noteVelocity = juce::jlimit(0.0f, 1.0f, velocity);
  baseFrequency = juce::MidiMessage::getMidiNoteInHertz(midiNoteNumber);
  keyOffsetOctaves = (float)std::log2(baseFrequency / 261.6256);
  lastWheelPosition = currentPitchWheelPosition;
  bendRatio = std::exp2(
      (double)pitchBendFromWheel(currentPitchWheelPosition, bendRange) / 12.0);

  for (auto &layer : layers) {
    // a touch of per-note drift keeps the two layers from sounding sterile
    layer.drift = 1.0f + (random.nextFloat() - 0.5f) * 0.006f;
    layer.glideOffsetSemitones = 0.0f;
    layer.glideSamplesLeft = 0;
    layer.panGains = layer.targetPanGains;
  }

  layers[tidePitchLayer].pitchModSemitones = pitchModStart;

  // every note wanders from a place of its own
  for (auto &source : wanderSources)
    source.reseed(random);

  // every note starts fresh
  noteAgeSeconds = 0.0;
  fermentLevel = 0.0f;
  fermentLow = {};
  fermentLow2 = {};
  driftDepth = drift = driftTarget = 0.0f;
  driftSamplesLeft = 0;
  crumbleGain = crumbleTarget = 1.0f;
  grainSamplesLeft = 0;

  for (auto &line : driftLines)
    std::fill(line.begin(), line.end(), 0.0f);

  const double previousFrequency = glide != nullptr ? glide->lastFrequency : 0.0;
  if (glide != nullptr)
    glide->lastFrequency = baseFrequency;

  startGlide(previousFrequency);
  applyFrequencies();

  for (auto &layer : layers) {
    layer.oscillator.reset();

    for (size_t i = 0; i < layer.thickCopies.size(); ++i) {
      layer.thickCopies[i].reset();
      layer.thickCopies[i].setPhase((double)(i + 1) /
                                    (double)(layer.thickCopies.size() + 1));
    }

    layer.subOscillator.reset();
    layer.overtones.reset();
    layer.currentLevelCompensation = 1.0f;
    layer.noise.reset();
    layer.filter.reset();
    applyPendingLadderMode(layer);
    layer.duck = 1.0f;
    layer.notch.reset();
    layer.notchMix = layer.filterType == dusty::filterNotch ? 1.0f : 0.0f;
    layer.notchRunning = layer.notchMix > 0.0f;
    layer.filterEnvelope = 0.0f;
    updateFilterCutoff(layer);
    layer.adsr.reset();
    layer.adsr.noteOn();
    layer.filterAdsr.reset();
    layer.filterAdsr.noteOn();
  }
}

void SynthVoice::startGlide(double fromFrequency) {
  if (glide == nullptr || glide->timeSeconds <= 0.0f || fromFrequency <= 0.0)
    return;

  const auto offset = (float)(12.0 * std::log2(fromFrequency / baseFrequency));
  const int samples = juce::jmax(1, (int)(glide->timeSeconds * sampleRate));

  for (auto &layer : layers) {
    layer.glideOffsetSemitones = offset;
    layer.glideSamplesLeft = samples;
  }
}

void SynthVoice::glideToNote(int midiNoteNumber) {
  // the pitch the layers are at right now, glide included
  const double currentFrequency =
      baseFrequency * std::exp2((double)layers[0].glideOffsetSemitones / 12.0);

  baseFrequency = juce::MidiMessage::getMidiNoteInHertz(midiNoteNumber);
  keyOffsetOctaves = (float)std::log2(baseFrequency / 261.6256);

  if (glide != nullptr)
    glide->lastFrequency = baseFrequency;

  for (auto &layer : layers) {
    layer.glideOffsetSemitones = 0.0f;
    layer.glideSamplesLeft = 0;
  }

  startGlide(currentFrequency);
  applyFrequencies();
}

void SynthVoice::stopNote(float velocity, bool allowTailOff) {
  juce::ignoreUnused(velocity);

  for (auto &layer : layers) {
    layer.adsr.noteOff();
    layer.filterAdsr.noteOff();
  }

  if (!allowTailOff) {
    for (auto &layer : layers) {
      layer.adsr.reset();
      layer.filterAdsr.reset();
    }
    finishNote();
  }
}

void SynthVoice::controllerMoved(int controllerNumber, int newControllerValue) {
  juce::ignoreUnused(controllerNumber, newControllerValue);
}

void SynthVoice::pitchWheelMoved(int newPitchWheelValue) {
  lastWheelPosition = newPitchWheelValue;
  bendRatio =
      std::exp2((double)pitchBendFromWheel(newPitchWheelValue, bendRange) /
                12.0);
  applyFrequencies();
}

/** Works out how loud the detuned copies are, how far out they sit and what
    gain keeps the sum level with a single oscillator.

    THICK rises as the square of the knob, so the low end of the travel has the
    resolution: that is where the beating is slow enough to hear as movement
    rather than as a wash. At zero the copies are silent and the normalising
    gain is exactly one, so a layer sounds precisely as it did before THICK
    existed.

    A layer hard-synced to another ignores THICK. Sync resets the oscillator's
    phase from its master on every cycle, which would pull the copies back into
    step and cancel the detune, leaving only a level change. */
void SynthVoice::applyThick(Layer &layer, float amount) {
  const bool synced = &layer == &layers[1] && syncEnabled;
  const float wanted = synced ? 0.0f : juce::jlimit(0.0f, 1.0f, amount);
  const float gain = wanted * wanted;
  const float cents = dusty::maxThickCents * gain;

  if (!parametersDiffer(layer.thickGain, gain) &&
      !parametersDiffer(layer.thickCents, cents))
    return;

  layer.thickGain = gain;
  layer.thickCents = cents;

  // copies are only partly correlated with the centre, so their powers add;
  // dividing by the root keeps the level steady as they fade in
  layer.thickNormalise =
      1.0f / std::sqrt(1.0f + (float)layer.thickCopies.size() * gain * gain);

  applyFrequency(layer);
}

void SynthVoice::applyFrequency(Layer &layer) {
  const double frequency =
      baseFrequency * layer.drift * bendRatio * layer.tuneRatio *
      std::exp2((double)(layer.glideOffsetSemitones +
                         layer.pitchModSemitones) /
                12.0);

  layer.oscillator.setFrequency(frequency);
  layer.overtones.setFrequency(frequency);
  layer.subOscillator.setFrequency(frequency * 0.5);

  // the copies sit either side of the centre pitch, the first pair furthest
  // out, so the centre pitch stays true however far they spread
  for (size_t i = 0; i < layer.thickCopies.size(); ++i) {
    const int step = (int)(i / 2) + 1;
    const float cents = layer.thickCents * (float)step /
                        (float)dusty::numThickCopies;
    const double ratio = std::exp2((double)((i % 2 == 0) ? cents : -cents) /
                                   1200.0);
    layer.thickCopies[i].setFrequency(frequency * ratio);
  }
}

void SynthVoice::applyFrequencies() {
  for (auto &layer : layers)
    applyFrequency(layer);
}

void SynthVoice::prepareToPlay(double newSampleRate, int samplesPerBlock,
                               int outputChannels) {
  sampleRate = newSampleRate;

  juce::dsp::ProcessSpec spec;
  spec.maximumBlockSize = (juce::uint32)samplesPerBlock;
  spec.sampleRate = newSampleRate;
  spec.numChannels = (juce::uint32)juce::jmax(1, outputChannels);

  for (auto &layer : layers) {
    layer.oscillator.prepare(newSampleRate);
    layer.oscillator.setWaveform(DustyOscillator::saw);

    for (auto &copy : layer.thickCopies) {
      copy.prepare(newSampleRate);
      copy.setWaveform(DustyOscillator::saw);
    }

    // the sub is always a sine, whatever the layer's waveform: it is there
    // for weight underneath, not for harmonics of its own
    layer.subOscillator.prepare(newSampleRate);
    layer.subOscillator.setWaveform(DustyOscillator::sine);

    layer.overtones.prepare(newSampleRate);
    layer.noise.prepare(newSampleRate);

    layer.filter.prepare(spec);
    layer.filter.setMode(juce::dsp::LadderFilterMode::LPF24);
    layer.ladderMode = (int)juce::dsp::LadderFilterMode::LPF24;
    layer.pendingLadderMode = -1;
    layer.duck = 1.0f;
    layer.filter.setCutoffFrequencyHz(2000.0f);
    layer.filter.setResonance(0.1f);
    layer.filter.setDrive(ladderDriveFor(0.1f));
    layer.notch.prepare(newSampleRate, spec.numChannels);
    layer.notchMix = 0.0f;
    layer.notchRunning = false;
    layer.appliedFilterCutoff = -1.0f;
    updateFilterCutoff(layer);

    layer.adsr.setSampleRate(newSampleRate);
    layer.filterAdsr.setSampleRate(newSampleRate);
    layer.adsrParams = {0.1f, 0.1f, 1.0f, 0.4f};
    layer.filterAdsrParams = {0.1f, 0.1f, 1.0f, 0.4f};
    layer.adsr.setParameters(layer.adsrParams);
    layer.filterAdsr.setParameters(layer.filterAdsrParams);
  }

  maxBlockSize = juce::jmax(1, samplesPerBlock);
  numPreparedChannels = juce::jmax(1, outputChannels);

  synthBuffer.setSize(numPreparedChannels, maxBlockSize);
  layerBuffer.setSize(numPreparedChannels, maxBlockSize);
  postFilterOvertoneBuffer.setSize(numPreparedChannels, maxBlockSize);
  notchBuffer.setSize(numPreparedChannels, maxBlockSize);
  synthBuffer.clear();
  layerBuffer.clear();
  postFilterOvertoneBuffer.clear();
  syncFraction.assign((size_t)maxBlockSize, -1.0f);
  mainEnvCurve.assign((size_t)maxBlockSize, 1.0f);
  mixCurve.assign((size_t)maxBlockSize, 0.5f);
  masterSignal.assign((size_t)maxBlockSize, 0.0f);

  // room for the ferment's pitch waver, which delays by up to 5 ms
  for (auto &line : driftLines)
    line.assign((size_t)std::ceil(0.006 * newSampleRate) + 4, 0.0f);

  driftWrite = 0;

  isPrepared = true;
}

void SynthVoice::renderNextBlock(juce::AudioBuffer<float> &outputBuffer,
                                 int startSample, int numSamples) {
  if (!isPrepared || !isVoiceActive())
    return;

  const int numChannels =
      juce::jmin(outputBuffer.getNumChannels(), numPreparedChannels);

  // hosts may send blocks larger than the size announced in prepareToPlay,
  // so work in chunks that fit the preallocated buffers
  bool anyEnvelopeActive = false;

  advanceWander(numSamples);

  // where this block sits in the LFO cycle; the block may have crossed the
  // wrap point, so the span is kept running forwards
  double phaseSpan = mixEndPhase - mixStartPhase;
  if (phaseSpan < 0.0)
    phaseSpan += 1.0;

  for (int done = 0; done < numSamples; done += maxBlockSize) {
    const int chunk = juce::jmin(maxBlockSize, numSamples - done);
    const float startPosition = (float)done / (float)numSamples;
    const float endPosition = (float)(done + chunk) / (float)numSamples;

    anyEnvelopeActive |= renderChunk(
        outputBuffer, startSample + done, chunk, numChannels,
        mixStartPhase + phaseSpan * startPosition,
        mixStartPhase + phaseSpan * endPosition,
        juce::jmap(startPosition, pitchModStart, pitchModEnd),
        juce::jmap(endPosition, pitchModStart, pitchModEnd));
  }

  if (!anyEnvelopeActive)
    finishNote();
}

bool SynthVoice::renderChunk(juce::AudioBuffer<float> &outputBuffer,
                             int startSample, int numSamples, int numChannels,
                             double phaseStart, double phaseEnd,
                             float startPitchMod, float endPitchMod) {
  synthBuffer.clear(0, numSamples);
  masterRendered = false;

  bool anyEnvelopeActive = false;

  // the main layer's envelope is what scales the blend depth; once its note
  // has gone, layer B's tail keeps breathing at the full depth
  if (!layers[0].adsr.isActive()) {
    std::fill(mainEnvCurve.begin(), mainEnvCurve.begin() + numSamples, 1.0f);
    buildMixCurve(numSamples, phaseStart, phaseEnd);
  }

  for (int layerIndex = 0; layerIndex < numLayers; ++layerIndex) {
    auto &layer = layers[(size_t)layerIndex];

    if (!layer.adsr.isActive())
      continue;

    anyEnvelopeActive = true;

    const bool isMaster = layerIndex == 0;
    const bool isSlave = layerIndex == 1 && syncEnabled && masterRendered;

    auto *layerData = layerBuffer.getWritePointer(0);
    auto *postData = postFilterOvertoneBuffer.getWritePointer(0);

    for (int sample = 0; sample < numSamples; ++sample) {
      bool pitchChanged = false;

      if (layer.glideSamplesLeft > 0 && sample % glideStep == 0) {
        const int step = juce::jmin(glideStep, layer.glideSamplesLeft);
        layer.glideOffsetSemitones *=
            1.0f - (float)step / (float)layer.glideSamplesLeft;
        layer.glideSamplesLeft -= step;

        if (layer.glideSamplesLeft == 0)
          layer.glideOffsetSemitones = 0.0f;

        pitchChanged = true;
      }

      if (layerIndex == (int)tidePitchLayer && sample % glideStep == 0) {
        const float semitones = juce::jmap((float)sample / (float)numSamples,
                                           startPitchMod, endPitchMod);

        if (parametersDiffer(semitones, layer.pitchModSemitones)) {
          layer.pitchModSemitones = semitones;
          pitchChanged = true;
        }
      }

      if (pitchChanged)
        applyFrequency(layer);

      const auto overtone = layer.overtones.getNextSample();

      // THICK sums detuned copies around the centre oscillator. Hard sync
      // resets layer B's phase from layer A on every cycle, which would drag
      // the copies back into step and undo the detune, so a synced layer
      // ignores THICK (see applyThick).
      // In FM, layer B is a sine carrier whose phase layer A pushes about.
      // The modulator is A after its own filter and envelope, so A's CUTOFF
      // decides how bright the FM gets and A's envelope makes the FM depth
      // follow it, which is why FM needs no depth control of its own.
      float oscillatorSample =
          (mixMode == dusty::mixModeFm && layerIndex == 1)
              ? layer.oscillator.getNextPhaseModulatedSine(
                    (double)(dusty::maxFmIndex * masterSignal[(size_t)sample]))
              : layer.oscillator.getNextSample();

      if (layer.thickGain > 0.0f) {
        float copies = 0.0f;

        for (auto &copy : layer.thickCopies)
          copies += copy.getNextSample();

        oscillatorSample =
            (oscillatorSample + layer.thickGain * copies) * layer.thickNormalise;
      }

      // The sub runs before the filter like everything else in the layer, so
      // the cutoff and the envelope shape it the same way. It is a plain sine
      // an octave down: weight underneath, no harmonics of its own.
      if (layer.subGain > 0.0f)
        oscillatorSample += layer.subGain * layer.subOscillator.getNextSample();

      layerData[sample] = oscillatorSample +
                          preFilterOvertoneShare * overtone +
                          layer.noise.getNextSample();
      postData[sample] = postFilterOvertoneShare * overtone;

      if (isMaster)
        syncFraction[(size_t)sample] =
            layer.oscillator.didWrap() ? (float)layer.oscillator.wrapFraction()
                                       : -1.0f;

      if (isSlave && syncFraction[(size_t)sample] >= 0.0f) {
        // restart the cycle, keeping the sub-sample position of the reset
        layer.oscillator.setPhase((double)syncFraction[(size_t)sample] *
                                  layer.oscillator.getIncrement());
        layer.overtones.lockToFundamental(layer.oscillator.getPhase());
      }
    }

    if (isMaster)
      masterRendered = true;

    // every channel carries the same signal
    for (int channel = 1; channel < numChannels; ++channel) {
      juce::FloatVectorOperations::copy(layerBuffer.getWritePointer(channel),
                                        layerData, numSamples);
      juce::FloatVectorOperations::copy(
          postFilterOvertoneBuffer.getWritePointer(channel), postData,
          numSamples);
    }

    // the cutoff follows the filter envelope in small steps
    for (int start = 0; start < numSamples; start += controlStep) {
      const int length = juce::jmin(controlStep, numSamples - start);

      for (int i = 0; i < length; ++i) {
        layer.filterEnvelope = layer.filterAdsr.getNextSample();

        if (isMaster)
          mainEnvCurve[(size_t)(start + i)] = layer.filterEnvelope;
      }

      updateFilterCutoff(layer);

      processFilterStep(layer, start, length, numChannels);
    }

    // with the main layer's envelope read, the blend curve is ready
    if (isMaster)
      buildMixCurve(numSamples, phaseStart, phaseEnd);

    for (int channel = 0; channel < numChannels; ++channel)
      layerBuffer.addFrom(
          channel, 0, postFilterOvertoneBuffer.getReadPointer(channel),
          numSamples);

    layer.adsr.applyEnvelopeToBuffer(layerBuffer, 0, numSamples);

    // layer A's finished signal, which RING multiplies layer B by. Taken
    // before pan and the blend, so it is the layer itself rather than its
    // share of the output.
    if (isMaster && (mixMode == dusty::mixModeRing ||
                     mixMode == dusty::mixModeFm))
      std::copy(layerBuffer.getReadPointer(0),
                layerBuffer.getReadPointer(0) + numSamples,
                masterSignal.begin());
    const float velocityGain =
        1.0f - velocityAmplitudeSensitivity * (1.0f - noteVelocity);
    layerBuffer.applyGain(0, numSamples, velocityGain);

    const float compensationStart = layer.currentLevelCompensation;
    const float compensationTarget =
        layer.overtones.getLevelCompensation(layer.oscillator.getNominalRms()) *
        filterTypeGain[(size_t)layer.filterType];
    const float compensationEnd =
        compensationTarget +
        (compensationStart - compensationTarget) *
            std::pow(1.0f - overtoneSmoothingCoefficient,
                     (float)numSamples);

    for (int channel = 0; channel < numChannels; ++channel)
      layerBuffer.applyGainRamp(channel, 0, numSamples, compensationStart,
                                compensationEnd);

    layer.currentLevelCompensation = compensationEnd;

    // the blend follows the LFO sample by sample, scaled by the main
    // layer's filter envelope, and the pan ramps across the chunk
    const float tStep =
        numSamples > 1 ? 1.0f / (float)(numSamples - 1) : 0.0f;

    for (int channel = 0; channel < numChannels; ++channel) {
      const size_t side = (size_t)juce::jmin(channel, 1);
      const bool stereoPan = numChannels == 2;
      const float panStart = stereoPan ? layer.panGains[side] : 1.0f;
      const float panEnd = stereoPan ? layer.targetPanGains[side] : 1.0f;
      const float panDelta = panEnd - panStart;

      const auto *src = layerBuffer.getReadPointer(channel);
      auto *dst = synthBuffer.getWritePointer(channel);

      // In RING the fader runs from layer A alone to the two layers
      // multiplied, so layer B reaches the output only through the product.
      // Layer A fades out across the fader exactly as it does in BLEND, which
      // is what keeps the fader meaning one thing in both modes.
      const bool ringing = mixMode == dusty::mixModeRing && layerIndex == 1;

      for (int sample = 0; sample < numSamples; ++sample) {
        const float t = (float)sample * tStep;
        const float pan = panStart + panDelta * t;
        const float blend = mixCurve[(size_t)sample];
        const float gain = (layerIndex == 0) ? 1.0f - blend : blend;
        const float source =
            ringing ? masterSignal[(size_t)sample] * src[sample] *
                          dusty::ringMakeUp
                    : src[sample];

        dst[sample] += source * (gain * pan);
      }
    }

    layer.panGains = layer.targetPanGains;
  }

  if (anyEnvelopeActive) {
    applyFerment(numSamples, numChannels);

    for (int channel = 0; channel < numChannels; ++channel)
      outputBuffer.addFrom(channel, startSample, synthBuffer, channel, 0,
                           numSamples);
  }

  return anyEnvelopeActive;
}

void SynthVoice::buildMixCurve(int numSamples, double phaseStart,
                               double phaseEnd) {
  if (numSamples <= 0)
    return;

  // the chunk may have crossed the cycle's wrap point; keep the span
  // running forwards so the phase never goes backwards
  double span = phaseEnd - phaseStart;
  if (span < 0.0)
    span += 1.0;

  const float tStep =
      numSamples > 1 ? 1.0f / (float)(numSamples - 1) : 0.0f;

  for (int sample = 0; sample < numSamples; ++sample) {
    const double phase = phaseStart + span * ((float)sample * tStep);
    const float lfo =
        dusty::MixModulator::Frame::lfoValue(phase, mixShape);

    // DEPTH is only the ceiling: the main layer's filter envelope decides
    // how much of it is applied right now, with no floor
    const float depth = mixDepth * mainEnvCurve[(size_t)sample];

    mixCurve[(size_t)sample] =
        juce::jlimit(0.0f, 1.0f, mixCentre + depth * lfo);
  }
}

void SynthVoice::applyFerment(int numSamples, int numChannels) {
  noteAgeSeconds += (double)numSamples / sampleRate;

  // how far along the note is: it stays fresh at first, turns in the middle
  // and is fully fermented at the set time
  const float progress =
      (float)juce::jmin(1.0, noteAgeSeconds / (double)fermentSeconds);
  const float target =
      fermentAmount * progress * progress * (3.0f - 2.0f * progress);
  const float startLevel = fermentLevel;
  fermentLevel = target;

  const int channels = juce::jmin(numChannels, 2);
  const int size = (int)driftLines[0].size();

  // the pitch waver reads the voice back through a short delay, so the line
  // is always written, even while the note is still fresh
  if (startLevel <= 0.0f && target <= 0.0f && driftDepth <= 0.0f) {
    for (int channel = 0; channel < channels; ++channel) {
      auto &line = driftLines[(size_t)channel];
      const auto *data = synthBuffer.getReadPointer(channel);
      int write = driftWrite;

      for (int i = 0; i < numSamples; ++i) {
        line[(size_t)write] = data[i];
        write = write + 1 < size ? write + 1 : 0;
      }
    }

    driftWrite = (driftWrite + numSamples) % size;
    return;
  }

  const float level = 0.5f * (startLevel + target);
  const float rate = (float)sampleRate;

  // darker: two gentle poles falling from 16 kHz to about 900 Hz
  const float cutoff = 16000.0f * std::pow(900.0f / 16000.0f, level);
  const float smoothing =
      1.0f - std::exp(-juce::MathConstants<float>::twoPi * cutoff / rate);

  // the waver: the delay wanders by up to 2.5 ms around its centre, which
  // bends the pitch by a few tens of cents at most. Its depth follows the
  // level slowly, so turning the knob does not chirp.
  const float depthTarget = level * 0.0025f * rate;
  const float depthGlide = 1.0f - std::exp(-1.0f / (0.3f * rate));
  const float driftGlide = 1.0f - std::exp(-1.0f / (0.12f * rate));

  // the crumbling: the level is re-chosen every few tens of milliseconds;
  // with age the dips get deeper and some become short dropouts
  const float gainGlide = 1.0f - std::exp(-1.0f / (0.004f * rate));
  const float dropoutChance = 0.45f * level * std::sqrt(level);

  for (int i = 0; i < numSamples; ++i) {
    if (--grainSamplesLeft <= 0) {
      grainSamplesLeft = (int)((0.015f + 0.055f * random.nextFloat()) * rate);

      crumbleTarget = random.nextFloat() < dropoutChance
                          ? 0.12f * random.nextFloat()
                          : 1.0f - 0.45f * level * random.nextFloat();
    }

    if (--driftSamplesLeft <= 0) {
      driftSamplesLeft = (int)(0.15f * rate);
      driftTarget = random.nextFloat() * 2.0f - 1.0f;
    }

    crumbleGain += gainGlide * (crumbleTarget - crumbleGain);
    drift += driftGlide * (driftTarget - drift);
    driftDepth += depthGlide * (depthTarget - driftDepth);

    const float wet =
        juce::jmin(1.0f, 3.0f * juce::jmap((float)i / (float)numSamples,
                                           startLevel, target));
    const float delay = juce::jmin((float)(size - 2),
                                   driftDepth * (1.0f + drift));

    for (int channel = 0; channel < channels; ++channel) {
      auto *data = synthBuffer.getWritePointer(channel);
      auto &line = driftLines[(size_t)channel];
      line[(size_t)driftWrite] = data[i];

      float position = (float)driftWrite - delay;
      if (position < 0.0f)
        position += (float)size;

      const int first = (int)position;
      const float fraction = position - (float)first;
      const int second = first + 1 < size ? first + 1 : 0;
      const float wavered =
          line[(size_t)first] +
          fraction * (line[(size_t)second] - line[(size_t)first]);

      auto &low = fermentLow[(size_t)channel];
      auto &low2 = fermentLow2[(size_t)channel];
      low += smoothing * (wavered - low);
      low2 += smoothing * (low - low2);

      const float darkened = wavered + wet * (low2 - wavered);
      data[i] = darkened * crumbleGain;
    }

    driftWrite = driftWrite + 1 < size ? driftWrite + 1 : 0;
  }

  // a third channel, if any, copies the second
  for (int channel = channels; channel < numChannels; ++channel)
    synthBuffer.copyFrom(channel, 0, synthBuffer, channels - 1, 0, numSamples);
}

void SynthVoice::updateLayer(int layerIndex, const LayerSettings &settings) {
  if (layerIndex < 0 || layerIndex >= numLayers)
    return;

  auto &layer = layers[(size_t)layerIndex];

  if (parametersDiffer(layer.cutoff, settings.cutoff)) {
    layer.cutoff = settings.cutoff;
    updateFilterCutoff(layer);
  }

  layer.filterEnvAmount = settings.filterEnvelope;
  layer.keyTrack = settings.keyTrack;
  layer.targetPanGains = panGains(settings.pan);

  const float tuneSemitones = (float)settings.tune + settings.fine / 100.0f;

  if (parametersDiffer(layer.tuneSemitones, tuneSemitones)) {
    layer.tuneSemitones = tuneSemitones;
    layer.tuneRatio = std::exp2((double)tuneSemitones / 12.0);
    applyFrequency(layer);
  }

  if (layer.waveform != settings.waveform) {
    layer.waveform = settings.waveform;
    layer.oscillator.setWaveform(settings.waveform);

    for (auto &copy : layer.thickCopies)
      copy.setWaveform(settings.waveform);
  }

  applyThick(layer, settings.thick);
  layer.subGain = juce::jlimit(0.0f, 1.0f, settings.sub);

  layer.overtones.setAmount(settings.overtone);
  layer.overtoneBright = settings.overtoneBright;
  applyOvertoneBrightness(layer);
  for (int i = 0; i < OvertoneGenerator::numPartials; ++i)
    layer.overtones.setPartialLevel(i, settings.partials[(size_t)i]);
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
  if (parametersDiffer(layer.filterAdsrParams.attack, settings.filterAttack) ||
      parametersDiffer(layer.filterAdsrParams.decay, settings.filterDecay) ||
      parametersDiffer(layer.filterAdsrParams.sustain, settings.filterSustain) ||
      parametersDiffer(layer.filterAdsrParams.release, settings.filterRelease)) {
    layer.filterAdsrParams.attack = settings.filterAttack;
    layer.filterAdsrParams.decay = settings.filterDecay;
    layer.filterAdsrParams.sustain = settings.filterSustain;
    layer.filterAdsrParams.release = settings.filterRelease;
    layer.filterAdsr.setParameters(layer.filterAdsrParams);
  }

  if (parametersDiffer(layer.resonance, settings.resonance)) {
    layer.resonance = settings.resonance;
    layer.filter.setResonance(settings.resonance);
    layer.filter.setDrive(ladderDriveFor(settings.resonance));
    layer.notch.setResonance(settings.resonance);
  }

  const int filterType =
      juce::jlimit(0, dusty::numFilterTypes - 1, settings.filterType);

  if (layer.filterType != filterType) {
    layer.filterType = filterType;

    // the notch has its own filter, so the ladder keeps its last mode
    int mode = layer.ladderMode;

    switch (filterType) {
    case dusty::filterLowPass24:
      mode = (int)juce::dsp::LadderFilterMode::LPF24;
      break;
    case dusty::filterLowPass12:
      mode = (int)juce::dsp::LadderFilterMode::LPF12;
      break;
    case dusty::filterBandPass:
      mode = (int)juce::dsp::LadderFilterMode::BPF12;
      break;
    case dusty::filterHighPass:
      mode = (int)juce::dsp::LadderFilterMode::HPF12;
      break;
    default:
      break;
    }

    layer.pendingLadderMode = mode != layer.ladderMode ? mode : -1;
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
      (noteVelocity - 0.5f) * 4.0f * velocityFilterSensitivity +
      layer.keyTrack * keyOffsetOctaves +
      layer.filterEnvAmount * layer.wanderEnvScale * layer.filterEnvelope *
          filterEnvelopeOctaves +
      layer.wanderOctaves;
  const float cutoff =
      juce::jlimit(20.0f, 20000.0f, layer.cutoff * std::exp2(offsetOctaves));
  if (parametersDiffer(cutoff, layer.appliedFilterCutoff)) {
    layer.filter.setCutoffFrequencyHz(cutoff);
    layer.notch.setCutoff(cutoff);
    layer.appliedFilterCutoff = cutoff;
  }
}

void SynthVoice::applyOvertoneBrightness(Layer &layer) {
  layer.overtones.setBrightness(
      juce::jlimit(0.0f, 1.0f, layer.overtoneBright + layer.wanderBright));
}

void SynthVoice::advanceWander(int numSamples) {
  const double seconds = (double)numSamples / sampleRate;

  for (size_t i = 0; i < wanderSources.size(); ++i) {
    auto &layer = layers[i];
    const float move =
        wanderSources[i].advance(seconds, wanderMoveSeconds, random);
    const float scaled = move * wanderAmount;

    layer.wanderOctaves = wanderCutoff ? scaled * wanderCutoffOctaves : 0.0f;
    layer.wanderBright = wanderTexture ? scaled * wanderBrightnessRange : 0.0f;

    // the envelope only gets shallower than the set amount, never deeper, so
    // it stays inside its range
    layer.wanderEnvScale =
        wanderEnvelope
            ? 1.0f - wanderEnvelopeShrink * wanderAmount * 0.5f * (1.0f - move)
            : 1.0f;

    applyOvertoneBrightness(layer);
    updateFilterCutoff(layer);
  }
}

void SynthVoice::applyPendingLadderMode(Layer &layer) {
  if (layer.pendingLadderMode < 0)
    return;

  layer.filter.setMode((juce::dsp::LadderFilterMode)layer.pendingLadderMode);
  layer.ladderMode = layer.pendingLadderMode;
  layer.pendingLadderMode = -1;
}

void SynthVoice::processFilterStep(Layer &layer, int start, int length,
                                   int numChannels) {
  // the layer is silent here, so the reset that comes with a mode change
  // cannot be heard
  if (layer.duck <= 0.0f)
    applyPendingLadderMode(layer);

  processFilters(layer, start, length, numChannels);

  const float duckTarget = layer.pendingLadderMode >= 0 ? 0.0f : 1.0f;

  if (layer.duck == 1.0f && duckTarget == 1.0f)
    return;

  const float step = 1.0f / modeChangeFadeSamples;
  float duck = layer.duck;

  for (int channel = 0; channel < numChannels; ++channel) {
    auto *data = layerBuffer.getWritePointer(channel) + start;
    duck = layer.duck;

    for (int i = 0; i < length; ++i) {
      duck = duckTarget > duck ? juce::jmin(duckTarget, duck + step)
                               : juce::jmax(duckTarget, duck - step);
      data[i] *= duck;
    }
  }

  layer.duck = duck;
}

void SynthVoice::processFilters(Layer &layer, int start, int length,
                                int numChannels) {
  juce::dsp::AudioBlock<float> block(layerBuffer);
  auto part = block.getSubsetChannelBlock(0, (size_t)numChannels)
                  .getSubBlock((size_t)start, (size_t)length);

  const float notchTarget = layer.filterType == dusty::filterNotch ? 1.0f : 0.0f;

  if (notchTarget == 0.0f && layer.notchMix <= 0.0f) {
    layer.notchRunning = false;
    layer.filter.process(juce::dsp::ProcessContextReplacing<float>(part));
    return;
  }

  // a filter that was idle starts from silence; the crossfade hides it
  if (!layer.notchRunning) {
    layer.notch.reset();
    layer.notchRunning = true;
  }

  // both filters see the same input; the ladder keeps running so it is warm
  // when the notch is left again
  for (int channel = 0; channel < numChannels; ++channel) {
    auto *notched = notchBuffer.getWritePointer(channel) + start;
    juce::FloatVectorOperations::copy(
        notched, layerBuffer.getReadPointer(channel) + start, length);
    layer.notch.process(channel, notched, length);
  }

  layer.filter.process(juce::dsp::ProcessContextReplacing<float>(part));

  const float startMix = layer.notchMix;
  const float step = 1.0f / notchFadeSamples;

  for (int channel = 0; channel < numChannels; ++channel) {
    auto *ladder = layerBuffer.getWritePointer(channel) + start;
    const auto *notched = notchBuffer.getReadPointer(channel) + start;
    float mix = startMix;

    for (int i = 0; i < length; ++i) {
      mix = notchTarget > mix ? juce::jmin(notchTarget, mix + step)
                              : juce::jmax(notchTarget, mix - step);
      ladder[i] += mix * (notched[i] - ladder[i]);
    }

    layer.notchMix = mix;
  }
}

//==============================================================================
void NotchFilter::prepare(double newSampleRate, int numChannels) {
  sampleRate = newSampleRate;
  states.assign((size_t)juce::jmax(1, numChannels), State{});
  dirty = true;
}

void NotchFilter::reset() {
  for (auto &state : states)
    state = State{};
}

void NotchFilter::setCutoff(float hz) {
  if (!parametersDiffer(cutoff, hz))
    return;

  cutoff = hz;
  dirty = true;
}

void NotchFilter::setResonance(float newResonance) {
  if (!parametersDiffer(resonance, newResonance))
    return;

  resonance = newResonance;
  dirty = true;
}

void NotchFilter::updateCoefficients() {
  // keep the tangent well away from the pole at Nyquist
  const double limited = juce::jmin((double)cutoff, 0.45 * sampleRate);
  const float g = (float)std::tan(juce::MathConstants<double>::pi * limited /
                                  sampleRate);

  // damping from 1.5 (wide) down to 0.1 (narrow)
  k = 1.5f * std::pow(0.1f / 1.5f, resonance);
  a1 = 1.0f / (1.0f + g * (g + k));
  a2 = g * a1;
  a3 = g * a2;
  dirty = false;
}

void NotchFilter::process(int channel, float *data, int numSamples) {
  if (dirty)
    updateCoefficients();

  auto &state = states[(size_t)juce::jmin(channel, (int)states.size() - 1)];

  for (int i = 0; i < numSamples; ++i) {
    const float v0 = data[i];
    const float v3 = v0 - state.ic2eq;
    const float v1 = a1 * state.ic1eq + a2 * v3;
    const float v2 = state.ic2eq + a2 * state.ic1eq + a3 * v3;
    state.ic1eq = 2.0f * v1 - state.ic1eq;
    state.ic2eq = 2.0f * v2 - state.ic2eq;

    // low pass plus high pass: everything except the band around the cutoff
    data[i] = v0 - k * v1;
  }
}

//==============================================================================
void DustySynthesiser::addDustyVoice() {
  auto *voice = new SynthVoice();
  voice->setGlideContext(&glide);
  addVoice(voice);
}

void DustySynthesiser::setMono(bool shouldBeMono) {
  if (shouldBeMono == mono)
    return;

  mono = shouldBeMono;
  numHeld = 0;
}

SynthVoice *DustySynthesiser::findKeyDownVoice(int midiChannel) const {
  for (int i = 0; i < getNumVoices(); ++i)
    if (auto *voice = dynamic_cast<SynthVoice *>(getVoice(i)))
      if (voice->isKeyDown() && voice->isPlayingChannel(midiChannel))
        return voice;

  return nullptr;
}

void DustySynthesiser::removeHeld(int midiNoteNumber) {
  int kept = 0;

  for (int i = 0; i < numHeld; ++i)
    if (heldNotes[(size_t)i] != midiNoteNumber)
      heldNotes[(size_t)kept++] = heldNotes[(size_t)i];

  numHeld = kept;
}

void DustySynthesiser::noteOn(int midiChannel, int midiNoteNumber,
                              float velocity) {
  if (!mono) {
    juce::Synthesiser::noteOn(midiChannel, midiNoteNumber, velocity);
    return;
  }

  removeHeld(midiNoteNumber);

  if (numHeld == (int)heldNotes.size()) {
    // forget the oldest note rather than refuse the new one
    for (int i = 1; i < numHeld; ++i)
      heldNotes[(size_t)(i - 1)] = heldNotes[(size_t)i];
    --numHeld;
  }

  heldNotes[(size_t)numHeld++] = midiNoteNumber;

  if (auto *voice = findKeyDownVoice(midiChannel))
    voice->glideToNote(midiNoteNumber);
  else
    juce::Synthesiser::noteOn(midiChannel, midiNoteNumber, velocity);
}

void DustySynthesiser::noteOff(int midiChannel, int midiNoteNumber,
                               float velocity, bool allowTailOff) {
  if (!mono) {
    juce::Synthesiser::noteOff(midiChannel, midiNoteNumber, velocity,
                               allowTailOff);
    return;
  }

  const bool wasNewest =
      numHeld > 0 && heldNotes[(size_t)(numHeld - 1)] == midiNoteNumber;
  removeHeld(midiNoteNumber);

  auto *voice = findKeyDownVoice(midiChannel);

  if (voice == nullptr)
    return;

  if (numHeld == 0)
    juce::Synthesiser::noteOff(midiChannel, voice->getCurrentlyPlayingNote(),
                               velocity, allowTailOff);
  else if (wasNewest)
    voice->glideToNote(heldNotes[(size_t)(numHeld - 1)]);
}

void DustySynthesiser::setBendRange(float semitones) {
  for (int i = 0; i < getNumVoices(); ++i)
    if (auto *voice = dynamic_cast<SynthVoice *>(getVoice(i)))
      voice->setBendRange(semitones);
}

void DustySynthesiser::allNotesOff(int midiChannel, bool allowTailOff) {
  numHeld = 0;
  juce::Synthesiser::allNotesOff(midiChannel, allowTailOff);
}
