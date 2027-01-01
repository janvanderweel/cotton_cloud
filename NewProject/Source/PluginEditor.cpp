/*
  ==============================================================================

    PluginEditor.cpp
    Created: 28 Nov 2025
    Author:  Antigravity

  ==============================================================================
*/

#include "PluginEditor.h"
#include "MixModulation.h"
#include "PluginProcessor.h"

#include <cmath>

namespace {

constexpr int kNumLayers = 2;
constexpr int kKnobsPerLayer = 26;

// Knob kinds 0-3 are the amplitude envelope and 16-19 the filter envelope.
// Both sets share the same sliders area; the switch above it picks the set.
// Kinds past the filter envelope are ordinary knobs, so these tests are
// bounded at both ends: they used to read "anything from 16 up", which hid the
// first knob appended after it behind the AMP/FILT switch.
constexpr int kFilterEnvFirst = 16;
constexpr int kNumEnvelopeStages = 4;

// THICK and SUB, appended after the filter envelope
constexpr int kThickKind = 20;
constexpr int kSubKind = 21;

// The six partial faders. Kinds 8 and 9 were the old BALANCE and COUNT, which
// the faders replace, so the first two reuse those slots and the other four
// are appended; kPartialKind() hides that from everything else.
constexpr int kPartialKinds[6] = {8, 9, 22, 23, 24, 25};
constexpr int kPartialKind(int partial) { return kPartialKinds[partial]; }

constexpr bool isPartialKind(int kind) {
  return kind == 8 || kind == 9 || (kind >= 22 && kind <= 25);
}

constexpr bool isFilterEnvKind(int kind) {
  return kind >= kFilterEnvFirst && kind < kFilterEnvFirst + kNumEnvelopeStages;
}

/** 0-3 (attack, decay, sustain, release) for an envelope slider, else -1. */
constexpr int envelopeStage(int kind) {
  return kind < kNumEnvelopeStages  ? kind
         : isFilterEnvKind(kind) ? kind - kFilterEnvFirst
                                 : -1;
}

using LAF = dusty::LookAndFeel;

const char *const paramIds[kNumLayers][kKnobsPerLayer] = {
    {"ATTACK", "DECAY", "SUSTAIN", "RELEASE", "CUTOFF", "RESONANCE",
     "OVERTONE", "OVERTONE_BRIGHT", "PARTIAL_1", "PARTIAL_2",
     "NOISE", "TUNE", "FINE", "FILTER_ENV", "KEY_TRACK", "PAN",
     "FILTER_ATK", "FILTER_DCY", "FILTER_SUS", "FILTER_REL", "THICK",
     "SUB", "PARTIAL_3", "PARTIAL_4", "PARTIAL_5", "PARTIAL_6"},
    {"ATTACK_B", "DECAY_B", "SUSTAIN_B", "RELEASE_B", "CUTOFF_B",
     "RESONANCE_B", "OVERTONE_B", "OVERTONE_BRIGHT_B", "PARTIAL_1_B",
     "PARTIAL_2_B", "NOISE_B", "TUNE_B", "FINE_B", "FILTER_ENV_B",
     "KEY_TRACK_B", "PAN_B", "FILTER_ATK_B", "FILTER_DCY_B", "FILTER_SUS_B",
     "FILTER_REL_B", "THICK_B", "SUB_B", "PARTIAL_3_B", "PARTIAL_4_B",
     "PARTIAL_5_B", "PARTIAL_6_B"}};

const juce::String knobNames[kKnobsPerLayer] = {
    "ATTACK",  "DECAY",  "SUSTAIN", "RELEASE", "CUTOFF", "RESONANCE",
    "AMOUNT",  "BRIGHT", "1",       "2",       "NOISE",
    "TUNE",    "FINE",   "ENV",     "KEY",    "PAN",
    "ATTACK",  "DECAY",  "SUSTAIN", "RELEASE", "THICK",   "SUB",
    "3",       "4",      "5",       "6"};

const char *const modParamIds[] = {
    "MIX_DEPTH", "RATE_DIV", "MIX_RANDOM", "TIDE",      "VEL_AMP",
    "VEL_FILTER", "GLIDE",   "DRIVE",      "TIDE_PITCH", "MIX_SHAPE",
    "MIX_SPREAD", "RATE_FEEL", "RATE_CYCLES", "RATE_BARS", "RATE_HZ",
    "TAPE_LOOP", "TAPE_AGE", "TAPE_WOBBLE", "TAPE_MIX", "FERMENT",
    "FERMENT_TIME", "WANDER", "WANDER_TIME", "MASTER", "BEND_RANGE",
    "SWAY"};

const juce::String modNames[] = {
    "DEPTH", "DIV",   "RND",   "TIDE",   "VEL AMP", "VEL FILT", "GLIDE",
    "DRIVE", "PITCH", "SHAPE", "SPREAD", "FEEL",    "CYCLES",   "BARS",
    "HZ",    "LOOP",  "AGE",   "WOBBLE", "MIX",     "FERMENT", "TIME",
    "AMOUNT", "TIME",  "MASTER", "BEND",   "SWAY"};

const double modDefaults[] = {
    0.0, (double)dusty::defaultRateDivision, 0.0, 0.0, 1.0, 0.25, 0.0, 0.0,
    0.0, 0.0, 0.0, 0.0, (double)dusty::defaultRateCycles,
    (double)dusty::defaultRateBars, (double)dusty::defaultRateHz,
    (double)dusty::defaultTapeLoop, 0.4, 0.25, 0.0, 0.0,
    (double)dusty::defaultFermentSeconds, 0.0,
    (double)dusty::defaultWanderSeconds, 0.0,
    (double)dusty::defaultBendRangeSemitones, 0.0};

static_assert(std::size(modParamIds) == ModKnob::count, "one ID per mod knob");
static_assert(std::size(modNames) == ModKnob::count, "one name per mod knob");
static_assert(std::size(modDefaults) == ModKnob::count,
              "one default per mod knob");

const double defaultValues[kKnobsPerLayer] = {0.1, 0.1, 1.0, 0.4, 2000.0,
                                              0.1, 0.0, 0.5, 1.0, 1.0,
                                              0.0, 0.0, 0.0, 0.0, 0.0, 0.0,
                                              0.1, 0.1, 1.0, 0.4, 0.0, 0.0,
                                              1.0, 1.0, 1.0, 1.0};

juce::String formatPercent(double value) {
  return juce::String(juce::roundToInt(value * 100.0)) + " %";
}

juce::String labelAt(const juce::StringArray &labels, double value) {
  return labels[juce::jlimit(0, labels.size() - 1, juce::roundToInt(value))];
}

juce::String formatSigned(double value, const juce::String &unit) {
  const int rounded = juce::roundToInt(value);
  return (rounded > 0 ? "+" : "") + juce::String(rounded) + unit;
}

juce::String formatGlide(double seconds) {
  if (seconds < 0.005)
    return "OFF";
  if (seconds < 1.0)
    return juce::String(juce::roundToInt(seconds * 1000.0)) + " ms";
  return juce::String(seconds, 2) + " s";
}

/** The text for modulation and performance knob i. */
juce::String formatMod(int i, double value) {
  if (i == ModKnob::rateDivision)
    return labelAt(dusty::rateDivisionLabels(), value);
  if (i == ModKnob::rateFeel)
    return labelAt(dusty::rateFeelLabels(), value);
  if (i == ModKnob::rateCycles)
    return juce::String(juce::roundToInt(value));
  if (i == ModKnob::rateBars)
    return labelAt(dusty::rateBarsLabels(), value) + " BAR";
  if (i == ModKnob::rateHz)
    return juce::String(value, value < 10.0 ? 2 : 1) + " Hz";
  if (i == ModKnob::tapeLoop)
    return labelAt(dusty::tapeLoopLabels(), value);
  if (i == ModKnob::glide)
    return formatGlide(value);
  if (i == ModKnob::master)
    return (value > 0.05 ? "+" : "") + juce::String(value, 1) + " dB";
  if (i == ModKnob::bendRange)
    return juce::String(juce::roundToInt(value)) + " ST";
  if (i == ModKnob::fermentTime || i == ModKnob::wanderTime)
    return juce::String(value, value < 10.0 ? 1 : 0) + " s";
  if (i == ModKnob::tidePitch)
    return (value > 0.05 ? "+" : "") + juce::String(value, 1) + " ST";
  if (i == ModKnob::shape)
    return (value > 0.005 ? "+" : "") +
           juce::String(juce::roundToInt(value * 100.0)) + " %";
  return formatPercent(value);
}

juce::String formatKnobValue(int kind, double value) {
  if (isFilterEnvKind(kind))
    kind -= kFilterEnvFirst; // the filter envelope reads like the amp one

  switch (kind) {
  case 0:
  case 1:
  case 3: // times in seconds
    if (value < 1.0)
      return juce::String(juce::roundToInt(value * 1000.0)) + " ms";
    return juce::String(value, 2) + " s";

  case 2:  // sustain
  case 5:  // resonance
  case 6:  // overtone amount
  case 7:  // overtone brightness
  case 10: // noise
  case kThickKind:
  case kSubKind:
    return formatPercent(value);

  case 8: // the partial faders
  case 9:
  case 22:
  case 23:
  case 24:
  case 25:
    return formatPercent(value);

  case 4: // cutoff
    if (value >= 1000.0)
      return juce::String(value / 1000.0, 2) + " kHz";
    return juce::String(juce::roundToInt(value)) + " Hz";

  case 11: // tune
    return formatSigned(value, " ST");

  case 12: // fine tune
    return formatSigned(value, " CT");

  case 13: // filter envelope amount
    return formatSigned(value * 100.0, " %");

  case 14: // key tracking
    return formatPercent(value);

  case 15: { // pan
    const int percent = juce::roundToInt(std::abs(value) * 100.0);

    if (percent == 0)
      return "CENTRE";

    return juce::String(value < 0.0 ? "L " : "R ") + juce::String(percent) +
           " %";
  }

  default:
    return juce::String(value, 2);
  }
}

juce::String dot() { return juce::String::charToString(0x00b7); }

enum class SectionIcon { pitch, envelope, filter, texture };

void drawSectionIcon(juce::Graphics &g, SectionIcon icon,
                     juce::Rectangle<float> area, juce::Colour colour) {
  juce::Path path;

  const auto left = area.getX();
  const auto right = area.getRight();
  const auto top = area.getY();
  const auto bottom = area.getBottom();
  const auto mid = area.getCentreY();
  const auto width = area.getWidth();
  const auto height = area.getHeight();

  switch (icon) {
  case SectionIcon::pitch: // a little keyboard
    path.addRectangle(left, top, width, height);
    path.startNewSubPath(left + width * 0.33f, top);
    path.lineTo(left + width * 0.33f, bottom);
    path.startNewSubPath(left + width * 0.66f, top);
    path.lineTo(left + width * 0.66f, bottom);
    break;

  case SectionIcon::envelope:
    path.startNewSubPath(left, bottom);
    path.lineTo(left + width * 0.22f, top);
    path.lineTo(left + width * 0.42f, mid + height * 0.12f);
    path.lineTo(left + width * 0.72f, mid + height * 0.12f);
    path.lineTo(right, bottom);
    break;

  case SectionIcon::filter:
    path.startNewSubPath(left, mid);
    path.lineTo(left + width * 0.55f, mid);
    path.quadraticTo(left + width * 0.68f, top,
                     left + width * 0.72f, mid);
    path.lineTo(right, bottom);
    break;

  case SectionIcon::texture:
    path.startNewSubPath(left, mid);
    path.lineTo(left + width * 0.20f, top + height * 0.20f);
    path.lineTo(left + width * 0.38f, bottom);
    path.lineTo(left + width * 0.56f, top);
    path.lineTo(left + width * 0.74f, bottom - height * 0.20f);
    path.lineTo(right, mid);
    break;
  }

  g.setColour(colour);
  g.strokePath(path, juce::PathStrokeType(1.0f, juce::PathStrokeType::curved,
                                          juce::PathStrokeType::rounded));
}

/** Gives a slider a logarithmic feel without changing the parameter mapping
    that the host sees or the values that are saved in a project.
*/
void applyVisualSkew(juce::Slider &slider, double skew) {
  const auto range = slider.getRange();
  const double currentValue = slider.getValue();

  slider.setNormalisableRange(juce::NormalisableRange<double>(
      range.getStart(), range.getEnd(), 0.0, skew));
  slider.setValue(currentValue, juce::dontSendNotification);
}

/** Flips a slider's travel so that its minimum sits at the top of a vertical
    track, without changing the parameter mapping the host sees. */
void applyInvertedTravel(juce::Slider &slider) {
  const auto range = slider.getRange();
  const double currentValue = slider.getValue();

  slider.setNormalisableRange(juce::NormalisableRange<double>(
      range.getStart(), range.getEnd(),
      [](double start, double end, double proportion) {
        return start + (end - start) * (1.0 - proportion);
      },
      [](double start, double end, double value) {
        return 1.0 - (value - start) / (end - start);
      },
      [](double start, double end, double value) {
        return juce::jlimit(start, end, value);
      }));
  slider.setValue(currentValue, juce::dontSendNotification);
}

/** A column caption: the name in tracked capitals, then a hairline. */
void drawGroupCaption(juce::Graphics &g, juce::Rectangle<int> area,
                      const juce::String &text) {
  const auto ink = dusty::colour(dusty::palette::ink);
  const int textWidth = text.length() * 7 + 8;

  LAF::drawTracked(g, text, LAF::sans(8.5f, true), ink.withAlpha(0.50f),
                   area.withWidth(textWidth), juce::Justification::centredLeft,
                   2.0f);

  if (area.getWidth() > textWidth) {
    g.setColour(ink.withAlpha(0.13f));
    g.fillRect(area.getX() + textWidth, area.getCentreY(),
               area.getWidth() - textWidth, 1);
  }
}

/** A long-lived look and feel keeps the asynchronous menus safe even if the
    editor is closed while one is open. */
dusty::LookAndFeel &menuLookAndFeel() {
  using namespace dusty;

  static dusty::LookAndFeel laf;

  laf.setColour(juce::PopupMenu::backgroundColourId, colour(palette::body));
  laf.setColour(juce::PopupMenu::textColourId,
                colour(palette::ink).withAlpha(0.85f));
  laf.setColour(juce::PopupMenu::headerTextColourId,
                colour(palette::ink).withAlpha(0.45f));
  laf.setColour(juce::PopupMenu::highlightedBackgroundColourId,
                colour(palette::ink));
  laf.setColour(juce::PopupMenu::highlightedTextColourId,
                colour(palette::body));
  return laf;
}

} // namespace

