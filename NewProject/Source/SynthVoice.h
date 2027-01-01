/*
  ==============================================================================

    SynthVoice.h
    Created: 28 Nov 2025
    Author:  Antigravity

  ==============================================================================
*/

#pragma once

#include "Parameters.h"
#include "SynthSound.h"
#include "Wander.h"
#include <JuceHeader.h>

#include <array>
#include <cmath>
#include <vector>

/** Simple free-running oscillator with a selectable waveform and PolyBLEP
    anti-aliasing on the discontinuous shapes. */
class DustyOscillator {
public:
  /** The order matches dusty::waveformLabels(). Add new shapes at the end. */
  enum Waveform {
    sine = 0,
    triangle,
    saw,
    square,
    sharkTooth, // a triangle leaning towards a saw, like the Minimoog's
    widePulse,  // 1:3
    narrowPulse, // 1:4
    numWaveforms
  };

  void prepare(double newSampleRate);
  void reset() { phase = 0.0; }

  void setFrequency(double frequencyHz);
  void setWaveform(int newWaveform) { waveform = newWaveform; }

  float getNextSample();

  /** Advances by one sample and returns a sine read `offsetCycles` away from
      the current phase, for phase modulation.

      A sine and nothing else, on purpose. Offsetting the phase of a waveform
      that has a discontinuity in it would break the PolyBLEP correction, which
      is placed relative to the unmodulated phase, so the anti-aliasing would
      fail exactly where FM makes the most high harmonics. A sine has no
      discontinuity to correct. */
  float getNextPhaseModulatedSine(double offsetCycles);

  float getNominalRms() const;

  /** True when the last sample completed a cycle. wrapFraction() then says
      how far into the next cycle that sample ended, in samples. */
  bool didWrap() const { return wrapped; }
  double wrapFraction() const { return increment > 0.0 ? phase / increment : 0.0; }

  double getPhase() const { return phase; }
  double getIncrement() const { return increment; }
  void setPhase(double newPhase) { phase = newPhase - std::floor(newPhase); }

private:
  static float polyBlep(float t, float dt);
  static float pulse(float t, float dt, float width);

  double phase = 0.0;
  double increment = 0.0;
  bool wrapped = false;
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

  /** How loud one partial is, 0 to 1, indexed 0..numPartials-1 (harmonic
      index + 2). The faders set the shape; setBrightness tilts the whole
      shape, so the two work together rather than fighting. */
  void setPartialLevel(int index, float level);

  float getNextSample();
  float getLevelCompensation(float baseRms) const;

  /** Puts every partial back in phase with a fundamental at this phase. */
  void lockToFundamental(double fundamentalPhase);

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
  // every partial present, which is the shape the old COUNT = 6 gave
  std::array<float, numPartials> partialLevels{
      {1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f}};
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

/** An ADSR whose segments are exponential rather than straight lines.
    Each stage is a one-pole heading for a target it never reaches: the attack
    climbs towards a point above full level and stops on the way past 1, and
    the decay and release fall towards a point below zero. That is what an
    analogue envelope does, and it is why its tails sound the way they do; a
    linear release, which is what juce::ADSR produces, is the main reason a
    warm patch still reads as digital.

    The interface matches the part of juce::ADSR the voice used, including
    juce::ADSR::Parameters, so the call sites did not have to change.

    A release always starts from wherever the envelope had got to, so a note
    let go during its attack fades faster than the release time. That is both
    authentic and what keeps the tail inside dusty::maxEnvelopeSeconds. */
class AnalogEnvelope {
public:
  /** How curved each stage is: the one-pole's overshoot past its end point,
      as a fraction of the stage's span. Small is strongly curved. The attack
      is nearly straight by comparison, which keeps transients crisp, while
      the fall stages get the pronounced analogue knee. */
  static constexpr float attackCurvature = 0.3f;
  static constexpr float fallCurvature = 0.0002f;

  void setSampleRate(double newSampleRate) {
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
    recalculate();
  }

  void setParameters(const juce::ADSR::Parameters &newParameters) {
    parameters = newParameters;
    parameters.sustain = juce::jlimit(0.0f, 1.0f, parameters.sustain);
    recalculate();
  }

  void reset() {
    stage = Stage::idle;
    value = 0.0f;
  }

  void noteOn() {
    if (parameters.attack > 0.0f) {
      stage = Stage::attack;
    } else if (parameters.decay > 0.0f) {
      value = 1.0f;
      stage = Stage::decay;
    } else {
      value = parameters.sustain;
      stage = Stage::sustain;
    }
  }

