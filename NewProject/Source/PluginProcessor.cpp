/*
  ==============================================================================

    PluginProcessor.cpp
    Created: 28 Nov 2025
    Author:  Antigravity

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <cmath>

DustySynthAudioProcessor::DustySynthAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
    : AudioProcessor(
          BusesProperties()
#if !JucePlugin_IsMidiEffect
#if !JucePlugin_IsSynth
              .withInput("Input", juce::AudioChannelSet::stereo(), true)
#endif
              .withOutput("Output", juce::AudioChannelSet::stereo(), true)
#endif
              ),
      apvts(*this, nullptr, "Parameters", dusty::createParameterLayout()),
      presetManager(apvts)
#endif
{
  synth.addSound(new SynthSound());

  for (int i = 0; i < dusty::numVoices; i++)
    synth.addDustyVoice();

  layerParameters[0] = findLayerParameters("", "WAVE_A");
  layerParameters[1] = findLayerParameters("_B", "WAVE_B");

  const auto find = [this](const char *id) {
    auto *value = apvts.getRawParameterValue(id);
    jassert(value != nullptr);
    return value;
  };

  mixParameter = find("MIX");
  mixDepthParameter = find("MIX_DEPTH");
  rateModeParameter = find("RATE_MODE");
  rateDivisionParameter = find("RATE_DIV");
  rateFeelParameter = find("RATE_FEEL");
  rateCyclesParameter = find("RATE_CYCLES");
  rateBarsParameter = find("RATE_BARS");
  rateHzParameter = find("RATE_HZ");
  mixRandomParameter = find("MIX_RANDOM");
  mixShapeParameter = find("MIX_SHAPE");
  mixSpreadParameter = find("MIX_SPREAD");
  velocityAmpParameter = find("VEL_AMP");
  velocityFilterParameter = find("VEL_FILTER");
  tideParameter = find("TIDE");
  syncParameter = find("SYNC");
  voiceModeParameter = find("VOICE_MODE");
  glideParameter = find("GLIDE");
  driveParameter = find("DRIVE");
  masterParameter = find("MASTER");
  bendRangeParameter = find("BEND_RANGE");
  swayParameter = find("SWAY");
  mixModeParameter = find("MIX_MODE");
  tidePitchParameter = find("TIDE_PITCH");
  fermentParameter = find("FERMENT");
  fermentTimeParameter = find("FERMENT_TIME");
  wanderParameter = find("WANDER");
  wanderTimeParameter = find("WANDER_TIME");
  wanderCutoffParameter = find("WANDER_CUTOFF");
  wanderTextureParameter = find("WANDER_TEXTURE");
  wanderEnvParameter = find("WANDER_ENV");
  tapeMixParameter = find("TAPE_MIX");
  tapeLoopParameter = find("TAPE_LOOP");
  tapeAgeParameter = find("TAPE_AGE");
  tapeWobbleParameter = find("TAPE_WOBBLE");
  tapeFreezeParameter = find("TAPE_FREEZE");
}

DustySynthAudioProcessor::LayerParameters
DustySynthAudioProcessor::findLayerParameters(const juce::String &suffix,
                                              const juce::String &waveId) {
  const auto find = [this, &suffix](const juce::String &id) {
    auto *value = apvts.getRawParameterValue(id + suffix);
    jassert(value != nullptr);
    return value;
  };

  LayerParameters p;
  p.wave = apvts.getRawParameterValue(waveId);
  p.attack = find("ATTACK");
  p.decay = find("DECAY");
  p.sustain = find("SUSTAIN");
  p.release = find("RELEASE");
  p.filterAttack = find("FILTER_ATK");
  p.filterDecay = find("FILTER_DCY");
  p.filterSustain = find("FILTER_SUS");
  p.filterRelease = find("FILTER_REL");
  p.cutoff = find("CUTOFF");
  p.resonance = find("RESONANCE");
  p.overtone = find("OVERTONE");
  p.overtoneBright = find("OVERTONE_BRIGHT");
  for (int i = 0; i < 6; ++i)
    p.partials[(size_t)i] = find("PARTIAL_" + juce::String(i + 1));
  p.noise = find("NOISE");
  p.thick = find("THICK");
  p.sub = find("SUB");
  p.tune = find("TUNE");
  p.fine = find("FINE");
  p.filterEnvelope = find("FILTER_ENV");
  p.keyTrack = find("KEY_TRACK");
  p.pan = find("PAN");
  p.filterType = find("FILTER_TYPE");
  return p;
}

LayerSettings
DustySynthAudioProcessor::readLayerSettings(const LayerParameters &p) {
  LayerSettings s;
  s.waveform = juce::roundToInt(p.wave->load());
  s.attack = p.attack->load();
  s.decay = p.decay->load();
  s.sustain = p.sustain->load();
  s.release = p.release->load();
  s.filterAttack = p.filterAttack->load();
  s.filterDecay = p.filterDecay->load();
  s.filterSustain = p.filterSustain->load();
  s.filterRelease = p.filterRelease->load();
  s.cutoff = p.cutoff->load();
  s.resonance = p.resonance->load();
  s.overtone = p.overtone->load();
  s.overtoneBright = p.overtoneBright->load();
  for (size_t i = 0; i < s.partials.size(); ++i)
    s.partials[i] = p.partials[i] != nullptr ? p.partials[i]->load() : 1.0f;
  s.noise = p.noise->load();
  s.thick = p.thick->load();
  s.sub = p.sub->load();
  s.tune = juce::roundToInt(p.tune->load());
  s.fine = p.fine->load();
  s.filterEnvelope = p.filterEnvelope->load();
  s.keyTrack = p.keyTrack->load();
  s.pan = p.pan->load();
  s.filterType = juce::roundToInt(p.filterType->load());
  return s;
}

DustySynthAudioProcessor::~DustySynthAudioProcessor() {}

const juce::String DustySynthAudioProcessor::getName() const {
  return JucePlugin_Name;
}

bool DustySynthAudioProcessor::acceptsMidi() const {
#if JucePlugin_WantsMidiInput
  return true;
#else
  return false;
#endif
}

bool DustySynthAudioProcessor::producesMidi() const {
#if JucePlugin_ProducesMidiOutput
  return true;
#else
  return false;
#endif
}

bool DustySynthAudioProcessor::isMidiEffect() const {
#if JucePlugin_IsMidiEffect
  return true;
#else
  return false;
#endif
}

double DustySynthAudioProcessor::getTailLengthSeconds() const {
  // longest release in the parameter layout, so hosts keep the tail; the tape
  // adds its own when it is in use
  return (double)dusty::maxEnvelopeSeconds +
         (tapeMixParameter->load() > 0.0f ? dusty::maxTapeLoopSeconds : 0.0);
}

int DustySynthAudioProcessor::getNumPrograms() { return 1; }

int DustySynthAudioProcessor::getCurrentProgram() { return 0; }

void DustySynthAudioProcessor::setCurrentProgram(int) {}

const juce::String DustySynthAudioProcessor::getProgramName(int) { return {}; }

void DustySynthAudioProcessor::changeProgramName(int,
                                                 const juce::String &) {}

void DustySynthAudioProcessor::prepareToPlay(double sampleRate,
                                             int samplesPerBlock) {
  synth.setCurrentPlaybackSampleRate(sampleRate);
  mixModulator.prepare(sampleRate);
  tape.prepare(sampleRate, 2);
  lastPresetLoad = presetManager.getLoadCount();
  driveSmoothed.reset(sampleRate, 0.02);
  driveSmoothed.setCurrentAndTargetValue(driveParameter->load());
  modWheelSmoothed.reset(sampleRate, 0.05);
  modWheelSmoothed.setCurrentAndTargetValue(0.0f);
  masterSmoothed.reset(sampleRate, 0.02);
  masterSmoothed.setCurrentAndTargetValue(
      juce::Decibels::decibelsToGain(masterParameter->load()));
  liveMix.store(0.5f, std::memory_order_relaxed);

  for (int i = 0; i < synth.getNumVoices(); i++) {
    if (auto voice = dynamic_cast<SynthVoice *>(synth.getVoice(i))) {
      voice->prepareToPlay(sampleRate, samplesPerBlock,
                           getTotalNumOutputChannels());
    }
  }
}

void DustySynthAudioProcessor::releaseResources() {}

bool DustySynthAudioProcessor::isBusesLayoutSupported(
    const BusesLayout &layouts) const {
#if JucePlugin_IsMidiEffect
  juce::ignoreUnused(layouts);
  return true;
#else
  if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono() &&
      layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
    return false;

#if !JucePlugin_IsSynth
  if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
    return false;
#endif

  return true;
#endif
}

void DustySynthAudioProcessor::processBlock(juce::AudioBuffer<float> &buffer,
                                            juce::MidiBuffer &midiMessages) {
  juce::ScopedNoDenormals noDenormals;
  auto totalNumInputChannels = getTotalNumInputChannels();
  auto totalNumOutputChannels = getTotalNumOutputChannels();

  for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
    buffer.clear(i, 0, buffer.getNumSamples());

  midiLearn.process(midiMessages);

  const auto mix = mixParameter->load();
  const auto mixDepth = modWheelDepth(midiMessages, mixDepthParameter->load(),
                                     buffer.getNumSamples());
  dusty::RateSetting mixRate;
  mixRate.mode = juce::roundToInt(rateModeParameter->load());
  mixRate.division = juce::roundToInt(rateDivisionParameter->load());
  mixRate.feel = juce::roundToInt(rateFeelParameter->load());
  mixRate.cycles = juce::roundToInt(rateCyclesParameter->load());
  mixRate.bars = juce::roundToInt(rateBarsParameter->load());
  mixRate.hz = (double)rateHzParameter->load();
  const auto mixRandom = mixRandomParameter->load();
  const auto mixShape = mixShapeParameter->load();
  const auto velocityAmp = velocityAmpParameter->load();
  const auto velocityFilter = velocityFilterParameter->load();
  const auto tideDepth = tideParameter->load();
  const auto ferment = fermentParameter->load();
  const auto fermentTime = fermentTimeParameter->load();
  const auto wander = wanderParameter->load();
  const auto wanderTime = wanderTimeParameter->load();
  const bool wanderCutoff = wanderCutoffParameter->load() > 0.5f;
  const bool wanderTexture = wanderTextureParameter->load() > 0.5f;
  const bool wanderEnv = wanderEnvParameter->load() > 0.5f;

  double bpm = 120.0;

  if (auto *playHead = getPlayHead())
    if (const auto position = playHead->getPosition())
      if (const auto hostBpm = position->getBpm())
        bpm = *hostBpm;

  auto settingsA = readLayerSettings(layerParameters[0]);
  auto settingsB = readLayerSettings(layerParameters[1]);
  const float cutoff = settingsA.cutoff;
  const float cutoffB = settingsB.cutoff;
  const float overtoneBright = settingsA.overtoneBright;
  const float overtoneBrightB = settingsB.overtoneBright;

  const auto mixFrame = mixModulator.advance(
      mix, mixDepth, mixRate, mixRandom, mixShape, bpm, buffer.getNumSamples());
  constexpr float tideCutoffOctaves = 0.75f;
  constexpr float tideBrightnessRange = 0.2f;

  // TIDE_PITCH and SWAY are their own amounts, so they work with the TIDE
  // knob at zero
  const float tidePitch = tidePitchParameter->load();
  const float sway = swayParameter->load();
  const int mixMode = juce::jlimit(0, dusty::numMixModes - 1,
                                   juce::roundToInt(mixModeParameter->load()));
  const float mixSpread = mixSpreadParameter->load();

  for (int i = 0; i < synth.getNumVoices(); i++) {
    if (auto voice = dynamic_cast<SynthVoice *>(synth.getVoice(i))) {
      // with SPREAD up, each voice reads the LFO from its own point in the
      // cycle; at zero they all share one
      const auto frame = mixSpread > 0.0f
                             ? mixFrame.withPhaseOffset(
                                   (double)(mixSpread * voice->getLfoOffset()))
                             : mixFrame;

      const float tideMotion = juce::jlimit(
          -1.0f, 1.0f, 0.5f * (frame.startTide + frame.endTide) * tideDepth);

      auto voiceA = settingsA;
      auto voiceB = settingsB;
      voiceA.cutoff = juce::jlimit(
          20.0f, 20000.0f, cutoff * std::exp2(tideMotion * tideCutoffOctaves));
      voiceB.cutoff = juce::jlimit(
          20.0f, 20000.0f,
          cutoffB * std::exp2(-tideMotion * tideCutoffOctaves));
      voiceA.overtoneBright = juce::jlimit(
          0.0f, 1.0f, overtoneBright + tideMotion * tideBrightnessRange);
      voiceB.overtoneBright = juce::jlimit(
          0.0f, 1.0f, overtoneBrightB - tideMotion * tideBrightnessRange);

      // SWAY walks the two layers across the stereo field in opposite
      // directions, from wherever their PAN knobs put them. With SPREAD up
      // each voice is at its own point in the cycle, so a chord smears across
      // the image rather than swinging as one block.
      const float swayMotion = 0.5f * (frame.startTide + frame.endTide) * sway;
      voiceA.pan = dusty::swayedPan(settingsA.pan, swayMotion);
      voiceB.pan = dusty::swayedPan(settingsB.pan, -swayMotion);

      const float pitchStart = juce::jlimit(-dusty::maxTidePitchSemitones,
                                            dusty::maxTidePitchSemitones,
                                            tidePitch * frame.startTide);
      const float pitchEnd = juce::jlimit(-dusty::maxTidePitchSemitones,
                                          dusty::maxTidePitchSemitones,
                                          tidePitch * frame.endTide);

      voice->setPitchModRamp(pitchStart, pitchEnd);
      voice->updateLayer(0, voiceA);
      voice->updateLayer(1, voiceB);
      voice->setVelocitySensitivity(velocityAmp, velocityFilter);
      voice->setFerment(ferment, fermentTime);
      voice->setWander(wander, wanderTime, wanderCutoff, wanderTexture,
                       wanderEnv);
      voice->setMixModulation(frame.centre, frame.depth, frame.shape,
                              frame.startPhase, frame.endPhase);
      voice->setSyncEnabled(syncParameter->load() > 0.5f);
      voice->setMixMode(mixMode);
    }
  }

  synth.setMono(voiceModeParameter->load() > 0.5f);
  synth.setGlideTime(glideParameter->load());
  synth.setBendRange(bendRangeParameter->load());

  liveMix.store(mixModulator.getLiveMix(), std::memory_order_relaxed);

  synth.renderNextBlock(buffer, midiMessages, 0, buffer.getNumSamples());

  applyDrive(buffer);

  // a new preset starts with an empty tape: the old loop would otherwise play
  // on under the new sound, and a new loop length would bend it
  if (const int loads = presetManager.getLoadCount(); loads != lastPresetLoad) {
    lastPresetLoad = loads;
    tape.requestClear();
  }

  // the tape is the last stage, so it ages the sound as it leaves the drive
  dusty::TapeMemory::Settings tapeSettings;
  const int loopIndex = juce::jlimit(0, 5, juce::roundToInt(tapeLoopParameter->load()));
  tapeSettings.loopSeconds = dusty::tapeLoopBeats[loopIndex] * 60.0 /
                             juce::jmax(1.0, bpm);
  tapeSettings.age = tapeAgeParameter->load();
  tapeSettings.wobble = tapeWobbleParameter->load();
  tapeSettings.mix = tapeMixParameter->load();
  tapeSettings.freeze = tapeFreezeParameter->load() > 0.5f;
  tape.process(buffer, tapeSettings);

  applyMaster(buffer);
}

/** How much the mix LFO should swing this block, given the patch's DEPTH and
    where the mod wheel is.

    The wheel interpolates from the patch's own depth up towards full rather
    than scaling it. At wheel zero a preset sounds exactly as saved, so DEPTH
    0 still means no movement at rest, and pushing the wheel opens movement on
    any patch, including a still one. Scaling the depth instead would leave the
    wheel dead on every still preset, which is the patch most worth animating.

    The wheel steps aside if it has been mapped to a parameter with MIDI learn,
    so one physical control never does two things at once. */
