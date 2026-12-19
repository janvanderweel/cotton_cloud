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
constexpr int kKnobsPerLayer = 16;

using LAF = dusty::LookAndFeel;

const char *const paramIds[kNumLayers][kKnobsPerLayer] = {
    {"ATTACK", "DECAY", "SUSTAIN", "RELEASE", "CUTOFF", "RESONANCE",
     "OVERTONE", "OVERTONE_BRIGHT", "OVERTONE_BALANCE", "OVERTONE_COUNT",
     "NOISE", "TUNE", "FINE", "FILTER_ENV", "KEY_TRACK", "PAN"},
    {"ATTACK_B", "DECAY_B", "SUSTAIN_B", "RELEASE_B", "CUTOFF_B",
     "RESONANCE_B", "OVERTONE_B", "OVERTONE_BRIGHT_B", "OVERTONE_BALANCE_B",
     "OVERTONE_COUNT_B", "NOISE_B", "TUNE_B", "FINE_B", "FILTER_ENV_B",
     "KEY_TRACK_B", "PAN_B"}};

const juce::String knobNames[kKnobsPerLayer] = {
    "ATTACK",  "DECAY",  "SUSTAIN", "RELEASE", "CUTOFF", "RESONANCE",
    "AMOUNT",  "BRIGHT", "BALANCE", "COUNT",   "NOISE",
    "TUNE",    "FINE",   "ENV",     "KEY",    "PAN"};

const char *const modParamIds[11] = {"MIX_DEPTH", "MIX_RATE", "MIX_RANDOM",
                                    "TIDE",      "VEL_AMP",  "VEL_FILTER",
                                    "GLIDE",     "DRIVE",    "TIDE_PITCH",
                                    "MIX_SHAPE", "MIX_SPREAD"};

const juce::String modNames[11] = {"DEPTH",   "RATE",     "RND",   "TIDE",
                                  "VEL AMP", "VEL FILT", "GLIDE", "DRIVE",
                                  "PITCH", "SHAPE", "SPREAD"};

const double modDefaults[11] = {0.0, (double)dusty::defaultMixRateIndex, 0.0,
                               0.0, 1.0, 0.25, 0.0, 0.0, 0.0, 0.0, 0.0};

const double defaultValues[kKnobsPerLayer] = {0.1, 0.1, 1.0, 0.4, 2000.0,
                                              0.1, 0.0, 0.5, 0.5, 6.0,
                                              0.0, 0.0, 0.0, 0.0, 0.0, 0.0};

juce::String formatPercent(double value) {
  return juce::String(juce::roundToInt(value * 100.0)) + " %";
}

juce::String formatRate(double value) {
  const auto &labels = dusty::mixRateLabels();
  const int index =
      juce::jlimit(0, labels.size() - 1, juce::roundToInt(value));
  return labels[index];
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
  if (i == 1)
    return formatRate(value);
  if (i == 6)
    return formatGlide(value);
  if (i == 8)
    return (value > 0.05 ? "+" : "") + juce::String(value, 1) + " ST";
  if (i == 9)
    return (value > 0.005 ? "+" : "") +
           juce::String(juce::roundToInt(value * 100.0)) + " %";
  return formatPercent(value);
}

