/*
  ==============================================================================

    PresetManager.h

    Factory presets plus user presets stored as XML in the user's
    Application Support folder.

    Every preset is a set of plain parameter values keyed by parameter ID.
    Anything a preset does not mention takes the parameter's default, so
    adding a parameter never shifts existing presets.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <atomic>

#include <functional>
#include <utility>
#include <vector>

class PresetManager {
public:
  explicit PresetManager(juce::AudioProcessorValueTreeState &stateToUse);

  int getNumPresets() const;
  int getNumFactoryPresets() const;
  juce::String getName(int index) const;

  /** The menu section a factory preset belongs to; empty for user presets
      and for INIT. */
  juce::String getGroup(int index) const;
  juce::String getCurrentName() const;
  int getCurrentIndex() const;
  bool currentIsUserPreset() const;

  void selectPreset(int index, bool notify = true);

  /** How many presets have been loaded, so the audio side can tell that the
      sound was replaced (the tape memory empties itself then). Saving or
      restoring a project does not count. */
  int getLoadCount() const { return loadCount.load(); }
  void next();
  void previous();

  /** Saves the current parameter state as a user preset and selects it.
      An empty name produces the next free "USER nn". Saving with the name
      of an existing user preset overwrites it. Returns the preset index,
      or -1 on failure. */
  int saveUserPreset(const juce::String &name = {});

  /** The next free "USER nn" name, used to pre-fill the save dialog. */
  juce::String suggestUserName() const;

  /** Called after the host restores a state, to bring the name back. A name
      that matches no preset is shown as CUSTOM. */
  void restoreFromStateName(const juce::String &name);

  /** The callback may run on any thread. Setting it blocks until a call in
      progress has finished, so it is safe to clear from a destructor. */
  void setPresetChangedCallback(std::function<void()> newCallback);

  //== compare ================================================================
  /** Remembers every parameter's current setting, so COMPARE can put it back.
      Called when a preset loads, so what you compare against is the preset as
      it was saved. */
  void holdCurrentAsComparison();

  /** Swaps the live settings with the held ones. Returns true when you are now
      hearing the held version. Swapping rather than restoring means you can
      flip back and forth without losing either side. */
  bool toggleComparison();

  bool isShowingComparison() const { return showingComparison; }

  //== shuffle ===============================================================
  /** Moves the texture and motion settings towards a random, musically bounded
      target, leaving the filter, the envelopes, the waveforms and the
      performance controls alone.

      `amount` is how far it travels: 0 changes nothing, 1 goes the whole way
      to the target. It holds the current settings first, so COMPARE puts them
      back. */
  void shuffle(float amount);

  static juce::File getUserPresetDirectory();

private:
  using ParameterValues = std::vector<std::pair<juce::String, float>>;

  struct Entry {
    juce::String name;
    juce::String group;
    bool isUser = false;
    juce::File file;
    ParameterValues values; // factory presets only
  };

  void rebuildList();
  void applyValues(const ParameterValues &overrides);

  /** Writes only the parameters listed, leaving every other one where it is.
      applyValues() is a whole-state apply that sends anything unlisted back to
      its default, which is right for loading a preset and wrong for the dice. */
  void applySomeValues(const ParameterValues &values);

  ParameterValues captureCurrent() const;
  bool applyUserPreset(const juce::File &);
  void setCurrent(int index);
  int indexOfName(const juce::String &name) const;
  juce::String makeUniqueName(const juce::String &requested) const;
  void notify();

  juce::AudioProcessorValueTreeState &apvts;

  ParameterValues heldValues;     // the other side of the compare
  bool showingComparison = false;
  juce::Random shuffleRandom;

  // guards presets, currentIndex and currentName, which the host and the
  // message thread both touch
  mutable juce::CriticalSection stateLock;
  std::vector<Entry> presets;
  int currentIndex = 0;
  juce::String currentName{"INIT"};

  std::atomic<int> loadCount{0};

  juce::CriticalSection callbackLock;
  std::function<void()> onPresetChanged;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PresetManager)
};
