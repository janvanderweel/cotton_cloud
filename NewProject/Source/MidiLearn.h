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
  /** The next controller that clearly moves is assigned to this parameter.
      A controller that only sends one value, or jitters by a step or two, is
      not learned: hosts and keyboards often send volume, pan or reset
      messages on their own, and those must not take the place of the knob
      you turn. */
  void startLearning(const juce::String &parameterId);
  void cancelLearning();
  bool isLearning(const juce::String &parameterId) const;
  bool isLearningAny() const { return learning.load() >= 0; }

  /** The controller number mapped to the parameter, or -1. */
  int getControllerFor(const juce::String &parameterId) const;

  /** True when this controller drives a parameter. The mod wheel has a job of
      its own (opening the mix depth), and it steps aside when you have mapped
      it to something yourself. */
  bool isControllerMapped(int controller) const;

  void clear(const juce::String &parameterId);
  void clearAll();

  /** Increases whenever the mappings or the learning state change, so the
      editor knows when to repaint. */
  int getVersion() const { return version.load(); }

  /** The most recent controller message that reached the plug-in, mapped or
      not. The editor shows it, so it is easy to see whether the host delivers
      a controller at all. The counter changes with every message. */
  struct Activity {
    int count = 0;
    int controller = -1;
    int value = 0;
  };

  Activity getActivity() const {
    return {activityCount.load(), lastController.load(), lastValue.load()};
  }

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
  // While learning: the first value seen from each controller, or -1
  static constexpr int minLearnMovement = 6;
  std::array<std::atomic<int>, numControllers> learnBaseline;
  std::atomic<int> learning{-1};
  std::atomic<int> version{0};
  std::atomic<int> activityCount{0};
  std::atomic<int> lastController{-1};
  std::atomic<int> lastValue{0};

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MidiLearn)
};
