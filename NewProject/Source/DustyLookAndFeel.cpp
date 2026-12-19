/*
  ==============================================================================

    DustyLookAndFeel.cpp

  ==============================================================================
*/

#include "DustyLookAndFeel.h"

#include <cmath>

namespace dusty {

namespace {

struct PixelGlyph {
  char character;
  const char *rows[7];
};

// A compact 5x7 alphabet. Only the characters the panel needs are included;
// anything else falls back to a blank cell.
constexpr PixelGlyph kPixelGlyphs[] = {
    {'A', {"01110", "10001", "10001", "11111", "10001", "10001", "10001"}},
    {'B', {"11110", "10001", "10001", "11110", "10001", "10001", "11110"}},
    {'C', {"01110", "10001", "10000", "10000", "10000", "10001", "01110"}},
    {'D', {"11110", "10001", "10001", "10001", "10001", "10001", "11110"}},
    {'E', {"11111", "10000", "10000", "11110", "10000", "10000", "11111"}},
    {'F', {"11111", "10000", "10000", "11110", "10000", "10000", "10000"}},
    {'G', {"01110", "10001", "10000", "10111", "10001", "10001", "01111"}},
    {'H', {"10001", "10001", "10001", "11111", "10001", "10001", "10001"}},
    {'I', {"11111", "00100", "00100", "00100", "00100", "00100", "11111"}},
    {'J', {"00111", "00010", "00010", "00010", "00010", "10010", "01100"}},
    {'K', {"10001", "10010", "10100", "11000", "10100", "10010", "10001"}},
    {'L', {"10000", "10000", "10000", "10000", "10000", "10000", "11111"}},
    {'M', {"10001", "11011", "10101", "10101", "10001", "10001", "10001"}},
    {'N', {"10001", "11001", "10101", "10011", "10001", "10001", "10001"}},
    {'O', {"01110", "10001", "10001", "10001", "10001", "10001", "01110"}},
    {'P', {"11110", "10001", "10001", "11110", "10000", "10000", "10000"}},
    {'Q', {"01110", "10001", "10001", "10001", "10101", "10010", "01101"}},
    {'R', {"11110", "10001", "10001", "11110", "10100", "10010", "10001"}},
    {'S', {"01111", "10000", "10000", "01110", "00001", "00001", "11110"}},
    {'T', {"11111", "00100", "00100", "00100", "00100", "00100", "00100"}},
    {'U', {"10001", "10001", "10001", "10001", "10001", "10001", "01110"}},
    {'V', {"10001", "10001", "10001", "10001", "10001", "01010", "00100"}},
    {'W', {"10001", "10001", "10001", "10101", "10101", "11011", "10001"}},
    {'X', {"10001", "10001", "01010", "00100", "01010", "10001", "10001"}},
    {'Y', {"10001", "10001", "01010", "00100", "00100", "00100", "00100"}},
    {'Z', {"11111", "00001", "00010", "00100", "01000", "10000", "11111"}},
    {'0', {"01110", "10001", "10011", "10101", "11001", "10001", "01110"}},
    {'1', {"00100", "01100", "00100", "00100", "00100", "00100", "01110"}},
    {'2', {"01110", "10001", "00001", "00010", "00100", "01000", "11111"}},
    {'3', {"11110", "00001", "00001", "01110", "00001", "00001", "11110"}},
    {'4', {"00010", "00110", "01010", "10010", "11111", "00010", "00010"}},
    {'5', {"11111", "10000", "11110", "00001", "00001", "10001", "01110"}},
    {'6', {"00110", "01000", "10000", "11110", "10001", "10001", "01110"}},
    {'7', {"11111", "00001", "00010", "00100", "01000", "01000", "01000"}},
    {'8', {"01110", "10001", "10001", "01110", "10001", "10001", "01110"}},
    {'9', {"01110", "10001", "10001", "01111", "00001", "00010", "01100"}},
    {'-', {"00000", "00000", "00000", "11111", "00000", "00000", "00000"}},
    {'.', {"00000", "00000", "00000", "00000", "00000", "00110", "00110"}},
    {'/', {"00001", "00010", "00010", "00100", "01000", "01000", "10000"}},
    {' ', {"00000", "00000", "00000", "00000", "00000", "00000", "00000"}},
};

// 27 x 13 pixel cloud, with a checkerboard patch in the body like the
// halftone reflection on an old CRT screen.
constexpr const char *kCloudRows[13] = {
    ".........####..............",
    ".......#######.............",
    "......########....####.....",
    "....##########...########..",
    "...###########..##########.",
    "..########################.",
    ".#########################.",
    "#################.#.#.####.",
    "################.#.#.#.###.",
    "#################.#.#.####.",
    ".########################..",
    "..######################...",
    "....##################.....",
};

const PixelGlyph *findPixelGlyph(juce_wchar character) {
  if (character >= 'a' && character <= 'z')
    character -= 'a' - 'A';

  for (const auto &glyph : kPixelGlyphs)
    if (glyph.character == (char)character)
      return &glyph;

  return nullptr;
}

} // namespace

namespace pixel {

int textWidth(const juce::String &text, int pixelSize, int letterGap) {
  if (text.isEmpty())
    return 0;

  return (text.length() * 5 + juce::jmax(0, text.length() - 1) * letterGap) *
         pixelSize;
}

void drawText(juce::Graphics &g, const juce::String &text, juce::Colour colour,
              juce::Rectangle<int> area, int pixelSize, int letterGap,
              juce::Justification justification) {
  if (text.isEmpty() || pixelSize <= 0)
    return;

  const int width = textWidth(text, pixelSize, letterGap);
  const int height = 7 * pixelSize;

  int x = area.getX();
  const auto flags = justification.getFlags();

  if ((flags & juce::Justification::horizontallyCentred) != 0)
    x = area.getCentreX() - width / 2;
  else if ((flags & juce::Justification::right) != 0)
    x = area.getRight() - width;

  const int y = area.getCentreY() - height / 2;

  g.setColour(colour);

  for (int i = 0; i < text.length(); ++i) {
    if (const auto *glyph = findPixelGlyph(text[i])) {
      for (int row = 0; row < 7; ++row) {
        const char *bits = glyph->rows[row];

        for (int column = 0; column < 5; ++column) {
          if (bits[column] == '1')
            g.fillRect(x + column * pixelSize, y + row * pixelSize, pixelSize,
                       pixelSize);
        }
      }
    }

    x += (5 + letterGap) * pixelSize;
  }
}

void drawCloud(juce::Graphics &g, juce::Colour colour,
               juce::Rectangle<int> area, int pixelSize) {
  g.setColour(colour);

  for (int row = 0; row < 13; ++row) {
    const char *bits = kCloudRows[row];

    for (int column = 0; column < 27; ++column) {
      if (bits[column] == '#')
        g.fillRect(area.getX() + column * pixelSize,
                   area.getY() + row * pixelSize, pixelSize, pixelSize);
    }
  }
}

} // namespace pixel

juce::Font LookAndFeel::sans(float height, bool bold) {
  return juce::Font(juce::FontOptions("Helvetica Neue", height,
                                      bold ? juce::Font::bold
                                           : juce::Font::plain));
}

juce::Font LookAndFeel::mono(float height) {
  return juce::Font(juce::FontOptions(
      juce::Font::getDefaultMonospacedFontName(), height, juce::Font::plain));
}

float LookAndFeel::trackedWidth(const juce::String &text,
                                const juce::Font &font, float tracking) {
  float total = 0.0f;

  for (int i = 0; i < text.length(); ++i)
    total += juce::GlyphArrangement::getStringWidth(font,
                                                    text.substring(i, i + 1));

  return total + tracking * (float)juce::jmax(0, text.length() - 1);
}

void LookAndFeel::drawTracked(juce::Graphics &g, const juce::String &text,
                              const juce::Font &font, juce::Colour colour,
                              juce::Rectangle<int> area,
                              juce::Justification justification,
                              float tracking) {
  const int numChars = text.length();
  if (numChars == 0)
    return;

  std::vector<float> widths;
  widths.reserve((size_t)numChars);
  float total = 0.0f;

  for (int i = 0; i < numChars; ++i) {
    const auto w = juce::GlyphArrangement::getStringWidth(
        font, text.substring(i, i + 1));
    widths.push_back(w);
    total += w;
  }
  total += tracking * (float)juce::jmax(0, numChars - 1);

  float x = (float)area.getX();
  const auto flags = justification.getFlags();
  if ((flags & juce::Justification::horizontallyCentred) != 0)
    x = (float)area.getX() + ((float)area.getWidth() - total) * 0.5f;
  else if ((flags & juce::Justification::right) != 0)
    x = (float)area.getRight() - total;

  const float baseline =
      (float)area.getCentreY() +
      (font.getAscent() - font.getDescent()) * 0.5f;

  juce::GlyphArrangement glyphs;
  for (int i = 0; i < numChars; ++i) {
    glyphs.addLineOfText(font, text.substring(i, i + 1), x, baseline);
    x += widths[(size_t)i] + tracking;
  }

  g.setColour(colour);
  glyphs.draw(g);
}

void LookAndFeel::drawRotarySlider(juce::Graphics &g, int x, int y, int width,
                                   int height, float sliderPosProportional,
                                   float rotaryStartAngle,
                                   float rotaryEndAngle, juce::Slider &slider) {
  const auto bounds =
      juce::Rectangle<int>(x, y, width, height).toFloat().reduced(1.0f);
  const auto centre = bounds.getCentre();
  const auto radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
  const auto angle =
      rotaryStartAngle +
      sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

  const auto ink = colour(palette::ink);
  const auto accent = colour(palette::accent);
  const bool hovered = slider.isMouseOverOrDragging();
  const bool active =
      (bool)slider.getProperties().getWithDefault(activeProperty, false);
  const bool dimmed =
      (bool)slider.getProperties().getWithDefault(dimmedProperty, false);
  const auto style = (KnobStyle)(int)slider.getProperties().getWithDefault(
      knobStyleProperty, (int)KnobStyle::continuous);
  const float dimAlpha = dimmed ? 0.65f : 1.0f;

  // The outer ring either shows the ten rotary divisions or, for a discrete
  // parameter such as the overtone count, one tick per value.
  const auto tickRadius = radius - 1.0f;

  if (style == KnobStyle::stepped) {
    const int steps = juce::jlimit(
        2, 12, (int)std::lround(slider.getMaximum() - slider.getMinimum()) + 1);

    for (int i = 0; i < steps; ++i) {
      const auto a = rotaryStartAngle +
                     (rotaryEndAngle - rotaryStartAngle) * (float)i /
                         (float)(steps - 1);
      const bool endpoint = (i == 0 || i == steps - 1);
      const auto length = endpoint ? 4.0f : 2.8f;

      const juce::Point<float> p1(
          centre.x + std::sin(a) * (tickRadius - length),
          centre.y - std::cos(a) * (tickRadius - length));
      const juce::Point<float> p2(centre.x + std::sin(a) * tickRadius,
                                  centre.y - std::cos(a) * tickRadius);

      g.setColour(ink.withAlpha((endpoint ? 0.45f : 0.28f) * dimAlpha));
      g.drawLine({p1, p2}, 1.0f);
    }
  } else {
    for (int i = 0; i <= 10; ++i) {
      const auto a = rotaryStartAngle +
                     (rotaryEndAngle - rotaryStartAngle) * (float)i / 10.0f;
      const bool major = (i == 0 || i == 5 || i == 10);
      const auto length = major ? 4.0f : 2.5f;

      const juce::Point<float> p1(
          centre.x + std::sin(a) * (tickRadius - length),
          centre.y - std::cos(a) * (tickRadius - length));
      const juce::Point<float> p2(centre.x + std::sin(a) * tickRadius,
                                  centre.y - std::cos(a) * tickRadius);

      g.setColour(ink.withAlpha((major ? 0.45f : 0.20f) * dimAlpha));
      g.drawLine({p1, p2}, 1.0f);
    }
  }

  const auto arcRadius = radius - 7.0f;

  juce::Path track;
  track.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                      rotaryStartAngle, rotaryEndAngle, true);
  g.setColour(ink.withAlpha(0.16f * dimAlpha));
  g.strokePath(track, juce::PathStrokeType(1.0f));

