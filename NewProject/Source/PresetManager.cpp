/*
  ==============================================================================

    PresetManager.cpp

  ==============================================================================
*/

#include "PresetManager.h"

#include <algorithm>

namespace {

const char *const parameterIds[] = {
    "WAVE_A",           "WAVE_B",           "ATTACK",
    "DECAY",            "SUSTAIN",          "RELEASE",
    "CUTOFF",           "RESONANCE",        "OVERTONE",
    "OVERTONE_BRIGHT",  "OVERTONE_BALANCE", "OVERTONE_COUNT",
    "NOISE",            "ATTACK_B",         "DECAY_B",
    "SUSTAIN_B",        "RELEASE_B",        "CUTOFF_B",
    "RESONANCE_B",      "OVERTONE_B",       "OVERTONE_BRIGHT_B",
    "OVERTONE_BALANCE_B", "OVERTONE_COUNT_B", "NOISE_B",
    "MIX",              "MIX_DEPTH",       "MIX_RATE",
    "MIX_RANDOM",       "VEL_AMP",         "VEL_FILTER", "TIDE"};

static_assert(sizeof(parameterIds) / sizeof(parameterIds[0]) == 31,
              "parameter list must match PresetManager::numParameters");

} // namespace

PresetManager::PresetManager(juce::AudioProcessorValueTreeState &stateToUse)
    : apvts(stateToUse) {
  rebuildList();
  setCurrent(0);
}

//==============================================================================
int PresetManager::getNumPresets() const { return (int)presets.size(); }

juce::String PresetManager::getName(int index) const {
  if (index < 0 || index >= (int)presets.size())
    return {};
  return presets[(size_t)index].name;
}

juce::String PresetManager::getCurrentName() const {
  const juce::ScopedLock lock(nameLock);
  return currentName;
}

int PresetManager::getCurrentIndex() const { return currentIndex; }

bool PresetManager::currentIsUserPreset() const {
  return currentIndex >= 0 && currentIndex < (int)presets.size() &&
         presets[(size_t)currentIndex].isUser;
}

//==============================================================================
void PresetManager::selectPreset(int index, bool shouldNotify) {
  if (index < 0 || index >= (int)presets.size())
    return;

  const auto &entry = presets[(size_t)index];

  if (entry.isUser)
    applyUserPreset(entry.file);
  else
    applyValues(entry.values);

  setCurrent(index);

  if (shouldNotify)
    notify();
}

void PresetManager::next() {
  if (presets.empty())
    return;

  const int size = (int)presets.size();
  selectPreset(currentIndex < 0 ? 0 : (currentIndex + 1) % size);
}

void PresetManager::previous() {
  if (presets.empty())
    return;

  const int size = (int)presets.size();
  selectPreset(currentIndex <= 0 ? size - 1 : currentIndex - 1);
}

//==============================================================================
int PresetManager::saveUserPreset(const juce::String &requestedName) {
  auto directory = getUserPresetDirectory();

  if (!directory.createDirectory())
    return -1;

  auto clean = requestedName.trim();

  // characters that are awkward in file names become spaces
  for (auto c : juce::String("/\\:*?\"<>|"))
    clean = clean.replaceCharacter(c, ' ');

  while (clean.contains("  "))
    clean = clean.replace("  ", " ");

  clean = clean.trimCharactersAtEnd(" .").toUpperCase();

  clean = makeUniqueName(clean);

  if (clean.isEmpty())
    return -1;

  auto file = directory.getChildFile(clean + ".xml");

  // saving over an existing user preset of the same name overwrites it
  for (const auto &entry : presets)
    if (entry.isUser && entry.name.equalsIgnoreCase(clean))
      file = entry.file;

  auto state = apvts.copyState();
  state.setProperty("presetName", clean, nullptr);

  if (auto xml = state.createXml())
    if (!xml->writeTo(file))
      return -1;

  rebuildList();

  const int index = indexOfName(clean);
  if (index < 0)
    return -1;

  setCurrent(index);
  notify();
  return index;
}

juce::String PresetManager::suggestUserName() const {
  for (int number = 1; number < 1000; ++number) {
    const auto name = "USER " + juce::String(number).paddedLeft('0', 2);
    if (indexOfName(name) < 0)
      return name;
  }

  return "USER";
}

juce::String
PresetManager::makeUniqueName(const juce::String &requested) const {
  if (requested.isEmpty())
    return suggestUserName();

  const int factoryEnd =
      juce::jmin(numFactoryPresets, (int)presets.size());

  for (int i = 0; i < factoryEnd; ++i)
    if (presets[(size_t)i].name.equalsIgnoreCase(requested)) {
      // never shadow a factory preset: add a suffix instead
      for (int suffix = 2; suffix < 1000; ++suffix) {
        const auto candidate = requested + " " + juce::String(suffix);
        if (indexOfName(candidate) < 0)
          return candidate;
      }
    }

  return requested;
}