float DustySynthAudioProcessor::modWheelDepth(const juce::MidiBuffer &midi,
                                              float depth, int numSamples) {
  constexpr int modWheelController = 1;

  if (midiLearn.isControllerMapped(modWheelController)) {
    modWheelSmoothed.setTargetValue(0.0f);
  } else {
    for (const auto metadata : midi) {
      const auto message = metadata.getMessage();

      if (message.isController() &&
          message.getControllerNumber() == modWheelController)
        modWheelSmoothed.setTargetValue((float)message.getControllerValue() /
                                        127.0f);
    }
  }

  const float wheel = modWheelSmoothed.skip(numSamples);
  return dusty::depthWithModWheel(depth, wheel);
}

void DustySynthAudioProcessor::applyMaster(juce::AudioBuffer<float> &buffer) {
  masterSmoothed.setTargetValue(
      juce::Decibels::decibelsToGain(masterParameter->load()));

  const int numChannels = juce::jmin(getTotalNumOutputChannels(),
                                     buffer.getNumChannels());

  // The very last thing in the chain, after the tape, so it trims everything
  // the instrument makes. Smoothed, because a preset change can move it a
  // long way at once.
  for (int sample = 0; sample < buffer.getNumSamples(); ++sample) {
    const float gain = masterSmoothed.getNextValue();

    for (int channel = 0; channel < numChannels; ++channel)
      buffer.getWritePointer(channel)[sample] *= gain;
  }
}