  const float centreAngle =
      rotaryStartAngle + 0.5f * (rotaryEndAngle - rotaryStartAngle);
  float valueFrom = rotaryStartAngle;
  float valueTo = angle;

  if (style == KnobStyle::bipolar) {
    valueFrom = juce::jmin(angle, centreAngle);
    valueTo = juce::jmax(angle, centreAngle);

    // a stronger tick makes the centre detent easy to find by eye
    const juce::Point<float> c1(
        centre.x + std::sin(centreAngle) * (arcRadius - 2.5f),
        centre.y - std::cos(centreAngle) * (arcRadius - 2.5f));
    const juce::Point<float> c2(
        centre.x + std::sin(centreAngle) * (arcRadius + 2.5f),
        centre.y - std::cos(centreAngle) * (arcRadius + 2.5f));

    g.setColour(ink.withAlpha(0.55f * dimAlpha));
    g.drawLine({c1, c2}, 1.0f);
  }

  if (std::abs(valueTo - valueFrom) > 0.001f) {
    juce::Path value;
    value.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                        valueFrom, valueTo, true);

    // neutral until the control is touched; orange is reserved for the
    // control that currently owns the panel.
    g.setColour(active ? accent : ink.withAlpha(0.38f * dimAlpha));
    g.strokePath(value, juce::PathStrokeType(2.0f));
  }

  // a faint notch marks the default value, so double-click has a target
  const float defaultProportion =
      (float)(double)slider.getProperties().getWithDefault(
          defaultProportionProperty, -1.0);

  if (defaultProportion >= 0.0f && style != KnobStyle::bipolar) {
    const auto defaultAngle =
        rotaryStartAngle +
        defaultProportion * (rotaryEndAngle - rotaryStartAngle);
    const auto r0 = arcRadius + 1.5f;
    const auto r1 = arcRadius + 4.0f;

    const juce::Point<float> p1(centre.x + std::sin(defaultAngle) * r0,
                                centre.y - std::cos(defaultAngle) * r0);
    const juce::Point<float> p2(centre.x + std::sin(defaultAngle) * r1,
                                centre.y - std::cos(defaultAngle) * r1);

    g.setColour(ink.withAlpha(0.38f * dimAlpha));
    g.drawLine({p1, p2}, 1.0f);
  }

  // flat knob body with a hairline outline
  const auto knobRadius = radius * 0.56f;
  const auto knobBounds = juce::Rectangle<float>(knobRadius * 2.0f,
                                                 knobRadius * 2.0f)
                              .withCentre(centre);
  g.setColour(colour(palette::knobFill));
  g.fillEllipse(knobBounds);
  g.setColour(ink.withAlpha((hovered || active ? 0.90f : 0.65f) * dimAlpha));
  g.drawEllipse(knobBounds, 1.0f);

  // indicator line
  const auto inner = knobRadius * 0.28f;
  const auto outer = knobRadius * 0.86f;
  juce::Path pointer;
  pointer.startNewSubPath(centre.x + std::sin(angle) * inner,
                          centre.y - std::cos(angle) * inner);
  pointer.lineTo(centre.x + std::sin(angle) * outer,
                 centre.y - std::cos(angle) * outer);
  g.setColour(ink.withAlpha(dimmed ? 0.65f : 1.0f));
  g.strokePath(pointer,
               juce::PathStrokeType(2.0f, juce::PathStrokeType::curved,
                                    juce::PathStrokeType::rounded));
}

