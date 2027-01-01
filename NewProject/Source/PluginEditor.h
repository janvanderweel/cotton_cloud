/*
  ==============================================================================

    PluginEditor.h
    Created: 28 Nov 2025
    Author:  Antigravity

  ==============================================================================
*/

#pragma once

#include "DustyLookAndFeel.h"
#include "Hints.h"
#include "PluginProcessor.h"
#include "WaveSelector.h"
#include <JuceHeader.h>

#include <array>
#include <cmath>
#include <memory>
#include <vector>

/** The modulation and performance knobs, in the order of the arrays in
    PluginEditor.cpp. Append new ones before count. */
struct ModKnob {
  enum : int {
    depth,
    rateDivision,
    random,
    tide,
    velocityAmp,
    velocityFilter,
    glide,
    drive,
    tidePitch,
    shape,
    spread,
    rateFeel,
    rateCycles,
    rateBars,
    rateHz,
    tapeLoop,
    tapeAge,
    tapeWobble,
    tapeMix,
    ferment,
    fermentTime,
    wander,
    wanderTime,
    master,
    bendRange,
    sway,
    count
  };
};

/** A rotary knob with an optional magnetic centre detent.

    The detent only engages on mouse-up, so the knob never fights the pointer
    while it is being dragged.
*/
class DustyKnob : public juce::Slider {
public:
  DustyKnob() = default;

  /** The detent captures values within detentFraction of the range around the
      centre. Fine-resolution controls pass a small fraction. */
  void setCentreDetent(bool shouldUseDetent, double detentFraction = 0.02) {
    centreDetent = shouldUseDetent;
    detentWidth = detentFraction;
  }

  /** Called on a right click (or control-click). The click does not touch
      the value. */
  std::function<void()> onContextMenu;

  void mouseDown(const juce::MouseEvent &event) override {
    if (event.mods.isPopupMenu()) {
      if (onContextMenu)
        onContextMenu();
      return;
    }

    juce::Slider::mouseDown(event);
  }

  void mouseDrag(const juce::MouseEvent &event) override {
    if (!event.mods.isPopupMenu())
      juce::Slider::mouseDrag(event);
  }

  void mouseUp(const juce::MouseEvent &event) override {
    if (event.mods.isPopupMenu())
      return;

    juce::Slider::mouseUp(event);

    if (!centreDetent)
      return;

    const auto range = getRange();
    const double span = range.getEnd() - range.getStart();

    if (span <= 0.0)
      return;

    const double centre = range.getStart() + span * 0.5;

    if (std::abs(getValue() - centre) <= span * detentWidth)
      setValue(centre, juce::sendNotificationSync);
  }

private:
  bool centreDetent = false;
  double detentWidth = 0.02;
};

/** The whole interface, drawn at one fixed size (designWidth x designHeight).
    The editor below scales it to the window. */
class DustyEditorView : public juce::Component, private juce::Timer {
public:
  explicit DustyEditorView(DustySynthAudioProcessor &);
  ~DustyEditorView() override;

  void paint(juce::Graphics &) override;
  void resized() override;
  void mouseDown(const juce::MouseEvent &) override;
  void mouseMove(const juce::MouseEvent &) override;
  void mouseExit(const juce::MouseEvent &) override;

private:
  void timerCallback() override;
  void refreshPresetDisplay();
  void setHint(const juce::String &parameterId);
  void registerHint(const juce::Component &, const juce::String &parameterId);
  juce::String hintIdForComponent(const juce::Component *) const;
  void paintPresetBar(juce::Graphics &);

  static constexpr int numLayers = 2;
  static constexpr int knobsPerLayer = 26;
  static constexpr int numKnobs = numLayers * knobsPerLayer;
  static constexpr int mixIndex = numKnobs;
  static constexpr int modDepthIndex = numKnobs + 1;
  // the mod knobs after glide's neighbours: the rate has one knob per
  // parameter (division, feel, cycles, bars, hertz); only the two that belong
  // to the chosen rate mode are shown, in the same two slots
  static constexpr int numModKnobs = ModKnob::count;
  // the last four mod knobs are the tape memory: loop, age, wobble, mix

  void setActiveControl(int index);
  void setActiveWave(int layer);
  void updateChannelEmphasis();
  // the envelope panel shows the amp or the filter envelope, per layer
  bool showsFilterEnvelope(int layer) const;
  bool isShown(int knobIndex) const;
  void updateEnvelopeView(int layer);
  void updateMixMode();
  void updateOvertoneEmphasis(int layer);
  void updateEnvelopeMarker(int layer);
  int activeLayerIndex() const;
  void capturePresetBaseline();
  void updateEditedState();
  void updateModulationDisplay();
  void updateRateMode();
  juce::String valueText(int index) const;
  juce::String controlLabel(int index) const;

  void showMidiMenu(int controlIndex, int waveLayer,
                    const juce::String &explicitId = {});
  juce::String parameterIdForControl(int index) const;
  void showPresetMenu();
  void beginPresetSave();
  void commitPresetSave();
  void cancelPresetSave();
  void dismissNameEditor();

  void paintBrand(juce::Graphics &);
  void paintDisplay(juce::Graphics &);
  void paintChannel(juce::Graphics &, int layer);
  void paintKnobText(juce::Graphics &, int index);
  void paintGlobalBar(juce::Graphics &);
  void paintEnvelopeCurve(juce::Graphics &, int layer);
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

  // layer A: POLY/MONO, layer B: FREE/SYNC
  std::array<std::unique_ptr<WaveSelector>, numLayers> modeSelectors;

