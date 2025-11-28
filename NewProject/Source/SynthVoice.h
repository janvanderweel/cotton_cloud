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

class SynthVoice : public juce::SynthesiserVoice {
public:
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

  void updateFilter(float cutoff, float resonance);
  void updateADSR(float attack, float decay, float sustain, float release);

private:
  juce::dsp::ProcessorChain<
      juce::dsp::Oscillator<float>, juce::dsp::Oscillator<float>,
      juce::dsp::Oscillator<float>, juce::dsp::LadderFilter<float>,
      juce::dsp::Gain<float>>
      processorChain;

  // We might need separate oscillators to mix them properly before the filter
  // Let's use a custom DSP chain or just member objects for more control

  juce::dsp::Oscillator<float> osc1;
  juce::dsp::Oscillator<float> osc2;
  juce::dsp::Oscillator<float> osc3;

  juce::dsp::Gain<float> osc1Gain;
  juce::dsp::Gain<float> osc2Gain;
  juce::dsp::Gain<float> osc3Gain;

  juce::dsp::LadderFilter<float> filter;
  juce::ADSR adsr;
  juce::ADSR::Parameters adsrParams;

  juce::AudioBuffer<float> synthBuffer;

  // Drift parameters for "dusty" sound
  float drift1 = 0.0f;
  float drift2 = 0.0f;
  float drift3 = 0.0f;
  juce::Random random;

  bool isPrepared = false;
};