void LookAndFeel::drawLinearSlider(juce::Graphics &g, int x, int y, int width,
                                   int height, float sliderPos,
                                   float minSliderPos, float maxSliderPos,
                                   juce::Slider::SliderStyle style,
                                   juce::Slider &slider) {
  if (style == juce::Slider::LinearVertical) {
    drawVerticalSlider(g, x, y, width, height, sliderPos, slider);
    return;
  }

  if (style != juce::Slider::LinearHorizontal) {
    juce::LookAndFeel_V4::drawLinearSlider(g, x, y, width, height, sliderPos,
                                           minSliderPos, maxSliderPos, style,
                                           slider);
    return;
  }

  if ((int)slider.getProperties().getWithDefault(segmentsProperty, 0) > 0) {
    drawSegmentedSlider(g, x, y, width, height, slider);
    return;
  }

  const auto ink = colour(palette::ink);
  const auto accent = colour(palette::accent);
  const bool active =
      (bool)slider.getProperties().getWithDefault(activeProperty, false);
  const auto centreY = (float)y + (float)height * 0.5f;

  // For a plain linear slider JUCE leaves minSliderPos/maxSliderPos at the
  // current value, so derive the track from the bounds it hands us instead.
  // The handle travels inside the thumb radius, so the track and the live
  // modulation tick use the same inset and stay aligned.
  const auto thumbRadius = (float)getSliderThumbRadius(slider);
  const auto left = (float)x + thumbRadius;
  const auto right = (float)x + (float)width - thumbRadius;
  const auto span = right - left;

  const double modMin = (double)slider.getProperties().getWithDefault(
      modMinProperty, -1.0);
  const double modMax = (double)slider.getProperties().getWithDefault(
      modMaxProperty, -1.0);
  const double modPosition = (double)slider.getProperties().getWithDefault(
      modPositionProperty, -1.0);

  if (modMin >= 0.0 && modMax > modMin) {
    const auto bandLeft =
        left + (float)juce::jlimit(0.0, 1.0, modMin) * span;
    const auto bandRight =
        left + (float)juce::jlimit(0.0, 1.0, modMax) * span;

    g.setColour(ink.withAlpha(0.07f));
    g.fillRect(bandLeft, centreY - 3.0f, bandRight - bandLeft, 6.0f);
  }

  // hairline track
  g.setColour(ink.withAlpha(0.25f));
  g.drawLine(left, centreY, right, centreY, 1.0f);

  // ticks with a slightly stronger centre mark
  for (int i = 0; i <= 4; ++i) {
    const auto tickX = left + span * (float)i / 4.0f;
    const bool centreTick = (i == 2);
    const auto halfLength = centreTick ? 5.0f : 3.0f;

    g.setColour(ink.withAlpha(centreTick ? 0.45f : 0.22f));
    g.drawLine(tickX, centreY - halfLength, tickX, centreY + halfLength, 1.0f);
  }

  // the live mix position, shown as a thin marker behind the handle
  if (modPosition >= 0.0 && modMax > modMin) {
    const auto ghostX =
        left + (float)juce::jlimit(0.0, 1.0, modPosition) * span;

    g.setColour(accent);
    g.fillRect(ghostX - 1.0f, centreY - 7.0f, 2.0f, 14.0f);
  }

  // flat fader handle
  const auto handleWidth = 10.0f;
  const auto handleHeight = 22.0f;
  const juce::Rectangle<float> handle(sliderPos - handleWidth * 0.5f,
                                      centreY - handleHeight * 0.5f,
                                      handleWidth, handleHeight);

  g.setColour(ink);
  g.fillRect(handle);

  g.setColour((active || slider.isMouseOverOrDragging())
                  ? accent
                  : colour(palette::body));
  g.fillRect(handle.getCentreX() - 3.0f, centreY - 1.0f, 6.0f, 2.0f);
}

