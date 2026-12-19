/*
  ==============================================================================

    DustyLookAndFeel.h

    Flat, minimal hardware-style look inspired by Teenage Engineering:
    warm off-white chassis, hairline rules, tiny tracked-out labels,
    flat knobs with thin value arcs and a single orange accent.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

namespace dusty {

namespace palette {
inline constexpr juce::uint32 body = 0xffdedbd3;
inline constexpr juce::uint32 band = 0xffd2cfc7;
inline constexpr juce::uint32 knobFill = 0xffe9e6de;
inline constexpr juce::uint32 ink = 0xff23231f;
inline constexpr juce::uint32 accent = 0xffff4d00;
inline constexpr juce::uint32 screen = 0xff1c1d18;
inline constexpr juce::uint32 screenInk = 0xffb8c3a7;
} // namespace palette

inline juce::Colour colour(juce::uint32 argb) { return juce::Colour(argb); }

enum class KnobStyle { continuous = 0, bipolar = 1, stepped = 2 };

// Component properties used to tell the shared look and feel how a particular
// slider should be drawn.
inline constexpr const char *knobStyleProperty = "dustyKnobStyle";
inline constexpr const char *defaultProportionProperty =
    "dustyDefaultProportion";
inline constexpr const char *dimmedProperty = "dustyDimmed";
inline constexpr const char *activeProperty = "dustyActive";

// A vertical slider draws as a long A/B fader when this is set, and as a
// short envelope slider otherwise.
inline constexpr const char *faderProperty = "dustyFader";

// A vertical slider drawn as a wide filled bar, for an amount that sits
// beside a fader (the LFO depth).
inline constexpr const char *barProperty = "dustyBar";

// A horizontal slider with this many segments draws as a segmented bar, one
// cell per value (the overtone count).
inline constexpr const char *segmentsProperty = "dustySegments";

// Proportions (0..1) used to show a modulation range and its live position on
// the MIX slider.
inline constexpr const char *modMinProperty = "dustyModMin";
inline constexpr const char *modMaxProperty = "dustyModMax";
inline constexpr const char *modPositionProperty = "dustyModPosition";

/** A tiny 5x7 bitmap alphabet for the wordmark and other hardware-style
    micro-details. Everything is drawn as whole squares, so the type stays
    crisp at every scale and keeps the chunky look of the reference art.
*/
namespace pixel {
/** Width in pixels of a string drawn at the given pixel size. */
int textWidth(const juce::String &text, int pixelSize, int letterGap = 1);

/** Draws uppercase bitmap text. Lowercase input is folded to uppercase. */
void drawText(juce::Graphics &, const juce::String &text, juce::Colour,
              juce::Rectangle<int> area, int pixelSize, int letterGap = 1,
              juce::Justification = juce::Justification::centredLeft);

/** The little pixel cloud with a dithered belly, echoing the halftone
    details of old CRT artwork. */
void drawCloud(juce::Graphics &, juce::Colour, juce::Rectangle<int> area,
               int pixelSize = 2);
} // namespace pixel

class LookAndFeel : public juce::LookAndFeel_V4 {
public:
  LookAndFeel() = default;

  void drawRotarySlider(juce::Graphics &, int x, int y, int width, int height,
                        float sliderPosProportional, float rotaryStartAngle,
                        float rotaryEndAngle, juce::Slider &) override;

  void drawLinearSlider(juce::Graphics &, int x, int y, int width, int height,
                        float sliderPos, float minSliderPos,
                        float maxSliderPos, juce::Slider::SliderStyle,
                        juce::Slider &) override;

  int getSliderThumbRadius(juce::Slider &) override;

  void drawButtonBackground(juce::Graphics &, juce::Button &,
                            const juce::Colour &backgroundColour,
                            bool shouldDrawButtonAsHighlighted,
                            bool shouldDrawButtonAsDown) override;

  void drawButtonText(juce::Graphics &, juce::TextButton &,
                      bool shouldDrawButtonAsHighlighted,
                      bool shouldDrawButtonAsDown) override;

  juce::Font getTextButtonFont(juce::TextButton &, int buttonHeight) override;

  juce::Font getPopupMenuFont() override;

  static juce::Font sans(float height, bool bold = false);
  static juce::Font mono(float height);

  /** The width drawTracked() needs for the text. */
  static float trackedWidth(const juce::String &text, const juce::Font &,
                            float tracking);

  /** Draws uppercase-style text with manual tracking (letter spacing),
      which JUCE's drawText does not offer. */
  static void drawTracked(juce::Graphics &, const juce::String &text,
                          const juce::Font &, juce::Colour,
                          juce::Rectangle<int> area, juce::Justification,
                          float tracking);

private:
  void drawVerticalSlider(juce::Graphics &, int x, int y, int width,
                          int height, float sliderPos, juce::Slider &);
  void drawSegmentedSlider(juce::Graphics &, int x, int y, int width,
                           int height, juce::Slider &);

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LookAndFeel)
};

} // namespace dusty
