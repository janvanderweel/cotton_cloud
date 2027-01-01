/*
  ==============================================================================

    Hints.h

    One plain-language line for every control, shown in the footer while the
    pointer is over it. Keep each hint to a sentence or two: say what the
    control does to the sound, in everyday words, and explain a term the first
    time it comes up.

    Hints are looked up by parameter ID. Channel B uses the same hint as
    channel A, so a "_B" ending is ignored.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

namespace dusty {

inline juce::String hintFor(juce::String id) {
  if (id.endsWith("_B"))
    id = id.dropLastCharacters(2);
  else if (id == "WAVE_A")
    id = "WAVE";

  struct Hint {
    const char *id;
    const char *text;
  };

  static const Hint hints[] = {
      // oscillator
      {"WAVE", "The basic shape of the sound. Sine is smooth, triangle is "
               "soft, saw is buzzy, square is hollow, pulses are thin."},
      {"TUNE", "Moves the pitch up or down in whole notes (semitones)."},
      {"FINE", "Nudges the pitch in tiny steps (cents). Two layers slightly "
               "apart sound wide and alive."},
      {"PAN", "Places this layer left or right in the stereo picture."},

      // envelope
      {"ENV_VIEW", "Chooses which envelope the four sliders under the curve "
                   "edit. AMP shapes the volume of the note, FILT shapes the "
                   "brightness of the filter."},
      {"ATTACK", "How long the sound takes to fade in after you press a key. "
                 "Short is punchy, long is a slow swell."},
      {"DECAY", "How long the sound takes to settle from its first peak down "
                "to the sustain level."},
      {"SUSTAIN", "The level the sound holds for as long as you keep the key "
                  "down."},
      {"RELEASE", "How long the sound keeps ringing after you let go of the "
                  "key."},

      // filter
      {"FILTER_ATK", "How long the filter takes to open after you press a "
                     "key. Short is a sharp pluck, long is a slow sweep."},
      {"FILTER_DCY", "How long the filter takes to fall from its peak down to "
                     "the sustain level."},
      {"FILTER_SUS", "Where the filter rests for as long as you keep the key "
                     "down."},
      {"FILTER_REL", "How long the filter keeps moving after you let go of "
                     "the key."},
      {"FILTER_TYPE", "How the filter cuts. LP lets the lows through (warm), "
                      "HP lets the highs through (thin), BP keeps a band, "
                      "NOTCH removes one."},
      {"CUTOFF", "Where the filter starts cutting the sound. Lower is darker "
                 "and softer, higher is brighter."},
      {"RESONANCE", "Boosts the sound right at the cutoff. A little adds bite, "
                    "a lot starts to whistle."},
      {"FILTER_ENV", "How much each note opens (or, below zero, closes) the "
                     "filter as it plays."},
      {"KEY_TRACK", "Makes the filter follow the key you play, so high notes "
                    "stay as bright as low ones."},

      // texture
      {"OVERTONE", "Adds extra tones on top of the note for a richer, "
                   "shimmering sound."},
      {"OVERTONE_BRIGHT", "Chooses which overtones are loudest. Higher favours "
                          "the shiny top ones, lower keeps them soft."},
      {"OVERTONE_BALANCE", "Picks the overtone flavour. Odd is hollow and "
                           "reedy, even is fuller and rounder."},
      {"OVERTONE_COUNT", "How many overtones are added, from 1 to 6."},
      {"NOISE", "Mixes in a soft hiss for breath, air and grit."},

      // mix and the slow movement (the LFO)
      {"MIX", "Blends the two layers. The top is only A, the bottom is only "
              "B."},
      {"MIX_DEPTH", "How far the slow movement may swing the A/B fader. The "
                    "main layer's filter envelope scales it, so the drift "
                    "is strongest as the note opens and settles as it "
                    "closes. At zero nothing moves."},
      {"RATE_MODE", "How the speed of the movement is set. BEAT follows the "
                    "song tempo in note lengths, RATIO fits cycles into bars, "
                    "TIME is a free speed in Hz."},
      {"RATE_DIV", "How long one cycle of the movement lasts, in note "
                   "lengths. Shorter notes are faster."},
      {"RATE_FEEL", "Bends the timing. Normal is even, dotted rolls along "
                    "more slowly, triplet bounces faster."},
      {"RATE_CYCLES", "How many cycles of the movement happen in the number "
                      "of bars you pick."},
      {"RATE_BARS", "The number of bars the cycles are spread over. Three "
                    "cycles over four bars drifts against the beat."},
      {"RATE_HZ", "The speed in cycles per second. It ignores the song "
                  "tempo."},
      {"MIX_SHAPE", "Changes how the movement swings. Below zero it snaps "
                    "through the middle, above zero it lingers at the ends."},
      {"MIX_SPREAD", "Gives every note its own point in the movement, so the "
                     "notes of a chord move against each other."},
      {"MIX_RANDOM", "Lets the depth and speed wander a little, so the "
                     "movement never repeats exactly."},
      {"TIDE", "Makes A and B brighten and darken in opposite directions "
               "along with the movement."},
      {"TIDE_PITCH", "Lets the movement bend layer B's pitch up or down. "
                     "Great together with Osc Sync."},

      // ferment
      {"FERMENT", "Lets every note fall apart as it sounds: it starts clean, "
                  "then darkens, crumbles and wavers. At zero notes stay "
                  "fresh."},
      {"FERMENT_TIME", "How long a note takes to ferment, from one second "
                       "to half a minute. Each new note starts fresh."},

      // wander
      {"WANDER", "Lets every note slowly wander on its own, so sounds keep "
                 "changing and never repeat. Each layer and each note goes "
                 "its own way. At zero nothing moves."},
      {"WANDER_TIME", "How long one wander takes, from 2 seconds to a "
                      "minute. Turn right for slower."},
      {"WANDER_CUTOFF", "Lets the wander open and close the filter."},
      {"WANDER_TEXTURE", "Lets the wander brighten and dull the overtones."},
      {"WANDER_ENV", "Lets the wander change how deep the filter envelope "
                     "sweeps on each note. Needs an ENV amount above zero "
                     "on the layer."},

      // tape memory
      {"TAPE_LOOP", "How long the tape loop is, in note lengths of the song "
                    "tempo. What you play comes back one loop later."},
      {"TAPE_AGE", "How fast old passes fade. Low remembers for a long time, "
                   "high lets each pass get darker and softer, then vanish."},
      {"TAPE_WOBBLE", "Slow pitch drift and flutter, like worn tape."},
      {"TAPE_MIX", "How much of the tape you hear. At zero the tape is off, "
                   "but it keeps listening."},
      {"TAPE_FREEZE", "Stops new sound going onto the tape and holds what is "
                      "on it, so you can keep one moment as a drone. Wobble "
                      "still drifts it."},

      // playing
      {"VOICE_MODE", "Poly lets you play chords. Mono plays one note at a "
                     "time, which suits basses and leads."},
      {"GLIDE", "Slides the pitch from one note to the next. At zero it is "
                "off."},
      {"SYNC", "Locks layer B to layer A's pitch cycle. Tune B higher for a "
               "ripping, classic sync lead sound."},
      {"VEL_AMP", "How much the force of your keypress changes the loudness. "
                  "At zero every note is equally loud."},
      {"VEL_FILTER", "How much the force of your keypress changes the "
                     "brightness. Harder hits sound brighter."},
      {"THICK", "Adds slightly detuned copies of this layer, so one note "
                "sounds like several playing together. Off at zero."},
      {"SUB", "Adds a soft tone an octave below this layer, for weight "
              "underneath."},
      {"DRIVE", "Warms up and thickens the sound with gentle distortion."},
      {"MASTER", "The overall loudness, after everything else. Use it to make "
                 "one sound sit at the same level as another."},
      {"BEND_RANGE", "How far the pitch wheel on your keyboard bends the "
                     "note, up or down."},
      {"SWAY", "Lets the slow movement walk the two layers across the stereo "
               "picture, each one the opposite way."},
      {"MIX_MODE", "What the far end of the fader gives you: layer B on its "
                   "own, the two layers multiplied into a bell-like ring, or "
                   "layer A shaping layer B into metallic FM tones."},

      // presets
      {"PRESET_PREV", "Go to the previous preset."},
      {"PRESET_NEXT", "Go to the next preset."},
      {"PRESET_SAVE", "Save the current sound as your own preset."},
      {"PRESET_COMPARE", "Flips between what you have now and the preset as "
                         "it was saved, so you can hear what you changed."},
      {"SHUFFLE_DICE", "Shakes up the texture and movement settings and leaves "
                       "the rest alone. COMPARE puts them back."},
      {"SHUFFLE_AMOUNT", "How far a shuffle moves things. Low nudges the "
                         "sound, high rethinks it."},
      {"PRESET_DISPLAY", "Click to pick a preset from the list."},
  };

  for (const auto &hint : hints)
    if (id == hint.id)
      return hint.text;

  return {};
}

/** The stages of the signal path, as shown in the footer. */
enum FlowStage : int {
  flowOsc = 1,
  flowTexture = 2,
  flowFilter = 4,
  flowAmp = 8,
  flowPan = 16,
  flowMix = 32,
  flowDrive = 64,
  flowTape = 128,
  flowFerment = 256,
  flowMaster = 512
};