//==============================================================================
DustyEditorView::DustyEditorView(
    DustySynthAudioProcessor &p)
    : audioProcessor(p) {
  setLookAndFeel(&lookAndFeel);

  for (int layer = 0; layer < numLayers; ++layer) {
    for (int kind = 0; kind < knobsPerLayer; ++kind) {
      const int index = layer * knobsPerLayer + kind;
      auto &slider = knobs[(size_t)index];

      slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
      slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
      slider.setDoubleClickReturnValue(true, defaultValues[kind]);
      slider.setNumDecimalPlacesToDisplay(2);
      slider.setWantsKeyboardFocus(false);
      slider.textFromValueFunction = [kind](double v) {
        return formatKnobValue(kind, v);
      };
      addAndMakeVisible(slider);

      knobAttachments[(size_t)index] = std::make_unique<
          juce::AudioProcessorValueTreeState::SliderAttachment>(
          audioProcessor.apvts, paramIds[layer][kind], slider);

      // A logarithmic travel makes the musically useful low end of the time
      // and cutoff ranges occupy a sensible part of the knob.
      const int stage = envelopeStage(kind);

      if (stage == 0 || stage == 1 || stage == 3)
        applyVisualSkew(slider, 0.35);
      else if (kind == 4)
        applyVisualSkew(slider, 0.30);

      const bool bipolar = kind == 11 || kind == 12 || kind == 13 ||
                           kind == 15;

      // fine tune needs single cents, so its detent is much narrower
      if (bipolar)
        slider.setCentreDetent(true, kind == 12 ? 0.002 : 0.02);

      slider.getProperties().set(
          dusty::knobStyleProperty,
          (int)(bipolar ? dusty::KnobStyle::bipolar
                        : dusty::KnobStyle::continuous));
      slider.getProperties().set(
          dusty::defaultProportionProperty,
          slider.valueToProportionOfLength(defaultValues[kind]));
      slider.getProperties().set(dusty::activeProperty, false);
      slider.getProperties().set(dusty::dimmedProperty, false);

      // Install the callbacks after the attachment has finished its initial
      // value update. Only a gesture that started on the knob owns the
      // highlight, so presets and host automation do not make the panel jump.
      slider.onDragStart = [this, index] {
        userDragging = true;
        setActiveControl(index);
      };
      // the envelope is four vertical sliders and the overtone stack is six
      // more; everything else stays a rotary
      if (stage >= 0 || isPartialKind(kind)) {
        slider.setSliderStyle(juce::Slider::LinearVertical);
        slider.setSliderSnapsToMousePosition(false);
      }

      slider.onDragEnd = [this] { userDragging = false; };
      slider.onValueChange = [this, index, layer, kind] {
        if (userDragging)
          setActiveControl(index);

        repaint(knobRects[(size_t)index]);
        repaint(valueRects[(size_t)index]);

        if (envelopeStage(kind) >= 0) {
          repaint(envCurveRects[(size_t)layer]);
          updateEnvelopeMarker(layer);
        }

        if (kind == 6)
          updateOvertoneEmphasis(layer);
      };
    }

    auto *waveParameter = audioProcessor.apvts.getParameter(
        layer == 0 ? "WAVE_A" : "WAVE_B");
    jassert(waveParameter != nullptr);

    waveSelectors[(size_t)layer] = std::make_unique<WaveSelector>(
        *waveParameter, dusty::waveformLabels(),
        WaveSelector::Style::waveGlyphs, WaveSelector::Layout::vertical);
    waveSelectors[(size_t)layer]->onSelectionChanged = [this, layer](int) {
      setActiveWave(layer);
    };
    addAndMakeVisible(*waveSelectors[(size_t)layer]);

    auto *modeParameter = audioProcessor.apvts.getParameter(
        layer == 0 ? "VOICE_MODE" : "SYNC");
    jassert(modeParameter != nullptr);

    modeSelectors[(size_t)layer] = std::make_unique<WaveSelector>(
        *modeParameter,
        layer == 0 ? juce::StringArray{"POLY", "MONO"}
                   : juce::StringArray{"FREE", "SYNC"});
    addAndMakeVisible(*modeSelectors[(size_t)layer]);

    auto *filterTypeParameter = audioProcessor.apvts.getParameter(
        layer == 0 ? "FILTER_TYPE" : "FILTER_TYPE_B");
    jassert(filterTypeParameter != nullptr);

    filterTypeSelectors[(size_t)layer] = std::make_unique<WaveSelector>(
        *filterTypeParameter, dusty::filterTypeLabels());
    addAndMakeVisible(*filterTypeSelectors[(size_t)layer]);

    envViewSelectors[(size_t)layer] =
        std::make_unique<WaveSelector>(juce::StringArray{"AMP", "FILT"});
    envViewSelectors[(size_t)layer]->onSelectionChanged = [this, layer](int) {
      updateEnvelopeView(layer);
    };
    addAndMakeVisible(*envViewSelectors[(size_t)layer]);
    updateEnvelopeView(layer);
  }

  mixSlider.setSliderStyle(juce::Slider::LinearVertical);
  mixSlider.setSliderSnapsToMousePosition(false);
  mixSlider.getProperties().set(dusty::faderProperty, true);
  mixSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
  mixSlider.setRange(0.0, 1.0, 0.0);
  mixSlider.setDoubleClickReturnValue(true, 0.5);
  mixSlider.textFromValueFunction = [](double v) {
    return formatPercent(v);
  };
  mixSlider.getProperties().set(dusty::knobStyleProperty,
                                (int)dusty::KnobStyle::continuous);
  mixSlider.getProperties().set(dusty::defaultProportionProperty, 0.5);
  mixSlider.getProperties().set(dusty::activeProperty, false);
  addAndMakeVisible(mixSlider);

  mixAttachment =
      std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
          audioProcessor.apvts, "MIX", mixSlider);

  // A is at the top of the fader and B at the bottom, like the two channels
  applyInvertedTravel(mixSlider);

  mixSlider.onDragStart = [this] {
    userDragging = true;
    setActiveControl(mixIndex);
  };
  mixSlider.onDragEnd = [this] { userDragging = false; };
  mixSlider.onValueChange = [this] {
    if (userDragging)
      setActiveControl(mixIndex);

    repaint(mixSliderRect);
    repaint(mixValueRect);
    updateModulationDisplay();
  };

  for (int i = 0; i < numModKnobs; ++i) {
    const int index = modDepthIndex + i;
    auto &slider = modKnobs[(size_t)i];

    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    slider.setDoubleClickReturnValue(true, modDefaults[i]);
    slider.setNumDecimalPlacesToDisplay(0);
    slider.setWantsKeyboardFocus(false);
    slider.textFromValueFunction = [i](double v) {
      return formatMod(i, v);
    };
    addAndMakeVisible(slider);

    modAttachments[(size_t)i] = std::make_unique<
        juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.apvts, modParamIds[i], slider);

    const bool stepped = (i == ModKnob::rateDivision ||
                          (i >= ModKnob::rateFeel && i <= ModKnob::rateBars) ||
                          i == ModKnob::tapeLoop || i == ModKnob::bendRange);
    const bool bipolar = (i == ModKnob::tidePitch || i == ModKnob::shape);

    // tide pitch is in tenths of a semitone, so its detent is narrow too
    if (bipolar)
      slider.setCentreDetent(true, i == ModKnob::shape ? 0.02 : 0.002);

    slider.getProperties().set(
        dusty::knobStyleProperty,
        (int)(stepped ? dusty::KnobStyle::stepped
                      : bipolar ? dusty::KnobStyle::bipolar
                                : dusty::KnobStyle::continuous));
    slider.getProperties().set(
        dusty::defaultProportionProperty,
        slider.valueToProportionOfLength(modDefaults[i]));
    slider.getProperties().set(dusty::activeProperty, false);
    slider.getProperties().set(dusty::dimmedProperty, false);

    // glide is a short horizontal slider in the voice column, and the
    // master trim is the same shape in the header
    if (i == ModKnob::glide || i == ModKnob::master)
      slider.setSliderStyle(juce::Slider::LinearHorizontal);

    // depth is a vertical slider beside the A/B fader it swings
    if (i == ModKnob::depth) {
      slider.setSliderStyle(juce::Slider::LinearVertical);
      slider.setSliderSnapsToMousePosition(false);
      slider.getProperties().set(dusty::barProperty, true);
    }

    slider.onDragStart = [this, index] {
      userDragging = true;
      setActiveControl(index);
    };
    slider.onDragEnd = [this] { userDragging = false; };
    slider.onValueChange = [this, index, i] {
      if (userDragging)
        setActiveControl(index);

      repaint(modKnobRects[(size_t)i]);
      repaint(modValueRects[(size_t)i]);

      if (i == ModKnob::depth || i == ModKnob::random)
        updateModulationDisplay();

      if (i == ModKnob::wander)
        updateWanderSwitches();
    };
  }

  {
    // the rate mode picks which two of the rate knobs are in use
    auto *modeParameter = audioProcessor.apvts.getParameter("RATE_MODE");
    jassert(modeParameter != nullptr);

    rateModeSelector = std::make_unique<WaveSelector>(
        *modeParameter, dusty::rateModeLabels());
    rateModeSelector->onSelectionChanged = [this](int) { updateRateMode(); };
    rateModeSelector->onContextMenu = [this] {
      showMidiMenu(-1, -1, "RATE_MODE");
    };
    addAndMakeVisible(*rateModeSelector);
    updateRateMode();

    // what the far end of the A/B fader means
    auto *mixModeParameter = audioProcessor.apvts.getParameter("MIX_MODE");
    jassert(mixModeParameter != nullptr);

    mixModeSelector = std::make_unique<WaveSelector>(*mixModeParameter,
                                                     dusty::mixModeLabels());
    mixModeSelector->onSelectionChanged = [this](int) { updateMixMode(); };
    mixModeSelector->onContextMenu = [this] {
      showMidiMenu(-1, -1, "MIX_MODE");
    };
    addAndMakeVisible(*mixModeSelector);
    updateMixMode();

    auto *freezeParameter = audioProcessor.apvts.getParameter("TAPE_FREEZE");
    jassert(freezeParameter != nullptr);

    freezeSelector = std::make_unique<WaveSelector>(
        *freezeParameter, juce::StringArray{"OFF", "FREEZE"});
    freezeSelector->onContextMenu = [this] {
      showMidiMenu(-1, -1, "TAPE_FREEZE");
    };
    addAndMakeVisible(*freezeSelector);
  }

  {
    // what the wander may move; lit means it moves that
    const char *const ids[] = {"WANDER_CUTOFF", "WANDER_TEXTURE",
                               "WANDER_ENV"};
    const char *const names[] = {"CUTOFF", "TEXTURE", "FILTER ENV"};

    for (int i = 0; i < numWanderSwitches; ++i) {
      auto &button = wanderButtons[(size_t)i];
      button.setButtonText(names[i]);
      button.setClickingTogglesState(true);
      button.setColour(juce::TextButton::buttonColourId,
                       juce::Colours::transparentBlack);
      button.setColour(juce::TextButton::textColourOffId,
                       juce::Colours::transparentBlack);
      button.setWantsKeyboardFocus(false);
      addAndMakeVisible(button);

      wanderButtonAttachments[(size_t)i] = std::make_unique<
          juce::AudioProcessorValueTreeState::ButtonAttachment>(
          audioProcessor.apvts, ids[i], button);
      registerHint(button, ids[i]);
    }

    updateWanderSwitches();
  }

  // the attachments have set their values by now, so the faders can be faded
  // or not according to whether their AMOUNT is up
  for (int layer = 0; layer < numLayers; ++layer)
    updateOvertoneEmphasis(layer);

  presetPrevButton.setButtonText(juce::String::charToString(0x2039));
  presetNextButton.setButtonText(juce::String::charToString(0x203a));
  presetSaveButton.setButtonText("SAVE");
  compareButton.setButtonText("COMPARE");
  diceButton.setButtonText("DICE");

  for (auto *button :
       {&presetPrevButton, &presetNextButton, &presetSaveButton,
        &compareButton, &diceButton}) {
    button->setColour(juce::TextButton::buttonColourId,
                      juce::Colours::transparentBlack);
    button->setColour(juce::TextButton::textColourOffId,
                      juce::Colours::transparentBlack);
    button->setWantsKeyboardFocus(false);
    addAndMakeVisible(*button);
  }

  presetPrevButton.onClick = [this] {
    audioProcessor.presetManager.previous();
  };
  presetNextButton.onClick = [this] {
    audioProcessor.presetManager.next();
  };
  presetSaveButton.onClick = [this] { beginPresetSave(); };

  // flips between what you have now and the preset as it was saved, so an
  // edit (or a shuffle) is never a one-way door
  compareButton.onClick = [this] {
    const bool held = audioProcessor.presetManager.toggleComparison();
    compareButton.setToggleState(held, juce::dontSendNotification);

    // the sliders and selectors follow their parameters on their own; this is
    // for the views derived from them
    updateMixMode();

    for (int layer = 0; layer < numLayers; ++layer)
      updateEnvelopeMarker(layer);

    repaint();
  };

  audioProcessor.presetManager.setPresetChangedCallback(
      [this] { refreshPresetDisplay(); });

  for (int index = 0; index < numKnobs; ++index)
    knobs[(size_t)index].onContextMenu = [this, index] {
      showMidiMenu(index, -1);
    };

  mixSlider.onContextMenu = [this] { showMidiMenu(mixIndex, -1); };

  for (int i = 0; i < numModKnobs; ++i)
    modKnobs[(size_t)i].onContextMenu = [this, i] {
      showMidiMenu(modDepthIndex + i, -1);
    };

  for (int layer = 0; layer < numLayers; ++layer) {
    waveSelectors[(size_t)layer]->onContextMenu = [this, layer] {
      showMidiMenu(-1, layer);
    };

    modeSelectors[(size_t)layer]->onContextMenu = [this, layer] {
      showMidiMenu(-1, -1, layer == 0 ? "VOICE_MODE" : "SYNC");
    };

    filterTypeSelectors[(size_t)layer]->onContextMenu = [this, layer] {
      showMidiMenu(-1, -1, layer == 0 ? "FILTER_TYPE" : "FILTER_TYPE_B");
    };
  }

  // hints: the footer explains whatever the pointer is over
  for (int layer = 0; layer < numLayers; ++layer) {
    for (int kind = 0; kind < knobsPerLayer; ++kind)
      registerHint(knobs[(size_t)(layer * knobsPerLayer + kind)],
                   paramIds[layer][kind]);

    registerHint(*waveSelectors[(size_t)layer], layer == 0 ? "WAVE_A" : "WAVE_B");
    registerHint(*modeSelectors[(size_t)layer],
                 layer == 0 ? "VOICE_MODE" : "SYNC");
    registerHint(*filterTypeSelectors[(size_t)layer],
                 layer == 0 ? "FILTER_TYPE" : "FILTER_TYPE_B");
    registerHint(*envViewSelectors[(size_t)layer], "ENV_VIEW");
  }

  registerHint(mixSlider, "MIX");
  registerHint(*rateModeSelector, "RATE_MODE");
  registerHint(*mixModeSelector, "MIX_MODE");
  registerHint(*freezeSelector, "TAPE_FREEZE");
  registerHint(presetPrevButton, "PRESET_PREV");
  registerHint(presetNextButton, "PRESET_NEXT");
  registerHint(presetSaveButton, "PRESET_SAVE");
  registerHint(compareButton, "PRESET_COMPARE");
  registerHint(diceButton, "SHUFFLE_DICE");
  registerHint(shuffleAmountSlider, "SHUFFLE_AMOUNT");

  // How far a roll travels. Not a parameter: it is a tool setting rather than
  // part of the sound, so it has no business in a preset or in automation. It
  // lives in the editor state beside the window width.
  shuffleAmountSlider.setSliderStyle(juce::Slider::LinearHorizontal);
  shuffleAmountSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
  shuffleAmountSlider.setRange(0.0, 1.0);
  shuffleAmountSlider.setDoubleClickReturnValue(true, 0.5);
  shuffleAmountSlider.setWantsKeyboardFocus(false);
  shuffleAmountSlider.setValue(
      (double)audioProcessor.apvts.state.getProperty("shuffleAmount", 0.5),
      juce::dontSendNotification);
  shuffleAmountSlider.onValueChange = [this] {
    audioProcessor.apvts.state.setProperty(
        "shuffleAmount", shuffleAmountSlider.getValue(), nullptr);
    repaint(shuffleAmountRect);
  };
  addAndMakeVisible(shuffleAmountSlider);

  diceButton.onClick = [this] {
    audioProcessor.presetManager.shuffle(
        (float)shuffleAmountSlider.getValue());
    compareButton.setToggleState(false, juce::dontSendNotification);
    updateMixMode();

    for (int layer = 0; layer < numLayers; ++layer) {
      updateEnvelopeMarker(layer);
      updateOvertoneEmphasis(layer);
    }

    repaint();
  };

  for (int i = 0; i < numModKnobs; ++i)
    registerHint(modKnobs[(size_t)i], modParamIds[i]);

  // the view hears the pointer over every control, to show their hints
  addMouseListener(this, true);

  capturePresetBaseline();
  setSize(DustySynthAudioProcessorEditor::designWidth,
          DustySynthAudioProcessorEditor::designHeight);
  startTimer(33);
}