juce::String formatKnobValue(int kind, double value) {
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
    return formatPercent(value);

  case 4: // cutoff
    if (value >= 1000.0)
      return juce::String(value / 1000.0, 2) + " kHz";
    return juce::String(juce::roundToInt(value)) + " Hz";

  case 8: { // odd/even balance
    const double offset = value - 0.5;

    if (std::abs(offset) < 0.02)
      return "BALANCED";

    const int percent = juce::roundToInt(std::abs(offset) * 200.0);
    return juce::String(offset < 0.0 ? "EVEN " : "ODD ") +
           juce::String(percent) + " %";
  }

  case 9: // overtone count
    return juce::String(juce::roundToInt(value));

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
DustySynthAudioProcessorEditor::DustySynthAudioProcessorEditor(
    DustySynthAudioProcessor &p)
    : AudioProcessorEditor(&p), audioProcessor(p) {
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
      if (kind == 0 || kind == 1 || kind == 3)
        applyVisualSkew(slider, 0.35);
      else if (kind == 4)
        applyVisualSkew(slider, 0.30);

      const bool bipolar = kind == 8 || kind == 11 || kind == 12 ||
                           kind == 13 || kind == 15;

      // fine tune needs single cents, so its detent is much narrower
      if (bipolar)
        slider.setCentreDetent(true, kind == 12 ? 0.002 : 0.02);

      slider.getProperties().set(
          dusty::knobStyleProperty,
          (int)(bipolar ? dusty::KnobStyle::bipolar
                          : kind == 9 ? dusty::KnobStyle::stepped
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
      slider.onDragEnd = [this] { userDragging = false; };
      slider.onValueChange = [this, index] {
        if (userDragging)
          setActiveControl(index);

        repaint(knobRects[(size_t)index]);
        repaint(valueRects[(size_t)index]);
      };
    }

    auto *waveParameter = audioProcessor.apvts.getParameter(
        layer == 0 ? "WAVE_A" : "WAVE_B");
    jassert(waveParameter != nullptr);

    waveSelectors[(size_t)layer] = std::make_unique<WaveSelector>(
        *waveParameter, dusty::waveformLabels(),
        WaveSelector::Style::waveGlyphs);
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
  }

  mixSlider.setSliderStyle(juce::Slider::LinearHorizontal);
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

    const bool stepped = (i == 1);
    const bool bipolar = (i == 8 || i == 9);

    // tide pitch is in tenths of a semitone, so its detent is narrow too
    if (bipolar)
      slider.setCentreDetent(true, i == 9 ? 0.02 : 0.002);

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

      if (i == 0 || i == 2)
        updateModulationDisplay();
    };
  }

  presetPrevButton.setButtonText(juce::String::charToString(0x2039));
  presetNextButton.setButtonText(juce::String::charToString(0x203a));
  presetSaveButton.setButtonText("SAVE");

  for (auto *button :
       {&presetPrevButton, &presetNextButton, &presetSaveButton}) {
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

  capturePresetBaseline();
  setSize(900, 904);
  startTimer(33);
}

DustySynthAudioProcessorEditor::~DustySynthAudioProcessorEditor() {
  audioProcessor.presetManager.setPresetChangedCallback(nullptr);

  // an armed parameter must not capture a controller after the editor closes
  audioProcessor.midiLearn.cancelLearning();

  dismissNameEditor();
  stopTimer();
  setLookAndFeel(nullptr);
}

