/*
  ==============================================================================

    PresetManager.cpp

  ==============================================================================
*/

#include "PresetManager.h"
#include "MixModulation.h"
#include "Parameters.h"

#include <algorithm>
#include <cmath>

namespace {

struct FactoryPreset {
  const char *group; // menu section; empty for no header
  const char *name;
  std::vector<std::pair<const char *, float>> values;
};

// Plain parameter values by ID. Parameters left out use their defaults.
// MIX_RATE is an index into dusty::legacyMixRates(); it is converted to the
// RATE_* parameters when the preset list is built.
const std::vector<FactoryPreset> &factoryPresets() {
  static const std::vector<FactoryPreset> presets = {
    {"", "INIT", {}},

    // the A/B crossfade and TIDE
    {"PADS", "VELVET NEBULA",
     {
      {"WAVE_A", 1.0f}, {"ATTACK", 2.8f}, {"DECAY", 2.4f}, {"SUSTAIN", 0.8f},
      {"RELEASE", 4.5f}, {"CUTOFF", 1600.0f}, {"RESONANCE", 0.18f},
      {"OVERTONE", 0.2f}, {"OVERTONE_BRIGHT", 0.25f}, {"NOISE", 0.015f},
      {"PAN", -0.3f}, {"ATTACK_B", 3.8f}, {"DECAY_B", 2.0f},
      {"SUSTAIN_B", 0.75f}, {"RELEASE_B", 5.0f}, {"CUTOFF_B", 800.0f},
      {"RESONANCE_B", 0.12f}, {"OVERTONE_B", 0.12f},
      {"OVERTONE_BRIGHT_B", 0.2f}, {"NOISE_B", 0.02f}, {"PAN_B", 0.3f},
      {"MIX_DEPTH", 0.35f}, {"RATE_DIV", 1.0f}, {"MIX_RANDOM", 0.25f},
      {"TIDE", 0.35f}, {"VEL_AMP", 0.55f}, {"VEL_FILTER", 0.65f},
      {"MIX_SPREAD", 0.5f}, {"MIX_SHAPE", 0.25f}, {"TAPE_LOOP", 4.0f},
      {"TAPE_AGE", 0.3f}, {"TAPE_WOBBLE", 0.3f}, {"TAPE_MIX", 0.3f},
      {"WANDER", 0.25f}, {"WANDER_TIME", 20.0f},
     }},
    // LP12 strings, SPREAD and WANDER across a chord
    {"PADS", "WOOL STRINGS",
     {
      {"MASTER", -1.0f},
      {"WAVE_A", 2.0f}, {"ATTACK", 0.8f}, {"DECAY", 0.8f},
      {"SUSTAIN", 0.85f}, {"RELEASE", 1.6f}, {"CUTOFF", 3200.0f},
      {"RESONANCE", 0.08f}, {"FILTER_TYPE", 1.0f}, {"FINE", -12.0f},
      {"KEY_TRACK", 0.4f}, {"PAN", -0.5f}, {"WAVE_B", 2.0f},
      {"ATTACK_B", 0.9f}, {"DECAY_B", 0.8f}, {"SUSTAIN_B", 0.85f},
      {"RELEASE_B", 1.7f}, {"CUTOFF_B", 3200.0f}, {"RESONANCE_B", 0.08f},
      {"FILTER_TYPE_B", 1.0f}, {"OVERTONE_B", 0.12f},
      {"OVERTONE_BRIGHT_B", 0.35f}, {"FINE_B", 12.0f}, {"KEY_TRACK_B", 0.4f},
      {"PAN_B", 0.5f}, {"MIX", 0.5f}, {"MIX_DEPTH", 0.15f},
      {"RATE_DIV", 4.0f}, {"MIX_RANDOM", 0.3f}, {"TIDE", 0.3f},
      {"MIX_SPREAD", 0.5f}, {"VEL_AMP", 0.5f}, {"VEL_FILTER", 0.6f},
      {"WANDER", 0.35f}, {"WANDER_TIME", 9.0f},
     }},
    // high-pass filter and noise air
    {"PADS", "HALO CHOIR",
     {
      {"WAVE_A", 1.0f}, {"ATTACK", 1.6f}, {"DECAY", 1.2f}, {"SUSTAIN", 0.9f},
      {"RELEASE", 3.4f}, {"CUTOFF", 420.0f}, {"RESONANCE", 0.1f},
      {"FILTER_TYPE", 3.0f}, {"OVERTONE", 0.25f}, {"OVERTONE_BRIGHT", 0.55f},
      {"NOISE", 0.12f}, {"PAN", -0.25f}, {"WAVE_B", 0.0f},
      {"ATTACK_B", 2.2f}, {"DECAY_B", 1.4f}, {"SUSTAIN_B", 0.9f},
      {"RELEASE_B", 3.8f}, {"CUTOFF_B", 300.0f}, {"FILTER_TYPE_B", 3.0f},
      {"NOISE_B", 0.18f}, {"PAN_B", 0.25f}, {"MIX", 0.45f},
      {"MIX_DEPTH", 0.2f}, {"RATE_DIV", 2.0f}, {"TIDE", 0.25f},
      {"MIX_SPREAD", 0.6f}, {"VEL_AMP", 0.4f}, {"MASTER", 8.0f},
     }},
    // band-pass formants moving with TIDE
    {"PADS", "VOWEL DRIFT",
     {
      {"WAVE_A", 2.0f}, {"ATTACK", 1.2f}, {"DECAY", 1.0f},
      {"SUSTAIN", 0.85f}, {"RELEASE", 2.6f}, {"CUTOFF", 700.0f},
      {"RESONANCE", 0.5f}, {"FILTER_TYPE", 2.0f}, {"OVERTONE", 0.3f},
      {"OVERTONE_BRIGHT", 0.4f}, {"PAN", -0.35f}, {"WAVE_B", 2.0f},
      {"ATTACK_B", 1.4f}, {"SUSTAIN_B", 0.85f}, {"RELEASE_B", 2.8f},
      {"CUTOFF_B", 1500.0f}, {"RESONANCE_B", 0.45f}, {"FILTER_TYPE_B", 2.0f},
      {"OVERTONE_B", 0.3f}, {"PAN_B", 0.35f}, {"MIX", 0.5f},
      {"MIX_DEPTH", 0.4f}, {"RATE_DIV", 2.0f}, {"TIDE", 0.7f},
      {"MIX_SPREAD", 0.4f}, {"VEL_FILTER", 0.4f}, {"MASTER", 3.0f},
     }},
    // SWAY walking the layers across the stereo picture
    {"PADS", "WIDE SWAY",
     {
      {"MASTER", -1.0f},
      {"PAN", -0.2f}, {"PAN_B", 0.2f},
      {"WAVE_A", 2.0f}, {"ATTACK", 1.8f}, {"DECAY", 1.5f}, {"SUSTAIN", 0.8f},
      {"RELEASE", 3.6f}, {"CUTOFF", 1800.0f}, {"RESONANCE", 0.12f},
      {"OVERTONE", 0.22f}, {"OVERTONE_BRIGHT", 0.4f}, {"FINE", -6.0f},
      {"WAVE_B", 1.0f}, {"ATTACK_B", 2.0f}, {"DECAY_B", 1.5f},
      {"SUSTAIN_B", 0.8f}, {"RELEASE_B", 3.8f}, {"CUTOFF_B", 1400.0f},
      {"OVERTONE_B", 0.18f}, {"FINE_B", 6.0f}, {"MIX", 0.5f},
      {"MIX_DEPTH", 0.2f}, {"RATE_DIV", 1.0f}, {"SWAY", 0.8f},
      {"MIX_SPREAD", 0.7f}, {"TIDE", 0.2f}, {"VEL_AMP", 0.45f},
      {"WANDER", 0.2f}, {"WANDER_TIME", 16.0f},
     }},
    // THICK on both layers, for one note that sounds like many
    {"PADS", "THICK HAZE",
     {
      {"WAVE_A", 2.0f}, {"ATTACK", 2.4f}, {"DECAY", 1.2f},
      {"SUSTAIN", 0.85f}, {"RELEASE", 3.6f}, {"CUTOFF", 2200.0f},
      {"RESONANCE", 0.1f}, {"THICK", 0.55f}, {"OVERTONE", 0.15f},
      {"PAN", -0.2f}, {"WAVE_B", 2.0f}, {"ATTACK_B", 2.6f},
      {"SUSTAIN_B", 0.85f}, {"RELEASE_B", 3.4f}, {"CUTOFF_B", 1600.0f},
      {"THICK_B", 0.4f}, {"SUB_B", 0.25f}, {"PAN_B", 0.2f}, {"MIX", 0.45f},
      {"MIX_DEPTH", 0.12f}, {"RATE_DIV", 0.0f}, {"VEL_AMP", 0.5f},
      {"TAPE_LOOP", 3.0f}, {"TAPE_AGE", 0.4f}, {"TAPE_MIX", 0.2f},
      {"MASTER", -1.5f},
     }},

    // velocity response
    {"KEYS & PLUCKS", "WARM KEYS",
     {
      {"MASTER", 5.0f},
      {"WAVE_A", 2.0f}, {"ATTACK", 0.01f}, {"DECAY", 1.1f},
      {"SUSTAIN", 0.3f}, {"RELEASE", 0.7f}, {"CUTOFF", 1800.0f},
      {"RESONANCE", 0.12f}, {"OVERTONE", 0.25f}, {"OVERTONE_BRIGHT", 0.35f},
      {"KEY_TRACK", 0.5f}, {"PAN", -0.3f}, {"WAVE_B", 0.0f},
      {"ATTACK_B", 0.01f}, {"DECAY_B", 0.9f}, {"SUSTAIN_B", 0.25f},
      {"RELEASE_B", 0.6f}, {"CUTOFF_B", 1200.0f}, {"PAN_B", 0.3f},
      {"MIX", 0.4f}, {"VEL_AMP", 0.85f}, {"VEL_FILTER", 0.8f},
      {"FILTER_ENV", 0.35f}, {"FILTER_DCY", 0.5f},
     }},
    // the partial faders used as drawbars
    {"KEYS & PLUCKS", "TONEWHEEL",
     {
      {"PAN", -0.25f}, {"PAN_B", 0.25f},
      {"WAVE_A", 0.0f}, {"ATTACK", 0.01f}, {"DECAY", 0.3f},
      {"SUSTAIN", 1.0f}, {"RELEASE", 0.2f}, {"CUTOFF", 6000.0f},
      {"OVERTONE", 0.85f}, {"OVERTONE_BRIGHT", 0.75f}, {"PARTIAL_1", 1.0f},
      {"PARTIAL_2", 0.25f}, {"PARTIAL_3", 0.8f}, {"PARTIAL_4", 0.15f},
      {"PARTIAL_5", 0.55f}, {"PARTIAL_6", 0.1f}, {"WAVE_B", 0.0f},
      {"ATTACK_B", 0.01f}, {"DECAY_B", 0.3f}, {"SUSTAIN_B", 1.0f},
      {"RELEASE_B", 0.2f}, {"CUTOFF_B", 6000.0f}, {"OVERTONE_B", 0.6f},
      {"OVERTONE_BRIGHT_B", 0.7f}, {"PARTIAL_1_B", 1.0f},
      {"PARTIAL_2_B", 0.1f}, {"PARTIAL_3_B", 0.6f}, {"PARTIAL_4_B", 0.1f},
      {"PARTIAL_5_B", 0.3f}, {"PARTIAL_6_B", 0.05f}, {"MIX", 0.35f},
      {"VEL_AMP", 0.5f}, {"MASTER", -4.5f},
     }},
    // odd partials only
    {"KEYS & PLUCKS", "GLASS BELL",
     {
      {"PAN", -0.3f}, {"PAN_B", 0.3f},
      {"WAVE_A", 0.0f}, {"ATTACK", 0.01f}, {"DECAY", 1.6f},
      {"SUSTAIN", 0.0f}, {"RELEASE", 1.4f}, {"CUTOFF", 7000.0f},
      {"OVERTONE", 0.7f}, {"OVERTONE_BRIGHT", 0.8f}, {"PARTIAL_1", 0.0f},
      {"PARTIAL_2", 1.0f}, {"PARTIAL_3", 0.0f}, {"PARTIAL_4", 0.7f},
      {"PARTIAL_5", 0.0f}, {"PARTIAL_6", 0.45f}, {"WAVE_B", 0.0f},
      {"ATTACK_B", 0.01f}, {"DECAY_B", 2.0f}, {"SUSTAIN_B", 0.0f},
      {"RELEASE_B", 1.8f}, {"CUTOFF_B", 7000.0f}, {"OVERTONE_B", 0.5f},
      {"TUNE_B", 12.0f}, {"MIX", 0.3f}, {"VEL_AMP", 0.7f},
      {"VEL_FILTER", 0.5f}, {"MASTER", -1.0f},
     }},
    // band-pass pluck
    {"KEYS & PLUCKS", "WOOD PLUCK",
     {
      {"PAN", -0.2f}, {"PAN_B", 0.2f},
      {"WAVE_A", 3.0f}, {"ATTACK", 0.01f}, {"DECAY", 0.35f},
      {"SUSTAIN", 0.0f}, {"RELEASE", 0.3f}, {"CUTOFF", 900.0f},
      {"RESONANCE", 0.15f}, {"FILTER_TYPE", 2.0f}, {"OVERTONE", 0.2f},
      {"NOISE", 0.05f}, {"KEY_TRACK", 0.6f}, {"WAVE_B", 1.0f},
      {"ATTACK_B", 0.01f}, {"DECAY_B", 0.3f}, {"SUSTAIN_B", 0.0f},
      {"RELEASE_B", 0.25f}, {"CUTOFF_B", 1400.0f}, {"FILTER_TYPE_B", 2.0f},
      {"MIX", 0.35f}, {"VEL_AMP", 0.8f}, {"VEL_FILTER", 0.6f},
      {"MASTER", 6.5f},
     }},
    // the note holds while the filter envelope plucks
    {"KEYS & PLUCKS", "PLUCK SWEEP",
     {
      {"PAN", -0.25f}, {"PAN_B", 0.25f},
      {"WAVE_A", 2.0f}, {"ATTACK", 0.01f}, {"DECAY", 1.2f},
      {"SUSTAIN", 0.7f}, {"RELEASE", 0.8f}, {"CUTOFF", 400.0f},
      {"RESONANCE", 0.3f}, {"FILTER_ENV", 0.75f}, {"FILTER_ATK", 0.01f},
      {"FILTER_DCY", 0.35f}, {"FILTER_SUS", 0.0f}, {"FILTER_REL", 0.3f},
      {"OVERTONE", 0.2f}, {"KEY_TRACK", 0.4f}, {"WAVE_B", 2.0f},
      {"ATTACK_B", 0.01f}, {"DECAY_B", 1.0f}, {"SUSTAIN_B", 0.65f},
      {"RELEASE_B", 0.7f}, {"CUTOFF_B", 500.0f}, {"FILTER_ENV_B", 0.6f},
      {"FILTER_ATK_B", 0.01f}, {"FILTER_DCY_B", 0.3f},
      {"FILTER_SUS_B", 0.0f}, {"FINE_B", 7.0f}, {"MIX", 0.4f},
      {"VEL_FILTER", 0.7f},
     }},
    // MIX MODE on RING, where the two layers multiply
    {"KEYS & PLUCKS", "RING BELL",
     {
      {"PAN", -0.3f}, {"PAN_B", 0.3f},
      {"MIX_MODE", 1.0f}, {"WAVE_A", 0.0f}, {"ATTACK", 0.01f},
      {"DECAY", 1.8f}, {"SUSTAIN", 0.0f}, {"RELEASE", 1.6f},
      {"CUTOFF", 8000.0f}, {"WAVE_B", 0.0f}, {"ATTACK_B", 0.01f},
      {"DECAY_B", 1.8f}, {"SUSTAIN_B", 0.0f}, {"RELEASE_B", 1.6f},
      {"CUTOFF_B", 8000.0f}, {"TUNE_B", 6.0f}, {"FINE_B", 8.0f},
      {"MIX", 0.75f}, {"MIX_DEPTH", 0.25f}, {"RATE_DIV", 3.0f},
      {"VEL_AMP", 0.6f}, {"TAPE_LOOP", 2.0f}, {"TAPE_AGE", 0.45f},
      {"TAPE_MIX", 0.25f}, {"MASTER", -1.0f},
     }},

    // overtones on a round bass
    {"BASS", "DUSTY BASS",
     {
      {"WAVE_A", 2.0f}, {"ATTACK", 0.01f}, {"DECAY", 0.5f},
      {"SUSTAIN", 0.6f}, {"RELEASE", 0.35f}, {"CUTOFF", 420.0f},
      {"RESONANCE", 0.2f}, {"OVERTONE", 0.35f}, {"OVERTONE_BRIGHT", 0.3f},
      {"PARTIAL_4", 0.5f}, {"PARTIAL_5", 0.3f}, {"PARTIAL_6", 0.15f},
      {"KEY_TRACK", 0.3f}, {"WAVE_B", 3.0f}, {"ATTACK_B", 0.01f},
      {"DECAY_B", 0.45f}, {"SUSTAIN_B", 0.55f}, {"RELEASE_B", 0.3f},
      {"CUTOFF_B", 300.0f}, {"TUNE_B", -12.0f}, {"MIX", 0.32f},
      {"VEL_AMP", 0.6f}, {"VEL_FILTER", 0.5f}, {"DRIVE", 0.2f},
      {"MASTER", 2.0f},
     }},
    // mono, glide, a filter envelope that snaps shut
    {"BASS", "ACID LINE",
     {
      {"MASTER", 3.0f},
      {"VOICE_MODE", 1.0f}, {"GLIDE", 0.12f}, {"WAVE_A", 2.0f},
      {"ATTACK", 0.01f}, {"DECAY", 0.3f}, {"SUSTAIN", 0.5f},
      {"RELEASE", 0.2f}, {"CUTOFF", 300.0f}, {"RESONANCE", 0.72f},
      {"FILTER_ENV", 0.8f}, {"FILTER_ATK", 0.01f}, {"FILTER_DCY", 0.18f},
      {"FILTER_SUS", 0.0f}, {"FILTER_REL", 0.15f}, {"KEY_TRACK", 0.5f},
      {"WAVE_B", 2.0f}, {"ATTACK_B", 0.01f}, {"DECAY_B", 0.3f},
      {"SUSTAIN_B", 0.5f}, {"RELEASE_B", 0.2f}, {"CUTOFF_B", 300.0f},
      {"RESONANCE_B", 0.6f}, {"FILTER_ENV_B", 0.7f}, {"FILTER_ATK_B", 0.01f},
      {"FILTER_DCY_B", 0.18f}, {"FILTER_SUS_B", 0.0f}, {"FINE_B", -8.0f},
      {"MIX", 0.4f}, {"VEL_FILTER", 0.6f}, {"DRIVE", 0.35f},
     }},
    // shark-tooth wave, dotted-eighth LFO
    {"BASS", "WOBBLE BASS",
     {
      {"WAVE_A", 4.0f}, {"ATTACK", 0.01f}, {"DECAY", 0.6f},
      {"SUSTAIN", 0.7f}, {"RELEASE", 0.3f}, {"CUTOFF", 500.0f},
      {"RESONANCE", 0.45f}, {"KEY_TRACK", 0.4f}, {"WAVE_B", 4.0f},
      {"ATTACK_B", 0.01f}, {"DECAY_B", 0.6f}, {"SUSTAIN_B", 0.7f},
      {"RELEASE_B", 0.3f}, {"CUTOFF_B", 1600.0f}, {"RESONANCE_B", 0.4f},
      {"FINE_B", -5.0f}, {"MIX", 0.5f}, {"MIX_DEPTH", 0.5f},
      {"RATE_DIV", 6.0f}, {"RATE_FEEL", 1.0f}, {"TIDE", 0.6f},
      {"DRIVE", 0.3f}, {"MASTER", 2.5f},
     }},
    // hard sync swept by TIDE PITCH
    {"BASS", "SYNC GROWL",
     {
      {"MASTER", 1.5f},
      {"SYNC", 1.0f}, {"WAVE_A", 2.0f}, {"ATTACK", 0.01f}, {"DECAY", 0.5f},
      {"SUSTAIN", 0.7f}, {"RELEASE", 0.25f}, {"CUTOFF", 900.0f},
      {"RESONANCE", 0.25f}, {"WAVE_B", 2.0f}, {"ATTACK_B", 0.01f},
      {"DECAY_B", 0.5f}, {"SUSTAIN_B", 0.7f}, {"RELEASE_B", 0.25f},
      {"CUTOFF_B", 1800.0f}, {"TUNE_B", 7.0f}, {"MIX", 0.7f},
      {"MIX_DEPTH", 0.3f}, {"RATE_DIV", 5.0f}, {"TIDE_PITCH", 7.0f},
      {"VEL_FILTER", 0.5f}, {"DRIVE", 0.25f},
     }},
    // SUB for weight under a clean bass
    {"BASS", "COTTON SUB",
     {
      {"WAVE_A", 0.0f}, {"ATTACK", 0.01f}, {"DECAY", 0.4f},
      {"SUSTAIN", 0.85f}, {"RELEASE", 0.25f}, {"CUTOFF", 700.0f},
      {"SUB", 0.8f}, {"WAVE_B", 1.0f}, {"ATTACK_B", 0.01f},
      {"DECAY_B", 0.4f}, {"SUSTAIN_B", 0.8f}, {"RELEASE_B", 0.25f},
      {"CUTOFF_B", 500.0f}, {"SUB_B", 0.5f}, {"MIX", 0.3f},
      {"VEL_AMP", 0.5f}, {"MASTER", -2.0f},
     }},
    // MIX MODE on FM, layer A shaping layer B
    {"BASS", "FM BASS",
     {
      {"MIX_MODE", 2.0f}, {"WAVE_A", 2.0f}, {"ATTACK", 0.01f},
      {"DECAY", 0.45f}, {"SUSTAIN", 0.35f}, {"RELEASE", 0.25f},
      {"CUTOFF", 1200.0f}, {"FILTER_ENV", 0.5f}, {"FILTER_DCY", 0.3f},
      {"FILTER_SUS", 0.1f}, {"ATTACK_B", 0.01f}, {"DECAY_B", 0.5f},
      {"SUSTAIN_B", 0.7f}, {"RELEASE_B", 0.3f}, {"CUTOFF_B", 4000.0f},
      {"MIX", 0.8f}, {"VEL_FILTER", 0.6f}, {"DRIVE", 0.2f}, {"MASTER", 3.0f},
     }},

    // drive and glide
    {"LEADS", "MINI LEAD",
     {
      {"VOICE_MODE", 1.0f}, {"GLIDE", 0.08f}, {"WAVE_A", 2.0f},
      {"ATTACK", 0.02f}, {"DECAY", 0.5f}, {"SUSTAIN", 0.8f},
      {"RELEASE", 0.3f}, {"CUTOFF", 2400.0f}, {"RESONANCE", 0.2f},
      {"OVERTONE", 0.2f}, {"THICK", 0.3f}, {"WAVE_B", 2.0f},
      {"ATTACK_B", 0.02f}, {"DECAY_B", 0.5f}, {"SUSTAIN_B", 0.8f},
      {"RELEASE_B", 0.3f}, {"CUTOFF_B", 2000.0f}, {"FINE_B", -7.0f},
      {"MIX", 0.45f}, {"VEL_FILTER", 0.4f}, {"DRIVE", 0.45f},
      {"MASTER", -1.0f},
     }},
    // hard sync
    {"LEADS", "SYNC LEAD",
     {
      {"SYNC", 1.0f}, {"VOICE_MODE", 1.0f}, {"GLIDE", 0.05f},
      {"WAVE_A", 2.0f}, {"ATTACK", 0.02f}, {"DECAY", 0.4f},
      {"SUSTAIN", 0.85f}, {"RELEASE", 0.25f}, {"CUTOFF", 3000.0f},
      {"WAVE_B", 2.0f}, {"ATTACK_B", 0.02f}, {"DECAY_B", 0.4f},
      {"SUSTAIN_B", 0.85f}, {"RELEASE_B", 0.25f}, {"CUTOFF_B", 3600.0f},
      {"TUNE_B", 12.0f}, {"MIX", 0.8f}, {"MIX_DEPTH", 0.3f},
      {"RATE_DIV", 4.0f}, {"TIDE_PITCH", 5.0f}, {"VEL_FILTER", 0.5f},
      {"DRIVE", 0.3f}, {"MASTER", -1.0f},
     }},
    // pulse widths
    {"LEADS", "REED LEAD",
     {
      {"TIDE_PITCH", 1.0f},
      {"VOICE_MODE", 1.0f}, {"GLIDE", 0.04f}, {"WAVE_A", 5.0f},
      {"ATTACK", 0.03f}, {"DECAY", 0.4f}, {"SUSTAIN", 0.85f},
      {"RELEASE", 0.3f}, {"CUTOFF", 2000.0f}, {"RESONANCE", 0.25f},
      {"OVERTONE", 0.15f}, {"WAVE_B", 6.0f}, {"ATTACK_B", 0.03f},
      {"DECAY_B", 0.4f}, {"SUSTAIN_B", 0.85f}, {"RELEASE_B", 0.3f},
      {"CUTOFF_B", 2600.0f}, {"FINE_B", 6.0f}, {"MIX", 0.5f},
      {"MIX_DEPTH", 0.2f}, {"RATE_DIV", 5.0f}, {"VEL_FILTER", 0.45f},
      {"DRIVE", 0.2f}, {"MASTER", -1.5f},
     }},
    // TIDE PITCH on a soft lead
    {"LEADS", "DREAM LEAD",
     {
      {"MASTER", -1.5f},
      {"WAVE_A", 1.0f}, {"ATTACK", 0.15f}, {"DECAY", 0.6f},
      {"SUSTAIN", 0.85f}, {"RELEASE", 0.9f}, {"CUTOFF", 2200.0f},
      {"OVERTONE", 0.25f}, {"OVERTONE_BRIGHT", 0.45f}, {"PAN", -0.2f},
      {"WAVE_B", 0.0f}, {"ATTACK_B", 0.2f}, {"DECAY_B", 0.6f},
      {"SUSTAIN_B", 0.85f}, {"RELEASE_B", 1.0f}, {"CUTOFF_B", 1800.0f},
      {"PAN_B", 0.2f}, {"MIX", 0.5f}, {"MIX_DEPTH", 0.25f},
      {"RATE_DIV", 3.0f}, {"TIDE_PITCH", 2.5f}, {"TIDE", 0.3f},
      {"MIX_SPREAD", 0.4f}, {"VEL_AMP", 0.4f}, {"WANDER", 0.3f},
      {"WANDER_TIME", 11.0f},
     }},
    // a quarter-note tape echo
    {"LEADS", "DUB LEAD",
     {
      {"MASTER", 4.0f},
      {"VOICE_MODE", 1.0f}, {"GLIDE", 0.06f}, {"WAVE_A", 3.0f},
      {"ATTACK", 0.02f}, {"DECAY", 0.35f}, {"SUSTAIN", 0.6f},
      {"RELEASE", 0.25f}, {"CUTOFF", 1600.0f}, {"RESONANCE", 0.3f},
      {"FILTER_ENV", 0.4f}, {"FILTER_DCY", 0.25f}, {"FILTER_SUS", 0.2f},
      {"WAVE_B", 2.0f}, {"ATTACK_B", 0.02f}, {"DECAY_B", 0.35f},
      {"SUSTAIN_B", 0.6f}, {"RELEASE_B", 0.25f}, {"CUTOFF_B", 1400.0f},
      {"MIX", 0.4f}, {"VEL_FILTER", 0.5f}, {"DRIVE", 0.25f},
      {"TAPE_LOOP", 1.0f}, {"TAPE_AGE", 0.5f}, {"TAPE_WOBBLE", 0.35f},
      {"TAPE_MIX", 0.55f},
     }},
    // a twelve-semitone pitch bend range
    {"LEADS", "BEND LEAD",
     {
      {"BEND_RANGE", 12.0f}, {"VOICE_MODE", 1.0f}, {"GLIDE", 0.03f},
      {"WAVE_A", 2.0f}, {"ATTACK", 0.02f}, {"DECAY", 0.4f},
      {"SUSTAIN", 0.85f}, {"RELEASE", 0.3f}, {"CUTOFF", 2600.0f},
      {"RESONANCE", 0.18f}, {"THICK", 0.25f}, {"WAVE_B", 2.0f},
      {"ATTACK_B", 0.02f}, {"DECAY_B", 0.4f}, {"SUSTAIN_B", 0.85f},
      {"RELEASE_B", 0.3f}, {"CUTOFF_B", 2200.0f}, {"FINE_B", 5.0f},
      {"MIX", 0.45f}, {"VEL_FILTER", 0.4f}, {"DRIVE", 0.3f},
      {"MASTER", -1.0f},
     }},

    // triplet feel
    {"PULSE", "TRIPLET RAIN",
     {
      {"WAVE_A", 0.0f}, {"ATTACK", 0.4f}, {"DECAY", 0.8f}, {"SUSTAIN", 0.7f},
      {"RELEASE", 1.2f}, {"CUTOFF", 2600.0f}, {"OVERTONE", 0.2f},
      {"PAN", -0.3f}, {"WAVE_B", 1.0f}, {"ATTACK_B", 0.5f},
      {"DECAY_B", 0.8f}, {"SUSTAIN_B", 0.7f}, {"RELEASE_B", 1.4f},
      {"CUTOFF_B", 1800.0f}, {"PAN_B", 0.3f}, {"MIX", 0.5f},
      {"MIX_DEPTH", 0.6f}, {"RATE_DIV", 6.0f}, {"RATE_FEEL", 2.0f},
      {"MIX_SPREAD", 0.5f}, {"TIDE", 0.3f}, {"VEL_AMP", 0.4f},
     }},
    // a square-ish SHAPE as a gate
    {"PULSE", "BREATHING GATE",
     {
      {"PAN", -0.35f}, {"PAN_B", 0.35f}, {"TIDE_PITCH", 1.5f},
      {"WAVE_A", 2.0f}, {"ATTACK", 0.2f}, {"DECAY", 0.6f}, {"SUSTAIN", 0.8f},
      {"RELEASE", 0.9f}, {"CUTOFF", 2200.0f}, {"RESONANCE", 0.15f},
      {"OVERTONE", 0.2f}, {"WAVE_B", 2.0f}, {"ATTACK_B", 0.2f},
      {"SUSTAIN_B", 0.8f}, {"RELEASE_B", 0.9f}, {"CUTOFF_B", 700.0f},
      {"FINE_B", -6.0f}, {"MIX", 0.5f}, {"MIX_DEPTH", 0.85f},
      {"RATE_DIV", 5.0f}, {"MIX_SHAPE", 0.8f}, {"TIDE", 0.4f},
      {"VEL_AMP", 0.35f},
     }},
    // a tempo-synced sync sweep
    {"PULSE", "SYNC SWEEP",
     {
      {"PAN", -0.2f}, {"PAN_B", 0.2f},
      {"SYNC", 1.0f}, {"WAVE_A", 2.0f}, {"ATTACK", 0.1f}, {"DECAY", 0.5f},
      {"SUSTAIN", 0.85f}, {"RELEASE", 0.6f}, {"CUTOFF", 3000.0f},
      {"WAVE_B", 2.0f}, {"ATTACK_B", 0.1f}, {"SUSTAIN_B", 0.85f},
      {"RELEASE_B", 0.6f}, {"CUTOFF_B", 3600.0f}, {"TUNE_B", 5.0f},
      {"MIX", 0.75f}, {"MIX_DEPTH", 0.4f}, {"RATE_DIV", 4.0f},
      {"TIDE_PITCH", 9.0f}, {"MIX_SHAPE", -0.3f}, {"VEL_FILTER", 0.4f},
      {"MASTER", -1.0f},
     }},
    // velocity to the filter
    {"PULSE", "WAH GUITAR",
     {
      {"WAVE_A", 2.0f}, {"ATTACK", 0.01f}, {"DECAY", 0.5f},
      {"SUSTAIN", 0.45f}, {"RELEASE", 0.35f}, {"CUTOFF", 600.0f},
      {"RESONANCE", 0.15f}, {"FILTER_TYPE", 2.0f}, {"OVERTONE", 0.25f},
      {"KEY_TRACK", 0.5f}, {"WAVE_B", 3.0f}, {"ATTACK_B", 0.01f},
      {"DECAY_B", 0.5f}, {"SUSTAIN_B", 0.4f}, {"RELEASE_B", 0.3f},
      {"CUTOFF_B", 900.0f}, {"FILTER_TYPE_B", 2.0f}, {"MIX", 0.4f},
      {"MIX_DEPTH", 0.3f}, {"RATE_DIV", 5.0f}, {"VEL_AMP", 0.8f},
      {"VEL_FILTER", 0.95f}, {"DRIVE", 0.2f}, {"MASTER", 7.5f},
     }},
    // RATIO: five crossfades per bar against four beats
    {"PULSE", "FIVE OVER FOUR",
     {
      {"RATE_MODE", 1.0f}, {"RATE_CYCLES", 5.0f}, {"RATE_BARS", 1.0f},
      {"WAVE_A", 1.0f}, {"ATTACK", 0.3f}, {"DECAY", 0.7f},
      {"SUSTAIN", 0.75f}, {"RELEASE", 1.0f}, {"CUTOFF", 2400.0f},
      {"OVERTONE", 0.2f}, {"PAN", -0.35f}, {"WAVE_B", 2.0f},
      {"ATTACK_B", 0.3f}, {"DECAY_B", 0.7f}, {"SUSTAIN_B", 0.75f},
      {"RELEASE_B", 1.0f}, {"CUTOFF_B", 1500.0f}, {"PAN_B", 0.35f},
      {"MIX", 0.5f}, {"MIX_DEPTH", 0.7f}, {"TIDE", 0.35f},
      {"MIX_SPREAD", 0.3f}, {"VEL_AMP", 0.4f},
     }},
    // RING with a rhythmic crossfade
    {"PULSE", "METAL PULSE",
     {
      {"PAN", -0.3f}, {"PAN_B", 0.3f}, {"TIDE_PITCH", 3.0f},
      {"MIX_MODE", 1.0f}, {"WAVE_A", 3.0f}, {"ATTACK", 0.05f},
      {"DECAY", 0.5f}, {"SUSTAIN", 0.8f}, {"RELEASE", 0.4f},
      {"CUTOFF", 4000.0f}, {"WAVE_B", 2.0f}, {"ATTACK_B", 0.05f},
      {"SUSTAIN_B", 0.8f}, {"RELEASE_B", 0.4f}, {"CUTOFF_B", 5000.0f},
      {"TUNE_B", 3.0f}, {"FINE_B", 12.0f}, {"MIX", 0.6f},
      {"MIX_DEPTH", 0.6f}, {"RATE_DIV", 6.0f}, {"MIX_SHAPE", 0.4f},
      {"SWAY", 0.4f}, {"VEL_AMP", 0.4f}, {"MASTER", -2.0f},
     }},

    // FERMENT and tape
    {"ATMOSPHERE", "TAPE GHOSTS",
     {
      {"MASTER", 1.0f},
      {"WAVE_A", 0.0f}, {"ATTACK", 1.2f}, {"DECAY", 1.5f}, {"SUSTAIN", 0.8f},
      {"RELEASE", 3.5f}, {"CUTOFF", 2400.0f}, {"RESONANCE", 0.3f},
      {"OVERTONE", 0.4f}, {"OVERTONE_BRIGHT", 0.5f}, {"NOISE", 0.4f},
      {"PAN", -0.5f}, {"WAVE_B", 1.0f}, {"TUNE_B", 12.0f},
      {"ATTACK_B", 1.4f}, {"DECAY_B", 1.5f}, {"SUSTAIN_B", 0.8f},
      {"RELEASE_B", 3.5f}, {"CUTOFF_B", 3000.0f}, {"RESONANCE_B", 0.3f},
      {"OVERTONE_B", 0.3f}, {"NOISE_B", 0.35f}, {"PAN_B", 0.5f},
      {"MIX", 0.5f}, {"MIX_DEPTH", 0.4f}, {"RATE_MODE", 2.0f},
      {"RATE_HZ", 0.5f}, {"MIX_RANDOM", 0.6f}, {"TIDE", 0.5f},
      {"MIX_SHAPE", -0.2f}, {"MIX_SPREAD", 0.6f}, {"VEL_AMP", 0.3f},
      {"VEL_FILTER", 0.2f}, {"FERMENT", 0.5f}, {"FERMENT_TIME", 10.0f},
      {"TAPE_LOOP", 3.0f}, {"TAPE_AGE", 0.45f}, {"TAPE_WOBBLE", 0.6f},
      {"TAPE_MIX", 0.45f}, {"WANDER", 0.35f}, {"WANDER_TIME", 16.0f},
      {"WANDER_TEXTURE", 1.0f},
     }},
    // free-Hz rate (TIME), notch filter
    {"ATMOSPHERE", "ATTIC DUST",
     {
      {"WAVE_A", 2.0f}, {"ATTACK", 0.9f}, {"DECAY", 1.2f},
      {"SUSTAIN", 0.75f}, {"RELEASE", 2.8f}, {"CUTOFF", 1200.0f},
      {"RESONANCE", 0.4f}, {"FILTER_TYPE", 4.0f}, {"OVERTONE", 0.3f},
      {"NOISE", 0.25f}, {"PAN", -0.4f}, {"WAVE_B", 2.0f}, {"ATTACK_B", 1.1f},
      {"SUSTAIN_B", 0.75f}, {"RELEASE_B", 3.0f}, {"CUTOFF_B", 2000.0f},
      {"RESONANCE_B", 0.35f}, {"FILTER_TYPE_B", 4.0f}, {"NOISE_B", 0.2f},
      {"PAN_B", 0.4f}, {"MIX", 0.5f}, {"MIX_DEPTH", 0.35f},
      {"RATE_MODE", 2.0f}, {"RATE_HZ", 0.17f}, {"MIX_RANDOM", 0.4f},
      {"TIDE", 0.4f}, {"MIX_SPREAD", 0.5f}, {"FERMENT", 0.3f},
      {"FERMENT_TIME", 18.0f}, {"TAPE_LOOP", 4.0f}, {"TAPE_AGE", 0.6f},
      {"TAPE_MIX", 0.3f}, {"MASTER", 2.0f},
     }},
    // RATIO rate, tape, a slow WANDER on cutoff and texture
    {"ATMOSPHERE", "WEIGHTLESS",
     {
      {"RATE_MODE", 1.0f}, {"RATE_CYCLES", 3.0f}, {"RATE_BARS", 3.0f},
      {"WAVE_A", 1.0f}, {"ATTACK", 2.4f}, {"DECAY", 2.0f},
      {"SUSTAIN", 0.85f}, {"RELEASE", 4.0f}, {"CUTOFF", 1400.0f},
      {"RESONANCE", 0.2f}, {"OVERTONE", 0.3f}, {"OVERTONE_BRIGHT", 0.35f},
      {"THICK", 0.3f}, {"PAN", -0.3f}, {"WAVE_B", 0.0f}, {"ATTACK_B", 2.8f},
      {"DECAY_B", 2.0f}, {"SUSTAIN_B", 0.85f}, {"RELEASE_B", 4.4f},
      {"CUTOFF_B", 900.0f}, {"OVERTONE_B", 0.2f}, {"SUB_B", 0.3f},
      {"PAN_B", 0.3f}, {"MIX", 0.5f}, {"MIX_DEPTH", 0.3f}, {"TIDE", 0.4f},
      {"MIX_SPREAD", 0.6f}, {"VEL_AMP", 0.35f}, {"SWAY", 0.5f},
      {"TAPE_LOOP", 4.0f}, {"TAPE_AGE", 0.4f}, {"TAPE_WOBBLE", 0.4f},
      {"TAPE_MIX", 0.4f}, {"WANDER", 0.45f}, {"WANDER_TIME", 26.0f},
      {"WANDER_TEXTURE", 1.0f},
     }},
    // a negative filter envelope
    {"ATMOSPHERE", "STATIC RAIN",
     {
      {"MASTER", 1.0f},
      {"WAVE_A", 2.0f}, {"ATTACK", 0.5f}, {"DECAY", 1.0f}, {"SUSTAIN", 0.8f},
      {"RELEASE", 2.4f}, {"CUTOFF", 5000.0f}, {"RESONANCE", 0.25f},
      {"FILTER_ENV", -0.7f}, {"FILTER_ATK", 0.4f}, {"FILTER_DCY", 1.2f},
      {"FILTER_SUS", 0.3f}, {"FILTER_REL", 1.5f}, {"OVERTONE", 0.3f},
      {"NOISE", 0.3f}, {"PAN", -0.35f}, {"WAVE_B", 2.0f}, {"ATTACK_B", 0.6f},
      {"DECAY_B", 1.0f}, {"SUSTAIN_B", 0.8f}, {"RELEASE_B", 2.6f},
      {"CUTOFF_B", 4000.0f}, {"FILTER_ENV_B", -0.6f}, {"FILTER_ATK_B", 0.4f},
      {"FILTER_DCY_B", 1.2f}, {"FILTER_SUS_B", 0.3f}, {"NOISE_B", 0.35f},
      {"PAN_B", 0.35f}, {"MIX", 0.5f}, {"MIX_DEPTH", 0.3f},
      {"RATE_DIV", 2.0f}, {"TIDE", 0.3f}, {"MIX_SPREAD", 0.5f},
      {"FERMENT", 0.25f}, {"FERMENT_TIME", 14.0f}, {"TAPE_LOOP", 3.0f},
      {"TAPE_AGE", 0.5f}, {"TAPE_MIX", 0.3f}, {"WANDER", 0.3f},
      {"WANDER_TIME", 20.0f},
     }},
    // made for FREEZE: play a chord, freeze it, play over it
    {"ATMOSPHERE", "FROZEN DRONE",
     {
      {"WAVE_A", 1.0f}, {"ATTACK", 2.0f}, {"DECAY", 2.0f}, {"SUSTAIN", 0.9f},
      {"RELEASE", 4.5f}, {"CUTOFF", 1800.0f}, {"RESONANCE", 0.2f},
      {"OVERTONE", 0.25f}, {"NOISE", 0.1f}, {"PAN", -0.4f}, {"WAVE_B", 0.0f},
      {"ATTACK_B", 2.4f}, {"DECAY_B", 2.0f}, {"SUSTAIN_B", 0.9f},
      {"RELEASE_B", 4.8f}, {"CUTOFF_B", 1200.0f}, {"SUB_B", 0.35f},
      {"PAN_B", 0.4f}, {"MIX", 0.5f}, {"MIX_DEPTH", 0.25f},
      {"RATE_DIV", 0.0f}, {"TIDE", 0.3f}, {"MIX_SPREAD", 0.7f},
      {"VEL_AMP", 0.3f}, {"TAPE_LOOP", 4.0f}, {"TAPE_AGE", 0.25f},
      {"TAPE_WOBBLE", 0.45f}, {"TAPE_MIX", 0.6f}, {"WANDER", 0.3f},
      {"WANDER_TIME", 30.0f}, {"MASTER", -3.0f},
     }},
    // FM aged through the tape
    {"ATMOSPHERE", "BELL MIST",
     {
      {"PAN", -0.35f}, {"PAN_B", 0.35f},
      {"MIX_MODE", 2.0f}, {"WAVE_A", 0.0f}, {"ATTACK", 0.8f},
      {"DECAY", 1.6f}, {"SUSTAIN", 0.6f}, {"RELEASE", 3.2f},
      {"CUTOFF", 3000.0f}, {"FILTER_ENV", 0.3f}, {"FILTER_DCY", 1.5f},
      {"FILTER_SUS", 0.2f}, {"ATTACK_B", 1.0f}, {"DECAY_B", 1.6f},
      {"SUSTAIN_B", 0.7f}, {"RELEASE_B", 3.4f}, {"CUTOFF_B", 5000.0f},
      {"MIX", 0.7f}, {"MIX_DEPTH", 0.3f}, {"RATE_MODE", 2.0f},
      {"RATE_HZ", 0.23f}, {"MIX_SPREAD", 0.5f}, {"SWAY", 0.4f},
      {"VEL_AMP", 0.35f}, {"FERMENT", 0.4f}, {"FERMENT_TIME", 12.0f},
      {"TAPE_LOOP", 3.0f}, {"TAPE_AGE", 0.5f}, {"TAPE_WOBBLE", 0.4f},
      {"TAPE_MIX", 0.45f}, {"WANDER", 0.35f}, {"WANDER_TIME", 22.0f},
      {"WANDER_TEXTURE", 1.0f}, {"MASTER", -3.5f},
     }},
  };

  return presets;
}

constexpr int maxPresetNameLength = 40;
constexpr const char *presetFolderName = "Cotton Cloud";
constexpr const char *legacyPresetFolderName = "Dusty Synth";

bool hasPresetDirectoryOverride() {
  return juce::SystemStats::getEnvironmentVariable("DUSTY_PRESET_DIR", {})
      .isNotEmpty();
}

juce::File presetDirectoryFor(const char *folderName) {
#if JUCE_MAC
  return juce::File::getSpecialLocation(
             juce::File::userApplicationDataDirectory)
      .getChildFile("Application Support")
      .getChildFile(folderName)
      .getChildFile("Presets");
#else
  return juce::File::getSpecialLocation(
             juce::File::userApplicationDataDirectory)
      .getChildFile(folderName)
      .getChildFile("Presets");
#endif
}

/** Presets used to live in a "Dusty Synth" folder. Copy them across once so
    existing users keep their sounds. The old folder is left untouched. */
void migrateLegacyPresets() {
  if (hasPresetDirectoryOverride())
    return;

  const auto legacy = presetDirectoryFor(legacyPresetFolderName);
  const auto current = presetDirectoryFor(presetFolderName);

  if (legacy.isDirectory() && !current.exists())
    legacy.copyDirectoryTo(current);
}

} // namespace