  // the filter type sits on the filter caption row of each channel
  std::array<std::unique_ptr<WaveSelector>, numLayers> filterTypeSelectors;

  // AMP | FILT: which envelope the sliders under the curve are editing
  std::array<std::unique_ptr<WaveSelector>, numLayers> envViewSelectors;
  std::array<juce::Rectangle<int>, numLayers> envViewRects;

  DustyKnob mixSlider;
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

  std::unique_ptr<WaveSelector> rateModeSelector;
  juce::Rectangle<int> rateModeRect;
  std::unique_ptr<WaveSelector> mixModeSelector;
  juce::Rectangle<int> mixModeRect;

  // the wander's three switches: what it is allowed to move
  static constexpr int numWanderSwitches = 3;
  std::array<juce::TextButton, numWanderSwitches> wanderButtons;
  std::array<std::unique_ptr<
                 juce::AudioProcessorValueTreeState::ButtonAttachment>,
             numWanderSwitches>
      wanderButtonAttachments;
  std::array<juce::Rectangle<int>, numWanderSwitches> wanderButtonRects;
  void updateWanderSwitches();

  // the tape memory's freeze switch
  std::unique_ptr<WaveSelector> freezeSelector;
  juce::Rectangle<int> freezeNameRect;
  juce::Rectangle<int> freezeRect;

  juce::TextButton presetPrevButton, presetNextButton, presetSaveButton;
  juce::TextButton compareButton;
  juce::TextButton diceButton;
  juce::Slider shuffleAmountSlider;
  std::unique_ptr<juce::TextEditor> nameEditor;

  std::array<juce::Rectangle<int>, numKnobs> knobRects;
  std::array<juce::Rectangle<int>, numKnobs> nameRects;
  std::array<juce::Rectangle<int>, numKnobs> valueRects;

  std::array<juce::Rectangle<int>, numLayers> panelRects;
  std::array<juce::Rectangle<int>, numLayers> channelHeaderRects;
  std::array<juce::Rectangle<int>, numLayers> waveRects;
  std::array<juce::Rectangle<int>, numLayers> pitchCaptionRects;
  // the voice mode and sync switches sit in the global bar under the header
  std::array<juce::Rectangle<int>, numLayers> modeNameRects;
  std::array<juce::Rectangle<int>, numLayers> modeRects;
  std::array<juce::Rectangle<int>, numLayers> envCaptionRects;
  std::array<juce::Rectangle<int>, numLayers> filterCaptionRects;
  std::array<juce::Rectangle<int>, numLayers> filterTypeRects;
  std::array<juce::Rectangle<int>, numLayers> textureCaptionRects;
  std::array<juce::Rectangle<int>, numLayers> overtoneCaptionRects;
  std::array<juce::Rectangle<int>, numLayers> overtoneRuleRects;

  juce::Rectangle<int> headerRect;
  juce::Rectangle<int> displayRect;
  juce::Rectangle<int> brandMarkRect;
  juce::Rectangle<int> brandTitleRect;
  juce::Rectangle<int> brandSubRect;
  juce::Rectangle<int> brandSpecRect;
  juce::Rectangle<int> badgeRect;
  juce::Rectangle<int> dividerRect;

  juce::Rectangle<int> mixSliderRect;
  juce::Rectangle<int> mixARect;
  juce::Rectangle<int> mixBRect;
  juce::Rectangle<int> mixValueRect;
  // captions for the voice, mix, motion, velocity, effects and tape groups
  std::array<juce::Rectangle<int>, 9> groupCaptionRects;
  std::array<juce::Rectangle<int>, 8> columnRuleRects;
  std::array<juce::Rectangle<int>, numLayers> envCurveRects;

  juce::Rectangle<int> presetCaptionRect;
  juce::Rectangle<int> presetPrevRect;
  juce::Rectangle<int> presetNextRect;
  juce::Rectangle<int> presetSaveRect;
  juce::Rectangle<int> compareRect;
  juce::Rectangle<int> diceRect;
  juce::Rectangle<int> shuffleAmountRect;
  juce::Rectangle<int> shuffleCaptionRect;

  juce::Rectangle<int> footerRect;

  // which control a hint belongs to, found by parameter ID, and the hint
  // currently on show in the footer
  std::vector<std::pair<const juce::Component *, juce::String>> hintTargets;
  juce::String hintId;

  int activeControl = -1;
  int activeWave = -1;
  juce::int64 activeUntilMs = 0;
  bool userDragging = false;
  int editedTickCounter = 0;
  int lastMidiVersion = -1;
  int lastMidiActivity = 0;
  juce::int64 midiShownUntilMs = 0;
  int learnControl = -1; // control or wave layer awaiting a controller
  int learnWave = -1;
  juce::String learnLabel;

  std::vector<float> presetBaseline;
  bool edited = false;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DustyEditorView)
};

/** The plug-in window. It holds the interface at its design size and scales
    it, so a resized window enlarges the controls and the text with it. The
    window keeps the proportions of the design, and remembers its size in the
    project. */
class DustySynthAudioProcessorEditor : public juce::AudioProcessorEditor {
public:
  explicit DustySynthAudioProcessorEditor(DustySynthAudioProcessor &);

  void resized() override;

  static constexpr int designWidth = 1506;
  static constexpr int designHeight = 648;

private:
  DustySynthAudioProcessor &audioProcessor;
  DustyEditorView view;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DustySynthAudioProcessorEditor)
};