void LookAndFeel::drawVerticalSlider(juce::Graphics &g, int x, int y,
                                     int width, int height, float sliderPos,
                                     juce::Slider &slider) {
  const auto ink = colour(palette::ink);
  const auto accent = colour(palette::accent);
  const bool active =
      (bool)slider.getProperties().getWithDefault(activeProperty, false);
  const bool dimmed =
      (bool)slider.getProperties().getWithDefault(dimmedProperty, false);
  const bool fader =
      (bool)slider.getProperties().getWithDefault(faderProperty, false);
  const float dimAlpha = dimmed ? 0.65f : 1.0f;
  const bool lit = active || slider.isMouseOverOrDragging();

  const auto centreX = (float)x + (float)width * 0.5f;
  const auto thumbRadius = (float)getSliderThumbRadius(slider);
  const auto top = (float)y + thumbRadius;
  const auto bottom = (float)y + (float)height - thumbRadius;
  const auto span = bottom - top;

  // the fader runs A (value 0) at the top to B at the bottom, so a value's
  // proportion maps straight down the track
  const double modMin = (double)slider.getProperties().getWithDefault(
      modMinProperty, -1.0);
  const double modMax = (double)slider.getProperties().getWithDefault(
      modMaxProperty, -1.0);
  const double modPosition = (double)slider.getProperties().getWithDefault(
      modPositionProperty, -1.0);

  if (fader && modMin >= 0.0 && modMax > modMin) {
    const auto bandTop = top + (float)juce::jlimit(0.0, 1.0, modMin) * span;
    const auto bandBottom = top + (float)juce::jlimit(0.0, 1.0, modMax) * span;

    g.setColour(ink.withAlpha(0.13f));
    g.fillRect(centreX - 8.0f, bandTop, 16.0f, bandBottom - bandTop);
  }

  // hairline track
  g.setColour(ink.withAlpha(0.25f * dimAlpha));
  g.drawLine(centreX, top, centreX, bottom, 1.0f);

  // ticks with a stronger centre mark
  const int tickCount = fader ? 4 : 2;

  for (int i = 0; i <= tickCount; ++i) {
    const auto tickY = top + span * (float)i / (float)tickCount;
    const bool centreTick = (i * 2 == tickCount);
    const auto halfLength = centreTick ? 5.0f : 3.0f;

    g.setColour(ink.withAlpha((centreTick ? 0.45f : 0.22f) * dimAlpha));
    g.drawLine(centreX - halfLength, tickY, centreX + halfLength, tickY, 1.0f);
  }

  if (fader) {
    if (modPosition >= 0.0 && modMax > modMin) {
      const auto ghostY = top + (float)juce::jlimit(0.0, 1.0, modPosition) * span;

      g.setColour(accent);
      g.fillRect(centreX - 7.0f, ghostY - 1.0f, 14.0f, 2.0f);
    }

    const juce::Rectangle<float> handle(centreX - 11.0f, sliderPos - 5.0f,
                                        22.0f, 10.0f);
    g.setColour(ink);
    g.fillRect(handle);
    g.setColour(lit ? accent : colour(palette::body));
    g.fillRect(handle.getCentreX() - 1.0f, handle.getCentreY() - 3.0f, 2.0f,
               6.0f);
    return;
  }

  if ((bool)slider.getProperties().getWithDefault(barProperty, false)) {
    // a wide bar that fills from the bottom: the amount reads at a glance
    const juce::Rectangle<float> bar(centreX - 8.0f, top, 16.0f, span);

    g.setColour(ink.withAlpha(0.10f * dimAlpha));
    g.fillRect(bar);

    g.setColour(lit ? accent : ink.withAlpha(0.80f * dimAlpha));
    g.fillRect(bar.withTop(sliderPos));

    g.setColour(ink.withAlpha(0.45f * dimAlpha));
    g.drawRect(bar, 1.0f);

    // the line at the bar's top edge is the handle
    g.setColour(ink.withAlpha(dimAlpha));
    g.fillRect(centreX - 11.0f, sliderPos - 1.0f, 22.0f, 2.0f);
    return;
  }

  // envelope slider: a thin filled column from the bottom up to the handle
  g.setColour(active ? accent : ink.withAlpha(0.38f * dimAlpha));
  g.fillRect(centreX - 1.5f, sliderPos, 3.0f, bottom - sliderPos);

  const juce::Rectangle<float> handle(centreX - 8.0f, sliderPos - 3.0f, 16.0f,
                                      6.0f);
  g.setColour(ink.withAlpha(dimAlpha));
  g.fillRect(handle);
  g.setColour(lit ? accent : colour(palette::body));
  g.fillRect(handle.getCentreX() - 3.0f, handle.getCentreY() - 0.5f, 6.0f,
             1.0f);
}