//==============================================================================
void PresetManager::restoreFromStateName(const juce::String &name) {
  if (name.isEmpty())
    return;

  const int index = indexOfName(name);

  {
    const juce::ScopedLock lock(nameLock);
    currentName = name;
  }

  currentIndex = index;
  notify();
}

//==============================================================================
juce::File PresetManager::getUserPresetDirectory() {
  // allows tests and portable installs to redirect the preset store
  const auto override = juce::SystemStats::getEnvironmentVariable(
      "DUSTY_PRESET_DIR", {});

  if (override.isNotEmpty())
    return juce::File(override);

#if JUCE_MAC
  return juce::File::getSpecialLocation(
             juce::File::userApplicationDataDirectory)
      .getChildFile("Application Support")
      .getChildFile("Dusty Synth")
      .getChildFile("Presets");
#else
  return juce::File::getSpecialLocation(
             juce::File::userApplicationDataDirectory)
      .getChildFile("Dusty Synth")
      .getChildFile("Presets");
#endif
}

//==============================================================================
void PresetManager::rebuildList() {
  presets.clear();

  static const char *const names[numFactoryPresets] = {
      "INIT",         "DUSTY BASS",   "WARM PAD",     "GLASS BELL",
      "ACID LINE",    "DUSTY KEYS",   "HOLLOW BRASS", "DEEP SPACE",
      "PLASTIC LEAD", "SOFT SUB",     "BROKEN RADIO", "CHIME",
      "VELVET NEBULA", "SLOW ORBIT", "ANALOG BLOOM", "FUNK MACHINE",
      "DISCO SUNSET", "GOLDEN HOUR", "PHASED KEYS", "COSMIC TIDE"};

  static const Values factoryValues[numFactoryPresets] = {
      // waveA, waveB,
      // A: attack decay sustain release, cutoff res, amount bright balance
      //    count noise,
      // B: attack decay sustain release, cutoff res, amount bright balance
      //    count noise, mix, mix depth, mix rate, mix random,
      //    velocity amp, velocity filter, tide depth
      {2, 0, 0.10f, 0.10f, 1.00f, 0.40f, 2000, 0.10f, 0.00f, 0.50f, 0.50f,
       6, 0.00f, 0.10f, 0.10f, 1.00f, 0.40f, 2000, 0.10f, 0.00f, 0.50f,
       0.50f, 6, 0.00f, 0.50f}, // INIT
      {2, 3, 0.01f, 0.28f, 0.55f, 0.14f, 420, 0.35f, 0.25f, 0.35f, 0.50f,
       5, 0.08f, 0.01f, 0.22f, 0.40f, 0.12f, 300, 0.25f, 0.12f, 0.40f,
       0.50f, 4, 0.05f, 0.32f}, // DUSTY BASS
      {1, 0, 1.10f, 0.90f, 0.90f, 2.40f, 1400, 0.12f, 0.12f, 0.45f, 0.50f,
       6, 0.04f, 1.50f, 1.10f, 0.85f, 2.90f, 900, 0.18f, 0.08f, 0.40f,
       0.50f, 6, 0.03f, 0.50f, 0.20f, 2, 0.25f}, // WARM PAD
      {0, 1, 0.01f, 1.20f, 0.00f, 1.70f, 6500, 0.08f, 0.45f, 0.80f, 0.50f,
       6, 0.02f, 0.01f, 0.90f, 0.00f, 1.30f, 4200, 0.14f, 0.30f, 0.70f,
       0.50f, 6, 0.02f, 0.45f}, // GLASS BELL
      {2, 3, 0.01f, 0.16f, 0.18f, 0.12f, 380, 0.72f, 0.30f, 0.65f, 0.50f,
       6, 0.03f, 0.01f, 0.12f, 0.00f, 0.10f, 700, 0.50f, 0.12f, 0.50f,
       0.50f, 4, 0.02f, 0.25f}, // ACID LINE
      {1, 2, 0.005f, 0.70f, 0.35f, 0.60f, 2800, 0.15f, 0.18f, 0.50f, 0.50f,
       5, 0.10f, 0.01f, 0.90f, 0.25f, 0.70f, 1800, 0.20f, 0.10f, 0.45f,
       0.50f, 5, 0.06f, 0.40f}, // DUSTY KEYS
      {2, 2, 0.06f, 0.40f, 0.80f, 0.30f, 1600, 0.28f, 0.22f, 0.55f, 0.75f,
       6, 0.05f, 0.09f, 0.50f, 0.75f, 0.35f, 1200, 0.22f, 0.16f, 0.50f,
       0.70f, 6, 0.04f, 0.50f, 0.25f, 3, 0.20f}, // HOLLOW BRASS
      {1, 0, 2.20f, 1.50f, 0.95f, 3.50f, 700, 0.40f, 0.08f, 0.30f, 0.50f,
       4, 0.12f, 1.80f, 1.20f, 0.90f, 4.00f, 450, 0.30f, 0.06f, 0.35f,
       0.50f, 4, 0.10f, 0.55f, 0.40f, 2, 0.45f}, // DEEP SPACE
      {3, 2, 0.005f, 0.30f, 0.70f, 0.25f, 4200, 0.18f, 0.35f, 0.70f, 0.50f,
       6, 0.02f, 0.008f, 0.35f, 0.60f, 0.30f, 3200, 0.22f, 0.22f, 0.60f,
       0.50f, 5, 0.02f, 0.40f}, // PLASTIC LEAD
      {0, 1, 0.02f, 0.20f, 0.90f, 0.50f, 380, 0.10f, 0.05f, 0.25f, 0.50f,
       3, 0.03f, 0.02f, 0.25f, 0.70f, 0.60f, 260, 0.12f, 0.03f, 0.30f,
       0.50f, 3, 0.02f, 0.30f}, // SOFT SUB
      {3, 1, 0.01f, 0.35f, 0.50f, 0.40f, 1200, 0.60f, 0.55f, 0.75f, 0.80f,
       6, 0.35f, 0.02f, 0.50f, 0.40f, 0.50f, 900, 0.45f, 0.35f, 0.65f,
       0.75f, 5, 0.22f, 0.55f}, // BROKEN RADIO
      {0, 1, 0.01f, 2.00f, 0.00f, 2.50f, 8000, 0.05f, 0.55f, 0.85f, 0.50f,
       6, 0.02f, 0.01f, 1.60f, 0.00f, 2.00f, 6000, 0.10f, 0.45f, 0.80f,
       0.50f, 6, 0.02f, 0.50f}, // CHIME
      {1, 0, 2.80f, 2.40f, 0.80f, 4.50f, 1600, 0.18f, 0.20f, 0.25f, 0.42f,
       5, 0.015f, 3.80f, 2.00f, 0.75f, 5.00f, 800, 0.12f, 0.12f, 0.20f,
       0.58f, 4, 0.02f, 0.50f, 0.35f, 0, 0.25f, 0.55f, 0.65f, 0.35f}, // VELVET NEBULA
      {0, 2, 3.50f, 1.80f, 0.88f, 4.80f, 950, 0.22f, 0.14f, 0.30f, 0.55f,
       4, 0.025f, 2.20f, 2.60f, 0.72f, 4.20f, 2400, 0.16f, 0.24f, 0.48f,
       0.38f, 6, 0.012f, 0.42f, 0.28f, 1, 0.38f, 0.45f, 0.72f, 0.55f}, // SLOW ORBIT
      {2, 1, 1.40f, 1.10f, 0.68f, 2.80f, 2200, 0.20f, 0.28f, 0.38f, 0.62f,
       5, 0.018f, 1.80f, 1.40f, 0.62f, 3.20f, 1400, 0.18f, 0.16f, 0.28f,
       0.35f, 4, 0.025f, 0.46f, 0.24f, 2, 0.22f, 0.70f, 0.48f, 0.20f}, // ANALOG BLOOM
      {3, 2, 0.01f, 0.18f, 0.42f, 0.18f, 1500, 0.48f, 0.24f, 0.66f, 0.72f,
       3, 0.015f, 0.01f, 0.24f, 0.30f, 0.16f, 900, 0.36f, 0.12f, 0.42f,
       0.60f, 4, 0.01f, 0.48f, 0.10f, 7, 0.08f, 0.92f, 0.68f, 0.12f}, // FUNK MACHINE
      {2, 3, 0.08f, 0.34f, 0.74f, 0.65f, 2800, 0.32f, 0.18f, 0.62f, 0.60f,
       5, 0.015f, 0.12f, 0.48f, 0.64f, 0.80f, 1900, 0.26f, 0.20f, 0.54f,
       0.40f, 5, 0.02f, 0.54f, 0.20f, 4, 0.20f, 0.82f, 0.58f, 0.28f}, // DISCO SUNSET
      {1, 0, 0.65f, 0.90f, 0.82f, 2.10f, 1250, 0.14f, 0.16f, 0.34f, 0.50f,
       4, 0.015f, 0.90f, 1.20f, 0.78f, 2.60f, 1750, 0.18f, 0.12f, 0.44f,
       0.62f, 5, 0.01f, 0.52f, 0.14f, 3, 0.16f, 0.65f, 0.42f, 0.42f}, // GOLDEN HOUR
      {2, 3, 0.015f, 0.26f, 0.56f, 0.24f, 1900, 0.44f, 0.30f, 0.72f, 0.82f,
       6, 0.025f, 0.04f, 0.32f, 0.48f, 0.30f, 1250, 0.30f, 0.22f, 0.58f,
       0.35f, 4, 0.015f, 0.44f, 0.08f, 6, 0.06f, 0.88f, 0.75f, 0.10f}, // PHASED KEYS
      {0, 1, 2.40f, 1.70f, 0.92f, 3.80f, 1200, 0.20f, 0.25f, 0.22f, 0.30f,
       3, 0.03f, 3.10f, 2.30f, 0.82f, 4.60f, 2200, 0.12f, 0.18f, 0.36f,
       0.72f, 6, 0.015f, 0.48f, 0.32f, 0, 0.45f, 0.50f, 0.80f, 0.50f}, // COSMIC TIDE
  };

  for (int i = 0; i < numFactoryPresets; ++i) {
    Entry entry;
    entry.name = names[i];
    entry.isUser = false;
    entry.values = factoryValues[i];
    presets.push_back(entry);
  }

  const auto directory = getUserPresetDirectory();

  if (directory.isDirectory()) {
    auto files = directory.findChildFiles(juce::File::findFiles, false, "*.xml");

    std::sort(files.begin(), files.end(),
              [](const juce::File &a, const juce::File &b) {
                return a.getFileName().compareIgnoreCase(b.getFileName()) < 0;
              });

    for (const auto &file : files) {
      Entry entry;
      entry.name = file.getFileNameWithoutExtension();
      entry.isUser = true;
      entry.file = file;
      presets.push_back(entry);
    }
  }
}