void DustySynthAudioProcessor::applyDrive(juce::AudioBuffer<float> &buffer) {
  driveSmoothed.setTargetValue(driveParameter->load());

  if (!driveSmoothed.isSmoothing() && driveSmoothed.getTargetValue() <= 0.0f)
    return;

  // a soft clip on the summed voices, like overdriving a mixer: chords
  // interact as well as individual notes
  const int numChannels = juce::jmin(getTotalNumOutputChannels(),
                                     buffer.getNumChannels());

  for (int sample = 0; sample < buffer.getNumSamples(); ++sample) {
    const float amount = driveSmoothed.getNextValue();
    const float gain = 1.0f + 7.0f * amount;
    const float makeUp = 1.0f / std::sqrt(gain);

    for (int channel = 0; channel < numChannels; ++channel) {
      auto *data = buffer.getWritePointer(channel);
      data[sample] = std::tanh(gain * data[sample]) * makeUp;
    }
  }
}

bool DustySynthAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor *DustySynthAudioProcessor::createEditor() {
  return new DustySynthAudioProcessorEditor(*this);
}

void DustySynthAudioProcessor::getStateInformation(
    juce::MemoryBlock &destData) {
  auto state = apvts.copyState();
  state.setProperty("presetName", presetManager.getCurrentName(), nullptr);
  state.removeChild(state.getChildWithName(MidiLearn::treeType), nullptr);
  state.appendChild(midiLearn.toValueTree(), nullptr);
  std::unique_ptr<juce::XmlElement> xml(state.createXml());
  copyXmlToBinary(*xml, destData);
}

