/*
  ==============================================================================

    MidiLearn.h

    Maps MIDI continuous controllers to parameters. Arm a parameter with
    startLearning(), move a controller, and the two are linked. Each
    parameter has at most one controller and each controller drives at most
    one parameter. The mappings belong to the plugin state (project), not to
    presets.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <array>
#include <atomic>
#include <vector>

class MidiLearn {
public:
  explicit MidiLearn(juce::AudioProcessor &processor);

  //== message thread ==========================================================
  /** The next controller that moves is assigned to this parameter. */
  void startLearning(const juce::String &parameterId);
  void cancelLearning();
  bool isLearning(const juce::String &parameterId) const;
  bool isLearningAny() const { return learning.load() >= 0; }

  /** The controller number mapped to the parameter, or -1. */
  int getControllerFor(const juce::String &parameterId) const;

  void clear(const juce::String &parameterId);
  void clearAll();

  /** Increases whenever the mappings or the learning state change, so the
      editor knows when to repaint. */
  int getVersion() const { return version.load(); }

  juce::ValueTree toValueTree() const;
  void restore(const juce::ValueTree &tree);

  static const juce::Identifier treeType;

  //== audio thread ============================================================
  void process(const juce::MidiBuffer &midi);

private:
  int indexOf(const juce::String &parameterId) const;

  // Controllers 120 and up are channel-mode messages (all notes off, ...).
  static constexpr int numControllers = 120;

  std::vector<juce::RangedAudioParameter *> parameters;
  std::array<std::atomic<int>, numControllers> controllerToParameter;
  std::atomic<int> learning{-1};
  std::atomic<int> version{0};

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MidiLearn)
};
