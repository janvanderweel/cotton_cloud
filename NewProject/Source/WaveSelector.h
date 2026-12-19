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
  /** Waveform selectors show only the shape glyphs; the display names the
      selected one. Other selectors show their labels as text. */
  enum class Style { waveGlyphs, labels };

  /** Options sit side by side, or stacked top to bottom. */
  enum class Layout { horizontal, vertical };

  WaveSelector(juce::RangedAudioParameter &parameter,
               juce::StringArray labelsToUse, Style styleToUse = Style::labels,
               Layout layoutToUse = Layout::horizontal);
  ~WaveSelector() override = default;

  void paint(juce::Graphics &) override;
  void mouseDown(const juce::MouseEvent &) override;
  void mouseMove(const juce::MouseEvent &) override;
  void mouseExit(const juce::MouseEvent &) override;

  int getSelectedIndex() const { return selected; }
  juce::String getSelectedLabel() const { return labels[selected]; }

  std::function<void(int)> onSelectionChanged;

  /** Called on a right click (or control-click). */
  std::function<void()> onContextMenu;

private:
  int indexAt(juce::Point<int> position) const;

  juce::StringArray labels;
  Style style;
  Layout layout;
  juce::ParameterAttachment attachment;
  int selected = 0;
  int hovered = -1;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WaveSelector)
};