//==============================================================================
void DustySynthAudioProcessorEditor::resized() {
  const int margin = 22;
  const int headerHeight = 64;

  headerRect = {margin, margin, getWidth() - 2 * margin, headerHeight};

  const int rule1Y = headerRect.getBottom() + 10;

  displayRect = {headerRect.getRight() - 246, headerRect.getY() + 6, 246, 52};

  const int presetGroupWidth = 26 + 4 + 26 + 10 + 58;
  const int presetX = displayRect.getX() - 18 - presetGroupWidth;

  presetCaptionRect = {presetX, displayRect.getY() + 1, presetGroupWidth, 10};
  presetPrevRect = {presetX, displayRect.getY() + 18, 26, 26};
  presetNextRect = {presetX + 30, displayRect.getY() + 18, 26, 26};
  presetSaveRect = {presetX + 66, displayRect.getY() + 18, 58, 26};

  presetPrevButton.setBounds(presetPrevRect);
  presetNextButton.setBounds(presetNextRect);
  presetSaveButton.setBounds(presetSaveRect);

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

  const int gap = 36;
  // the global bar (voices, glide, osc sync) sits between the header and
  // the two channel panels
  const int barTop = rule1Y + 12;
  const int panelTop = barTop + 44 + 10 + 14;
  const int panelWidth = (getWidth() - 2 * margin - gap) / 2;
  const int panelHeight = 548;

  panelRects[0] = {margin, panelTop, panelWidth, panelHeight};
  panelRects[1] = {panelRects[0].getRight() + gap, panelTop, panelWidth,
                   panelHeight};

  dividerRect = {panelRects[0].getRight() + gap / 2, panelTop, 1, panelHeight};

  for (int layer = 0; layer < numLayers; ++layer) {
    const auto panel = panelRects[(size_t)layer];
    const int contentX = panel.getX() + 8;
    const int contentWidth = panel.getWidth() - 16;

    channelHeaderRects[(size_t)layer] = {contentX, panel.getY(), contentWidth,
                                         22};
    waveRects[(size_t)layer] = {contentX, panel.getY() + 30, contentWidth, 26};
    pitchCaptionRects[(size_t)layer] = {contentX, panel.getY() + 66,
                                        contentWidth, 12};
    envCaptionRects[(size_t)layer] = {contentX, panel.getY() + 172,
                                      contentWidth, 12};
    filterCaptionRects[(size_t)layer] = {contentX, panel.getY() + 292,
                                         contentWidth, 12};
    textureCaptionRects[(size_t)layer] = {contentX, panel.getY() + 438,
                                          contentWidth, 12};

    waveSelectors[(size_t)layer]->setBounds(waveRects[(size_t)layer]);

    // the filter type sits at the right end of the filter caption's rule
    auto filterCaption = filterCaptionRects[(size_t)layer];
    filterTypeRects[(size_t)layer] =
        filterCaption.removeFromRight(filterTypeWidth)
            .withSizeKeepingCentre(filterTypeWidth, 16);
    filterTypeSelectors[(size_t)layer]->setBounds(
        filterTypeRects[(size_t)layer]);

    // a row of equal cells with a knob in each; shared by every row below
    auto layoutRow = [&](int firstKind, int count, int nameY, int knobY,
                         int cellWidth, const int *sizes) {
      for (int slot = 0; slot < count; ++slot) {
        const int index = layer * knobsPerLayer + firstKind + slot;
        const int size = sizes[slot];
        const int x = contentX + slot * cellWidth;

        nameRects[(size_t)index] = {x, nameY, cellWidth, 14};
        knobRects[(size_t)index] = {x + (cellWidth - size) / 2,
                                    knobY + (sizes[0] - size) / 2, size, size};
        valueRects[(size_t)index] = {x, knobY + sizes[0] + 6, cellWidth, 16};
        knobs[(size_t)index].setBounds(knobRects[(size_t)index]);
      }
    };

    // pitch row: tune, fine tune and pan
    const int quarter = contentWidth / 4;
    const int pitchSizes[3] = {46, 46, 46};
    layoutRow(11, 2, panel.getY() + 80, panel.getY() + 94, quarter,
              pitchSizes);

    {
      const int index = layer * knobsPerLayer + 15;
      const int x = contentX + 2 * quarter;

      nameRects[(size_t)index] = {x, panel.getY() + 80, quarter, 14};
      knobRects[(size_t)index] = {x + (quarter - pitchSizes[2]) / 2,
                                  panel.getY() + 94, pitchSizes[2],
                                  pitchSizes[2]};
      valueRects[(size_t)index] = {x, panel.getY() + 94 + pitchSizes[0] + 6,
                                   quarter, 16};
      knobs[(size_t)index].setBounds(knobRects[(size_t)index]);
    }

    // envelope row: four medium knobs
    const int envSizes[4] = {62, 62, 62, 62};
    layoutRow(0, 4, panel.getY() + 184, panel.getY() + 198, quarter,
              envSizes);

    // filter row: the cutoff is the largest knob on the panel
    const int filterSizes[4] = {84, 64, 64, 64};
    layoutRow(4, 2, panel.getY() + 304, panel.getY() + 320, quarter,
              filterSizes);

    // the envelope amount and key tracking sit on the same row
    for (int slot = 0; slot < 2; ++slot) {
      const int index = layer * knobsPerLayer + 13 + slot;
      const int size = filterSizes[2 + slot];
      const int x = contentX + (2 + slot) * quarter;

      nameRects[(size_t)index] = {x, panel.getY() + 304, quarter, 14};
      knobRects[(size_t)index] = {x + (quarter - size) / 2,
                                  panel.getY() + 320 + (84 - size) / 2, size,
                                  size};
      valueRects[(size_t)index] = {x, panel.getY() + 320 + 84 + 6, quarter, 16};
      knobs[(size_t)index].setBounds(knobRects[(size_t)index]);
    }

    // texture row: five smaller knobs (the overtone stack plus the noise level)
    const int texCellWidth = contentWidth / 5;
    const int texSize = juce::jmin(texCellWidth - 14, 54);
    const int texSizes[5] = {texSize, texSize, texSize, texSize, texSize};
    layoutRow(6, 5, panel.getY() + 450, panel.getY() + 466, texCellWidth,
              texSizes);
  }

  // global bar: voice mode, glide and oscillator sync
  {
    constexpr int selectorWidth = 140;
    constexpr int glideWidth = 76;
    constexpr int spacing = 36;
    const int barWidth = 2 * selectorWidth + glideWidth + 2 * spacing;
    int x = (getWidth() - barWidth) / 2;

    modeNameRects[0] = {x, barTop, selectorWidth, 12};
    modeRects[0] = {x, barTop + 16, selectorWidth, 26};
    modeSelectors[0]->setBounds(modeRects[0]);
    x += selectorWidth + spacing;

    constexpr int glide = 6;
    modNameRects[glide] = {x, barTop, glideWidth, 12};
    modKnobRects[glide] = {x, barTop + 12, 32, 32};
    modValueRects[glide] = {x + 34, barTop + 12, glideWidth - 34, 32};
    modKnobs[glide].setBounds(modKnobRects[glide]);
    x += glideWidth + spacing;

    modeNameRects[1] = {x, barTop, selectorWidth, 12};
    modeRects[1] = {x, barTop + 16, selectorWidth, 26};
    modeSelectors[1]->setBounds(modeRects[1]);
  }

  // the signal chain along the bottom, left to right: velocity and tide
  // shape the channels, the mix combines them, and drive colours the output
  {
    constexpr int cell = 52;
    constexpr int knobSize = 42;
    constexpr int arrowGap = 18;
    constexpr int mixBlockWidth = 14 + 210 + 4 + 14 + 46;

    const int groupWidths[4] = {2 * cell, 2 * cell,
                                mixBlockWidth + 8 + 5 * cell, cell};
    const int total = groupWidths[0] + groupWidths[1] + groupWidths[2] +
                      groupWidths[3] + 3 * arrowGap;
    const int y0 = panelRects[0].getBottom() + 14;
    const int nameY = y0 + 22;
    const int knobY = y0 + 36;
    const int valueY = knobY + knobSize + 4;
    const int centreY = knobY + knobSize / 2;

    auto placeKnob = [&](int i, int x) {
      modNameRects[(size_t)i] = {x, nameY, cell, 12};
      modKnobRects[(size_t)i] = {x + (cell - knobSize) / 2, knobY, knobSize,
                                 knobSize};
      modValueRects[(size_t)i] = {x, valueY, cell, 14};
      modKnobs[(size_t)i].setBounds(modKnobRects[(size_t)i]);
    };

    int x = (getWidth() - total) / 2;

    for (int group = 0; group < 4; ++group) {
      groupCaptionRects[(size_t)group] = {x, y0, groupWidths[group], 12};
      groupRuleRects[(size_t)group] = {x, y0 + 16, groupWidths[group], 1};

      if (group == 0) { // velocity: amp, filter
        placeKnob(4, x);
        placeKnob(5, x + cell);
      } else if (group == 1) { // tide: filter and overtone motion, pitch of B
        placeKnob(3, x);
        placeKnob(8, x + cell);
      } else if (group == 2) { // crossfade, then the LFO that drives it
        mixARect = {x, centreY - 17, 14, 34};
        mixSliderRect = {mixARect.getRight(), centreY - 15, 210, 30};
        mixBRect = {mixSliderRect.getRight() + 4, centreY - 17, 14, 34};
        mixValueRect = {mixBRect.getRight(), centreY - 17, 46, 34};
        mixSlider.setBounds(mixSliderRect);

        const int lfoX = x + mixBlockWidth + 8;
        placeKnob(0, lfoX);
        placeKnob(1, lfoX + cell);
        placeKnob(9, lfoX + 2 * cell);
        placeKnob(2, lfoX + 3 * cell);
        placeKnob(10, lfoX + 4 * cell);
      } else { // output: drive
        placeKnob(7, x);
      }

      x += groupWidths[group];

      if (group < 3) {
        groupArrowRects[(size_t)group] = {x, centreY - 10, arrowGap, 20};
        x += arrowGap;
      }
    }
  }

  footerRect = {margin, getHeight() - 48, getWidth() - 2 * margin, 26};

  if (nameEditor != nullptr)
    nameEditor->setBounds(displayRect.getX() + 9, displayRect.getY() + 26,
                          displayRect.getWidth() - 18, 20);
}