/** Projects saved before the LFO rate was split hold one MIX_RATE index. */
static void migrateLegacyRate(juce::ValueTree &tree) {
  auto legacy = tree.getChildWithProperty("id", "MIX_RATE");

  if (!legacy.isValid())
    return;

  const bool hasNewRate = tree.getChildWithProperty("id", "RATE_MODE").isValid();
  const int index = juce::roundToInt((double)legacy.getProperty("value"));

  tree.removeChild(legacy, nullptr);

  if (hasNewRate)
    return;

  for (const auto &[id, value] :
       dusty::rateParameterValues(dusty::rateFromLegacyIndex(index))) {
    juce::ValueTree param("PARAM");
    param.setProperty("id", id, nullptr);
    param.setProperty("value", value, nullptr);
    tree.appendChild(param, nullptr);
  }
}

void DustySynthAudioProcessor::setStateInformation(const void *data,
                                                   int sizeInBytes) {
  std::unique_ptr<juce::XmlElement> xmlState(
      getXmlFromBinary(data, sizeInBytes));
  if (xmlState.get() != nullptr)
    if (xmlState->hasTagName(apvts.state.getType())) {
      auto tree = juce::ValueTree::fromXml(*xmlState);

      // the mappings live in the project state only, never in apvts.state,
      // which presets are saved from
      const auto mappings = tree.getChildWithName(MidiLearn::treeType);
      midiLearn.restore(mappings);
      tree.removeChild(mappings, nullptr);

      migrateLegacyRate(tree);
      dusty::migrateLegacyFilterEnvelope(tree);

      apvts.replaceState(tree);
      presetManager.restoreFromStateName(
          tree.getProperty("presetName").toString());
    }
}

// This creates new instances of the plugin..
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() {
  return new DustySynthAudioProcessor();
}