void LookAndFeel::drawSegmentedSlider(juce::Graphics &g, int x, int y,
                                      int width, int height,
                                      juce::Slider &slider) {
  const auto ink = colour(palette::ink);
  const auto accent = colour(palette::accent);
  const bool active =
      (bool)slider.getProperties().getWithDefault(activeProperty, false);
  const bool dimmed =
      (bool)slider.getProperties().getWithDefault(dimmedProperty, false);
  const float dimAlpha = dimmed ? 0.65f : 1.0f;
  const bool lit = active || slider.isMouseOverOrDragging();

  const int segments =
      (int)slider.getProperties().getWithDefault(segmentsProperty, 0);
  const int filled = juce::roundToInt(slider.getValue() -
                                      slider.getMinimum()) + 1;

  const auto cellWidth = (float)width / (float)segments;
  const auto cellHeight = juce::jmin((float)height, 14.0f);
  const auto cellTop = (float)y + ((float)height - cellHeight) * 0.5f;

  for (int i = 0; i < segments; ++i) {
    const juce::Rectangle<float> cell((float)x + (float)i * cellWidth + 1.0f,
                                      cellTop, cellWidth - 2.0f, cellHeight);

    if (i < filled) {
      g.setColour(active ? accent : ink.withAlpha(dimAlpha));
      g.fillRect(cell);
    } else {
      g.setColour(ink.withAlpha((lit ? 0.55f : 0.35f) * dimAlpha));
      g.drawRect(cell, 1.0f);
    }
  }
}