PresetManager::PresetManager(juce::AudioProcessorValueTreeState &stateToUse)
    : apvts(stateToUse) {
  migrateLegacyPresets();
  rebuildList();
  setCurrent(0);
}

//==============================================================================
int PresetManager::getNumPresets() const {
  const juce::ScopedLock lock(stateLock);
  return (int)presets.size();
}

int PresetManager::getNumFactoryPresets() const {
  const juce::ScopedLock lock(stateLock);
  return (int)std::count_if(presets.begin(), presets.end(),
                            [](const Entry &e) { return !e.isUser; });
}

juce::String PresetManager::getName(int index) const {
  const juce::ScopedLock lock(stateLock);

  if (index < 0 || index >= (int)presets.size())
    return {};
  return presets[(size_t)index].name;
}

juce::String PresetManager::getGroup(int index) const {
  const juce::ScopedLock lock(stateLock);

  if (index < 0 || index >= (int)presets.size())
    return {};
  return presets[(size_t)index].group;
}

juce::String PresetManager::getCurrentName() const {
  const juce::ScopedLock lock(stateLock);
  return currentName;
}

int PresetManager::getCurrentIndex() const {
  const juce::ScopedLock lock(stateLock);
  return currentIndex;
}

bool PresetManager::currentIsUserPreset() const {
  const juce::ScopedLock lock(stateLock);
  return currentIndex >= 0 && currentIndex < (int)presets.size() &&
         presets[(size_t)currentIndex].isUser;
}

