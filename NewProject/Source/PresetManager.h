/*
  ==============================================================================

    PresetManager.h

    Factory presets plus user presets stored as XML in the user's
    Application Support folder.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <functional>
#include <vector>

class PresetManager {
public:
  explicit PresetManager(juce::AudioProcessorValueTreeState &stateToUse);

  int getNumPresets() const;
  juce::String getName(int index) const;
  juce::String getCurrentName() const;
  int getCurrentIndex() const;
  bool currentIsUserPreset() const;

  void selectPreset(int index, bool notify = true);
  void next();
  void previous();

  /** Saves the current parameter state as a user preset and selects it.
      An empty name produces the next free "USER nn". Saving with the name
      of an existing user preset overwrites it. Returns the preset index,
      or -1 on failure. */
  int saveUserPreset(const juce::String &name = {});

  /** The next free "USER nn" name, used to pre-fill the save dialog. */
  juce::String suggestUserName() const;

  /** Called after the host restores a state, to bring the name back. */
  void restoreFromStateName(const juce::String &name);

  std::function<void()> onPresetChanged;

  static juce::File getUserPresetDirectory();

  static constexpr int numFactoryPresets = 20;

private:
  static constexpr int numParameters = 31;

  struct Values {
    float waveA, waveB;
    float attackA, decayA, sustainA, releaseA;
    float cutoffA, resonanceA, overtoneA, brightA, balanceA, countA, noiseA;
    float attackB, decayB, sustainB, releaseB;
    float cutoffB, resonanceB, overtoneB, brightB, balanceB, countB, noiseB;
    float mix;
    float mixDepth = 0.0f;
    float mixRate = 3.0f;
    float mixRandom = 0.0f;
    float velocityAmp = 1.0f;
    float velocityFilter = 0.25f;
    float tide = 0.0f;
  };

  struct Entry {
    juce::String name;
    bool isUser = false;
    juce::File file;
    Values values{};
  };

  void rebuildList();
  void applyValues(const Values &);
  void applyUserPreset(const juce::File &);
  void setCurrent(int index);
  int indexOfName(const juce::String &name) const;
  juce::String makeUniqueName(const juce::String &requested) const;
  void notify();

  juce::AudioProcessorValueTreeState &apvts;
  std::vector<Entry> presets;
  int currentIndex = 0;
  juce::String currentName{"INIT"};
  mutable juce::CriticalSection nameLock;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PresetManager)
};
