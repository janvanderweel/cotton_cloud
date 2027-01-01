/*
  ==============================================================================

    PluginProcessor.h
    Created: 28 Nov 2025
    Author:  Antigravity

  ==============================================================================
*/

#pragma once

#include "MidiLearn.h"
#include "MixModulation.h"
#include "Parameters.h"
#include "PresetManager.h"
#include "SynthSound.h"
#include "SynthVoice.h"
#include "TapeMemory.h"
#include <JuceHeader.h>

#include <array>
#include <atomic>

class DustySynthAudioProcessor : public juce::AudioProcessor {
public:
  DustySynthAudioProcessor();
  ~DustySynthAudioProcessor() override;

  void prepareToPlay(double sampleRate, int samplesPerBlock) override;
  void releaseResources() override;

#ifndef JucePlugin_PreferredChannelConfigurations
  bool isBusesLayoutSupported(const BusesLayout &layouts) const override;
#endif

  void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;

  juce::AudioProcessorEditor *createEditor() override;
  bool hasEditor() const override;

  const juce::String getName() const override;

  bool acceptsMidi() const override;
  bool producesMidi() const override;
  bool isMidiEffect() const override;
  double getTailLengthSeconds() const override;

  int getNumPrograms() override;
  int getCurrentProgram() override;
  void setCurrentProgram(int index) override;
  const juce::String getProgramName(int index) override;
  void changeProgramName(int index, const juce::String &newName) override;

  void getStateInformation(juce::MemoryBlock &destData) override;
  void setStateInformation(const void *data, int sizeInBytes) override;

  juce::AudioProcessorValueTreeState apvts;
  PresetManager presetManager;
  MidiLearn midiLearn{*this};

  /** The crossfade position currently being played. The editor uses this to
      draw the moving tick on the MIX slider. */
  float getLiveMix() const { return liveMix.load(std::memory_order_relaxed); }

private:
  DustySynthesiser synth;
  dusty::MixModulator mixModulator;
  dusty::TapeMemory tape;
  int lastPresetLoad = 0;
  std::atomic<float> liveMix{0.5f};

  /** Raw parameter values, looked up once so processBlock does no string
      searches. */
  struct LayerParameters {
    std::atomic<float> *wave = nullptr;
    std::atomic<float> *attack = nullptr;
    std::atomic<float> *decay = nullptr;
    std::atomic<float> *sustain = nullptr;
    std::atomic<float> *release = nullptr;
    std::atomic<float> *filterAttack = nullptr;
    std::atomic<float> *filterDecay = nullptr;
    std::atomic<float> *filterSustain = nullptr;
    std::atomic<float> *filterRelease = nullptr;
    std::atomic<float> *cutoff = nullptr;
    std::atomic<float> *resonance = nullptr;
    std::atomic<float> *overtone = nullptr;
    std::atomic<float> *overtoneBright = nullptr;
    std::atomic<float> *overtoneBalance = nullptr;
    std::atomic<float> *overtoneCount = nullptr;
    std::atomic<float> *noise = nullptr;
    std::atomic<float> *thick = nullptr;
    std::atomic<float> *sub = nullptr;
    std::atomic<float> *tune = nullptr;
    std::atomic<float> *fine = nullptr;
    std::atomic<float> *filterEnvelope = nullptr;
    std::atomic<float> *keyTrack = nullptr;
    std::atomic<float> *pan = nullptr;
    std::atomic<float> *filterType = nullptr;
  };

  LayerParameters findLayerParameters(const juce::String &suffix,
                                      const juce::String &waveId);
  static LayerSettings readLayerSettings(const LayerParameters &);
  void applyDrive(juce::AudioBuffer<float> &buffer);
  void applyMaster(juce::AudioBuffer<float> &buffer);
  float modWheelDepth(const juce::MidiBuffer &midi, float depth,
                      int numSamples);

  std::array<LayerParameters, 2> layerParameters;
  std::atomic<float> *mixParameter = nullptr;
  std::atomic<float> *mixDepthParameter = nullptr;
  std::atomic<float> *rateModeParameter = nullptr;
  std::atomic<float> *rateDivisionParameter = nullptr;
  std::atomic<float> *rateFeelParameter = nullptr;
  std::atomic<float> *rateCyclesParameter = nullptr;
  std::atomic<float> *rateBarsParameter = nullptr;
  std::atomic<float> *rateHzParameter = nullptr;
  std::atomic<float> *mixRandomParameter = nullptr;
  std::atomic<float> *mixShapeParameter = nullptr;
  std::atomic<float> *mixSpreadParameter = nullptr;
  std::atomic<float> *velocityAmpParameter = nullptr;
  std::atomic<float> *velocityFilterParameter = nullptr;
  std::atomic<float> *tideParameter = nullptr;
  std::atomic<float> *syncParameter = nullptr;
  std::atomic<float> *voiceModeParameter = nullptr;
  std::atomic<float> *glideParameter = nullptr;
  std::atomic<float> *driveParameter = nullptr;
  std::atomic<float> *masterParameter = nullptr;
  std::atomic<float> *bendRangeParameter = nullptr;
  std::atomic<float> *swayParameter = nullptr;
  std::atomic<float> *mixModeParameter = nullptr;
  std::atomic<float> *tidePitchParameter = nullptr;
  std::atomic<float> *fermentParameter = nullptr;
  std::atomic<float> *fermentTimeParameter = nullptr;
  std::atomic<float> *wanderParameter = nullptr;
  std::atomic<float> *wanderTimeParameter = nullptr;
  std::atomic<float> *wanderCutoffParameter = nullptr;
  std::atomic<float> *wanderTextureParameter = nullptr;
  std::atomic<float> *wanderEnvParameter = nullptr;
  std::atomic<float> *tapeMixParameter = nullptr;
  std::atomic<float> *tapeLoopParameter = nullptr;
  std::atomic<float> *tapeAgeParameter = nullptr;
  std::atomic<float> *tapeWobbleParameter = nullptr;
  std::atomic<float> *tapeFreezeParameter = nullptr;

  juce::SmoothedValue<float> driveSmoothed;
  juce::SmoothedValue<float> masterSmoothed;
  juce::SmoothedValue<float> modWheelSmoothed;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DustySynthAudioProcessor)
};