namespace {

/** What the DICE is allowed to move, and how far.

    Texture and motion only. The filter and the envelopes are left alone
    because they are the patch's identity: shuffling them gives a different
    sound rather than a variation of yours. Waveforms and tuning are left alone
    because pitch relationships are compositional. MIX and MIX MODE are left
    alone because RING and FM are a different instrument, not a shuffle. The
    tape and FERMENT are left alone because they are the most destructive, and
    they can be let in later if the dice turns out too timid.

    The bounds matter more than the list. A full-range roll lands on noise soup
    most of the time; these ranges land on something playable most of the time.
    */
struct ShuffleTarget {
  const char *id;
  float low;
  float high;
  bool integral;
};

const ShuffleTarget shuffleTargets[] = {
    // texture, layer A then layer B
    {"THICK", 0.0f, 0.6f, false},
    {"OVERTONE", 0.0f, 0.6f, false},
    {"OVERTONE_BRIGHT", 0.2f, 0.8f, false},
    {"PARTIAL_1", 0.15f, 1.0f, false},
    {"PARTIAL_2", 0.15f, 1.0f, false},
    {"PARTIAL_3", 0.15f, 1.0f, false},
    {"PARTIAL_4", 0.15f, 1.0f, false},
    {"PARTIAL_5", 0.15f, 1.0f, false},
    {"PARTIAL_6", 0.15f, 1.0f, false},
    {"NOISE", 0.0f, 0.4f, false},
    {"SUB", 0.0f, 0.5f, false},
    {"THICK_B", 0.0f, 0.6f, false},
    {"OVERTONE_B", 0.0f, 0.6f, false},
    {"OVERTONE_BRIGHT_B", 0.2f, 0.8f, false},
    {"PARTIAL_1_B", 0.15f, 1.0f, false},
    {"PARTIAL_2_B", 0.15f, 1.0f, false},
    {"PARTIAL_3_B", 0.15f, 1.0f, false},
    {"PARTIAL_4_B", 0.15f, 1.0f, false},
    {"PARTIAL_5_B", 0.15f, 1.0f, false},
    {"PARTIAL_6_B", 0.15f, 1.0f, false},
    {"NOISE_B", 0.0f, 0.4f, false},
    {"SUB_B", 0.0f, 0.5f, false},

    // motion
    {"MIX_DEPTH", 0.0f, 0.5f, false},
    {"MIX_SHAPE", -0.5f, 0.5f, false},
    {"MIX_SPREAD", 0.0f, 1.0f, false},
    {"MIX_RANDOM", 0.0f, 0.6f, false},
    {"TIDE", 0.0f, 0.7f, false},
    {"TIDE_PITCH", -3.0f, 3.0f, false},
    {"SWAY", 0.0f, 0.7f, false},
    {"WANDER", 0.0f, 0.6f, false},
    {"WANDER_TIME", 8.0f, 40.0f, false},
    // the rate: whichever pair the current mode uses will take effect, and
    // the divisions list is already musical, so only the extremes are kept out
    {"RATE_DIV", 2.0f, 8.0f, true},
    {"RATE_FEEL", 0.0f, 2.0f, true},
    {"RATE_CYCLES", 1.0f, 8.0f, true},
    {"RATE_BARS", 0.0f, 3.0f, true},
};

/** The switches the dice may flip, as opposed to move. */
const char *const shuffleSwitches[] = {"WANDER_CUTOFF", "WANDER_TEXTURE",
                                       "WANDER_ENV"};

} // namespace