//==============================================================================
void DustySynthAudioProcessorEditor::paint(juce::Graphics &g) {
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
  g.fillRect(headerRect.getX(), panelRects[0].getY() - 14,
             headerRect.getWidth(), 1);

  // centre divider between channel strips
  g.setColour(ink.withAlpha(0.18f));
  g.fillRect(dividerRect);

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

void DustySynthAudioProcessorEditor::paintBrand(juce::Graphics &g) {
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

  LAF::drawTracked(g, "8 VOICE  " + dot() + "  DUAL LAYER", LAF::mono(7.0f),
                   ink.withAlpha(0.38f), brandSpecRect,
                   juce::Justification::centredLeft, 1.1f);
}

void DustySynthAudioProcessorEditor::paintPresetBar(juce::Graphics &g) {
  using namespace dusty;

  const auto ink = colour(palette::ink);

  LAF::drawTracked(g, "PRESETS", LAF::sans(8.0f, true),
                   ink.withAlpha(0.45f), presetCaptionRect,
                   juce::Justification::centredLeft, 2.0f);
}

void DustySynthAudioProcessorEditor::paintDisplay(juce::Graphics &g) {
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
  } else {
    label = "8 VOICE  " + dot() + "  POLYPHONIC";
    value = "READY";
  }

  LAF::drawTracked(g, label, LAF::mono(8.0f), screenInk.withAlpha(0.62f),
                   bottom, juce::Justification::centredLeft, 1.1f);

  const bool showingControl = activeControl >= 0 || activeWave >= 0;
  g.setColour(showingControl ? screenInk : screenInk.withAlpha(0.45f));
  g.setFont(LAF::mono(12.0f));
  g.drawText(value, valueArea, juce::Justification::centredRight, true);
}

