/*
  ==============================================================================

    PluginEditor.cpp
    Created: 28 Nov 2025
    Author:  Antigravity

  ==============================================================================
*/

#include "PluginEditor.h"
#include "PluginProcessor.h"

DustySynthAudioProcessorEditor::DustySynthAudioProcessorEditor(
    DustySynthAudioProcessor &p)
    : AudioProcessorEditor(&p), audioProcessor(p) {
  setSize(600, 400);

  // Helper lambda to setup sliders
  auto setupSlider =
      [this](
          juce::Slider &slider, juce::Label &label, const juce::String &name,
          const juce::String &paramId,
          std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>
              &attachment) {
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        addAndMakeVisible(slider);

        label.setText(name, juce::dontSendNotification);
        label.setJustificationType(juce::Justification::centred);
        label.attachToComponent(&slider, false);
        addAndMakeVisible(label);

        attachment = std::make_unique<
            juce::AudioProcessorValueTreeState::SliderAttachment>(
            audioProcessor.apvts, paramId, slider);
      };

  setupSlider(attackSlider, attackLabel, "Attack", "ATTACK", attackAttachment);
  setupSlider(decaySlider, decayLabel, "Decay", "DECAY", decayAttachment);
  setupSlider(sustainSlider, sustainLabel, "Sustain", "SUSTAIN",
              sustainAttachment);
  setupSlider(releaseSlider, releaseLabel, "Release", "RELEASE",
              releaseAttachment);

  setupSlider(cutoffSlider, cutoffLabel, "Cutoff", "CUTOFF", cutoffAttachment);
  setupSlider(resonanceSlider, resonanceLabel, "Resonance", "RESONANCE",
              resonanceAttachment);
}

DustySynthAudioProcessorEditor::~DustySynthAudioProcessorEditor() {}

void DustySynthAudioProcessorEditor::paint(juce::Graphics &g) {
  // Minimalistic dark background
  g.fillAll(juce::Colour::fromRGB(30, 30, 35));

  g.setColour(juce::Colours::white);
  g.setFont(20.0f);
  g.drawFittedText("Dusty Synth", getLocalBounds().removeFromTop(40),
                   juce::Justification::centred, 1);

  // Add some "dust" or texture if possible, but keep it simple for now.
  g.setColour(juce::Colours::white.withAlpha(0.1f));
  g.drawRect(getLocalBounds().reduced(10), 2);
}

void DustySynthAudioProcessorEditor::resized() {
  auto area = getLocalBounds().reduced(20);
  auto titleArea = area.removeFromTop(40);

  auto topArea = area.removeFromTop(area.getHeight() / 2);
  auto bottomArea = area;

  // Filter Section
  auto filterArea = topArea.removeFromLeft(topArea.getWidth() / 2);
  cutoffSlider.setBounds(
      filterArea.removeFromLeft(filterArea.getWidth() / 2).reduced(10));
  resonanceSlider.setBounds(filterArea.reduced(10));

  // ADSR Section
  auto adsrWidth = bottomArea.getWidth() / 4;
  attackSlider.setBounds(bottomArea.removeFromLeft(adsrWidth).reduced(10));
  decaySlider.setBounds(bottomArea.removeFromLeft(adsrWidth).reduced(10));
  sustainSlider.setBounds(bottomArea.removeFromLeft(adsrWidth).reduced(10));
  releaseSlider.setBounds(bottomArea.reduced(10));
}