void PresetManager::shuffle(float amount) {
  const float travel = juce::jlimit(0.0f, 1.0f, amount);

  if (travel <= 0.0f)
    return;

  // so COMPARE puts back what you had before the roll
  holdCurrentAsComparison();

  ParameterValues values;

  for (const auto &target : shuffleTargets) {
    auto *parameter = dynamic_cast<juce::RangedAudioParameter *>(
        apvts.getParameter(target.id));

    if (parameter == nullptr)
      continue;

    const auto range = parameter->getNormalisableRange();
    const auto current = parameter->convertFrom0to1(parameter->getValue());
    const auto low = juce::jmax(range.start, target.low);
    const auto high = juce::jmin(range.end, target.high);
    const auto wanted = low + shuffleRandom.nextFloat() * (high - low);

    auto moved = current + travel * (wanted - current);

    if (target.integral)
      moved = std::round(moved);

    values.emplace_back(target.id, juce::jlimit(range.start, range.end, moved));
  }

  // a switch cannot be moved half way, so the amount is the chance of it
  // changing at all
  for (const auto *id : shuffleSwitches)
    if (apvts.getParameter(id) != nullptr &&
        shuffleRandom.nextFloat() < travel)
      values.emplace_back(id, shuffleRandom.nextBool() ? 1.0f : 0.0f);

  applySomeValues(values);
  showingComparison = false;
}

