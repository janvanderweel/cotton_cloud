/*
  ==============================================================================

    SynthVoice.cpp
    Created: 28 Nov 2025
    Author:  Antigravity

  ==============================================================================
*/

#include "SynthVoice.h"

SynthVoice::SynthVoice() {}

bool SynthVoice::canPlaySound(juce::SynthesiserSound *sound) {
  return dynamic_cast<SynthSound *>(sound) != nullptr;
}

void SynthVoice::startNote(int midiNoteNumber, float velocity,
                           juce::SynthesiserSound *sound,
                           int currentPitchWheelPosition) {
  auto frequency = juce::MidiMessage::getMidiNoteInHertz(midiNoteNumber);

  // Add some random drift to start phase or frequency for authenticity
  float driftAmount = 0.005f; // 0.5% drift
  float detune1 =
      1.0f + (random.nextFloat() * driftAmount - (driftAmount / 2.0f));
  float detune2 =
      1.0f + (random.nextFloat() * driftAmount - (driftAmount / 2.0f));
  float detune3 =
      1.0f + (random.nextFloat() * driftAmount - (driftAmount / 2.0f));

  osc1.setFrequency(frequency * detune1);
  osc2.setFrequency(frequency * 1.01f * detune2); // Slight detune
  osc3.setFrequency(frequency * 0.99f * detune3); // Slight detune underneath

  adsr.noteOn();
}

void SynthVoice::stopNote(float velocity, bool allowTailOff) {
  adsr.noteOff();
  if (!allowTailOff || !adsr.isActive())
    clearCurrentNote();
}

void SynthVoice::controllerMoved(int controllerNumber, int newControllerValue) {
}

void SynthVoice::pitchWheelMoved(int newPitchWheelValue) {}

void SynthVoice::prepareToPlay(double sampleRate, int samplesPerBlock,
                               int outputChannels) {
  juce::dsp::ProcessSpec spec;
  spec.maximumBlockSize = samplesPerBlock;
  spec.sampleRate = sampleRate;
  spec.numChannels = outputChannels;

  osc1.prepare(spec);
  osc2.prepare(spec);
  osc3.prepare(spec);

  osc1Gain.prepare(spec);
  osc2Gain.prepare(spec);
  osc3Gain.prepare(spec);

  filter.prepare(spec);

  adsr.setSampleRate(sampleRate);

  // Initialize oscillators with waveforms
  // Minimoog style: Sawtooth is very common
  osc1.initialise([](float x) {
    return x / juce::MathConstants<float>::pi;
  }); // Sawtooth approximation
  osc2.initialise([](float x) { return x < 0.0f ? -1.0f : 1.0f; }); // Square
  osc3.initialise([](float x) {
    return (std::asin(std::sin(x)) * 2.0f) / juce::MathConstants<float>::pi;
  }); // Triangle

  osc1Gain.setGainLinear(0.4f);
  osc2Gain.setGainLinear(0.3f);
  osc3Gain.setGainLinear(0.3f);

  filter.setMode(juce::dsp::LadderFilterMode::LPF24);
  filter.setCutoffFrequencyHz(2000.0f);
  filter.setResonance(0.1f);

  adsrParams.attack = 0.1f;
  adsrParams.decay = 0.1f;
  adsrParams.sustain = 1.0f;
  adsrParams.release = 0.4f;
  adsr.setParameters(adsrParams);

  isPrepared = true;
}

void SynthVoice::renderNextBlock(juce::AudioBuffer<float> &outputBuffer,
                                 int startSample, int numSamples) {
  if (!isPrepared)
    return;

  if (!isVoiceActive())
    return;

  synthBuffer.setSize(outputBuffer.getNumChannels(), numSamples, false, false,
                      true);
  synthBuffer.clear();

  juce::dsp::AudioBlock<float> audioBlock(synthBuffer);

  // Process Oscillators
  // We need to process them into the block. Since dsp::Oscillator replaces
  // content, we need to mix. Actually dsp::Oscillator::process adds to the
  // context? No, it replaces.

  // Strategy: Process each osc into a temp buffer/block, apply gain, then mix.
  // To keep it simple and efficient, let's process sample by sample or use the
  // context properly. But dsp::Oscillator is designed for block processing.

  // Let's use the context object.
  // We can use a mixer, or just sum them up.

  // For simplicity in this "simple synth", let's iterate samples. It's often
  // easier for custom mixing. But for performance, block is better.

  // Let's try to use the dsp modules correctly.
  // We can process osc1 into the block.
  osc1.process(juce::dsp::ProcessContextReplacing<float>(audioBlock));
  osc1Gain.process(juce::dsp::ProcessContextReplacing<float>(audioBlock));

  // Need a temp block for osc2
  juce::AudioBuffer<float> tempBuffer(outputBuffer.getNumChannels(),
                                      numSamples);
  juce::dsp::AudioBlock<float> tempBlock(tempBuffer);

  osc2.process(juce::dsp::ProcessContextReplacing<float>(tempBlock));
  osc2Gain.process(juce::dsp::ProcessContextReplacing<float>(tempBlock));
  audioBlock.add(tempBlock);

  osc3.process(juce::dsp::ProcessContextReplacing<float>(tempBlock));
  osc3Gain.process(juce::dsp::ProcessContextReplacing<float>(tempBlock));
  audioBlock.add(tempBlock);

  // Filter
  filter.process(juce::dsp::ProcessContextReplacing<float>(audioBlock));

  // ADSR
  adsr.applyEnvelopeToBuffer(synthBuffer, 0, numSamples);

  // Copy to output
  for (int channel = 0; channel < outputBuffer.getNumChannels(); ++channel) {
    outputBuffer.addFrom(channel, startSample, synthBuffer, channel, 0,
                         numSamples);

    if (!adsr.isActive()) {
      clearCurrentNote();
    }
  }
}

void SynthVoice::updateFilter(float cutoff, float resonance) {
  filter.setCutoffFrequencyHz(cutoff);
  filter.setResonance(resonance);
}

void SynthVoice::updateADSR(float attack, float decay, float sustain,
                            float release) {
  adsrParams.attack = attack;
  adsrParams.decay = decay;
  adsrParams.sustain = sustain;
  adsrParams.release = release;
  adsr.setParameters(adsrParams);
}
