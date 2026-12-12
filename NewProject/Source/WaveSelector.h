/*
  ==============================================================================

    WaveSelector.h

    Flat segmented control for choosing an oscillator waveform.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

class WaveSelector : public juce::Component {
public:
  WaveSelector(juce::RangedAudioParameter &parameter,
               juce::StringArray labelsToUse);
  ~WaveSelector() override = default;

  void paint(juce::Graphics &) override;
  void mouseDown(const juce::MouseEvent &) override;
  void mouseMove(const juce::MouseEvent &) override;
  void mouseExit(const juce::MouseEvent &) override;

  int getSelectedIndex() const { return selected; }
  juce::String getSelectedLabel() const { return labels[selected]; }

  std::function<void(int)> onSelectionChanged;

private:
  int indexAt(juce::Point<int> position) const;

  juce::StringArray labels;
  juce::ParameterAttachment attachment;
  int selected = 0;
  int hovered = -1;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WaveSelector)
};