PresetManager::ParameterValues PresetManager::captureCurrent() const {
  ParameterValues values;

  for (auto *parameter : apvts.processor.getParameters())
    if (auto *ranged = dynamic_cast<juce::RangedAudioParameter *>(parameter))
      values.emplace_back(ranged->paramID,
                          ranged->convertFrom0to1(ranged->getValue()));

  return values;
}

void PresetManager::holdCurrentAsComparison() {
  heldValues = captureCurrent();
  showingComparison = false;
}

bool PresetManager::toggleComparison() {
  if (heldValues.empty())
    return false;

  auto live = captureCurrent();
  applyValues(heldValues);
  heldValues = std::move(live);
  showingComparison = !showingComparison;

  return showingComparison;
}

void PresetManager::setPresetChangedCallback(
    std::function<void()> newCallback) {
  const juce::ScopedLock lock(callbackLock);
  onPresetChanged = std::move(newCallback);
}

//==============================================================================
void PresetManager::selectPreset(int index, bool shouldNotify) {
  Entry entry;

  {
    const juce::ScopedLock lock(stateLock);

    if (index < 0 || index >= (int)presets.size())
      return;

    entry = presets[(size_t)index];
  }

  if (entry.isUser) {
    // a missing or corrupt file leaves the current sound and name alone
    if (!applyUserPreset(entry.file))
      return;
  } else {
    applyValues(entry.values);
  }

  ++loadCount;
  setCurrent(index);

  // what COMPARE puts back is the preset as it was saved, so the hold is taken
  // here rather than when the button is first pressed
  holdCurrentAsComparison();

  if (shouldNotify)
    notify();
}

