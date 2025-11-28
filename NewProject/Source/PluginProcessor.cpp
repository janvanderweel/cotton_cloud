/*
  ==============================================================================

    PluginProcessor.cpp
    Created: 28 Nov 2025
    Author:  Antigravity

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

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
      apvts(*this, nullptr, "Parameters", createParameterLayout())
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

double DustySynthAudioProcessor::getTailLengthSeconds() const { return 0.0; }

int DustySynthAudioProcessor::getNumPrograms() { return 1; }

int DustySynthAudioProcessor::getCurrentProgram() { return 0; }

void DustySynthAudioProcessor::setCurrentProgram(int index) {}

const juce::String DustySynthAudioProcessor::getProgramName(int index) {
  return {};
}

void DustySynthAudioProcessor::changeProgramName(int index,
                                                 const juce::String &newName) {}

void DustySynthAudioProcessor::prepareToPlay(double sampleRate,
                                             int samplesPerBlock) {
  synth.setCurrentPlaybackSampleRate(sampleRate);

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
  auto attack = apvts.getRawParameterValue("ATTACK")->load();
  auto decay = apvts.getRawParameterValue("DECAY")->load();
  auto sustain = apvts.getRawParameterValue("SUSTAIN")->load();
  auto release = apvts.getRawParameterValue("RELEASE")->load();
  auto cutoff = apvts.getRawParameterValue("CUTOFF")->load();
  auto resonance = apvts.getRawParameterValue("RESONANCE")->load();

  for (int i = 0; i < synth.getNumVoices(); i++) {
    if (auto voice = dynamic_cast<SynthVoice *>(synth.getVoice(i))) {
      voice->updateADSR(attack, decay, sustain, release);
      voice->updateFilter(cutoff, resonance);
    }
  }

  synth.renderNextBlock(buffer, midiMessages, 0, buffer.getNumSamples());
}

bool DustySynthAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor *DustySynthAudioProcessor::createEditor() {
  return new DustySynthAudioProcessorEditor(*this);
}

void DustySynthAudioProcessor::getStateInformation(
    juce::MemoryBlock &destData) {
  auto state = apvts.copyState();
  std::unique_ptr<juce::XmlElement> xml(state.createXml());
  copyXmlToBinary(*xml, destData);
}

void DustySynthAudioProcessor::setStateInformation(const void *data,
                                                   int sizeInBytes) {
  std::unique_ptr<juce::XmlElement> xmlState(
      getXmlFromBinary(data, sizeInBytes));
  if (xmlState.get() != nullptr)
    if (xmlState->hasTagName(apvts.state.getType()))
      apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

// This creates new instances of the plugin..
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() {
  return new DustySynthAudioProcessor();
}