DustyEditorView::~DustyEditorView() {
  audioProcessor.presetManager.setPresetChangedCallback(nullptr);

  // an armed parameter must not capture a controller after the editor closes
  audioProcessor.midiLearn.cancelLearning();

  dismissNameEditor();
  stopTimer();
  setLookAndFeel(nullptr);
}

//==============================================================================
void DustyEditorView::resized() {
  const int margin = 22;
  const int headerHeight = 64;

  headerRect = {margin, margin, getWidth() - 2 * margin, headerHeight};

  const int rule1Y = headerRect.getBottom() + 10;

  displayRect = {headerRect.getRight() - 246, headerRect.getY() + 6, 246, 52};

  // the dice and how far it travels, next to the compare that makes it safe
  constexpr int shuffleGroupWidth = 52 + 8 + 72;
  const int shuffleX = displayRect.getX() - 18 - shuffleGroupWidth;

  shuffleCaptionRect = {shuffleX, displayRect.getY() + 1, shuffleGroupWidth,
                        10};
  diceRect = {shuffleX, displayRect.getY() + 18, 52, 26};
  shuffleAmountRect = {shuffleX + 60, displayRect.getY() + 22, 72, 18};
  diceButton.setBounds(diceRect);
  shuffleAmountSlider.setBounds(shuffleAmountRect);

  const int presetGroupWidth = 26 + 4 + 26 + 10 + 58 + 8 + 72;
  const int presetX = shuffleX - 18 - presetGroupWidth;

  presetCaptionRect = {presetX, displayRect.getY() + 1, presetGroupWidth, 10};
  presetPrevRect = {presetX, displayRect.getY() + 18, 26, 26};
  presetNextRect = {presetX + 30, displayRect.getY() + 18, 26, 26};
  presetSaveRect = {presetX + 66, displayRect.getY() + 18, 58, 26};
  compareRect = {presetX + 132, displayRect.getY() + 18, 72, 26};

  presetPrevButton.setBounds(presetPrevRect);
  presetNextButton.setBounds(presetNextRect);
  presetSaveButton.setBounds(presetSaveRect);
  compareButton.setBounds(compareRect);

  // The output trim lives in the header rather than in a column: it is a trim
  // on everything the instrument makes, not a part of the voice, and the
  // column that holds the other output stages has no room for it. Laid out on
  // the preset group's rows so the header keeps one horizontal rhythm.
  {
    constexpr int masterWidth = 124;
    const int masterX = presetX - 20 - masterWidth;

    modNameRects[ModKnob::master] = {masterX, displayRect.getY() + 1,
                                     masterWidth, 10};
    modKnobRects[ModKnob::master] = {masterX, displayRect.getY() + 18,
                                     masterWidth, 22};
    modValueRects[ModKnob::master] = {masterX, displayRect.getY() + 42,
                                      masterWidth, 14};
    modKnobs[ModKnob::master].setBounds(modKnobRects[ModKnob::master]);
  }

  constexpr int markPixel = 2;
  brandMarkRect = {headerRect.getX(), headerRect.getY() + 6, 27 * markPixel,
                   13 * markPixel};

  constexpr int logoPixel = 4;
  const int logoWidth = dusty::pixel::textWidth("COTTON CLOUD", logoPixel);
  brandTitleRect = {brandMarkRect.getRight() + 14, headerRect.getY() + 4,
                    logoWidth, 32};

  badgeRect = {brandTitleRect.getRight() + 12, headerRect.getY() + 11, 56, 18};

  brandSubRect = {headerRect.getX(), headerRect.getY() + 42, 200, 12};
  brandSpecRect = {headerRect.getX() + 220, headerRect.getY() + 42, 170, 12};

  const int panelTop = rule1Y + 16;
  constexpr int rowHeight = 232;
  constexpr int totalHeight = 2 * rowHeight;

  // columns, left to right: the signal path from the oscillators to the
  // output. The first five are shared by both channels, one row each.
  // TEXTURE sits beside OSC because both are the source, and ENV follows
  // FILTER because it is the amp stage; that is the order the footer's flow
  // line prints.
  enum Column { voiceColumn, oscColumn, textureColumn, filterColumn,
                envColumn, mixColumn, motionColumn, wanderColumn,
                effectsColumn,
                numColumns };
  constexpr int columnWidths[] = {88, 128, 264, 208, 152, 100, 208, 150, 164};
  static_assert(std::size(columnWidths) == numColumns, "one width per column");

  int columnX[numColumns + 1];
  columnX[0] = margin;

  for (int i = 0; i < numColumns; ++i)
    columnX[i + 1] = columnX[i] + columnWidths[i];

  auto content = [&](int column) {
    auto area = juce::Rectangle<int>(columnX[column], 0, columnWidths[column],
                                     0);
    return column == voiceColumn     ? area.withTrimmedRight(8)
           : column == effectsColumn ? area.withTrimmedLeft(8)
                         : area.reduced(8, 0);
  };

  // a rule between each pair of columns
  for (int i = 0; i < numColumns - 1; ++i)
    columnRuleRects[(size_t)i] = {columnX[i + 1], panelTop, 1, totalHeight};

  dividerRect = {columnX[oscColumn], panelTop + rowHeight,
                 columnX[mixColumn] - columnX[oscColumn], 1};

  // a name above, the control, and its value below; the control is centred
  // in rowSize so cells of different sizes share a baseline
  auto layoutCell = [](juce::Rectangle<int> &name, juce::Rectangle<int> &knob,
                       juce::Rectangle<int> &value, int x, int y, int width,
                       int size, int rowSize) {
    if (rowSize == 0)
      rowSize = size;

    name = {x, y, width, 12};
    knob = {x + (width - size) / 2, y + 13 + (rowSize - size) / 2, size, size};
    value = {x, y + 13 + rowSize + 1, width, 14};
  };

  auto placeLayerCell = [&](int layer, int kind, int x, int y, int width,
                            int size, int rowSize = 0) {
    const auto index = (size_t)(layer * knobsPerLayer + kind);
    layoutCell(nameRects[index], knobRects[index], valueRects[index], x, y,
               width, size, rowSize);
    knobs[index].setBounds(knobRects[index]);
  };

  auto placeModCell = [&](int i, int x, int y, int width, int size,
                          int rowSize = 0) {
    layoutCell(modNameRects[(size_t)i], modKnobRects[(size_t)i],
               modValueRects[(size_t)i], x, y, width, size, rowSize);
    modKnobs[(size_t)i].setBounds(modKnobRects[(size_t)i]);
  };

  for (int layer = 0; layer < numLayers; ++layer) {
    const int rowY = panelTop + layer * rowHeight;
    const int top = rowY + 26;

    panelRects[(size_t)layer] = {columnX[oscColumn], rowY,
                                 columnX[mixColumn] - columnX[oscColumn],
                                 rowHeight};

    // oscillator: the channel letter, a stack of waveforms, then the pitch
    // and pan knobs beside it
    const auto osc = content(oscColumn);
    channelHeaderRects[(size_t)layer] = {osc.getX(), rowY + 2, 16, 18};
    pitchCaptionRects[(size_t)layer] = {osc.getX() + 18, rowY + 4,
                                        osc.getWidth() - 18, 12};
    waveRects[(size_t)layer] = {osc.getX(), top, 34, 182};
    waveSelectors[(size_t)layer]->setBounds(waveRects[(size_t)layer]);

    const int pitchX = osc.getX() + 40;
    const int pitchKinds[3] = {11, 12, 15};

    for (int slot = 0; slot < 3; ++slot)
      placeLayerCell(layer, pitchKinds[slot], pitchX, top + slot * 66,
                     osc.getWidth() - 40, 34);

    // envelope: the curve above four sliders
    const auto env = content(envColumn);
    envCaptionRects[(size_t)layer] = {env.getX(), rowY + 4, env.getWidth(), 12};
    envViewRects[(size_t)layer] = {env.getRight() - 64, rowY + 3, 64, 14};
    envViewSelectors[(size_t)layer]->setBounds(envViewRects[(size_t)layer]);
    envCurveRects[(size_t)layer] = {env.getX(), top, env.getWidth(), 50};

    const int sliderCell = env.getWidth() / 4;

    for (int slot = 0; slot < 4; ++slot) {
      const int x = env.getX() + slot * sliderCell;

      // the amp and the filter sliders share one place
      for (const int kind : {slot, kFilterEnvFirst + slot}) {
        const auto index = (size_t)(layer * knobsPerLayer + kind);

        knobRects[index] = {x, top + 60, sliderCell, 118};
        nameRects[index] = {x, top + 180, sliderCell, 14};
        valueRects[index] = {};
        knobs[index].setBounds(knobRects[index]);
      }
    }

    // filter: the type on top, the cutoff as the largest knob, then the
    // resonance, envelope amount and key tracking
    const auto filter = content(filterColumn);
    filterCaptionRects[(size_t)layer] = {filter.getX(), rowY + 4,
                                         filter.getWidth(), 12};
    filterTypeRects[(size_t)layer] = {filter.getX(), top, filter.getWidth(),
                                      18};
    filterTypeSelectors[(size_t)layer]->setBounds(
        filterTypeRects[(size_t)layer]);

    const int filterCell = filter.getWidth() / 3;
    placeLayerCell(layer, 4, filter.getX(), top + 28, 2 * filterCell, 64);
    placeLayerCell(layer, 5, filter.getX() + 2 * filterCell, top + 28,
                   filterCell, 44, 64);
    placeLayerCell(layer, 13, filter.getX(), top + 124, filterCell, 44);
    placeLayerCell(layer, 14, filter.getX() + filterCell, top + 124,
                   filterCell, 44);

    // Texture, in two tiers. The top row holds the plain amounts, ordered by
    // where they sit against the fundamental: SUB below it, THICK at it, NOISE
    // across everything. Below them, under a caption of its own, the overtone
    // stack: AMOUNT is its master and BRIGHT tilts it, then the six faders that
    // set its shape. AMOUNT at zero fades the faders, the same way WANDER at
    // zero fades the MOVES switches.
    const auto texture = content(textureColumn);
    const int cell = texture.getWidth() / 4;
    textureCaptionRects[(size_t)layer] = {texture.getX(), rowY + 4,
                                          texture.getWidth(), 12};

    const int plainKinds[3] = {kSubKind, kThickKind, 10};

    for (int slot = 0; slot < 3; ++slot)
      placeLayerCell(layer, plainKinds[slot], texture.getX() + slot * cell,
                     top + 4, cell, 44);

    overtoneCaptionRects[(size_t)layer] = {texture.getX(), top + 92,
                                           texture.getWidth(), 12};

    // the master and the tilt, then a hairline, then the shape
    placeLayerCell(layer, 6, texture.getX(), top + 108, cell, 40);
    placeLayerCell(layer, 7, texture.getX() + cell, top + 108, cell, 40);

    const int faderX = texture.getX() + 2 * cell + 10;
    const int faderWidth = texture.getWidth() - 2 * cell - 10;
    const int faderCell = faderWidth / OvertoneGenerator::numPartials;

    overtoneRuleRects[(size_t)layer] = {texture.getX() + 2 * cell + 2,
                                        top + 110, 1, 80};

    for (int partial = 0; partial < OvertoneGenerator::numPartials; ++partial) {
      const auto index =
          (size_t)(layer * knobsPerLayer + kPartialKind(partial));

      knobRects[index] = {faderX + partial * faderCell, top + 108, faderCell,
                          66};
      nameRects[index] = {faderX + partial * faderCell, top + 176, faderCell,
                          14};
      valueRects[index] = {};
      knobs[index].setBounds(knobRects[index]);
    }
  }

  // voice column: mode, glide and oscillator sync
  {
    const auto voice = content(voiceColumn);
    const int x = voice.getX();
    const int w = voice.getWidth();

    groupCaptionRects[0] = {x, panelTop + 4, w, 12};

    modeNameRects[0] = {x, panelTop + 40, w, 12};
    modeRects[0] = {x, panelTop + 56, w, 22};
    modeSelectors[0]->setBounds(modeRects[0]);

    modNameRects[ModKnob::glide] = {x, panelTop + 150, w, 12};
    modKnobRects[ModKnob::glide] = {x, panelTop + 166, w, 22};
    modValueRects[ModKnob::glide] = {x, panelTop + 192, w, 14};
    modKnobs[ModKnob::glide].setBounds(modKnobRects[ModKnob::glide]);

    modeNameRects[1] = {x, panelTop + 270, w, 12};
    modeRects[1] = {x, panelTop + 286, w, 22};
    modeSelectors[1]->setBounds(modeRects[1]);

    // how far the pitch wheel bends: a performance setting, so it belongs
    // with the other ones rather than near the oscillators it acts on
    placeModCell(ModKnob::bendRange, x, panelTop + 360, w, 44, 56);
  }

  // A/B fader with DEPTH beside it: the depth is how far the LFO swings the
  // fader, so it gets a slider of the same length right next to it, and the
  // swing shows as a band on the fader. Two full-height tracks are what give
  // this column the weight of a hub; it does not need width for that.
  {
    const int x = columnX[mixColumn];
    const auto mixArea = content(mixColumn);

    groupCaptionRects[1] = {mixArea.getX(), panelTop + 4,
                            mixArea.getWidth(), 12};

    mixModeRect = {x, panelTop + 22, columnWidths[mixColumn], 20};
    mixModeSelector->setBounds(mixModeRect);

    mixARect = {x, panelTop + 48, 52, 14};
    mixSliderRect = {x + 11, panelTop + 66, 30, totalHeight - 66 - 48};
    mixBRect = {x, mixSliderRect.getBottom() + 2, 52, 14};
    mixValueRect = {x, mixBRect.getBottom() + 4, 52, 14};
    mixSlider.setBounds(mixSliderRect);

    const int depthX = x + 52;

    // the depth slider's track is 4 px shorter at each end than the fader's,
    // so inset it to line the two tracks up
    modNameRects[ModKnob::depth] = {depthX, mixARect.getY(), 48, 14};
    modKnobRects[ModKnob::depth] = {depthX + 9, mixSliderRect.getY() + 4, 30,
                       mixSliderRect.getHeight() - 8};
    modValueRects[ModKnob::depth] = {depthX, mixValueRect.getY(), 48, 14};
    modKnobs[ModKnob::depth].setBounds(modKnobRects[ModKnob::depth]);
  }

  // motion: the LFO that moves the mix, and tide; below it the velocity
  // response and the drive
  {
    const auto motion = content(motionColumn);
    const int x = motion.getX();
    const int cell = motion.getWidth() / 4;

    groupCaptionRects[2] = {x, panelTop + 4, motion.getWidth(), 12};
    groupCaptionRects[3] = {x, panelTop + 262, motion.getWidth(), 12};

    rateModeRect = {x, panelTop + 30, motion.getWidth(), 20};
    rateModeSelector->setBounds(rateModeRect);

    // the two rate slots hold whichever knobs the rate mode uses, so each
    // knob of a slot sits on the same cell
    const int firstSlot[3] = {ModKnob::rateDivision, ModKnob::rateCycles,
                              ModKnob::rateHz};
    const int secondSlot[2] = {ModKnob::rateFeel, ModKnob::rateBars};

    for (const int i : firstSlot)
      placeModCell(i, x, panelTop + 60, cell, 44);

    for (const int i : secondSlot)
      placeModCell(i, x + cell, panelTop + 60, cell, 44);

    placeModCell(ModKnob::shape, x + 2 * cell, panelTop + 60, cell, 44);
    placeModCell(ModKnob::spread, x + 3 * cell, panelTop + 60, cell, 44);

    const int secondRow[4] = {ModKnob::random, ModKnob::tide,
                              ModKnob::tidePitch, ModKnob::sway};

    for (int slot = 0; slot < 4; ++slot)
      placeModCell(secondRow[slot], x + slot * cell, panelTop + 156, cell, 44);

    const int half = motion.getWidth() / 2;
    placeModCell(ModKnob::velocityAmp, x, panelTop + 292, half, 44, 56);
    placeModCell(ModKnob::velocityFilter, x + half, panelTop + 292, half, 44,
                  56);
  }

  // wander: the slow random mover, then what it is allowed to move
  {
    const auto wanderArea = content(wanderColumn);
    const int x = wanderArea.getX();
    const int half = wanderArea.getWidth() / 2;

    groupCaptionRects[6] = {x, panelTop + 4, wanderArea.getWidth(), 12};
    groupCaptionRects[7] = {x, panelTop + 138, wanderArea.getWidth(), 12};

    placeModCell(ModKnob::wander, x, panelTop + 30, half, 44, 56);
    placeModCell(ModKnob::wanderTime, x + half, panelTop + 30,
                 wanderArea.getWidth() - half, 44, 56);

    for (int i = 0; i < numWanderSwitches; ++i) {
      wanderButtonRects[(size_t)i] = {x, panelTop + 162 + i * 30,
                                      wanderArea.getWidth(), 22};
      wanderButtons[(size_t)i].setBounds(wanderButtonRects[(size_t)i]);
    }
  }

  // the post-mix stages, in signal order down the column: the note ferments,
  // the sum is driven, the tape remembers it. Three captions rather than one,
  // because a per-note ageing effect and a global soft-clip are not the same
  // kind of thing and one "EFFECTS" heading said they were.
  {
    const auto tapeColumn = content(effectsColumn);
    const int x = tapeColumn.getX();
    const int cell = tapeColumn.getWidth() / 2;

    groupCaptionRects[8] = {x, panelTop + 4, tapeColumn.getWidth(), 12};
    groupCaptionRects[4] = {x, panelTop + 116, tapeColumn.getWidth(), 12};
    groupCaptionRects[5] = {x, panelTop + 216, tapeColumn.getWidth(), 12};

    // ferment is sized like the tape knobs, not like the small modulation
    // ones, since ferment and tape are the two effects this instrument is
    // known for
    placeModCell(ModKnob::ferment, x, panelTop + 24, cell, 56);
    placeModCell(ModKnob::fermentTime, x + cell, panelTop + 24, cell, 56);

    placeModCell(ModKnob::drive, x, panelTop + 136, tapeColumn.getWidth(), 44);

    placeModCell(ModKnob::tapeLoop, x, panelTop + 236, cell, 56);
    placeModCell(ModKnob::tapeAge, x + cell, panelTop + 236, cell, 56);
    placeModCell(ModKnob::tapeWobble, x, panelTop + 328, cell, 56);
    placeModCell(ModKnob::tapeMix, x + cell, panelTop + 328, cell, 56);

    freezeNameRect = {x, panelTop + 418, tapeColumn.getWidth(), 12};
    freezeRect = {x, panelTop + 434, tapeColumn.getWidth(), 22};
    freezeSelector->setBounds(freezeRect);
  }

  footerRect = {margin, getHeight() - 48, getWidth() - 2 * margin, 26};

  if (nameEditor != nullptr)
    nameEditor->setBounds(displayRect.getX() + 9, displayRect.getY() + 26,
                          displayRect.getWidth() - 18, 20);
}

