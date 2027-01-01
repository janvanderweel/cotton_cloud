/*
  ==============================================================================

    MidiLearn.cpp

  ==============================================================================
*/

#include "MidiLearn.h"

#include <cmath>

const juce::Identifier MidiLearn::treeType{"MIDI_MAP"};

MidiLearn::MidiLearn(juce::AudioProcessor &processor) {
  for (auto *parameter : processor.getParameters())
    if (auto *ranged = dynamic_cast<juce::RangedAudioParameter *>(parameter))
      parameters.push_back(ranged);

  for (auto &entry : controllerToParameter)
    entry.store(-1);

  for (auto &baseline : learnBaseline)
    baseline.store(-1);
}

int MidiLearn::indexOf(const juce::String &parameterId) const {
  for (size_t i = 0; i < parameters.size(); ++i)
    if (parameters[i]->paramID == parameterId)
      return (int)i;

  return -1;
}

//==============================================================================
void MidiLearn::startLearning(const juce::String &parameterId) {
  for (auto &baseline : learnBaseline)
    baseline.store(-1);

  learning.store(indexOf(parameterId));
  ++version;
}

void MidiLearn::cancelLearning() {
  learning.store(-1);
  ++version;
}

bool MidiLearn::isLearning(const juce::String &parameterId) const {
  const int index = learning.load();
  return index >= 0 && parameters[(size_t)index]->paramID == parameterId;
}

int MidiLearn::getControllerFor(const juce::String &parameterId) const {
  const int index = indexOf(parameterId);

  if (index < 0)
    return -1;

  for (int controller = 0; controller < numControllers; ++controller)
    if (controllerToParameter[(size_t)controller].load() == index)
      return controller;

  return -1;
}

bool MidiLearn::isControllerMapped(int controller) const {
  if (controller < 0 || controller >= numControllers)
    return false;

  return controllerToParameter[(size_t)controller].load() >= 0;
}

void MidiLearn::clear(const juce::String &parameterId) {
  const int index = indexOf(parameterId);

  for (auto &entry : controllerToParameter) {
    int expected = index;
    entry.compare_exchange_strong(expected, -1);
  }

  ++version;
}

void MidiLearn::clearAll() {
  for (auto &entry : controllerToParameter)
    entry.store(-1);

  ++version;
}

//==============================================================================
juce::ValueTree MidiLearn::toValueTree() const {
  juce::ValueTree tree(treeType);

  for (int controller = 0; controller < numControllers; ++controller) {
    const int index = controllerToParameter[(size_t)controller].load();

    if (index >= 0) {
      juce::ValueTree entry("CC");
      entry.setProperty("cc", controller, nullptr);
      entry.setProperty("id", parameters[(size_t)index]->paramID, nullptr);
      tree.appendChild(entry, nullptr);
    }
  }

  return tree;
}

void MidiLearn::restore(const juce::ValueTree &tree) {
  clearAll();

  for (const auto &entry : tree) {
    const int controller = entry.getProperty("cc", -1);
    const int index = indexOf(entry.getProperty("id").toString());

    if (controller >= 0 && controller < numControllers && index >= 0)
      controllerToParameter[(size_t)controller].store(index);
  }
}

//==============================================================================
void MidiLearn::process(const juce::MidiBuffer &midi) {
  for (const auto metadata : midi) {
    const auto message = metadata.getMessage();

    if (!message.isController())
      continue;

    const int controller = message.getControllerNumber();

    lastController.store(controller);
    lastValue.store(message.getControllerValue());
    ++activityCount;

    if (controller < 0 || controller >= numControllers)
      continue;

    const int learningIndex = learning.load();

    if (learningIndex >= 0) {
      // only a controller that moves is learned: remember where each one
      // starts, and wait until one has travelled a few steps
      const int value = message.getControllerValue();
      auto &baseline = learnBaseline[(size_t)controller];
      const int start = baseline.load();

      if (start < 0) {
        baseline.store(value);
        continue;
      }

      if (std::abs(value - start) < minLearnMovement)
        continue;

      // one controller per parameter, one parameter per controller
      for (auto &entry : controllerToParameter) {
        int expected = learningIndex;
        entry.compare_exchange_strong(expected, -1);
      }

      controllerToParameter[(size_t)controller].store(learningIndex);
      learning.store(-1);
      ++version;
      continue; // do not jump the parameter to the controller's position
    }

    const int index = controllerToParameter[(size_t)controller].load();

    if (index >= 0)
      parameters[(size_t)index]->setValueNotifyingHost(
          (float)message.getControllerValue() / 127.0f);
  }
}