  void noteOff() {
    if (stage == Stage::idle)
      return;

    if (parameters.release > 0.0f) {
      stage = Stage::release;
    } else {
      value = 0.0f;
      stage = Stage::idle;
    }
  }

  bool isActive() const noexcept { return stage != Stage::idle; }

  float getNextSample() {
    switch (stage) {
    case Stage::idle:
      break;

    case Stage::attack:
      value = attackBase + value * attackCoefficient;

      if (value >= 1.0f) {
        value = 1.0f;
        stage = parameters.decay > 0.0f ? Stage::decay : Stage::sustain;
      }
      break;

    case Stage::decay:
      value = decayBase + value * decayCoefficient;

      if (value <= parameters.sustain) {
        value = parameters.sustain;
        stage = Stage::sustain;
      }
      break;

    case Stage::sustain:
      value = parameters.sustain;
      break;

    case Stage::release:
      value = releaseBase + value * releaseCoefficient;

      if (value <= 0.0f) {
        value = 0.0f;
        stage = Stage::idle;
      }
      break;
    }

    return value;
  }

  /** Multiplies every channel of the region by the envelope, as
      juce::ADSR::applyEnvelopeToBuffer did, including its shortcuts for a
      finished and a holding envelope. */
  void applyEnvelopeToBuffer(juce::AudioBuffer<float> &buffer, int startSample,
                             int numSamples) {
    jassert(startSample + numSamples <= buffer.getNumSamples());

    if (stage == Stage::idle) {
      buffer.clear(startSample, numSamples);
      return;
    }

    if (stage == Stage::sustain) {
      buffer.applyGain(startSample, numSamples, parameters.sustain);
      return;
    }

    const int numChannels = buffer.getNumChannels();

    while (--numSamples >= 0) {
      const auto envelope = getNextSample();

      for (int channel = 0; channel < numChannels; ++channel)
        buffer.getWritePointer(channel)[startSample] *= envelope;

      ++startSample;
    }
  }

  /** The attack stage's shape, for a position of 0 to 1 through it. The
      editor draws the envelope with these, so the picture curves the way the
      sound does. */
  static float attackShape(float position) {
    const float k = std::log((1.0f + attackCurvature) / attackCurvature);
    return (1.0f + attackCurvature) * (1.0f - std::exp(-k * position));
  }

  /** A fall from 1 to 0 over a position of 0 to 1, the shape the decay and
      the release shares. */
  static float fallShape(float position) {
    const float k = std::log((1.0f + fallCurvature) / fallCurvature);
    return (1.0f + fallCurvature) * std::exp(-k * position) - fallCurvature;
  }

private:
  enum class Stage { idle, attack, decay, sustain, release };

  /** The one-pole coefficient that walks `curvature` past the end of a stage
      and crosses it after `seconds`. */
  float coefficientFor(float seconds, float curvature) const {
    const auto samples = (double)seconds * sampleRate;

    if (samples <= 0.0)
      return 0.0f;

    return (float)std::exp(
        -std::log((1.0 + (double)curvature) / (double)curvature) / samples);
  }

  void recalculate() {
    attackCoefficient = coefficientFor(parameters.attack, attackCurvature);
    attackBase = (1.0f + attackCurvature) * (1.0f - attackCoefficient);

    decayCoefficient = coefficientFor(parameters.decay, fallCurvature);
    decayBase =
        (parameters.sustain - fallCurvature) * (1.0f - decayCoefficient);

    releaseCoefficient = coefficientFor(parameters.release, fallCurvature);
    releaseBase = -fallCurvature * (1.0f - releaseCoefficient);
  }

  juce::ADSR::Parameters parameters{0.1f, 0.1f, 1.0f, 0.4f};
  double sampleRate = 44100.0;
  Stage stage = Stage::idle;
  float value = 0.0f;

  float attackCoefficient = 0.0f, attackBase = 0.0f;
  float decayCoefficient = 0.0f, decayBase = 0.0f;
  float releaseCoefficient = 0.0f, releaseBase = 0.0f;
};

/** A state-variable filter (topology-preserving transform) with a notch
    output. The ladder filter has no notch, so this one runs next to it and
    the layer crossfades between the two when the notch is chosen. */
class NotchFilter {
public:
  void prepare(double newSampleRate, int numChannels);
  void reset();
  void setCutoff(float hz);

  /** 0 = a wide, shallow dip, 1 = a narrow, deep one. */
  void setResonance(float newResonance);