int LookAndFeel::getSliderThumbRadius(juce::Slider &slider) {
  const int segments =
      (int)slider.getProperties().getWithDefault(segmentsProperty, 0);

  // the thumb sits at the cell centres, so the track is inset by half a cell
  if (segments > 0 && slider.getSliderStyle() == juce::Slider::LinearHorizontal)
    return slider.getWidth() / (2 * segments);

  if (slider.getSliderStyle() == juce::Slider::LinearVertical)
    return slider.getProperties().getWithDefault(faderProperty, false) ? 9 : 5;

  if (slider.getSliderStyle() == juce::Slider::LinearHorizontal)
    return 8;

  return juce::LookAndFeel_V4::getSliderThumbRadius(slider);
}

//==============================================================================
void LookAndFeel::drawButtonBackground(
    juce::Graphics &g, juce::Button &button, const juce::Colour &,
    bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) {
  const auto ink = colour(palette::ink);
  const auto bounds = button.getLocalBounds().toFloat();

  const bool engaged = shouldDrawButtonAsDown || button.getToggleState();

  if (engaged) {
    g.setColour(ink);
    g.fillRect(bounds);
    return;
  }

  if (shouldDrawButtonAsHighlighted) {
    g.setColour(ink.withAlpha(0.07f));
    g.fillRect(bounds);
  }

  g.setColour(ink.withAlpha(0.45f));
  g.drawRect(bounds, 1.0f);
}

void LookAndFeel::drawButtonText(juce::Graphics &g, juce::TextButton &button,
                                 bool shouldDrawButtonAsHighlighted,
                                 bool shouldDrawButtonAsDown) {
  const auto text = button.getButtonText();
  const bool chevron = (text == juce::String::charToString(0x2039) ||
                        text == juce::String::charToString(0x203a));
  const bool engaged = shouldDrawButtonAsDown || button.getToggleState();

  const auto colourForText =
      engaged ? colour(palette::body)
              : colour(palette::ink).withAlpha(
                    shouldDrawButtonAsHighlighted ? 0.95f : 0.75f);

  drawTracked(g, text, chevron ? sans(12.0f) : sans(8.0f, true),
              colourForText, button.getLocalBounds(),
              juce::Justification::centred, chevron ? 0.0f : 1.6f);
}

juce::Font LookAndFeel::getTextButtonFont(juce::TextButton &, int) {
  return sans(8.0f, true);
}

juce::Font LookAndFeel::getPopupMenuFont() { return mono(11.5f); }

} // namespace dusty