//==============================================================================
void DustyEditorView::paint(juce::Graphics &g) {
  const auto ink = dusty::colour(dusty::palette::ink);

  g.fillAll(dusty::colour(dusty::palette::body));

  const int rule1Y = headerRect.getBottom() + 10;
  const int footerRuleY = footerRect.getY() - 10;

  g.setColour(dusty::colour(dusty::palette::band));
  g.fillRect(0, 0, getWidth(), rule1Y);
  g.fillRect(0, footerRuleY, getWidth(), getHeight() - footerRuleY);

  // faint dust speckle for character
  juce::Random rng(0x5eed);
  g.setColour(ink.withAlpha(0.035f));
  for (int i = 0; i < 420; ++i)
    g.fillRect(rng.nextFloat() * (float)getWidth(),
               rng.nextFloat() * (float)getHeight(), 1.0f, 1.0f);

  // hairline rules
  g.setColour(ink.withAlpha(0.30f));
  g.fillRect(headerRect.getX(), rule1Y, headerRect.getWidth(), 1);
  g.fillRect(footerRect.getX(), footerRuleY, footerRect.getWidth(), 1);

  // hairlines between the columns, and between the two channel rows
  g.setColour(ink.withAlpha(0.18f));
  g.fillRect(dividerRect);

  for (const auto &rule : columnRuleRects)
    g.fillRect(rule);

  // panel screws
  auto drawScrew = [&g, ink](int cx, int cy) {
    g.setColour(ink.withAlpha(0.28f));
    g.drawEllipse((float)cx - 3.5f, (float)cy - 3.5f, 7.0f, 7.0f, 1.0f);
    g.setColour(ink.withAlpha(0.20f));
    g.drawLine((float)cx - 2.0f, (float)cy, (float)cx + 2.0f, (float)cy, 1.0f);
  };
  drawScrew(12, 12);
  drawScrew(getWidth() - 12, 12);
  drawScrew(12, getHeight() - 12);
  drawScrew(getWidth() - 12, getHeight() - 12);

  paintBrand(g);
  paintPresetBar(g);
  paintDisplay(g);

  paintGlobalBar(g);

  for (int layer = 0; layer < numLayers; ++layer)
    paintChannel(g, layer);

  paintMix(g);
  paintModulation(g);
  paintFooter(g);
}

