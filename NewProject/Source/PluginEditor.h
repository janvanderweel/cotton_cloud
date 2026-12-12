/*
  ==============================================================================

    PluginEditor.h
    Created: 28 Nov 2025
    Author:  Antigravity

  ==============================================================================
*/

#pragma once

#include "DustyLookAndFeel.h"
#include "PluginProcessor.h"
#include "WaveSelector.h"
#include <JuceHeader.h>

#include <array>
#include <cmath>
#include <memory>
#include <vector>

/** A rotary knob with an optional magnetic centre detent.

    The detent only engages on mouse-up, so the knob never fights the pointer
    while it is being dragged.
*/
class DustyKnob : public juce::Slider {
public:
  DustyKnob() = default;

  void setCentreDetent(bool shouldUseDetent) { centreDetent = shouldUseDetent; }

  void mouseUp(const juce::MouseEvent &event) override {
    juce::Slider::mouseUp(event);

    if (!centreDetent)
      return;

    const auto range = getRange();
    const double span = range.getEnd() - range.getStart();

    if (span <= 0.0)
      return;

    const double centre = range.getStart() + span * 0.5;

    if (std::abs(getValue() - centre) <= span * 0.02)
      setValue(centre, juce::sendNotificationSync);
  }

private:
  bool centreDetent = false;
};

class DustySynthAudioProcessorEditor : public juce::AudioProcessorEditor,
                                       private juce::Timer {
public:
  explicit DustySynthAudioProcessorEditor(DustySynthAudioProcessor &);
  ~DustySynthAudioProcessorEditor() override;

  void paint(juce::Graphics &) override;
  void resized() override;
  void mouseDown(const juce::MouseEvent &) override;
  void mouseMove(const juce::MouseEvent &) override;
  void mouseExit(const juce::MouseEvent &) override;

private:
  void timerCallback() override;
  void refreshPresetDisplay();
  void paintPresetBar(juce::Graphics &);

  static constexpr int numLayers = 2;
  static constexpr int knobsPerLayer = 11;
  static constexpr int numKnobs = numLayers * knobsPerLayer;
  static constexpr int mixIndex = numKnobs;
  static constexpr int modDepthIndex = numKnobs + 1;
  static constexpr int modRateIndex = numKnobs + 2;
  static constexpr int modRandomIndex = numKnobs + 3;
  static constexpr int tideIndex = numKnobs + 4;
  static constexpr int velocityAmpIndex = numKnobs + 5;
  static constexpr int velocityFilterIndex = numKnobs + 6;
  static constexpr int numModKnobs = 6;

  void setActiveControl(int index);
  void setActiveWave(int layer);
  void updateChannelEmphasis();
  int activeLayerIndex() const;
  void capturePresetBaseline();
  void updateEditedState();
  void updateModulationDisplay();
  juce::String valueText(int index) const;
  juce::String controlLabel(int index) const;

  void showPresetMenu();
  void beginPresetSave();
  void commitPresetSave();
  void cancelPresetSave();
  void dismissNameEditor();

  void paintBrand(juce::Graphics &);
  void paintDisplay(juce::Graphics &);
  void paintChannel(juce::Graphics &, int layer);
  void paintKnobText(juce::Graphics &, int index);
  void paintMix(juce::Graphics &);
  void paintModulation(juce::Graphics &);
  void paintFooter(juce::Graphics &);

  DustySynthAudioProcessor &audioProcessor;
  dusty::LookAndFeel lookAndFeel;

  std::array<DustyKnob, numKnobs> knobs;
  std::array<std::unique_ptr<
                 juce::AudioProcessorValueTreeState::SliderAttachment>,
             numKnobs>
      knobAttachments;
  std::array<std::unique_ptr<WaveSelector>, numLayers> waveSelectors;

  juce::Slider mixSlider;
  std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>
      mixAttachment;

  std::array<DustyKnob, numModKnobs> modKnobs;
  std::array<std::unique_ptr<
                 juce::AudioProcessorValueTreeState::SliderAttachment>,
             numModKnobs>
      modAttachments;
  std::array<juce::Rectangle<int>, numModKnobs> modKnobRects;
  std::array<juce::Rectangle<int>, numModKnobs> modNameRects;
  std::array<juce::Rectangle<int>, numModKnobs> modValueRects;

  juce::TextButton presetPrevButton, presetNextButton, presetSaveButton;
  std::unique_ptr<juce::TextEditor> nameEditor;

  std::array<juce::Rectangle<int>, numKnobs> knobRects;
  std::array<juce::Rectangle<int>, numKnobs> nameRects;
  std::array<juce::Rectangle<int>, numKnobs> valueRects;

  std::array<juce::Rectangle<int>, numLayers> panelRects;
  std::array<juce::Rectangle<int>, numLayers> channelHeaderRects;
  std::array<juce::Rectangle<int>, numLayers> waveRects;
  std::array<juce::Rectangle<int>, numLayers> envCaptionRects;
  std::array<juce::Rectangle<int>, numLayers> filterCaptionRects;
  std::array<juce::Rectangle<int>, numLayers> textureCaptionRects;

  juce::Rectangle<int> headerRect;
  juce::Rectangle<int> displayRect;
  juce::Rectangle<int> brandMarkRect;
  juce::Rectangle<int> brandTitleRect;
  juce::Rectangle<int> brandSubRect;
  juce::Rectangle<int> brandSpecRect;
  juce::Rectangle<int> badgeRect;
  juce::Rectangle<int> dividerRect;

  juce::Rectangle<int> mixCaptionRect;
  juce::Rectangle<int> mixSliderRect;
  juce::Rectangle<int> mixARect;
  juce::Rectangle<int> mixBRect;
  juce::Rectangle<int> mixValueRect;
  juce::Rectangle<int> modDividerRect;

  juce::Rectangle<int> presetCaptionRect;
  juce::Rectangle<int> presetPrevRect;
  juce::Rectangle<int> presetNextRect;
  juce::Rectangle<int> presetSaveRect;

  juce::Rectangle<int> footerRect;

  int activeControl = -1;
  int activeWave = -1;
  juce::int64 activeUntilMs = 0;
  bool userDragging = false;
  int editedTickCounter = 0;

  std::vector<float> presetBaseline;
  bool edited = false;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DustySynthAudioProcessorEditor)
};