void DustySynthAudioProcessorEditor::paintChannel(juce::Graphics &g,
                                                  int layer) {
  using namespace dusty;

  const auto ink = colour(palette::ink);
  const auto accent = colour(palette::accent);

  const int active = activeLayerIndex();
  const bool isActive = active == layer;
  const bool isDim = active >= 0 && active != layer;

  // channel header
  auto header = channelHeaderRects[(size_t)layer];

  g.setColour(isActive ? accent : ink.withAlpha(isDim ? 0.38f : 0.70f));
  g.setFont(LAF::sans(18.0f, true));
  g.drawText(layer == 0 ? "A" : "B", header.removeFromLeft(18),
             juce::Justification::centredLeft, false);

  header.removeFromLeft(8);

  LAF::drawTracked(g, layer == 0 ? "CHANNEL A" : "CHANNEL B",
                   LAF::sans(9.0f, true),
                   ink.withAlpha(isDim ? 0.45f : 0.80f),
                   header.withWidth(140), juce::Justification::centredLeft,
                   2.0f);

  LAF::drawTracked(g, layer == 0 ? "01" : "02", LAF::mono(8.0f),
                   ink.withAlpha(isDim ? 0.22f : 0.32f),
                   channelHeaderRects[(size_t)layer],
                   juce::Justification::centredRight, 1.2f);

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

  drawCaption(pitchCaptionRects[(size_t)layer], "PITCH", SectionIcon::pitch);
  drawCaption(envCaptionRects[(size_t)layer], "ENVELOPE",
              SectionIcon::envelope);
  drawCaption(filterCaptionRects[(size_t)layer], "FILTER", SectionIcon::filter,
              filterTypeWidth + 8);
  drawCaption(textureCaptionRects[(size_t)layer], "TEXTURE",
              SectionIcon::texture);

  for (int kind = 0; kind < knobsPerLayer; ++kind)
    paintKnobText(g, layer * knobsPerLayer + kind);
}