/** The stages a control acts on, so the footer can light them up while the
    pointer is over it. */
inline int flowStagesFor(juce::String id) {
  if (id.endsWith("_B"))
    id = id.dropLastCharacters(2);

  if (id == "WAVE_A" || id == "WAVE" || id == "TUNE" || id == "FINE" ||
      id == "SYNC" || id == "GLIDE" || id == "VOICE_MODE" ||
      id == "TIDE_PITCH" || id == "BEND_RANGE")
    return flowOsc;

  if (id == "THICK" || id == "SUB")
    return flowOsc;

  if (id.startsWith("OVERTONE") || id == "NOISE")
    return flowTexture;

  if (id.startsWith("FILTER_") || id == "CUTOFF" || id == "RESONANCE" ||
      id == "KEY_TRACK" || id == "VEL_FILTER")
    return flowFilter;

  if (id == "ATTACK" || id == "DECAY" || id == "SUSTAIN" ||
      id == "RELEASE" || id == "VEL_AMP")
    return flowAmp;

  // the view switch acts on both envelopes
  if (id == "ENV_VIEW")
    return flowFilter | flowAmp;

  if (id == "PAN")
    return flowPan;

  if (id == "MIX" || id.startsWith("MIX_") || id.startsWith("RATE_"))
    return flowMix;

  // the tide moves the filter and the overtones along with the mix
  if (id == "TIDE")
    return flowFilter | flowTexture;

  if (id == "SWAY")
    return flowPan;

  if (id == "MIX_MODE")
    return flowMix;

  if (id == "DRIVE")
    return flowDrive;

  if (id.startsWith("FERMENT"))
    return flowFerment;

  if (id == "WANDER" || id == "WANDER_TIME")
    return flowFilter | flowTexture;

  if (id == "WANDER_CUTOFF" || id == "WANDER_ENV")
    return flowFilter;

  if (id == "WANDER_TEXTURE")
    return flowTexture;

  if (id.startsWith("TAPE_"))
    return flowTape;

  if (id == "MASTER")
    return flowMaster;

  return 0;
}

} // namespace dusty
