/*
  ==============================================================================

    WaveSelector.cpp

  ==============================================================================
*/

#include "WaveSelector.h"
#include "DustyLookAndFeel.h"

#include <cmath>

namespace {

void drawWaveGlyph(juce::Graphics &g, int waveform,
                   juce::Rectangle<float> area, juce::Colour colour) {
  juce::Path path;

  const auto left = area.getX();
  const auto right = area.getRight();
  const auto top = area.getY();
  const auto bottom = area.getBottom();
  const auto width = area.getWidth();
  const auto height = area.getHeight();
  const auto mid = area.getCentreY();

  switch (waveform) {
  case 0: { // sine
    const int steps = 28;
    for (int i = 0; i <= steps; ++i) {
      const float t = (float)i / (float)steps;
      const float x = left + width * t;
      const float y =
          mid - std::sin(t * juce::MathConstants<float>::twoPi) * height * 0.40f;

      if (i == 0)
        path.startNewSubPath(x, y);
      else
        path.lineTo(x, y);
    }
    break;
  }

  case 1: // triangle
    path.startNewSubPath(left, mid);
    path.lineTo(left + width * 0.25f, top);
    path.lineTo(left + width * 0.75f, bottom);
    path.lineTo(right, mid);
    break;

  case 2: // saw
    path.startNewSubPath(left, bottom);
    path.lineTo(left + width * 0.50f, top);
    path.lineTo(left + width * 0.50f, bottom);
    path.lineTo(right, top);
    break;

  case 4: // shark-tooth: a slow rise and a fast fall
    path.startNewSubPath(left, mid);
    path.lineTo(left + width * 0.38f, top);
    path.lineTo(left + width * 0.62f, bottom);
    path.lineTo(right, mid);
    break;

  case 5: // wide pulse
  case 6: { // narrow pulse
    const float pulseWidth = waveform == 5 ? 0.45f : 0.25f;
    const float start = left + width * 0.15f;
    path.startNewSubPath(left, bottom);
    path.lineTo(start, bottom);
    path.lineTo(start, top);
    path.lineTo(start + width * pulseWidth, top);
    path.lineTo(start + width * pulseWidth, bottom);
    path.lineTo(right, bottom);
    break;
  }

  case 3: // square
  default:
    path.startNewSubPath(left, bottom);
    path.lineTo(left + width * 0.25f, bottom);
    path.lineTo(left + width * 0.25f, top);
    path.lineTo(left + width * 0.65f, top);
    path.lineTo(left + width * 0.65f, bottom);
    path.lineTo(right, bottom);
    break;
  }

  g.setColour(colour);
  g.strokePath(path, juce::PathStrokeType(1.0f, juce::PathStrokeType::curved,
                                          juce::PathStrokeType::rounded));
}

} // namespace

WaveSelector::WaveSelector(juce::RangedAudioParameter &parameter,
                           juce::StringArray labelsToUse, Style styleToUse,
                           Layout layoutToUse)
    : labels(std::move(labelsToUse)), style(styleToUse), layout(layoutToUse),
      attachment(std::make_unique<juce::ParameterAttachment>(
          parameter, [this](float newValue) {
            setSelected(juce::roundToInt(newValue));
          })) {
  setMouseCursor(juce::MouseCursor::PointingHandCursor);
  attachment->sendInitialUpdate();
}

WaveSelector::WaveSelector(juce::StringArray labelsToUse, Layout layoutToUse)
    : labels(std::move(labelsToUse)), style(Style::labels),
      layout(layoutToUse) {
  setMouseCursor(juce::MouseCursor::PointingHandCursor);
}

void WaveSelector::setSelected(int newIndex) {
  newIndex = juce::jlimit(0, labels.size() - 1, newIndex);

  if (newIndex == selected)
    return;

  selected = newIndex;
  repaint();

  if (onSelectionChanged)
    onSelectionChanged(selected);
}

void WaveSelector::setDimmed(bool shouldDim) {
  if (dimmed == shouldDim)
    return;

  dimmed = shouldDim;
  repaint();
}