void DustySynthAudioProcessorEditor::paintGlobalBar(juce::Graphics &g) {
  using namespace dusty;

  const auto ink = colour(palette::ink);

  auto drawName = [&](const juce::String &text, juce::Rectangle<int> area) {
    LAF::drawTracked(g, text, LAF::sans(9.0f), ink.withAlpha(0.62f), area,
                     juce::Justification::centred, 1.6f);
  };

  drawName("VOICES", modeNameRects[0]);
  drawName("OSC SYNC", modeNameRects[1]);
}

void DustySynthAudioProcessorEditor::paintKnobText(juce::Graphics &g,
                                                   int index) {
  using namespace dusty;

  const auto ink = colour(palette::ink);
  const int active = activeLayerIndex();
  const int layer = index / knobsPerLayer;
  const bool isDim = active >= 0 && layer != active;
  const bool isActive = index == activeControl;

  LAF::drawTracked(g, knobNames[(size_t)(index % knobsPerLayer)],
                   LAF::sans(9.0f), ink.withAlpha(isDim ? 0.42f : 0.62f),
                   nameRects[(size_t)index], juce::Justification::centred,
                   1.6f);

  g.setColour(isActive ? colour(palette::accent)
                       : ink.withAlpha(isDim ? 0.52f : 0.80f));
  g.setFont(LAF::mono(11.0f));
  g.drawText(valueText(index), valueRects[(size_t)index],
             juce::Justification::centred, false);
}

