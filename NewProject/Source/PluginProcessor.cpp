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
      apvts(*this, nullptr, "Parameters", createParameterLayout()),
      presetManager(apvts)
#endif
{
  synth.addSound(new SynthSound());

  for (int i = 0; i < 8; i++) {
    synth.addVoice(new SynthVoice());
  }
}

DustySynthAudioProcessor::~DustySynthAudioProcessor() {}

juce::AudioProcessorValueTreeState::ParameterLayout
DustySynthAudioProcessor::createParameterLayout() {
  std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

  const juce::StringArray waveChoices{"SINE", "TRIANGLE", "SAW", "SQUARE"};

  params.push_back(std::make_unique<juce::AudioParameterChoice>(
      "WAVE_A", "Wave A", waveChoices, 2)); // SAW
  params.push_back(std::make_unique<juce::AudioParameterChoice>(
      "WAVE_B", "Wave B", waveChoices, 0)); // SINE

  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "ATTACK", "Attack", 0.01f, 5.0f, 0.1f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "DECAY", "Decay", 0.01f, 5.0f, 0.1f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "SUSTAIN", "Sustain", 0.0f, 1.0f, 1.0f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "RELEASE", "Release", 0.01f, 5.0f, 0.4f));

  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "CUTOFF", "Cutoff", 20.0f, 20000.0f, 2000.0f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "RESONANCE", "Resonance", 0.0f, 1.0f, 0.1f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "OVERTONE", "Overtone", 0.0f, 1.0f, 0.0f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "OVERTONE_BRIGHT", "Overtone Bright", 0.0f, 1.0f, 0.5f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "OVERTONE_BALANCE", "Overtone Balance", 0.0f, 1.0f, 0.5f));
  params.push_back(std::make_unique<juce::AudioParameterInt>(
      "OVERTONE_COUNT", "Overtone Count", 1, 6, 6));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "NOISE", "Noise", 0.0f, 1.0f, 0.0f));

  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "ATTACK_B", "Attack B", 0.01f, 5.0f, 0.1f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "DECAY_B", "Decay B", 0.01f, 5.0f, 0.1f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "SUSTAIN_B", "Sustain B", 0.0f, 1.0f, 1.0f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "RELEASE_B", "Release B", 0.01f, 5.0f, 0.4f));

  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "CUTOFF_B", "Cutoff B", 20.0f, 20000.0f, 2000.0f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "RESONANCE_B", "Resonance B", 0.0f, 1.0f, 0.1f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "OVERTONE_B", "Overtone B", 0.0f, 1.0f, 0.0f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "OVERTONE_BRIGHT_B", "Overtone Bright B", 0.0f, 1.0f, 0.5f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "OVERTONE_BALANCE_B", "Overtone Balance B", 0.0f, 1.0f, 0.5f));
  params.push_back(std::make_unique<juce::AudioParameterInt>(
      "OVERTONE_COUNT_B", "Overtone Count B", 1, 6, 6));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "NOISE_B", "Noise B", 0.0f, 1.0f, 0.0f));

  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "MIX", "Mix", 0.0f, 1.0f, 0.5f));

  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "MIX_DEPTH", "Mix Depth", 0.0f, 1.0f, 0.0f));
  params.push_back(std::make_unique<juce::AudioParameterChoice>(
      "MIX_RATE", "Mix Rate", dusty::mixRateLabels(),
      dusty::defaultMixRateIndex));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "MIX_RANDOM", "Mix Random", 0.0f, 1.0f, 0.0f));

  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "VEL_AMP", "Velocity Amp", 0.0f, 1.0f, 1.0f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "VEL_FILTER", "Velocity Filter", 0.0f, 1.0f, 0.25f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      "TIDE", "Tide", 0.0f, 1.0f, 0.0f));

  return {params.begin(), params.end()};
}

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
  // longest release in the parameter layout, so hosts keep the tail
  return 5.0;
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

  // Update Voice Parameters
  auto waveA = juce::roundToInt(apvts.getRawParameterValue("WAVE_A")->load());
  auto waveB = juce::roundToInt(apvts.getRawParameterValue("WAVE_B")->load());

  auto attack = apvts.getRawParameterValue("ATTACK")->load();
  auto decay = apvts.getRawParameterValue("DECAY")->load();
  auto sustain = apvts.getRawParameterValue("SUSTAIN")->load();
  auto release = apvts.getRawParameterValue("RELEASE")->load();
  auto cutoff = apvts.getRawParameterValue("CUTOFF")->load();
  auto resonance = apvts.getRawParameterValue("RESONANCE")->load();
  auto overtone = apvts.getRawParameterValue("OVERTONE")->load();
  auto overtoneBright =
      apvts.getRawParameterValue("OVERTONE_BRIGHT")->load();
  auto overtoneBalance =
      apvts.getRawParameterValue("OVERTONE_BALANCE")->load();
  auto overtoneCount = juce::roundToInt(
      apvts.getRawParameterValue("OVERTONE_COUNT")->load());
  auto noise = apvts.getRawParameterValue("NOISE")->load();

  auto attackB = apvts.getRawParameterValue("ATTACK_B")->load();
  auto decayB = apvts.getRawParameterValue("DECAY_B")->load();
  auto sustainB = apvts.getRawParameterValue("SUSTAIN_B")->load();
  auto releaseB = apvts.getRawParameterValue("RELEASE_B")->load();
  auto cutoffB = apvts.getRawParameterValue("CUTOFF_B")->load();
  auto resonanceB = apvts.getRawParameterValue("RESONANCE_B")->load();
  auto overtoneB = apvts.getRawParameterValue("OVERTONE_B")->load();
  auto overtoneBrightB =
      apvts.getRawParameterValue("OVERTONE_BRIGHT_B")->load();
  auto overtoneBalanceB =
      apvts.getRawParameterValue("OVERTONE_BALANCE_B")->load();
  auto overtoneCountB = juce::roundToInt(
      apvts.getRawParameterValue("OVERTONE_COUNT_B")->load());
  auto noiseB = apvts.getRawParameterValue("NOISE_B")->load();

  auto mix = apvts.getRawParameterValue("MIX")->load();
  auto mixDepth = apvts.getRawParameterValue("MIX_DEPTH")->load();
  auto mixRate = juce::roundToInt(
      apvts.getRawParameterValue("MIX_RATE")->load());
  auto mixRandom = apvts.getRawParameterValue("MIX_RANDOM")->load();
  auto velocityAmp = apvts.getRawParameterValue("VEL_AMP")->load();
  auto velocityFilter = apvts.getRawParameterValue("VEL_FILTER")->load();
  auto tideDepth = apvts.getRawParameterValue("TIDE")->load();

  double bpm = 120.0;

  if (auto *playHead = getPlayHead())
    if (const auto position = playHead->getPosition())
      if (const auto hostBpm = position->getBpm())
        bpm = *hostBpm;

  LayerSettings settingsA;
  settingsA.waveform = waveA;
  settingsA.attack = attack;
  settingsA.decay = decay;
  settingsA.sustain = sustain;
  settingsA.release = release;
  settingsA.cutoff = cutoff;
  settingsA.resonance = resonance;
  settingsA.overtone = overtone;
  settingsA.overtoneBright = overtoneBright;
  settingsA.overtoneBalance = overtoneBalance;
  settingsA.overtoneCount = overtoneCount;
  settingsA.noise = noise;

  LayerSettings settingsB;
  settingsB.waveform = waveB;
  settingsB.attack = attackB;
  settingsB.decay = decayB;
  settingsB.sustain = sustainB;
  settingsB.release = releaseB;
  settingsB.cutoff = cutoffB;
  settingsB.resonance = resonanceB;
  settingsB.overtone = overtoneB;
  settingsB.overtoneBright = overtoneBrightB;
  settingsB.overtoneBalance = overtoneBalanceB;
  settingsB.overtoneCount = overtoneCountB;
  settingsB.noise = noiseB;

  const auto mixFrame = mixModulator.advance(
      mix, mixDepth, mixRate, mixRandom, bpm, buffer.getNumSamples());
  const float tideMotion =
      juce::jlimit(-1.0f, 1.0f,
                   0.5f * (mixFrame.startTide + mixFrame.endTide) * tideDepth);

  constexpr float tideCutoffOctaves = 0.75f;
  constexpr float tideBrightnessRange = 0.2f;
  settingsA.cutoff = juce::jlimit(
      20.0f, 20000.0f, cutoff * std::exp2(tideMotion * tideCutoffOctaves));
  settingsB.cutoff = juce::jlimit(
      20.0f, 20000.0f, cutoffB * std::exp2(-tideMotion * tideCutoffOctaves));
  settingsA.overtoneBright = juce::jlimit(
      0.0f, 1.0f, overtoneBright + tideMotion * tideBrightnessRange);
  settingsB.overtoneBright = juce::jlimit(
      0.0f, 1.0f, overtoneBrightB - tideMotion * tideBrightnessRange);

  for (int i = 0; i < synth.getNumVoices(); i++) {
    if (auto voice = dynamic_cast<SynthVoice *>(synth.getVoice(i))) {
      voice->updateLayer(0, settingsA);
      voice->updateLayer(1, settingsB);
      voice->setVelocitySensitivity(velocityAmp, velocityFilter);
      voice->setMixRamp(mixFrame.startMix, mixFrame.endMix);
    }
  }

  liveMix.store(mixModulator.getLiveMix(), std::memory_order_relaxed);

  synth.renderNextBlock(buffer, midiMessages, 0, buffer.getNumSamples());
}

bool DustySynthAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor *DustySynthAudioProcessor::createEditor() {
  return new DustySynthAudioProcessorEditor(*this);
}

void DustySynthAudioProcessor::getStateInformation(
    juce::MemoryBlock &destData) {
  auto state = apvts.copyState();
  state.setProperty("presetName", presetManager.getCurrentName(), nullptr);
  std::unique_ptr<juce::XmlElement> xml(state.createXml());
  copyXmlToBinary(*xml, destData);
}

void DustySynthAudioProcessor::setStateInformation(const void *data,
                                                   int sizeInBytes) {
  std::unique_ptr<juce::XmlElement> xmlState(
      getXmlFromBinary(data, sizeInBytes));
  if (xmlState.get() != nullptr)
    if (xmlState->hasTagName(apvts.state.getType())) {
      auto tree = juce::ValueTree::fromXml(*xmlState);
      apvts.replaceState(tree);
      presetManager.restoreFromStateName(
          tree.getProperty("presetName").toString());
    }
}

// This creates new instances of the plugin..
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() {
  return new DustySynthAudioProcessor();
}