void DustyEditorView::paintBrand(juce::Graphics &g) {
  using namespace dusty;

  const auto ink = colour(palette::ink);
  const auto accent = colour(palette::accent);
  const auto dash = juce::String::charToString(0x2013);

  // chunky pixel lockup: the little dithered cloud, the bitmap wordmark,
  // and the model tag, laid out like print on the top panel of a device
  pixel::drawCloud(g, ink, brandMarkRect, 2);
  pixel::drawText(g, "COTTON CLOUD", ink, brandTitleRect, 4, 1,
                  juce::Justification::centredLeft);

  g.setColour(accent);
  g.fillRect(badgeRect);
  LAF::drawTracked(g, "CC" + dash + "01", LAF::mono(9.0f),
                   colour(palette::body), badgeRect, juce::Justification::centred,
                   1.2f);

  auto sub = brandSubRect;
  g.setColour(accent);
  g.fillRect(sub.removeFromLeft(4).withSizeKeepingCentre(4, 4));
  sub.removeFromLeft(8);

  LAF::drawTracked(g, "POLYPHONIC SYNTHESIZER", LAF::sans(8.0f),
                   ink.withAlpha(0.45f), sub, juce::Justification::centredLeft,
                   2.4f);

  LAF::drawTracked(g, juce::String(dusty::numVoices) + " VOICE  " + dot() +
                          "  DUAL LAYER",
                   LAF::mono(7.0f),
                   ink.withAlpha(0.38f), brandSpecRect,
                   juce::Justification::centredLeft, 1.1f);
}

void DustyEditorView::paintPresetBar(juce::Graphics &g) {
  using namespace dusty;

  const auto ink = colour(palette::ink);

  LAF::drawTracked(g, "PRESETS", LAF::sans(8.0f, true),
                   ink.withAlpha(0.45f), presetCaptionRect,
                   juce::Justification::centredLeft, 2.0f);
  LAF::drawTracked(g, "SHUFFLE", LAF::sans(8.0f, true),
                   ink.withAlpha(0.45f), shuffleCaptionRect,
                   juce::Justification::centredLeft, 2.0f);
}

void DustyEditorView::paintDisplay(juce::Graphics &g) {
  using namespace dusty;

  const auto screen = colour(palette::screen);
  const auto screenInk = colour(palette::screenInk);
  const auto accent = colour(palette::accent);

  g.setColour(screen);
  g.fillRect(displayRect);

  g.setColour(screenInk.withAlpha(0.10f));
  g.drawRect(displayRect.reduced(3), 1);

  const auto &presetManager = audioProcessor.presetManager;
  const int presetCount = presetManager.getNumPresets();
  const int presetIndex = presetManager.getCurrentIndex();

  auto top = juce::Rectangle<int>(displayRect.getX() + 10,
                                  displayRect.getY() + 7,
                                  displayRect.getWidth() - 20, 15);

  auto led = top.removeFromLeft(5).withSizeKeepingCentre(4, 4);
  g.setColour(edited ? accent : screenInk.withAlpha(0.16f));
  g.fillRect(led);
  top.removeFromLeft(7);

  const int bankWidth = 78;
  auto bank = top.removeFromRight(bankWidth);
  auto caret = top.removeFromRight(8);

  if (nameEditor == nullptr) {
    juce::Path triangle;
    triangle.addTriangle((float)caret.getX() + 1.0f,
                         (float)caret.getY() + 5.0f,
                         (float)caret.getX() + 7.0f,
                         (float)caret.getY() + 5.0f,
                         (float)caret.getCentreX(),
                         (float)caret.getY() + 9.0f);
    g.setColour(screenInk.withAlpha(0.40f));
    g.fillPath(triangle);
  }

  if (nameEditor != nullptr) {
    LAF::drawTracked(g, "SAVE PRESET", LAF::mono(9.0f), screenInk, top,
                     juce::Justification::centredLeft, 1.4f);
    LAF::drawTracked(g, "ENTER SAVE  " + dot() + "  ESC",
                     LAF::mono(6.5f), screenInk.withAlpha(0.45f), bank,
                     juce::Justification::right, 0.8f);
  } else {
    g.setColour(screenInk);
    g.setFont(LAF::mono(11.5f));
    g.drawText(presetManager.getCurrentName(), top,
               juce::Justification::centredLeft, true);

    juce::String bankText = "CUSTOM";
    if (presetIndex >= 0 && presetCount > 0) {
      bankText = (presetManager.currentIsUserPreset() ? "USER " : "FACTORY ") +
                 juce::String(presetIndex + 1).paddedLeft('0', 2) + "/" +
                 juce::String(presetCount).paddedLeft('0', 2);
    }

    LAF::drawTracked(g, bankText, LAF::mono(7.0f),
                     screenInk.withAlpha(0.45f), bank,
                     juce::Justification::right, 1.0f);
  }

  g.setColour(screenInk.withAlpha(0.10f));
  g.fillRect(displayRect.getX() + 10, displayRect.getY() + 24,
             displayRect.getWidth() - 20, 1);

  if (nameEditor != nullptr)
    return;

  auto bottom = juce::Rectangle<int>(displayRect.getX() + 10,
                                     displayRect.getY() + 28,
                                     displayRect.getWidth() - 20, 18);
  auto valueArea = bottom.removeFromRight(84);

  juce::String label;
  juce::String value;

  const auto &midiLearn = audioProcessor.midiLearn;

  if (midiLearn.isLearningAny()) {
    label = "MIDI LEARN  " + dot() + "  " + learnLabel;
    value = "MOVE A CC";
  } else if (activeWave >= 0) {
    const auto &selector = waveSelectors[(size_t)activeWave];
    label = juce::String(activeWave == 0 ? "A" : "B") + "  " + dot() +
            "  OSCILLATOR  " + dot() + "  WAVE";
    value = selector->getSelectedLabel();

    if (const int cc = midiLearn.getControllerFor(activeWave == 0 ? "WAVE_A"
                                                                  : "WAVE_B");
        cc >= 0)
      label += "  " + dot() + "  CC " + juce::String(cc);
  } else if (activeControl >= 0) {
    label = controlLabel(activeControl);
    value = valueText(activeControl);

    if (const int cc =
            midiLearn.getControllerFor(parameterIdForControl(activeControl));
        cc >= 0)
      label += "  " + dot() + "  CC " + juce::String(cc);
  } else if (juce::Time::currentTimeMillis() < midiShownUntilMs) {
    // a controller message arrived: show it, mapped or not
    const auto activity = midiLearn.getActivity();
    label = "MIDI IN  " + dot() + "  CC " + juce::String(activity.controller);
    value = juce::String(activity.value);
  } else {
    label = juce::String(dusty::numVoices) + " VOICE  " + dot() +
            "  POLYPHONIC";
    value = "READY";
  }

  LAF::drawTracked(g, label, LAF::mono(8.0f), screenInk.withAlpha(0.62f),
                   bottom, juce::Justification::centredLeft, 1.1f);

  const bool showingControl = activeControl >= 0 || activeWave >= 0 ||
                              juce::Time::currentTimeMillis() < midiShownUntilMs;
  g.setColour(showingControl ? screenInk : screenInk.withAlpha(0.45f));
  g.setFont(LAF::mono(12.0f));
  g.drawText(value, valueArea, juce::Justification::centredRight, true);
}