void DustySynthAudioProcessorEditor::paintMix(juce::Graphics &g) {
  using namespace dusty;

  const auto ink = colour(palette::ink);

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

void DustySynthAudioProcessorEditor::paintModulation(juce::Graphics &g) {
  using namespace dusty;

  const auto ink = colour(palette::ink);
  const auto accent = colour(palette::accent);

  // the chain reads left to right: each group acts on what the one before
  // it hands over
  static const char *const groupNames[4] = {"VELOCITY", "TIDE", "A/B MIX + LFO",
                                            "OUTPUT"};

  for (int group = 0; group < 4; ++group) {
    LAF::drawTracked(g, groupNames[group], LAF::sans(8.5f, true),
                     ink.withAlpha(0.50f), groupCaptionRects[(size_t)group],
                     juce::Justification::centredLeft, 2.0f);
    g.setColour(ink.withAlpha(0.13f));
    g.fillRect(groupRuleRects[(size_t)group]);
  }

  g.setColour(ink.withAlpha(0.40f));
  g.setFont(LAF::sans(13.0f));

  for (const auto &arrow : groupArrowRects)
    g.drawText(juce::String::charToString(0x2192), arrow,
               juce::Justification::centred, false);

  for (int i = 0; i < numModKnobs; ++i) {
    const int index = modDepthIndex + i;

    LAF::drawTracked(g, modNames[i], LAF::sans(9.0f),
                     ink.withAlpha(0.62f), modNameRects[(size_t)i],
                     juce::Justification::centred, 1.6f);

    g.setColour(index == activeControl ? accent : ink.withAlpha(0.80f));
    g.setFont(LAF::mono(10.5f));
    g.drawText(valueText(index), modValueRects[(size_t)i],
               juce::Justification::centred, false);
  }
}

void DustySynthAudioProcessorEditor::paintFooter(juce::Graphics &g) {
  using namespace dusty;

  const auto ink = colour(palette::ink);

  auto strip = footerRect;
  LAF::drawTracked(g, "2 CH  " + dot() + "  8 VOICE", LAF::sans(7.5f),
                   ink.withAlpha(0.32f), strip.withWidth(112),
                   juce::Justification::centredLeft, 1.4f);

  // the credit sits between the spec text and the signal chain
  LAF::drawTracked(g, "CREATED BY JAN VAN DER WEEL WITH KIRO", LAF::sans(7.5f),
                   ink.withAlpha(0.42f),
                   footerRect.withTrimmedLeft(150).withTrimmedRight(360),
                   juce::Justification::centred, 1.4f);

  const auto arrow = juce::String::charToString(0x2192);
  LAF::drawTracked(g,
                   "OSC + NOISE  " + arrow + "  FILTER  " + arrow +
                       "  AMP  " + arrow + "  A/B MIX  " + arrow + "  DRIVE",
                   LAF::sans(7.5f), ink.withAlpha(0.42f), footerRect,
                   juce::Justification::centredRight, 1.1f);
}

//==============================================================================
void DustySynthAudioProcessorEditor::timerCallback() {
  const auto now = juce::Time::currentTimeMillis();

  if ((activeControl >= 0 || activeWave >= 0) && now >= activeUntilMs) {
    activeControl = -1;
    activeWave = -1;
    activeUntilMs = 0;
    updateChannelEmphasis();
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

void DustySynthAudioProcessorEditor::refreshPresetDisplay() {
  if (!juce::MessageManager::existsAndIsCurrentThread()) {
    juce::Component::SafePointer<DustySynthAudioProcessorEditor> safeThis(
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
  repaint();
}

void DustySynthAudioProcessorEditor::setActiveControl(int index) {
  activeUntilMs = juce::Time::currentTimeMillis() + 1800;

  if (index == activeControl && activeWave < 0)
    return;

  activeControl = index;
  activeWave = -1;
  updateChannelEmphasis();
  repaint(displayRect);
}

void DustySynthAudioProcessorEditor::setActiveWave(int layer) {
  activeUntilMs = juce::Time::currentTimeMillis() + 1800;

  if (layer == activeWave && activeControl < 0)
    return;

  activeControl = -1;
  activeWave = layer;
  updateChannelEmphasis();
  repaint(displayRect);
}

int DustySynthAudioProcessorEditor::activeLayerIndex() const {
  if (activeControl >= 0 && activeControl < numKnobs)
    return activeControl / knobsPerLayer;
  if (activeWave >= 0)
    return activeWave;
  return -1;
}

void DustySynthAudioProcessorEditor::updateChannelEmphasis() {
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

void DustySynthAudioProcessorEditor::capturePresetBaseline() {
  presetBaseline.clear();

  for (auto *parameter : audioProcessor.getParameters())
    presetBaseline.push_back(parameter->getValue());

  edited = false;
}

void DustySynthAudioProcessorEditor::updateEditedState() {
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

void DustySynthAudioProcessorEditor::updateModulationDisplay() {
  using namespace dusty;

  const float centre = (float)mixSlider.getValue();
  const float depth = (float)modKnobs[0].getValue();
  const float randomness = (float)modKnobs[2].getValue();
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

juce::String DustySynthAudioProcessorEditor::valueText(int index) const {
  if (index == mixIndex)
    return formatPercent(mixSlider.getValue());

  if (index >= modDepthIndex) {
    const int i = index - modDepthIndex;
    return formatMod(i, modKnobs[(size_t)i].getValue());
  }

  return formatKnobValue(index % knobsPerLayer,
                         knobs[(size_t)index].getValue());
}

juce::String DustySynthAudioProcessorEditor::controlLabel(int index) const {
  if (index == mixIndex)
    return "MIX  " + dot() + "  A " +
           juce::String::charToString(0x2194) + " B";

  if (index == modDepthIndex)
    return "MIX  " + dot() + "  DEPTH";

  if (index == modRateIndex)
    return "MIX  " + dot() + "  RATE";

  if (index == modRandomIndex)
    return "MIX  " + dot() + "  RANDOM";

  if (index == tideIndex)
    return "MOTION  " + dot() + "  TIDE";

  if (index == velocityAmpIndex)
    return "PERFORMANCE  " + dot() + "  VELOCITY AMP";

  if (index == velocityFilterIndex)
    return "PERFORMANCE  " + dot() + "  VELOCITY FILTER";

  if (index == modDepthIndex + 6)
    return "PERFORMANCE  " + dot() + "  GLIDE";

  if (index == modDepthIndex + 7)
    return "OUTPUT  " + dot() + "  DRIVE";

  if (index == modDepthIndex + 8)
    return "MOTION  " + dot() + "  TIDE PITCH  " + dot() + "  B";

  if (index == modDepthIndex + 9)
    return "MIX  " + dot() + "  SHAPE";

  if (index == modDepthIndex + 10)
    return "MIX  " + dot() + "  SPREAD  " + dot() + "  VOICE PHASE";

  const int layer = index / knobsPerLayer;
  const int kind = index % knobsPerLayer;

  juce::String group;
  juce::String name = knobNames[(size_t)kind];

  if (kind == 15)
    group = "OUTPUT";
  else if (kind < 4)
    group = "ENVELOPE";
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
void DustySynthAudioProcessorEditor::mouseDown(const juce::MouseEvent &event) {
  if (nameEditor != nullptr)
    return;

  if (displayRect.contains(event.getPosition()))
    showPresetMenu();
}

void DustySynthAudioProcessorEditor::mouseMove(const juce::MouseEvent &event) {
  setMouseCursor(displayRect.contains(event.getPosition())
                     ? juce::MouseCursor::PointingHandCursor
                     : juce::MouseCursor::NormalCursor);
}

void DustySynthAudioProcessorEditor::mouseExit(const juce::MouseEvent &) {
  setMouseCursor(juce::MouseCursor::NormalCursor);
}

juce::String DustySynthAudioProcessorEditor::parameterIdForControl(
    int index) const {
  if (index >= 0 && index < numKnobs)
    return paramIds[index / knobsPerLayer][index % knobsPerLayer];

  if (index == mixIndex)
    return "MIX";

  return modParamIds[index - modDepthIndex];
}

void DustySynthAudioProcessorEditor::showMidiMenu(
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

  juce::Component::SafePointer<DustySynthAudioProcessorEditor> safeThis(this);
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

void DustySynthAudioProcessorEditor::showPresetMenu() {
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

  juce::Component::SafePointer<DustySynthAudioProcessorEditor> safeThis(this);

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

void DustySynthAudioProcessorEditor::beginPresetSave() {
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

  juce::Component::SafePointer<DustySynthAudioProcessorEditor> safeThis(this);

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

void DustySynthAudioProcessorEditor::commitPresetSave() {
  if (nameEditor == nullptr)
    return;

  const juce::String name = nameEditor->getText().trim();
  dismissNameEditor();

  if (name.isNotEmpty())
    audioProcessor.presetManager.saveUserPreset(name);

  repaint(displayRect);
}

void DustySynthAudioProcessorEditor::cancelPresetSave() {
  dismissNameEditor();
  repaint(displayRect);
}

void DustySynthAudioProcessorEditor::dismissNameEditor() {
  if (nameEditor == nullptr)
    return;

  auto editor = std::move(nameEditor);
  editor->onReturnKey = nullptr;
  editor->onEscapeKey = nullptr;
  editor->onFocusLost = nullptr;
}