void WaveSelector::paint(juce::Graphics &g) {
  using namespace dusty;

  // one layer for the whole control, so the fill, the rules, the glyphs and
  // the text all fade together
  if (dimmed)
    g.beginTransparencyLayer(0.3f);

  const juce::ScopeGuard endDim{[&] {
    if (dimmed)
      g.endTransparencyLayer();
  }};

  const auto ink = colour(palette::ink);
  const auto body = colour(palette::body);
  const auto accent = colour(palette::accent);

  g.setColour(ink.withAlpha(0.55f));
  g.drawRect(getLocalBounds(), 1);

  const auto numOptions = labels.size();
  if (numOptions == 0)
    return;

  const bool vertical = layout == Layout::vertical;
  const auto segmentWidth =
      vertical ? (float)getWidth() : (float)getWidth() / (float)numOptions;
  const auto segmentHeight =
      vertical ? (float)getHeight() / (float)numOptions : (float)getHeight();
  const auto font = dusty::LookAndFeel::sans(8.0f, true);
  const float tracking = segmentWidth < 40.0f ? 0.5f : 1.4f;

  for (int i = 0; i < numOptions; ++i) {
    const juce::Rectangle<float> segment(
        vertical ? 0.0f : (float)i * segmentWidth,
        vertical ? (float)i * segmentHeight : 0.0f, segmentWidth,
        segmentHeight);

    if (i == selected) {
      g.setColour(ink);
      g.fillRect(segment);
    } else if (i == hovered) {
      g.setColour(ink.withAlpha(0.07f));
      g.fillRect(segment);
    }

    if (i > 0) {
      g.setColour(ink.withAlpha(0.22f));

      if (vertical)
        g.fillRect(0.0f, segment.getY(), segmentWidth, 1.0f);
      else
        g.fillRect(segment.getX(), 0.0f, 1.0f, segmentHeight);
    }

    const auto textColour = i == selected ? body : ink.withAlpha(0.72f);
    const auto glyphColour = i == selected ? accent : ink.withAlpha(0.60f);

    if (style == Style::waveGlyphs) {
      drawWaveGlyph(g, i,
                    juce::Rectangle<float>(0.0f, 0.0f, 22.0f, 11.0f)
                        .withCentre(segment.getCentre()),
                    glyphColour);
      continue;
    }

    dusty::LookAndFeel::drawTracked(
        g, labels[i], font, textColour, segment.toNearestInt().reduced(2, 0),
        juce::Justification::centred, tracking);

    if (i == markedIndex) {
      g.setColour(accent);
      g.fillEllipse(segment.getRight() - 6.0f, segment.getY() + 3.0f, 3.0f,
                    3.0f);
    }
  }
}

void WaveSelector::setMarkedIndex(int index) {
  if (index == markedIndex)
    return;

  markedIndex = index;
  repaint();
}

void WaveSelector::mouseDown(const juce::MouseEvent &event) {
  if (event.mods.isPopupMenu()) {
    if (onContextMenu)
      onContextMenu();
    return;
  }

  const int index = indexAt(event.getPosition());
  if (index < 0)
    return;

  const bool wasSelected = (index == selected);

  if (attachment != nullptr)
    attachment->setValueAsCompleteGesture((float)index);
  else
    setSelected(index);

  if (wasSelected && onSelectionChanged)
    onSelectionChanged(index);
}

void WaveSelector::mouseMove(const juce::MouseEvent &event) {
  const int index = indexAt(event.getPosition());
  if (index != hovered) {
    hovered = index;
    repaint();
  }
}

void WaveSelector::mouseExit(const juce::MouseEvent &) {
  if (hovered != -1) {
    hovered = -1;
    repaint();
  }
}

int WaveSelector::indexAt(juce::Point<int> position) const {
  if (!getLocalBounds().contains(position) || labels.isEmpty())
    return -1;

  if (layout == Layout::vertical) {
    const auto segmentHeight = (float)getHeight() / (float)labels.size();
    return juce::jlimit(0, labels.size() - 1,
                        (int)((float)position.y / segmentHeight));
  }

  const auto segmentWidth = (float)getWidth() / (float)labels.size();
  const int index = (int)((float)position.x / segmentWidth);
  return juce::jlimit(0, labels.size() - 1, index);
}