void DustyEditorView::paintChannel(juce::Graphics &g,
                                                  int layer) {
  using namespace dusty;

  const auto ink = colour(palette::ink);
  const auto accent = colour(palette::accent);

  const int active = activeLayerIndex();
  const bool isActive = active == layer;
  const bool isDim = active >= 0 && active != layer;

  // the channel letter at the head of the row
  g.setColour(isActive ? accent : ink.withAlpha(isDim ? 0.38f : 0.70f));
  g.setFont(LAF::sans(18.0f, true));
  g.drawText(layer == 0 ? "A" : "B", channelHeaderRects[(size_t)layer],
             juce::Justification::centredLeft, false);

  // group captions: a tiny technical glyph, the name, then a hairline
  auto drawCaption = [&g, ink, isDim](juce::Rectangle<int> area,
                                      const juce::String &text,
                                      SectionIcon icon, int reserveRight = 0) {
    auto iconArea = area.removeFromLeft(13);
    drawSectionIcon(g, icon,
                    iconArea.withSizeKeepingCentre(10, 9).toFloat(),
                    ink.withAlpha(isDim ? 0.30f : 0.42f));

    auto textArea = area.removeFromLeft(66);
    LAF::drawTracked(g, text, LAF::sans(8.5f, true),
                     ink.withAlpha(isDim ? 0.34f : 0.50f), textArea,
                     juce::Justification::centredLeft, 2.0f);

    area.removeFromRight(reserveRight);

    g.setColour(ink.withAlpha(isDim ? 0.08f : 0.13f));
    g.fillRect(area.getX(), area.getCentreY(), area.getWidth(), 1);
  };

  drawCaption(pitchCaptionRects[(size_t)layer], "OSC", SectionIcon::pitch);
  drawCaption(envCaptionRects[(size_t)layer], "ENV", SectionIcon::envelope,
              envViewRects[(size_t)layer].getWidth() + 8);
  drawCaption(filterCaptionRects[(size_t)layer], "FILTER",
              SectionIcon::filter);
  drawCaption(textureCaptionRects[(size_t)layer], "TEXTURE",
              SectionIcon::texture);

  // the overtone stack's own caption and the hairline that separates its
  // master and tilt from the faders that set its shape
  {
    const auto sub = overtoneCaptionRects[(size_t)layer];
    const int textWidth = 9 * 7 + 8;

    LAF::drawTracked(g, "OVERTONES", LAF::sans(8.0f, true),
                     ink.withAlpha(isDim ? 0.26f : 0.42f),
                     sub.withWidth(textWidth),
                     juce::Justification::centredLeft, 2.0f);

    if (sub.getWidth() > textWidth) {
      g.setColour(ink.withAlpha(isDim ? 0.07f : 0.11f));
      g.fillRect(sub.getX() + textWidth, sub.getCentreY(),
                 sub.getWidth() - textWidth, 1);
    }

    g.setColour(ink.withAlpha(isDim ? 0.07f : 0.13f));
    g.fillRect(overtoneRuleRects[(size_t)layer]);
  }

  paintEnvelopeCurve(g, layer);

  for (int kind = 0; kind < knobsPerLayer; ++kind)
    paintKnobText(g, layer * knobsPerLayer + kind);
}

void DustyEditorView::paintEnvelopeCurve(juce::Graphics &g,
                                                        int layer) {
  using namespace dusty;

  const auto ink = colour(palette::ink);
  const auto accent = colour(palette::accent);
  const int active = activeLayerIndex();
  const bool isDim = active >= 0 && active != layer;
  const int first =
      layer * knobsPerLayer + (showsFilterEnvelope(layer) ? kFilterEnvFirst : 0);
  const bool editing = activeControl >= first && activeControl < first + 4;

  // the filter envelope is drawn in a wash of the accent colour
  const bool filterView = showsFilterEnvelope(layer);
  const auto tint = filterView ? accent : ink;

  const auto plate = envCurveRects[(size_t)layer].toFloat();
  g.setColour(tint.withAlpha(filterView ? 0.09f : 0.05f));
  g.fillRect(plate);

  const auto area = plate.reduced(4.0f, 6.0f);

  // each stage takes a share of the width that follows its slider; the
  // sustain stage has a fixed length
  auto share = [&](int kind) {
    return 0.12f + 0.88f * (float)knobs[(size_t)(first + kind)]
                               .valueToProportionOfLength(
                                   knobs[(size_t)(first + kind)].getValue());
  };

  const float attack = share(0);
  const float decay = share(1);
  const float release = share(3);
  const float hold = 0.5f;
  const float scale = area.getWidth() / (attack + decay + hold + release);
  const float sustainY =
      area.getBottom() - (float)knobs[(size_t)(first + 2)].getValue() *
                             area.getHeight();

  const float x1 = area.getX() + attack * scale;
  const float x2 = x1 + decay * scale;
  const float x3 = x2 + hold * scale;
  const float x4 = x3 + release * scale;

  // The envelope's stages are exponential (see AnalogEnvelope), so the
  // drawing follows the same two shape functions rather than drawing
  // straight lines. The decay's early stop at the sustain level is not
  // modelled here: this is the character of the curve, not a simulation.
  juce::Path line;
  line.startNewSubPath(area.getX(), area.getBottom());

  const int stepsPerStage = 16;

  auto addStage = [&](float fromX, float toX, float fromY, float toY,
                      bool rising) {
    for (int step = 1; step <= stepsPerStage; ++step) {
      const float position = (float)step / (float)stepsPerStage;
      const float shape = rising ? AnalogEnvelope::attackShape(position)
                                 : 1.0f - AnalogEnvelope::fallShape(position);

      line.lineTo(fromX + (toX - fromX) * position,
                  fromY + (toY - fromY) * juce::jlimit(0.0f, 1.0f, shape));
    }
  };

  addStage(area.getX(), x1, area.getBottom(), area.getY(), true);
  addStage(x1, x2, area.getY(), sustainY, false);
  line.lineTo(x3, sustainY);
  addStage(x3, x4, sustainY, area.getBottom(), false);

  juce::Path fill(line);
  fill.closeSubPath();
  g.setColour(tint.withAlpha(isDim ? 0.04f : filterView ? 0.12f : 0.07f));
  g.fillPath(fill);

  g.setColour(editing ? accent
                      : tint.withAlpha(isDim ? 0.40f : filterView ? 0.85f : 0.75f));
  g.strokePath(line, juce::PathStrokeType(1.2f, juce::PathStrokeType::curved,
                                          juce::PathStrokeType::rounded));
}

void DustyEditorView::paintGlobalBar(juce::Graphics &g) {
  using namespace dusty;

  const auto ink = colour(palette::ink);

  auto drawName = [&](const juce::String &text, juce::Rectangle<int> area) {
    LAF::drawTracked(g, text, LAF::sans(9.0f), ink.withAlpha(0.62f), area,
                     juce::Justification::centred, 1.6f);
  };

  drawGroupCaption(g, groupCaptionRects[0], "VOICE");
  drawName("VOICES", modeNameRects[0]);
  drawName("OSC SYNC", modeNameRects[1]);
}

void DustyEditorView::paintKnobText(juce::Graphics &g,
                                                   int index) {
  using namespace dusty;

  const auto ink = colour(palette::ink);
  const int active = activeLayerIndex();
  const int layer = index / knobsPerLayer;
  const bool isDim = active >= 0 && layer != active;
  const bool isActive = index == activeControl;

  // the envelope sliders are too narrow for a name, so they carry A D S R
  if (!isShown(index))
    return;

  const int kind = index % knobsPerLayer;
  const bool isStage = envelopeStage(kind) >= 0;
  const auto name = isStage ? knobNames[(size_t)kind].substring(0, 1)
                            : knobNames[(size_t)kind];

  LAF::drawTracked(g, name, LAF::sans(9.0f),
                   isActive ? colour(palette::accent)
                            : ink.withAlpha(isDim ? 0.42f : 0.62f),
                   nameRects[(size_t)index], juce::Justification::centred,
                   isStage ? 0.0f : 1.6f);

  if (valueRects[(size_t)index].isEmpty())
    return;

  g.setColour(isActive ? colour(palette::accent)
                       : ink.withAlpha(isDim ? 0.52f : 0.80f));
  g.setFont(LAF::mono(11.0f));
  g.drawText(valueText(index), valueRects[(size_t)index],
             juce::Justification::centred, false);
}

void DustyEditorView::paintMix(juce::Graphics &g) {
  using namespace dusty;

  const auto ink = colour(palette::ink);

  drawGroupCaption(g, groupCaptionRects[1], "MIX");

  g.setColour(ink.withAlpha(0.55f));
  g.setFont(LAF::sans(9.0f, true));
  g.drawText("A", mixARect, juce::Justification::centred, false);
  g.drawText("B", mixBRect, juce::Justification::centred, false);

  g.setColour(activeControl == mixIndex ? colour(palette::accent)
                                        : ink.withAlpha(0.80f));
  g.setFont(LAF::mono(11.0f));
  g.drawText(valueText(mixIndex), mixValueRect,
             juce::Justification::centred, false);
}

void DustyEditorView::paintModulation(juce::Graphics &g) {
  using namespace dusty;

  const auto ink = colour(palette::ink);
  const auto accent = colour(palette::accent);

  drawGroupCaption(g, groupCaptionRects[2], "A/B LFO + TIDE");
  drawGroupCaption(g, groupCaptionRects[3], "VELOCITY");
  drawGroupCaption(g, groupCaptionRects[4], "OUTPUT");
  drawGroupCaption(g, groupCaptionRects[5], "TAPE MEMORY");
  drawGroupCaption(g, groupCaptionRects[6], "WANDER");
  drawGroupCaption(g, groupCaptionRects[7], "MOVES");
  drawGroupCaption(g, groupCaptionRects[8], "FERMENT");

  LAF::drawTracked(g, "FREEZE", LAF::sans(9.0f), ink.withAlpha(0.62f),
                   freezeNameRect, juce::Justification::centred, 1.6f);

  for (int i = 0; i < numModKnobs; ++i) {
    const int index = modDepthIndex + i;

    if (!modKnobs[(size_t)i].isVisible())
      continue;

    LAF::drawTracked(g, modNames[i], LAF::sans(8.5f),
                     index == activeControl ? accent : ink.withAlpha(0.62f),
                     modNameRects[(size_t)i], juce::Justification::centred,
                     1.0f);

    g.setColour(index == activeControl ? accent : ink.withAlpha(0.80f));
    g.setFont(LAF::mono(10.5f));
    g.drawText(valueText(index), modValueRects[(size_t)i],
               juce::Justification::centred, false);
  }
}

void DustyEditorView::paintFooter(juce::Graphics &g) {
  using namespace dusty;

  const auto ink = colour(palette::ink);
  const auto accent = colour(palette::accent);

  // The signal path sits at the right. The stages the pointer's control acts
  // on light up, so the layout and the path can be read together.
  struct Token {
    juce::String text;
    int stage; // 0 for the arrows and plus signs
  };

  const auto arrow = juce::String::charToString(0x2192);
  const juce::String arrowText = "  " + arrow + "  ";
  const Token flow[] = {
      {"OSC", flowOsc},       {"  +  ", 0},           {"TEXTURE", flowTexture},
      {arrowText, 0}, {"FILTER", flowFilter}, {arrowText, 0},
      {"AMP", flowAmp},       {arrowText, 0}, {"PAN", flowPan},
      {"  +  ", 0},           {"A/B MIX", flowMix},   {arrowText, 0},
      {"FERMENT", flowFerment}, {arrowText, 0},
      {"DRIVE", flowDrive},   {arrowText, 0}, {"TAPE", flowTape},
      {arrowText, 0},         {"MASTER", flowMaster}};

  const auto flowFont = LAF::sans(7.5f);
  constexpr float tracking = 1.1f;
  const int lit = flowStagesFor(hintId);

  float flowWidth = 0.0f;

  for (const auto &token : flow)
    flowWidth += LAF::trackedWidth(token.text, flowFont, tracking) + tracking;

  float x = (float)footerRect.getRight() - flowWidth;
  const float flowStart = x;

  for (const auto &token : flow) {
    const float width = LAF::trackedWidth(token.text, flowFont, tracking);
    const bool highlighted = token.stage != 0 && (lit & token.stage) != 0;

    LAF::drawTracked(g, token.text, flowFont,
                     highlighted ? accent : ink.withAlpha(0.42f),
                     {(int)x, footerRect.getY(), (int)width + 2,
                      footerRect.getHeight()},
                     juce::Justification::centredLeft, tracking);
    x += width + tracking;
  }

  auto left = footerRect.withRight((int)flowStart - 24);

  // while the pointer is over a control, the footer explains it
  if (hintId.isNotEmpty()) {
    g.setColour(accent);
    g.fillRect(left.removeFromLeft(4).withSizeKeepingCentre(4, 4));
    left.removeFromLeft(10);

    g.setColour(ink.withAlpha(0.80f));
    g.setFont(LAF::sans(10.0f));
    g.drawFittedText(hintFor(hintId), left.expanded(0, 4),
                     juce::Justification::centredLeft, 2, 0.9f);
    return;
  }

  LAF::drawTracked(g, "CREATED BY JAN VAN DER WEEL WITH KIRO", LAF::sans(7.5f),
                   ink.withAlpha(0.42f), left, juce::Justification::centredLeft,
                   1.4f);
}