void PresetManager::next() {
  const int size = getNumPresets();

  if (size > 0)
    selectPreset((getCurrentIndex() + 1) % size);
}

void PresetManager::previous() {
  const int size = getNumPresets();

  if (size > 0) {
    const int current = getCurrentIndex();
    selectPreset(current <= 0 ? size - 1 : current - 1);
  }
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

  clean = clean.substring(0, maxPresetNameLength)
              .trimCharactersAtEnd(" .")
              .toUpperCase();

  clean = makeUniqueName(clean);

  if (clean.isEmpty())
    return -1;

  auto file = directory.getChildFile(clean + ".xml");

  // saving over an existing user preset of the same name overwrites it
  {
    const juce::ScopedLock lock(stateLock);

    for (const auto &entry : presets)
      if (entry.isUser && entry.name.equalsIgnoreCase(clean))
        file = entry.file;
  }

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

  const juce::ScopedLock lock(stateLock);

  for (const auto &entry : presets) {
    if (entry.isUser || !entry.name.equalsIgnoreCase(requested))
      continue;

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

  // the parameters were restored by the host; only the label changes
  setCurrent(indexOfName(name));
  notify();
}

//==============================================================================
juce::File PresetManager::getUserPresetDirectory() {
  // allows tests and portable installs to redirect the preset store
  const auto override = juce::SystemStats::getEnvironmentVariable(
      "DUSTY_PRESET_DIR", {});

  if (override.isNotEmpty())
    return juce::File(override);

  return presetDirectoryFor(presetFolderName);
}

//==============================================================================
void PresetManager::rebuildList() {
  std::vector<Entry> list;

  for (const auto &factory : factoryPresets()) {
    Entry entry;
    entry.name = factory.name;
    entry.group = factory.group;

    ParameterValues values;

    for (const auto &[id, value] : factory.values)
      values.emplace_back(id, value);

    dusty::migrateLegacyRate(values);
    dusty::migrateLegacyFilterEnvelope(values);

    for (const auto &[id, value] : values) {
      // a misspelt ID or an out-of-range value would silently do nothing
      auto *parameter = dynamic_cast<juce::RangedAudioParameter *>(
          apvts.getParameter(id));
      jassert(parameter != nullptr &&
              value >= parameter->getNormalisableRange().start &&
              value <= parameter->getNormalisableRange().end);
      juce::ignoreUnused(parameter);
      entry.values.emplace_back(id, value);
    }

    list.push_back(std::move(entry));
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
      list.push_back(std::move(entry));
    }
  }

  const juce::ScopedLock lock(stateLock);
  presets = std::move(list);
}