  /** Filters one channel in place. */
  void process(int channel, float *data, int numSamples);

private:
  void updateCoefficients();

  struct State {
    float ic1eq = 0.0f;
    float ic2eq = 0.0f;
  };

  std::vector<State> states;
  double sampleRate = 44100.0;
  float cutoff = 2000.0f;
  float resonance = 0.1f;
  float k = 1.0f;
  float a1 = 0.0f, a2 = 0.0f, a3 = 0.0f;
  bool dirty = true;
};

/** Everything the processor sends a voice once per block. */
struct LayerSettings {
  int waveform = DustyOscillator::saw;
  float attack = 0.1f;
  float decay = 0.1f;
  float sustain = 1.0f;
  float release = 0.4f;
  float filterAttack = 0.1f;    // filter envelope
  float filterDecay = 0.1f;
  float filterSustain = 1.0f;
  float filterRelease = 0.4f;
  float cutoff = 2000.0f;
  float resonance = 0.1f;
  int filterType = dusty::filterLowPass24;
  float overtone = 0.0f;
  float overtoneBright = 0.5f;
  /** How loud each partial is, harmonics 2 to 7. The default is the shape the
      old BRIGHT/BALANCE/COUNT trio produced at its own defaults: every partial
      present and even. */
  std::array<float, OvertoneGenerator::numPartials> partials{
      {1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f}};
  float noise = 0.0f;
  float thick = 0.0f;      // 0 = one oscillator, 1 = fully detuned copies
  float sub = 0.0f;        // a sine an octave below, 0 = none
  int tune = 0;            // semitones
  float fine = 0.0f;       // cents
  float filterEnvelope = 0.0f; // -1..1, scales the envelope sweep
  float keyTrack = 0.0f;   // 0..1, how much the cutoff follows the note
  float pan = 0.0f;        // -1 (left) .. 1 (right)
};

/** Shared by every voice so a new note can glide from the previous one. */
struct GlideContext {
  double lastFrequency = 0.0;
  float timeSeconds = 0.0f;
};

class SynthVoice : public juce::SynthesiserVoice {
public:
  static constexpr int numLayers = 2;

  SynthVoice();

  /** Fixes everything this voice decides at random: its wander starting
      points, its LFO phase offset and its noise seeds. A voice normally seeds
      itself randomly, so that voices do not drift and hiss in lockstep; this
      exists so a test can make a measurement of the wander repeatable instead
      of depending on where the wander happens to travel. */
  void setRandomSeed(juce::int64 newSeed);

  /** How far the pitch wheel bends, in semitones either way. A change takes
      effect at once, so a held note follows the new range rather than waiting
      for the wheel to move again. */
  void setBendRange(float semitones);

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

  /** Moves a sounding note to another pitch without restarting it. */
  void glideToNote(int midiNoteNumber);

  void setGlideContext(GlideContext *context) { glide = context; }

  /** Layer B restarts its cycle whenever layer A does. */
  void setSyncEnabled(bool shouldSync) { syncEnabled = shouldSync; }

  /** What the far end of the A/B fader means: layer B on its own, or the two
      layers multiplied together. See dusty::mixModeBlend. */
  void setMixMode(int mode) { mixMode = mode; }

  void updateLayer(int layerIndex, const LayerSettings &settings);
  void setVelocitySensitivity(float amplitude, float filter);
  /** Pitch offset of layer B, in semitones, ramped across the block. */
  void setPitchModRamp(float startSemitones, float endSemitones) {
    pitchModStart = startSemitones;
    pitchModEnd = endSemitones;
  }

  /** Where this voice sits in the LFO cycle (0..1) when the LFO is spread
      across voices. It changes only between notes, so a sounding note keeps
      its place and a note start never jumps. */
  float getLfoOffset() const { return lfoOffset; }

  /** How far each note ferments (0 = never) and how many seconds it takes
      to get all the way there. A note starts clean; the longer it
      sounds, the coarser and duller it gets. */
  void setFerment(float amount, float seconds) {
    fermentAmount = juce::jlimit(0.0f, 1.0f, amount);
    fermentSeconds = juce::jmax(0.1f, seconds);
  }

