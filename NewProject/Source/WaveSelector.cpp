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
                           juce::StringArray labelsToUse)
    : labels(std::move(labelsToUse)),
      attachment(parameter, [this](float newValue) {
        const int newIndex =
            juce::jlimit(0, labels.size() - 1, juce::roundToInt(newValue));

        if (newIndex == selected)
          return;

        selected = newIndex;
        repaint();

        if (onSelectionChanged)
          onSelectionChanged(selected);
      }) {
  setMouseCursor(juce::MouseCursor::PointingHandCursor);
  attachment.sendInitialUpdate();
}

void WaveSelector::paint(juce::Graphics &g) {
  using namespace dusty;

  const auto ink = colour(palette::ink);
  const auto body = colour(palette::body);
  const auto accent = colour(palette::accent);

  g.setColour(ink.withAlpha(0.55f));
  g.drawRect(getLocalBounds(), 1);

  const auto numOptions = labels.size();
  if (numOptions == 0)
    return;

  const auto segmentWidth = (float)getWidth() / (float)numOptions;
  const auto height = (float)getHeight();
  const auto font = dusty::LookAndFeel::sans(8.0f, true);
  constexpr float tracking = 1.4f;
  constexpr float glyphWidth = 11.0f;
  constexpr float gap = 6.0f;

  for (int i = 0; i < numOptions; ++i) {
    const juce::Rectangle<float> segment((float)i * segmentWidth, 0.0f,
                                         segmentWidth, height);

    if (i == selected) {
      g.setColour(ink);
      g.fillRect(segment);
    } else if (i == hovered) {
      g.setColour(ink.withAlpha(0.07f));
      g.fillRect(segment);
    }

    if (i > 0) {
      g.setColour(ink.withAlpha(0.22f));
      g.fillRect(segment.getX(), 0.0f, 1.0f, height);
    }

    const auto textColour = i == selected ? body : ink.withAlpha(0.72f);
    const auto glyphColour = i == selected ? accent : ink.withAlpha(0.60f);

    float textWidth = 0.0f;
    for (int c = 0; c < labels[i].length(); ++c)
      textWidth += juce::GlyphArrangement::getStringWidth(
          font, labels[i].substring(c, c + 1));
    textWidth += tracking * (float)juce::jmax(0, labels[i].length() - 1);

    const float total = glyphWidth + gap + textWidth;

    if (total > segment.getWidth() - 6.0f) {
      dusty::LookAndFeel::drawTracked(
          g, labels[i], font, textColour, segment.toNearestInt().reduced(2, 0),
          juce::Justification::centred, tracking);
    } else {
      const float startX = segment.getCentreX() - total * 0.5f;

      drawWaveGlyph(g, i,
                    {startX, segment.getCentreY() - 5.0f, glyphWidth, 10.0f},
                    glyphColour);

      const auto textArea = juce::Rectangle<int>(
          (int)std::round(startX + glyphWidth + gap), (int)segment.getY(),
          (int)std::ceil(textWidth) + 2, (int)height);

      dusty::LookAndFeel::drawTracked(g, labels[i], font, textColour, textArea,
                                      juce::Justification::centredLeft,
                                      tracking);
    }
  }
}

void WaveSelector::mouseDown(const juce::MouseEvent &event) {
  const int index = indexAt(event.getPosition());
  if (index < 0)
    return;

  const bool wasSelected = (index == selected);

  attachment.setValueAsCompleteGesture((float)index);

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

  const auto segmentWidth = (float)getWidth() / (float)labels.size();
  const int index = (int)((float)position.x / segmentWidth);
  return juce::jlimit(0, labels.size() - 1, index);
}