//==============================================================================
void DustyEditorView::timerCallback() {
  const auto now = juce::Time::currentTimeMillis();

  if ((activeControl >= 0 || activeWave >= 0) && now >= activeUntilMs) {
    activeControl = -1;
    activeWave = -1;
    activeUntilMs = 0;
    updateChannelEmphasis();
    repaint(displayRect);
  }

  const int midiActivity = audioProcessor.midiLearn.getActivity().count;

  if (midiActivity != lastMidiActivity) {
    lastMidiActivity = midiActivity;
    midiShownUntilMs = now + 1500;
    repaint(displayRect);
  } else if (midiShownUntilMs != 0 && now >= midiShownUntilMs) {
    midiShownUntilMs = 0;
    repaint(displayRect);
  }

  const int midiVersion = audioProcessor.midiLearn.getVersion();

  if (midiVersion != lastMidiVersion) {
    lastMidiVersion = midiVersion;

    // a controller arrived while a parameter was armed: show the new mapping
    if ((learnControl >= 0 || learnWave >= 0) &&
        !audioProcessor.midiLearn.isLearningAny()) {
      if (learnWave >= 0)
        setActiveWave(learnWave);
      else
        setActiveControl(learnControl);

      learnControl = learnWave = -1;
    }

    repaint(displayRect);
  }

  updateModulationDisplay();

  if (++editedTickCounter >= 8) {
    editedTickCounter = 0;
    updateEditedState();
  }
}

void DustyEditorView::refreshPresetDisplay() {
  if (!juce::MessageManager::existsAndIsCurrentThread()) {
    juce::Component::SafePointer<DustyEditorView> safeThis(
        this);
    juce::MessageManager::callAsync([safeThis] {
      if (safeThis != nullptr)
        safeThis->refreshPresetDisplay();
    });
    return;
  }

  dismissNameEditor();
  activeControl = -1;
  activeWave = -1;
  activeUntilMs = 0;
  capturePresetBaseline();
  updateChannelEmphasis();

  for (int layer = 0; layer < numLayers; ++layer)
    updateOvertoneEmphasis(layer);

  repaint();
}

void DustyEditorView::setActiveControl(int index) {
  activeUntilMs = juce::Time::currentTimeMillis() + 1800;

  if (index == activeControl && activeWave < 0)
    return;

  activeControl = index;
  activeWave = -1;
  updateChannelEmphasis();
  repaint(displayRect);
}

void DustyEditorView::setActiveWave(int layer) {
  activeUntilMs = juce::Time::currentTimeMillis() + 1800;

  if (layer == activeWave && activeControl < 0)
    return;

  activeControl = -1;
  activeWave = layer;
  updateChannelEmphasis();
  repaint(displayRect);
}

int DustyEditorView::activeLayerIndex() const {
  if (activeControl >= 0 && activeControl < numKnobs)
    return activeControl / knobsPerLayer;
  if (activeWave >= 0)
    return activeWave;
  return -1;
}

bool DustyEditorView::showsFilterEnvelope(int layer) const {
  const auto *selector = envViewSelectors[(size_t)layer].get();
  return selector != nullptr && selector->getSelectedIndex() == 1;
}

bool DustyEditorView::isShown(int knobIndex) const {
  const int kind = knobIndex % knobsPerLayer;

  return envelopeStage(kind) < 0 ||
         isFilterEnvKind(kind) ==
             showsFilterEnvelope(knobIndex / knobsPerLayer);
}

void DustyEditorView::updateOvertoneEmphasis(int layer) {
  // AMOUNT is the stack's master: at zero the faders shape something nobody
  // hears, so they fade. The same 0.45 the MOVES switches use when WANDER is
  // at zero, and setAlpha rather than dimmedProperty, which already means
  // "this is the layer you are not working on".
  const float alpha =
      knobs[(size_t)(layer * knobsPerLayer + 6)].getValue() > 0.0 ? 1.0f
                                                                  : 0.45f;

  for (int partial = 0; partial < OvertoneGenerator::numPartials; ++partial)
    knobs[(size_t)(layer * knobsPerLayer + kPartialKind(partial))]
        .setAlpha(alpha);
}

void DustyEditorView::updateMixMode() {
  // In FM, layer B is a sine carrier whatever its waveform selector says, so
  // the selector fades to show the choice has been taken out of its hands.
  const bool forced =
      mixModeSelector->getSelectedIndex() == dusty::mixModeFm;

  waveSelectors[1]->setDimmed(forced);
}

void DustyEditorView::updateEnvelopeView(int layer) {
  for (int kind = 0; kind < knobsPerLayer; ++kind) {
    const int index = layer * knobsPerLayer + kind;
    knobs[(size_t)index].setVisible(isShown(index));
  }

  updateEnvelopeMarker(layer);
  repaint(panelRects[(size_t)layer]);
}

void DustyEditorView::updateEnvelopeMarker(int layer) {
  auto *selector = envViewSelectors[(size_t)layer].get();

  if (selector == nullptr)
    return;

  // flag the filter side when its envelope is not simply the amp envelope
  const int first = layer * knobsPerLayer;
  bool differs = false;

  for (int stage = 0; stage < 4; ++stage)
    differs |= std::abs(knobs[(size_t)(first + stage)].getValue() -
                        knobs[(size_t)(first + kFilterEnvFirst + stage)]
                            .getValue()) > 1.0e-4;

  selector->setMarkedIndex(differs ? 1 : -1);
}

void DustyEditorView::updateChannelEmphasis() {
  const int active = activeLayerIndex();

  for (int layer = 0; layer < numLayers; ++layer) {
    const bool dim = active >= 0 && active != layer;

    for (int kind = 0; kind < knobsPerLayer; ++kind) {
      const int index = layer * knobsPerLayer + kind;
      auto &slider = knobs[(size_t)index];

      slider.getProperties().set(dusty::dimmedProperty, dim);
      slider.getProperties().set(dusty::activeProperty,
                                 index == activeControl);
      slider.repaint();
    }

    if (auto *wave = waveSelectors[(size_t)layer].get())
      wave->setAlpha(dim ? 0.75f : 1.0f);

    if (auto *type = filterTypeSelectors[(size_t)layer].get())
      type->setAlpha(dim ? 0.75f : 1.0f);

    repaint(panelRects[(size_t)layer]);
  }

  mixSlider.getProperties().set(dusty::activeProperty,
                                activeControl == mixIndex);
  mixSlider.repaint();

  for (int i = 0; i < numModKnobs; ++i) {
    const bool isActive = activeControl == modDepthIndex + i;

    modKnobs[(size_t)i].getProperties().set(dusty::activeProperty, isActive);
    modKnobs[(size_t)i].repaint();
    repaint(modValueRects[(size_t)i]);
  }

  repaint(mixValueRect);
}

void DustyEditorView::capturePresetBaseline() {
  presetBaseline.clear();

  for (auto *parameter : audioProcessor.getParameters())
    presetBaseline.push_back(parameter->getValue());

  edited = false;
}

void DustyEditorView::updateEditedState() {
  const auto &parameters = audioProcessor.getParameters();
  bool differs = false;

  if ((int)presetBaseline.size() == parameters.size()) {
    for (int i = 0; i < parameters.size(); ++i) {
      if (std::abs(parameters[i]->getValue() -
                   presetBaseline[(size_t)i]) > 0.0005f) {
        differs = true;
        break;
      }
    }
  }

  if (differs != edited) {
    edited = differs;
    repaint(displayRect);
  }
}

void DustyEditorView::updateRateMode() {
  const int mode = rateModeSelector->getSelectedIndex();

  modKnobs[ModKnob::rateDivision].setVisible(mode == dusty::rateBeat);
  modKnobs[ModKnob::rateFeel].setVisible(mode == dusty::rateBeat);
  modKnobs[ModKnob::rateCycles].setVisible(mode == dusty::rateRatio);
  modKnobs[ModKnob::rateBars].setVisible(mode == dusty::rateRatio);
  modKnobs[ModKnob::rateHz].setVisible(mode == dusty::rateTime);

  repaint(modNameRects[ModKnob::rateDivision].getUnion(
      modValueRects[ModKnob::rateFeel]));
}

void DustyEditorView::updateModulationDisplay() {
  using namespace dusty;

  const float centre = (float)mixSlider.getValue();
  const float depth = (float)modKnobs[ModKnob::depth].getValue();
  const float randomness = (float)modKnobs[ModKnob::random].getValue();
  const float live = audioProcessor.getLiveMix();
  const bool hasSwing = depth > 0.0001f;

  // RANDOM can push the depth past its nominal setting, so show the widest
  // range the sway can reach rather than letting the live tick escape it.
  const float shownDepth =
      juce::jlimit(0.0f, 1.0f,
                   depth * (1.0f + randomDepthSwing * randomness));

  auto &properties = mixSlider.getProperties();

  const double newMin =
      hasSwing ? (double)juce::jlimit(0.0f, 1.0f, centre - shownDepth) : -1.0;
  const double newMax =
      hasSwing ? (double)juce::jlimit(0.0f, 1.0f, centre + shownDepth) : -1.0;
  const double newPosition =
      hasSwing ? (double)juce::jlimit(0.0f, 1.0f, live) : -1.0;

  const double oldMin =
      (double)properties.getWithDefault(modMinProperty, -1.0);
  const double oldMax =
      (double)properties.getWithDefault(modMaxProperty, -1.0);
  const double oldPosition =
      (double)properties.getWithDefault(modPositionProperty, -1.0);

  const bool changed =
      std::abs(oldMin - newMin) > 0.0005 ||
      std::abs(oldMax - newMax) > 0.0005 ||
      std::abs(oldPosition - newPosition) > 0.0005;

  if (!changed)
    return;

  properties.set(modMinProperty, newMin);
  properties.set(modMaxProperty, newMax);
  properties.set(modPositionProperty, newPosition);

  repaint(mixSliderRect);
}

void DustyEditorView::updateWanderSwitches() {
  // the switches do nothing while the wander is at zero, so they fade
  const float alpha =
      modKnobs[(size_t)ModKnob::wander].getValue() > 0.0 ? 1.0f : 0.45f;

  for (auto &button : wanderButtons)
    button.setAlpha(alpha);
}

juce::String DustyEditorView::valueText(int index) const {
  if (index == mixIndex)
    return formatPercent(mixSlider.getValue());

  if (index >= modDepthIndex) {
    const int i = index - modDepthIndex;
    return formatMod(i, modKnobs[(size_t)i].getValue());
  }

  return formatKnobValue(index % knobsPerLayer,
                         knobs[(size_t)index].getValue());
}