  /** The slow random wander. AMOUNT is how far it goes (0 = still), MOVE
      is about how many seconds one move takes, and the three switches pick
      what it moves: each layer's cutoff, each layer's overtone brightness,
      and how deep each layer's filter envelope sweeps. Each layer wanders on
      its own, and so does each voice. */
  void setWander(float amount, float moveSeconds, bool moveCutoff,
                 bool moveTexture, bool moveEnvelope) {
    wanderAmount = juce::jlimit(0.0f, 1.0f, amount);
    wanderMoveSeconds = moveSeconds;
    wanderCutoff = moveCutoff;
    wanderTexture = moveTexture;
    wanderEnvelope = moveEnvelope;
  }

  /** The blend LFO's ingredients. DEPTH is only the ceiling: the main
      layer's filter envelope scales it sample by sample, so the drift is
      strongest as the note opens and settles as the envelope closes. The
      phases say where this block sits in the LFO cycle. */
  void setMixModulation(float newCentre, float newDepth, float newShape,
                        double startPhase, double endPhase) {
    mixCentre = juce::jlimit(0.0f, 1.0f, newCentre);
    mixDepth = juce::jlimit(0.0f, 1.0f, newDepth);
    mixShape = juce::jlimit(-1.0f, 1.0f, newShape);
    mixStartPhase = startPhase;
    mixEndPhase = endPhase;
  }

private:
  void finishNote();

  struct Layer {
    DustyOscillator oscillator;
    /** Detuned copies of the oscillator, which THICK fades in. The centre
        oscillator above always sounds, so at THICK 0 a layer is exactly what
        it was before these existed. */
    std::array<DustyOscillator, 2 * dusty::numThickCopies> thickCopies;
    float thickGain = 0.0f;      // how loud each copy is, 0 to 1
    float thickNormalise = 1.0f; // keeps the sum at the level of one oscillator
    float thickCents = 0.0f;     // how far the outer copies sit from centre
    DustyOscillator subOscillator; // a sine an octave down
    float subGain = 0.0f;
    OvertoneGenerator overtones;
    NoiseGenerator noise;
    juce::dsp::LadderFilter<float> filter;
    NotchFilter notch;
    int filterType = dusty::filterLowPass24;
    float notchMix = 0.0f; // 0 = ladder only, 1 = notch only
    bool notchRunning = false;
    // Changing the ladder's mode resets it, so the layer fades out, changes
    // the mode while silent and fades back in.
    int ladderMode = (int)juce::dsp::LadderFilterMode::LPF24;
    int pendingLadderMode = -1;
    float duck = 1.0f;
    juce::ADSR::Parameters adsrParams;       // amplitude envelope settings
    juce::ADSR::Parameters filterAdsrParams; // filter envelope settings
    AnalogEnvelope adsr;                     // amplitude envelope
    AnalogEnvelope filterAdsr;               // filter envelope
    int waveform = DustyOscillator::saw;
    float cutoff = 2000.0f;
    float resonance = 0.1f;
    float appliedFilterCutoff = -1.0f;
    float currentLevelCompensation = 1.0f;
    float drift = 1.0f;
    float tuneSemitones = 0.0f;
    double tuneRatio = 1.0;
    float filterEnvAmount = 0.0f;
    float keyTrack = 0.0f;
    float filterEnvelope = 0.0f;
    // what the wander adds to this layer right now
    float wanderOctaves = 0.0f;   // on the cutoff
    float wanderBright = 0.0f;    // on the overtone brightness
    float wanderEnvScale = 1.0f;  // on the filter envelope amount, 0..1
    float overtoneBright = 0.5f;  // as set, before the wander
    float glideOffsetSemitones = 0.0f;
    int glideSamplesLeft = 0;
    float pitchModSemitones = 0.0f;
    std::array<float, 2> panGains{{1.0f, 1.0f}}; // applied, left and right
    std::array<float, 2> targetPanGains{{1.0f, 1.0f}};
  };

  void updateFilterCutoff(Layer &layer);
  void applyOvertoneBrightness(Layer &layer);

  /** Sets how loud the detuned copies are and how far out they sit. */
  void applyThick(Layer &layer, float amount);

  /** Derives the wander starting points, the LFO phase offset and the noise
      seeds from the current state of `random`. */
  void seedFromRandom();

  /** Moves both layers' wander on by one block and applies it. */
  void advanceWander(int numSamples);
  void processFilterStep(Layer &layer, int start, int length, int numChannels);
  void processFilters(Layer &layer, int start, int length, int numChannels);
  static void applyPendingLadderMode(Layer &layer);
  void applyFrequencies();
  void applyFrequency(Layer &layer);
  void startGlide(double fromFrequency);