//==============================================================================
void PresetManager::applyValues(const ParameterValues &overrides) {
  // every parameter is written exactly once, to its final value, so the
  // audio thread never sees defaults mixed with the new preset
  for (auto *processorParameter : apvts.processor.getParameters()) {
    auto *parameter =
        dynamic_cast<juce::RangedAudioParameter *>(processorParameter);

    if (parameter == nullptr)
      continue;

    float normalised = parameter->getDefaultValue();

    for (const auto &[id, value] : overrides)
      if (id == parameter->paramID) {
        normalised = parameter->convertTo0to1(value);
        break;
      }

    parameter->beginChangeGesture();
    parameter->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, normalised));
    parameter->endChangeGesture();
  }
}

void PresetManager::applySomeValues(const ParameterValues &values) {
  for (const auto &[id, value] : values)
    if (auto *parameter = dynamic_cast<juce::RangedAudioParameter *>(
            apvts.getParameter(id))) {
      parameter->beginChangeGesture();
      parameter->setValueNotifyingHost(
          juce::jlimit(0.0f, 1.0f, parameter->convertTo0to1(value)));
      parameter->endChangeGesture();
    }
}

bool PresetManager::applyUserPreset(const juce::File &file) {
  const auto xml = juce::XmlDocument::parse(file);

  if (xml == nullptr)
    return false;

  const auto tree = juce::ValueTree::fromXml(*xml);

  if (!tree.isValid() || !tree.hasType(apvts.state.getType()))
    return false;

  ParameterValues values;

  for (const auto &child : tree) {
    if (!child.hasType("PARAM") || !child.hasProperty("value"))
      continue;

    const auto id = child.getProperty("id").toString();
    const auto value = (double)child.getProperty("value");

    if (std::isfinite(value))
      values.emplace_back(id, (float)value);
  }

  // a preset saved before the rate was split still has its MIX_RATE index
  dusty::migrateLegacyRate(values);
  dusty::migrateLegacyFilterEnvelope(values);

  // ignore parameters from other versions
  values.erase(std::remove_if(values.begin(), values.end(),
                              [this](const auto &entry) {
                                return apvts.getParameter(entry.first) ==
                                       nullptr;
                              }),
               values.end());

  if (values.empty())
    return false;

  // anything the file lacks, such as parameters added after it was saved,
  // takes its default, so the preset sounds the same every time
  applyValues(values);
  return true;
}

void PresetManager::setCurrent(int index) {
  const juce::ScopedLock lock(stateLock);

  currentIndex = index;
  currentName = (index >= 0 && index < (int)presets.size())
                    ? presets[(size_t)index].name
                    : juce::String("CUSTOM");
}

int PresetManager::indexOfName(const juce::String &name) const {
  const juce::ScopedLock lock(stateLock);

  for (int i = 0; i < (int)presets.size(); ++i)
    if (presets[(size_t)i].name.equalsIgnoreCase(name))
      return i;

  return -1;
}

void PresetManager::notify() {
  const juce::ScopedLock lock(callbackLock);

  if (onPresetChanged)
    onPresetChanged();
}