juce::String DustyEditorView::controlLabel(int index) const {
  if (index == mixIndex)
    return "MIX  " + dot() + "  A " +
           juce::String::charToString(0x2194) + " B";

  if (index == modDepthIndex)
    return "MIX  " + dot() + "  DEPTH";

  if (index == modDepthIndex + ModKnob::rateDivision)
    return "RATE  " + dot() + "  DIVISION";

  if (index == modDepthIndex + ModKnob::rateFeel)
    return "RATE  " + dot() + "  FEEL";

  if (index == modDepthIndex + ModKnob::rateCycles)
    return "RATE  " + dot() + "  CYCLES";

  if (index == modDepthIndex + ModKnob::rateBars)
    return "RATE  " + dot() + "  BARS";

  if (index == modDepthIndex + ModKnob::rateHz)
    return "RATE  " + dot() + "  HERTZ";

  if (index == modDepthIndex + ModKnob::random)
    return "MIX  " + dot() + "  RANDOM";

  if (index == modDepthIndex + ModKnob::tide)
    return "MOTION  " + dot() + "  TIDE";

  if (index == modDepthIndex + ModKnob::velocityAmp)
    return "PERFORMANCE  " + dot() + "  VELOCITY AMP";

  if (index == modDepthIndex + ModKnob::velocityFilter)
    return "PERFORMANCE  " + dot() + "  VELOCITY FILTER";

  if (index == modDepthIndex + ModKnob::glide)
    return "PERFORMANCE  " + dot() + "  GLIDE";

  if (index == modDepthIndex + ModKnob::drive)
    return "OUTPUT  " + dot() + "  DRIVE";

  if (index == modDepthIndex + ModKnob::master)
    return "OUTPUT  " + dot() + "  MASTER  " + dot() + "  AFTER THE TAPE";

  if (index == modDepthIndex + ModKnob::bendRange)
    return "PERFORMANCE  " + dot() + "  BEND RANGE";

  if (index == modDepthIndex + ModKnob::sway)
    return "MOTION  " + dot() + "  SWAY  " + dot() + "  STEREO";

  if (index == modDepthIndex + ModKnob::tidePitch)
    return "MOTION  " + dot() + "  TIDE PITCH  " + dot() + "  B";

  if (index == modDepthIndex + ModKnob::shape)
    return "MIX  " + dot() + "  SHAPE";

  if (index == modDepthIndex + ModKnob::spread)
    return "MIX  " + dot() + "  SPREAD  " + dot() + "  VOICE PHASE";

  if (index == modDepthIndex + ModKnob::ferment)
    return "FERMENT  " + dot() + "  AMOUNT";

  if (index == modDepthIndex + ModKnob::fermentTime)
    return "FERMENT  " + dot() + "  TIME";

  if (index == modDepthIndex + ModKnob::wander)
    return "WANDER  " + dot() + "  AMOUNT";

  if (index == modDepthIndex + ModKnob::wanderTime)
    return "WANDER  " + dot() + "  TIME";

  if (index == modDepthIndex + ModKnob::tapeLoop)
    return "TAPE  " + dot() + "  LOOP LENGTH";

  if (index == modDepthIndex + ModKnob::tapeAge)
    return "TAPE  " + dot() + "  AGE";

  if (index == modDepthIndex + ModKnob::tapeWobble)
    return "TAPE  " + dot() + "  WOBBLE";

  if (index == modDepthIndex + ModKnob::tapeMix)
    return "TAPE  " + dot() + "  MIX";

  const int layer = index / knobsPerLayer;
  const int kind = index % knobsPerLayer;

  juce::String group;
  juce::String name = knobNames[(size_t)kind];

  if (kind == 15)
    group = "OUTPUT";
  else if (kind == kThickKind || kind == kSubKind)
    group = "TEXTURE";
  else if (isPartialKind(kind))
    group = "OVERTONES";
  else if (kind < 4)
    group = "ENVELOPE";
  else if (isFilterEnvKind(kind))
    group = "FILTER ENV";
  else if (kind < 6 || kind >= 13)
    group = "FILTER";
  else if (kind >= 11)
    group = "PITCH";
  else
    group = "TEXTURE";

  if (kind == 13)
    name = "ENV AMOUNT";
  else if (kind == 14)
    name = "KEY TRACK";

  if (kind == 10)
    name = "NOISE";

  return juce::String(layer == 0 ? "A" : "B") + "  " + dot() + "  " + group +
         "  " + dot() + "  " + name;
}

//==============================================================================
void DustyEditorView::mouseDown(const juce::MouseEvent &event) {
  // clicks on the controls reach the view too, in their own coordinates
  if (event.originalComponent != this || nameEditor != nullptr)
    return;

  if (displayRect.contains(event.getPosition()))
    showPresetMenu();
}

void DustyEditorView::mouseMove(const juce::MouseEvent &event) {
  // over a control: show its hint
  if (event.originalComponent != this) {
    setHint(hintIdForComponent(event.originalComponent));
    return;
  }

  const bool overDisplay = displayRect.contains(event.getPosition());

  setMouseCursor(overDisplay ? juce::MouseCursor::PointingHandCursor
                             : juce::MouseCursor::NormalCursor);
  setHint(overDisplay ? juce::String("PRESET_DISPLAY") : juce::String());
}

void DustyEditorView::mouseExit(const juce::MouseEvent &event) {
  if (event.originalComponent == this)
    setMouseCursor(juce::MouseCursor::NormalCursor);

  setHint({});
}

void DustyEditorView::registerHint(const juce::Component &component,
                                   const juce::String &parameterId) {
  hintTargets.emplace_back(&component, parameterId);
}

juce::String
DustyEditorView::hintIdForComponent(const juce::Component *component) const {
  // a control may be a child of the registered one
  for (; component != nullptr && component != this;
       component = component->getParentComponent())
    for (const auto &[target, id] : hintTargets)
      if (target == component)
        return id;

  return {};
}

void DustyEditorView::setHint(const juce::String &parameterId) {
  if (parameterId == hintId)
    return;

  hintId = parameterId;
  repaint(footerRect.expanded(0, 8));
}

juce::String DustyEditorView::parameterIdForControl(
    int index) const {
  if (index >= 0 && index < numKnobs)
    return paramIds[index / knobsPerLayer][index % knobsPerLayer];

  if (index == mixIndex)
    return "MIX";

  return modParamIds[index - modDepthIndex];
}

void DustyEditorView::showMidiMenu(
    int controlIndex, int waveLayer, const juce::String &explicitId) {
  const juce::String id =
      explicitId.isNotEmpty()
          ? explicitId
          : waveLayer >= 0
                ? juce::String(waveLayer == 0 ? "WAVE_A" : "WAVE_B")
                : parameterIdForControl(controlIndex);

  auto *parameter = audioProcessor.apvts.getParameter(id);
  jassert(parameter != nullptr);

  if (parameter == nullptr)
    return;

  auto &midiLearn = audioProcessor.midiLearn;
  const bool learning = midiLearn.isLearning(id);
  const int controller = midiLearn.getControllerFor(id);

  juce::PopupMenu menu;
  menu.setLookAndFeel(&menuLookAndFeel());
  menu.addSectionHeader(parameter->getName(32).toUpperCase());
  menu.addItem(1, learning ? "CANCEL MIDI LEARN" : "MIDI LEARN");

  if (controller >= 0)
    menu.addItem(2, "CLEAR CC " + juce::String(controller));

  menu.addSeparator();
  menu.addItem(3, "CLEAR ALL MIDI MAPPINGS");

  juce::Component::SafePointer<DustyEditorView> safeThis(this);
  const auto label = parameter->getName(32).toUpperCase();

  menu.showMenuAsync(
      juce::PopupMenu::Options().withStandardItemHeight(24).withMinimumWidth(
          190),
      [safeThis, id, label, learning, controlIndex, waveLayer](int result) {
        if (safeThis == nullptr)
          return;

        auto &learner = safeThis->audioProcessor.midiLearn;

        if (result == 1) {
          if (learning) {
            learner.cancelLearning();
            safeThis->learnControl = safeThis->learnWave = -1;
          } else {
            safeThis->learnLabel = label;
            safeThis->learnControl = controlIndex;
            safeThis->learnWave = waveLayer;
            learner.startLearning(id);
          }
        } else if (result == 2) {
          learner.clear(id);
        } else if (result == 3) {
          learner.clearAll();
        }
      });
}

void DustyEditorView::showPresetMenu() {
  const auto &presetManager = audioProcessor.presetManager;
  const int count = presetManager.getNumPresets();

  if (count <= 0)
    return;

  using namespace dusty;

  juce::PopupMenu menu;
  menu.setLookAndFeel(&menuLookAndFeel());

  const int factoryCount =
      juce::jmin(presetManager.getNumFactoryPresets(), count);

  // factory presets come in groups; a group's first preset adds its header
  juce::String previousGroup;

  for (int i = 0; i < factoryCount; ++i) {
    const auto group = presetManager.getGroup(i);

    if (group.isNotEmpty() && group != previousGroup) {
      if (i > 0)
        menu.addSeparator();

      menu.addSectionHeader(group);
    }

    previousGroup = group;
    menu.addItem(i + 1, presetManager.getName(i), true,
                 i == presetManager.getCurrentIndex());
  }

  if (count > factoryCount) {
    menu.addSeparator();
    menu.addSectionHeader("USER");

    for (int i = factoryCount; i < count; ++i)
      menu.addItem(i + 1, presetManager.getName(i), true,
                   i == presetManager.getCurrentIndex());
  }

  juce::Component::SafePointer<DustyEditorView> safeThis(this);

  menu.showMenuAsync(
      juce::PopupMenu::Options()
          .withTargetComponent(this)
          .withTargetScreenArea(localAreaToGlobal(displayRect))
          .withMinimumWidth(displayRect.getWidth())
          .withStandardItemHeight(24),
      [safeThis](int result) {
        if (safeThis == nullptr)
          return;

        safeThis->setMouseCursor(juce::MouseCursor::NormalCursor);

        if (result > 0)
          safeThis->audioProcessor.presetManager.selectPreset(result - 1);
      });
}

void DustyEditorView::beginPresetSave() {
  if (nameEditor != nullptr) {
    nameEditor->grabKeyboardFocus();
    return;
  }

  using namespace dusty;

  const auto screen = colour(palette::screen);
  const auto screenInk = colour(palette::screenInk);
  const auto accent = colour(palette::accent);

  nameEditor = std::make_unique<juce::TextEditor>();
  nameEditor->setBounds(displayRect.getX() + 9, displayRect.getY() + 26,
                        displayRect.getWidth() - 18, 20);
  nameEditor->setFont(LAF::mono(11.0f));
  nameEditor->setJustification(juce::Justification::centredLeft);
  nameEditor->setIndents(3, 0);
  nameEditor->setInputRestrictions(28);
  nameEditor->setText(audioProcessor.presetManager.suggestUserName(), false);
  nameEditor->setColour(juce::TextEditor::backgroundColourId, screen);
  nameEditor->setColour(juce::TextEditor::textColourId, screenInk);
  nameEditor->setColour(juce::TextEditor::highlightColourId,
                        accent.withAlpha(0.35f));
  nameEditor->setColour(juce::TextEditor::highlightedTextColourId, screenInk);
  nameEditor->setColour(juce::TextEditor::outlineColourId,
                        screenInk.withAlpha(0.20f));
  nameEditor->setColour(juce::TextEditor::focusedOutlineColourId,
                        accent.withAlpha(0.80f));
  nameEditor->setColour(juce::CaretComponent::caretColourId, accent);
  nameEditor->setColour(juce::TextEditor::shadowColourId,
                        juce::Colours::transparentBlack);

  juce::Component::SafePointer<DustyEditorView> safeThis(this);

  nameEditor->onReturnKey = [safeThis] {
    juce::MessageManager::callAsync([safeThis] {
      if (safeThis != nullptr)
        safeThis->commitPresetSave();
    });
  };
  nameEditor->onEscapeKey = [safeThis] {
    juce::MessageManager::callAsync([safeThis] {
      if (safeThis != nullptr)
        safeThis->cancelPresetSave();
    });
  };
  nameEditor->onFocusLost = [safeThis] {
    juce::MessageManager::callAsync([safeThis] {
      if (safeThis != nullptr)
        safeThis->cancelPresetSave();
    });
  };

  addAndMakeVisible(*nameEditor);
  nameEditor->toFront(true);
  nameEditor->grabKeyboardFocus();
  nameEditor->selectAll();
  repaint(displayRect);
}

void DustyEditorView::commitPresetSave() {
  if (nameEditor == nullptr)
    return;

  const juce::String name = nameEditor->getText().trim();
  dismissNameEditor();

  if (name.isNotEmpty())
    audioProcessor.presetManager.saveUserPreset(name);

  repaint(displayRect);
}

void DustyEditorView::cancelPresetSave() {
  dismissNameEditor();
  repaint(displayRect);
}

void DustyEditorView::dismissNameEditor() {
  if (nameEditor == nullptr)
    return;

  auto editor = std::move(nameEditor);
  editor->onReturnKey = nullptr;
  editor->onEscapeKey = nullptr;
  editor->onFocusLost = nullptr;
}

//==============================================================================
DustySynthAudioProcessorEditor::DustySynthAudioProcessorEditor(
    DustySynthAudioProcessor &p)
    : AudioProcessorEditor(&p), audioProcessor(p), view(p) {
  // Read the remembered width first: setting the size limits below resizes
  // the window, and resized() would overwrite it with the smallest size.
  const int savedWidth = juce::jlimit(
      designWidth * 3 / 4, designWidth * 2,
      (int)audioProcessor.apvts.state.getProperty("editorWidth", designWidth));

  addAndMakeVisible(view);

  // from three quarters of the design size up to double it, always in the
  // proportions of the design
  setResizable(true, true);
  setResizeLimits(designWidth * 3 / 4, designHeight * 3 / 4, designWidth * 2,
                  designHeight * 2);
  getConstrainer()->setFixedAspectRatio((double)designWidth /
                                        (double)designHeight);

  setSize(savedWidth, juce::roundToInt((double)savedWidth * designHeight /
                                       designWidth));
}

void DustySynthAudioProcessorEditor::resized() {
  view.setBounds(0, 0, designWidth, designHeight);
  view.setTransform(
      juce::AffineTransform::scale((float)getWidth() / (float)designWidth));

  if (getWidth() > 0)
    audioProcessor.apvts.state.setProperty("editorWidth", getWidth(), nullptr);
}