  /** Lets the voice in synthBuffer fall apart as the note ages: it darkens,
      its level crumbles into dips and dropouts, and its pitch wavers. */
  void applyFerment(int numSamples, int numChannels);

  /** Fills mixCurve with the A/B blend for one chunk: the LFO swing at its
      full depth, scaled by the main layer's filter envelope. */
  void buildMixCurve(int numSamples, double phaseStart, double phaseEnd);

  /** Renders up to maxBlockSize samples. Returns true while any layer's
      envelope is still running. */
  bool renderChunk(juce::AudioBuffer<float> &outputBuffer, int startSample,
                   int numSamples, int numChannels, double phaseStart,
                   double phaseEnd, float startPitchMod, float endPitchMod);

  std::array<Layer, numLayers> layers;

  juce::AudioBuffer<float> synthBuffer;
  juce::AudioBuffer<float> layerBuffer;
  juce::AudioBuffer<float> postFilterOvertoneBuffer;
  juce::AudioBuffer<float> notchBuffer;

  GlideContext *glide = nullptr;
  bool syncEnabled = false;
  bool masterRendered = false;
  std::vector<float> syncFraction; // per sample of the chunk, -1 = no wrap
  std::vector<float> mainEnvCurve; // the main layer's filter envelope
  std::vector<float> mixCurve;     // the A/B blend, per sample of the chunk
  // Layer A's finished signal, kept so RING can multiply layer B by it. Every
  // channel of a layer carries the same signal until pan, so one copy does.
  std::vector<float> masterSignal;
  int mixMode = dusty::mixModeBlend;
  double sampleRate = 44100.0;
  double bendRatio = 1.0;
  float bendRange = 2.0f;
  int lastWheelPosition = 8192;
  float keyOffsetOctaves = 0.0f; // the note relative to middle C

  int maxBlockSize = 0;
  int numPreparedChannels = 0;
  double baseFrequency = 440.0;

  float lfoOffset = 0.0f;
  float mixCentre = 0.5f;
  float mixDepth = 0.0f;
  float mixShape = 0.0f;
  double mixStartPhase = 0.0;
  double mixEndPhase = 0.0;
  float pitchModStart = 0.0f;
  float pitchModEnd = 0.0f;
  float noteVelocity = 1.0f;

  std::array<dusty::WanderSource, numLayers> wanderSources;
  float wanderAmount = 0.0f;
  float wanderMoveSeconds = dusty::defaultWanderSeconds;
  bool wanderCutoff = true;
  bool wanderTexture = false;
  bool wanderEnvelope = false;
  float velocityAmplitudeSensitivity = 1.0f;
  float velocityFilterSensitivity = 0.25f;
  juce::Random random;

  float fermentAmount = 0.0f;
  float fermentSeconds = 8.0f;
  double noteAgeSeconds = 0.0;
  float fermentLevel = 0.0f;      // what was applied at the end of last chunk
  std::array<float, 2> fermentLow{};
  std::array<float, 2> fermentLow2{};

  // the pitch waver: a short delay whose length wanders
  std::array<std::vector<float>, 2> driftLines;
  int driftWrite = 0;
  float driftDepth = 0.0f; // samples, follows the level slowly
  float drift = 0.0f;      // -1..1, smoothed
  float driftTarget = 0.0f;
  int driftSamplesLeft = 0;

  // the crumbling: a level that is re-chosen grain by grain
  float crumbleGain = 1.0f;
  float crumbleTarget = 1.0f;
  int grainSamplesLeft = 0;

  bool isPrepared = false;
};

/** A synthesiser with an optional monophonic mode. Notes played while another
    is held glide to the new pitch without retriggering the envelopes, and
    releasing the newest note returns to the previous one still held. */
class DustySynthesiser : public juce::Synthesiser {
public:
  void addDustyVoice();

  void setMono(bool shouldBeMono);
  bool isMono() const { return mono; }

  void setGlideTime(float seconds) { glide.timeSeconds = seconds; }

  /** Passes the pitch bend range on to every voice. */
  void setBendRange(float semitones);

  void noteOn(int midiChannel, int midiNoteNumber, float velocity) override;
  void noteOff(int midiChannel, int midiNoteNumber, float velocity,
               bool allowTailOff) override;
  void allNotesOff(int midiChannel, bool allowTailOff) override;

private:
  SynthVoice *findKeyDownVoice(int midiChannel) const;
  void removeHeld(int midiNoteNumber);

  GlideContext glide;
  bool mono = false;
  std::array<int, 32> heldNotes{};
  int numHeld = 0;
};