//==============================================================================
void PresetManager::applyValues(const Values &values) {
  const float plain[numParameters] = {
      values.waveA,     values.waveB,     values.attackA,
      values.decayA,    values.sustainA,  values.releaseA,
      values.cutoffA,   values.resonanceA, values.overtoneA,
      values.brightA,   values.balanceA,  values.countA,
      values.noiseA,    values.attackB,   values.decayB,
      values.sustainB,  values.releaseB,  values.cutoffB,
      values.resonanceB, values.overtoneB, values.brightB,
      values.balanceB,  values.countB,    values.noiseB,
      values.mix,       values.mixDepth,  values.mixRate,
      values.mixRandom, values.velocityAmp, values.velocityFilter, values.tide};

  for (int i = 0; i < numParameters; ++i)
    if (auto *parameter = apvts.getParameter(parameterIds[i]))
      parameter->setValueNotifyingHost(
          parameter->convertTo0to1(plain[i]));
}

void PresetManager::applyUserPreset(const juce::File &file) {
  auto xml = juce::XmlDocument::parse(file);

  if (xml == nullptr)
    return;

  const auto tree = juce::ValueTree::fromXml(*xml);
  if (!tree.isValid())
    return;

  // start from the defaults so presets saved by older versions, which do
  // not contain every parameter, still sound the same every time
  for (int i = 0; i < numParameters; ++i)
    if (auto *parameter = apvts.getParameter(parameterIds[i]))
      parameter->setValueNotifyingHost(parameter->getDefaultValue());

  for (const auto &child : tree) {
    if (!child.hasType("PARAM"))
      continue;

    const auto id = child.getProperty("id").toString();
    const auto value = (float)(double)child.getProperty("value");

    if (auto *parameter = apvts.getParameter(id))
      parameter->setValueNotifyingHost(
          parameter->convertTo0to1(value));
  }
}

void PresetManager::setCurrent(int index) {
  currentIndex = index;

  const juce::String name =
      (index >= 0 && index < (int)presets.size())
          ? presets[(size_t)index].name
          : juce::String("CUSTOM");

  const juce::ScopedLock lock(nameLock);
  currentName = name;
}

int PresetManager::indexOfName(const juce::String &name) const {
  for (int i = 0; i < (int)presets.size(); ++i)
    if (presets[(size_t)i].name.equalsIgnoreCase(name))
      return i;

  return -1;
}

void PresetManager::notify() {
  if (onPresetChanged)
    onPresetChanged();
}
