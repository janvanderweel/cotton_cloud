/*
  ==============================================================================

    PluginEditor.h
    Created: 28 Nov 2025
    Author:  Antigravity

  ==============================================================================
*/

#pragma once

#include "PluginProcessor.h"
#include <JuceHeader.h>

class DustySynthAudioProcessorEditor : public juce::AudioProcessorEditor {
public:
  DustySynthAudioProcessorEditor(DustySynthAudioProcessor &);
  ~DustySynthAudioProcessorEditor() override;

  void paint(juce::Graphics &) override;
  void resized() override;

private:
  DustySynthAudioProcessor &audioProcessor;

  juce::Slider attackSlider;
  juce::Slider decaySlider;
  juce::Slider sustainSlider;
  juce::Slider releaseSlider;

  juce::Slider cutoffSlider;
  juce::Slider resonanceSlider;

  juce::Label attackLabel;
  juce::Label decayLabel;
  juce::Label sustainLabel;
  juce::Label releaseLabel;
  juce::Label cutoffLabel;
  juce::Label resonanceLabel;

  std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>
      attackAttachment;
  std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>
      decayAttachment;
  std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>
      sustainAttachment;
  std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>
      releaseAttachment;
  std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>
      cutoffAttachment;
  std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>
      resonanceAttachment;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DustySynthAudioProcessorEditor)
};
