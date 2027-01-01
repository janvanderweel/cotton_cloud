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

    {"PADS", "VELVET NEBULA",
     {
      {"WAVE_A", 1.0f}, {"ATTACK", 2.8f}, {"DECAY", 2.4f}, {"SUSTAIN", 0.8f},
      {"RELEASE", 4.5f}, {"CUTOFF", 1600.0f}, {"RESONANCE", 0.18f},
      {"OVERTONE", 0.2f}, {"OVERTONE_BRIGHT", 0.25f},
      {"OVERTONE_BALANCE", 0.42f}, {"OVERTONE_COUNT", 5.0f}, {"NOISE", 0.015f},
      {"PAN", -0.3f}, {"ATTACK_B", 3.8f}, {"DECAY_B", 2.0f},
      {"SUSTAIN_B", 0.75f}, {"RELEASE_B", 5.0f}, {"CUTOFF_B", 800.0f},
      {"RESONANCE_B", 0.12f}, {"OVERTONE_B", 0.12f},
      {"OVERTONE_BRIGHT_B", 0.2f}, {"OVERTONE_BALANCE_B", 0.58f},
      {"OVERTONE_COUNT_B", 4.0f}, {"NOISE_B", 0.02f}, {"PAN_B", 0.3f},
      {"MIX_DEPTH", 0.35f}, {"MIX_RATE", 0.0f}, {"MIX_RANDOM", 0.25f},
      {"TIDE", 0.35f}, {"VEL_AMP", 0.55f}, {"VEL_FILTER", 0.65f},
      {"MIX_SPREAD", 0.50f}, {"MIX_SHAPE", 0.25f},
      {"TAPE_LOOP", 4.0f}, {"TAPE_AGE", 0.30f}, {"TAPE_WOBBLE", 0.30f}, {"TAPE_MIX", 0.30f},
      {"WANDER", 0.25f}, {"WANDER_TIME", 20.0f},
     }},
    {"PADS", "WOOL STRINGS",
     {
      {"WAVE_A", 2.0f}, {"ATTACK", 0.8f}, {"DECAY", 0.8f}, {"SUSTAIN", 0.85f},
      {"RELEASE", 1.6f}, {"CUTOFF", 3200.0f}, {"RESONANCE", 0.08f},
      {"FILTER_TYPE", 1.0f}, {"FINE", -12.0f}, {"KEY_TRACK", 0.4f},
      {"PAN", -0.5f}, {"WAVE_B", 2.0f}, {"ATTACK_B", 0.9f}, {"DECAY_B", 0.8f},
      {"SUSTAIN_B", 0.85f}, {"RELEASE_B", 1.7f}, {"CUTOFF_B", 3200.0f},
      {"RESONANCE_B", 0.08f}, {"FILTER_TYPE_B", 1.0f}, {"OVERTONE_B", 0.12f},
      {"OVERTONE_BRIGHT_B", 0.35f}, {"FINE_B", 12.0f}, {"KEY_TRACK_B", 0.4f},
      {"PAN_B", 0.5f}, {"MIX", 0.5f}, {"MIX_DEPTH", 0.15f},
      {"MIX_RATE", 8.0f}, {"MIX_RANDOM", 0.3f}, {"TIDE", 0.3f},
      {"MIX_SPREAD", 0.5f}, {"VEL_AMP", 0.5f}, {"VEL_FILTER", 0.6f},
      // each string wanders its own way, like players drifting in a section
      {"WANDER", 0.35f}, {"WANDER_TIME", 9.0f},
     }},
    {"PADS", "HALO CHOIR",
     {
      {"WAVE_A", 0.0f}, {"ATTACK", 1.8f}, {"DECAY", 1.5f}, {"SUSTAIN", 0.85f},
      {"RELEASE", 3.0f}, {"CUTOFF", 500.0f}, {"RESONANCE", 0.2f},
      {"FILTER_TYPE", 3.0f}, {"OVERTONE", 0.7f}, {"OVERTONE_BRIGHT", 0.55f},
      {"OVERTONE_BALANCE", 0.8f}, {"OVERTONE_COUNT", 5.0f}, {"NOISE", 0.03f},
      {"PAN", -0.6f}, {"WAVE_B", 1.0f}, {"ATTACK_B", 2.2f}, {"DECAY_B", 1.5f},
      {"SUSTAIN_B", 0.8f}, {"RELEASE_B", 3.4f}, {"CUTOFF_B", 600.0f},
      {"RESONANCE_B", 0.2f}, {"FILTER_TYPE_B", 3.0f}, {"OVERTONE_B", 0.6f},
      {"OVERTONE_BRIGHT_B", 0.5f}, {"OVERTONE_BALANCE_B", 0.75f},
      {"OVERTONE_COUNT_B", 4.0f}, {"TUNE_B", 12.0f}, {"FINE_B", 7.0f},
      {"PAN_B", 0.6f}, {"MIX", 0.5f}, {"MIX_DEPTH", 0.3f},
      {"MIX_RATE", 17.0f}, {"MIX_RANDOM", 0.3f}, {"TIDE", 0.5f},
      {"MIX_SPREAD", 0.6f}, {"VEL_AMP", 0.4f}, {"VEL_FILTER", 0.5f},
      {"TAPE_LOOP", 4.0f}, {"TAPE_AGE", 0.30f}, {"TAPE_WOBBLE", 0.25f}, {"TAPE_MIX", 0.30f},
      // each singer's overtones shift on their own
      {"WANDER", 0.4f}, {"WANDER_TIME", 14.0f}, {"WANDER_CUTOFF", 0.0f},
      {"WANDER_TEXTURE", 1.0f},
     }},
    {"PADS", "VOWEL DRIFT",
     {
      {"WAVE_A", 1.0f}, {"ATTACK", 1.0f}, {"DECAY", 1.0f}, {"SUSTAIN", 0.9f},
      {"RELEASE", 2.4f}, {"CUTOFF", 700.0f}, {"RESONANCE", 0.15f},
      {"FILTER_TYPE", 2.0f}, {"OVERTONE", 0.2f}, {"OVERTONE_BRIGHT", 0.4f},
      {"PAN", -0.5f}, {"WAVE_B", 1.0f}, {"ATTACK_B", 1.2f}, {"DECAY_B", 1.0f},
      {"SUSTAIN_B", 0.9f}, {"RELEASE_B", 2.6f}, {"CUTOFF_B", 1800.0f},
      {"RESONANCE_B", 0.15f}, {"FILTER_TYPE_B", 2.0f}, {"OVERTONE_B", 0.2f},
      {"OVERTONE_BRIGHT_B", 0.4f}, {"FINE_B", 6.0f}, {"PAN_B", 0.5f},
      {"MIX", 0.5f}, {"MIX_DEPTH", 0.4f}, {"MIX_RATE", 2.0f},
      {"MIX_RANDOM", 0.2f}, {"TIDE", 1.0f}, {"MIX_SPREAD", 0.5f},
      {"VEL_AMP", 0.4f}, {"VEL_FILTER", 0.4f},
     }},
    {"PADS", "SLOW OPEN",
     {
      // the amp opens quickly, the filter takes four seconds to follow
      {"WAVE_A", 2.0f}, {"ATTACK", 0.4f}, {"DECAY", 1.0f}, {"SUSTAIN", 1.0f},
      {"RELEASE", 3.0f}, {"FILTER_ATK", 4.0f}, {"FILTER_DCY", 1.5f},
      {"FILTER_SUS", 0.85f}, {"FILTER_REL", 3.0f}, {"CUTOFF", 380.0f},
      {"RESONANCE", 0.25f}, {"FILTER_ENV", 0.6f}, {"KEY_TRACK", 0.4f},
      {"FINE", -7.0f}, {"PAN", -0.4f}, {"WAVE_B", 1.0f}, {"ATTACK_B", 0.6f},
      {"DECAY_B", 1.0f}, {"SUSTAIN_B", 1.0f}, {"RELEASE_B", 3.2f},
      {"FILTER_ATK_B", 4.5f}, {"FILTER_DCY_B", 1.5f}, {"FILTER_SUS_B", 0.8f},
      {"FILTER_REL_B", 3.2f}, {"CUTOFF_B", 600.0f}, {"RESONANCE_B", 0.15f},
      {"FILTER_TYPE_B", 1.0f}, {"FILTER_ENV_B", 0.5f}, {"KEY_TRACK_B", 0.4f},
      {"FINE_B", 7.0f}, {"TUNE_B", 12.0f}, {"PAN_B", 0.4f}, {"MIX", 0.4f},
      {"MIX_DEPTH", 0.2f}, {"RATE_MODE", 0.0f}, {"RATE_DIV", 1.0f},
      {"MIX_SPREAD", 0.4f}, {"TIDE", 0.2f}, {"VEL_AMP", 0.4f},
      {"VEL_FILTER", 0.3f},
      // each note opens a little differently
      {"WANDER", 0.5f}, {"WANDER_TIME", 6.0f}, {"WANDER_CUTOFF", 0.0f},
      {"WANDER_ENV", 1.0f},
     }},

    {"KEYS & PLUCKS", "WARM KEYS",
     {
      {"WAVE_A", 1.0f}, {"ATTACK", 0.01f}, {"DECAY", 1.1f}, {"SUSTAIN", 0.3f},
      {"RELEASE", 0.7f}, {"CUTOFF", 3200.0f}, {"RESONANCE", 0.1f},
      {"OVERTONE", 0.3f}, {"OVERTONE_BRIGHT", 0.5f}, {"OVERTONE_BALANCE", 0.6f},
      {"OVERTONE_COUNT", 4.0f}, {"FILTER_ENV", 0.3f}, {"KEY_TRACK", 0.5f},
      {"PAN", -0.3f}, {"WAVE_B", 0.0f}, {"ATTACK_B", 0.01f}, {"DECAY_B", 0.9f},
      {"SUSTAIN_B", 0.2f}, {"RELEASE_B", 0.6f}, {"CUTOFF_B", 5000.0f},
      {"OVERTONE_B", 0.2f}, {"TUNE_B", 12.0f}, {"FINE_B", 4.0f},
      {"PAN_B", 0.3f}, {"MIX", 0.35f}, {"MIX_DEPTH", 0.1f}, {"MIX_RATE", 3.0f},
      {"TIDE_PITCH", 0.08f}, {"VEL_AMP", 0.7f}, {"VEL_FILTER", 0.5f},
      {"MIX_SPREAD", 0.50f},
     }},
    {"KEYS & PLUCKS", "TONEWHEEL",
     {
      {"WAVE_A", 0.0f}, {"ATTACK", 0.01f}, {"DECAY", 0.3f},
      {"SUSTAIN", 1.0f}, {"RELEASE", 0.12f}, {"CUTOFF", 6000.0f},
      {"OVERTONE", 0.7f}, {"OVERTONE_BRIGHT", 0.45f},
      {"OVERTONE_BALANCE", 0.35f}, {"OVERTONE_COUNT", 6.0f}, {"PAN", -0.25f},
      {"WAVE_B", 0.0f}, {"ATTACK_B", 0.01f}, {"DECAY_B", 0.3f},
      {"SUSTAIN_B", 1.0f}, {"RELEASE_B", 0.12f}, {"CUTOFF_B", 6000.0f},
      {"OVERTONE_B", 0.5f}, {"OVERTONE_BRIGHT_B", 0.3f},
      {"OVERTONE_COUNT_B", 4.0f}, {"TUNE_B", 12.0f}, {"FINE_B", 3.0f},
      {"PAN_B", 0.25f}, {"MIX", 0.5f}, {"VEL_AMP", 0.15f},
      {"VEL_FILTER", 0.1f}, {"DRIVE", 0.18f},
     }},
    {"KEYS & PLUCKS", "GLASS BELL",
     {
      {"WAVE_A", 0.0f}, {"ATTACK", 0.01f}, {"DECAY", 1.2f}, {"SUSTAIN", 0.0f},
      {"RELEASE", 1.7f}, {"CUTOFF", 6500.0f}, {"RESONANCE", 0.08f},
      {"OVERTONE", 0.45f}, {"OVERTONE_BRIGHT", 0.8f}, {"NOISE", 0.02f},
      {"PAN", -0.4f}, {"WAVE_B", 1.0f}, {"ATTACK_B", 0.01f}, {"DECAY_B", 0.9f},
      {"SUSTAIN_B", 0.0f}, {"RELEASE_B", 1.3f}, {"CUTOFF_B", 4200.0f},
      {"RESONANCE_B", 0.14f}, {"OVERTONE_B", 0.3f}, {"OVERTONE_BRIGHT_B", 0.7f},
      {"NOISE_B", 0.02f}, {"PAN_B", 0.4f}, {"MIX", 0.45f}, {"MIX_DEPTH", 0.2f},
      {"MIX_RATE", 4.0f},
      {"MIX_SPREAD", 0.50f},
      {"TAPE_LOOP", 2.0f}, {"TAPE_AGE", 0.40f}, {"TAPE_WOBBLE", 0.20f}, {"TAPE_MIX", 0.35f},
     }},
    {"KEYS & PLUCKS", "WOOD PLUCK",
     {
      {"WAVE_A", 2.0f}, {"ATTACK", 0.01f}, {"DECAY", 0.35f},
      {"SUSTAIN", 0.0f}, {"RELEASE", 0.5f}, {"CUTOFF", 700.0f},
      {"RESONANCE", 0.4f}, {"FILTER_TYPE", 2.0f}, {"FILTER_ENV", 0.5f},
      {"KEY_TRACK", 0.7f}, {"WAVE_B", 3.0f}, {"ATTACK_B", 0.01f},
      {"DECAY_B", 0.3f}, {"SUSTAIN_B", 0.0f}, {"RELEASE_B", 0.4f},
      {"CUTOFF_B", 1100.0f}, {"RESONANCE_B", 0.35f}, {"FILTER_TYPE_B", 2.0f},
      {"TUNE_B", 12.0f}, {"FILTER_ENV_B", 0.4f}, {"KEY_TRACK_B", 0.7f},
      {"MIX", 0.35f}, {"MIX_DEPTH", 0.0f}, {"VEL_AMP", 0.7f},
      {"VEL_FILTER", 0.6f},
     }},
    {"KEYS & PLUCKS", "PLUCK SWEEP",
     {
      // a held note keeps ringing; only the filter plucks
      {"WAVE_A", 2.0f}, {"ATTACK", 0.01f}, {"DECAY", 1.2f},
      {"SUSTAIN", 0.6f}, {"RELEASE", 0.6f}, {"FILTER_ATK", 0.01f},
      {"FILTER_DCY", 0.25f}, {"FILTER_SUS", 0.0f}, {"FILTER_REL", 0.3f},
      {"CUTOFF", 480.0f}, {"RESONANCE", 0.35f}, {"FILTER_ENV", 0.7f},
      {"KEY_TRACK", 0.6f}, {"OVERTONE", 0.15f}, {"PAN", -0.25f},
      {"WAVE_B", 5.0f}, {"ATTACK_B", 0.01f}, {"DECAY_B", 1.0f},
      {"SUSTAIN_B", 0.5f}, {"RELEASE_B", 0.5f}, {"FILTER_ATK_B", 0.01f},
      {"FILTER_DCY_B", 0.18f}, {"FILTER_SUS_B", 0.0f}, {"FILTER_REL_B", 0.2f},
      {"CUTOFF_B", 700.0f}, {"RESONANCE_B", 0.3f}, {"FILTER_ENV_B", 0.65f},
      {"KEY_TRACK_B", 0.6f}, {"TUNE_B", 12.0f}, {"PAN_B", 0.25f},
      {"MIX", 0.35f}, {"VEL_AMP", 0.6f}, {"VEL_FILTER", 0.7f},
     }},

    {"BASS", "DUSTY BASS",
     {
      {"ATTACK", 0.01f}, {"DECAY", 0.28f}, {"SUSTAIN", 0.55f},
      {"RELEASE", 0.14f}, {"CUTOFF", 420.0f}, {"RESONANCE", 0.35f},
      {"OVERTONE", 0.25f}, {"OVERTONE_BRIGHT", 0.35f}, {"OVERTONE_COUNT", 5.0f},
      {"NOISE", 0.08f}, {"WAVE_B", 3.0f}, {"ATTACK_B", 0.01f},
      {"DECAY_B", 0.22f}, {"SUSTAIN_B", 0.4f}, {"RELEASE_B", 0.12f},
      {"CUTOFF_B", 300.0f}, {"RESONANCE_B", 0.25f}, {"OVERTONE_B", 0.12f},
      {"OVERTONE_BRIGHT_B", 0.4f}, {"OVERTONE_COUNT_B", 4.0f},
      {"NOISE_B", 0.05f}, {"MIX", 0.32f},
     }},
    {"BASS", "ACID LINE",
     {
      // the amp holds while the filter snaps shut: the squelch is the
      // filter envelope, not the volume
      {"ATTACK", 0.01f}, {"DECAY", 0.3f}, {"SUSTAIN", 0.8f},
      {"RELEASE", 0.12f}, {"FILTER_ATK", 0.01f}, {"FILTER_DCY", 0.18f},
      {"FILTER_SUS", 0.05f}, {"FILTER_REL", 0.1f}, {"CUTOFF", 300.0f},
      {"RESONANCE", 0.72f}, {"FILTER_ENV", 0.7f}, {"KEY_TRACK", 0.3f},
      {"OVERTONE", 0.3f}, {"OVERTONE_BRIGHT", 0.65f}, {"NOISE", 0.03f},
      {"WAVE_B", 3.0f}, {"ATTACK_B", 0.01f}, {"DECAY_B", 0.25f},
      {"SUSTAIN_B", 0.7f}, {"RELEASE_B", 0.1f}, {"FILTER_ATK_B", 0.01f},
      {"FILTER_DCY_B", 0.14f}, {"FILTER_SUS_B", 0.0f}, {"FILTER_REL_B", 0.1f},
      {"CUTOFF_B", 500.0f}, {"RESONANCE_B", 0.5f}, {"FILTER_ENV_B", 0.6f},
      {"OVERTONE_B", 0.12f}, {"OVERTONE_COUNT_B", 4.0f}, {"NOISE_B", 0.02f},
      {"MIX", 0.25f}, {"VOICE_MODE", 1.0f}, {"GLIDE", 0.06f},
      {"DRIVE", 0.3f}, {"VEL_FILTER", 0.6f},
     }},
    {"BASS", "WOBBLE BASS",
     {
      {"WAVE_A", 4.0f}, {"ATTACK", 0.01f}, {"DECAY", 0.3f}, {"SUSTAIN", 0.8f},
      {"RELEASE", 0.15f}, {"CUTOFF", 260.0f}, {"RESONANCE", 0.4f},
      {"KEY_TRACK", 0.3f}, {"WAVE_B", 3.0f}, {"ATTACK_B", 0.01f},
      {"DECAY_B", 0.3f}, {"SUSTAIN_B", 0.8f}, {"RELEASE_B", 0.15f},
      {"CUTOFF_B", 1800.0f}, {"RESONANCE_B", 0.45f}, {"TUNE_B", -12.0f},
      {"KEY_TRACK_B", 0.3f}, {"MIX", 0.5f}, {"MIX_DEPTH", 0.5f},
      {"MIX_RATE", 11.0f}, {"TIDE", 1.0f}, {"VOICE_MODE", 1.0f},
      {"GLIDE", 0.05f}, {"DRIVE", 0.35f}, {"VEL_AMP", 0.6f},
      {"VEL_FILTER", 0.3f},
     }},
    {"BASS", "SYNC GROWL",
     {
      {"WAVE_A", 2.0f}, {"ATTACK", 0.01f}, {"DECAY", 0.4f}, {"SUSTAIN", 0.7f},
      {"RELEASE", 0.12f}, {"CUTOFF", 600.0f}, {"RESONANCE", 0.3f},
      {"FILTER_ENV", 0.4f}, {"KEY_TRACK", 0.3f}, {"WAVE_B", 2.0f},
      {"ATTACK_B", 0.01f}, {"DECAY_B", 0.4f}, {"SUSTAIN_B", 0.7f},
      {"RELEASE_B", 0.12f}, {"CUTOFF_B", 1200.0f}, {"RESONANCE_B", 0.3f},
      {"TUNE_B", 5.0f}, {"FILTER_ENV_B", 0.5f}, {"KEY_TRACK_B", 0.3f},
      {"MIX", 0.6f}, {"MIX_DEPTH", 0.2f}, {"MIX_RATE", 4.0f},
      {"MIX_RANDOM", 0.15f}, {"TIDE", 0.3f}, {"TIDE_PITCH", 5.0f},
      {"SYNC", 1.0f}, {"VOICE_MODE", 1.0f}, {"GLIDE", 0.04f}, {"DRIVE", 0.35f},
      {"VEL_AMP", 0.7f}, {"VEL_FILTER", 0.4f},
     }},
    {"BASS", "COTTON SUB",
     {
      {"WAVE_A", 0.0f}, {"ATTACK", 0.02f}, {"DECAY", 0.3f}, {"SUSTAIN", 0.9f},
      {"RELEASE", 0.3f}, {"CUTOFF", 700.0f}, {"RESONANCE", 0.08f},
      {"FILTER_TYPE", 1.0f}, {"TUNE", -12.0f}, {"KEY_TRACK", 0.3f},
      {"WAVE_B", 1.0f}, {"ATTACK_B", 0.02f}, {"DECAY_B", 0.3f},
      {"SUSTAIN_B", 0.85f}, {"RELEASE_B", 0.3f}, {"CUTOFF_B", 900.0f},
      {"RESONANCE_B", 0.1f}, {"FILTER_TYPE_B", 1.0f}, {"NOISE_B", 0.03f},
      {"TUNE_B", -12.0f}, {"FINE_B", 4.0f}, {"KEY_TRACK_B", 0.3f},
      {"MIX", 0.45f}, {"MIX_DEPTH", 0.1f}, {"MIX_RATE", 2.0f},
      {"VOICE_MODE", 1.0f}, {"GLIDE", 0.06f}, {"VEL_AMP", 0.5f},
      {"VEL_FILTER", 0.4f},
     }},

    {"LEADS", "MINI LEAD",
     {
      {"WAVE_A", 2.0f}, {"ATTACK", 0.01f}, {"DECAY", 0.35f}, {"SUSTAIN", 0.6f},
      {"RELEASE", 0.2f}, {"CUTOFF", 900.0f}, {"RESONANCE", 0.35f},
      {"FILTER_ENV", 0.6f}, {"KEY_TRACK", 0.5f}, {"WAVE_B", 6.0f},
      {"ATTACK_B", 0.01f}, {"DECAY_B", 0.35f}, {"SUSTAIN_B", 0.6f},
      {"RELEASE_B", 0.2f}, {"CUTOFF_B", 1100.0f}, {"RESONANCE_B", 0.3f},
      {"FINE_B", 7.0f}, {"FILTER_ENV_B", 0.5f}, {"KEY_TRACK_B", 0.5f},
      {"MIX", 0.45f}, {"VOICE_MODE", 1.0f}, {"GLIDE", 0.08f}, {"DRIVE", 0.2f},
     }},
    {"LEADS", "SYNC LEAD",
     {
      {"WAVE_A", 2.0f}, {"ATTACK", 0.01f}, {"DECAY", 0.4f}, {"SUSTAIN", 0.6f},
      {"RELEASE", 0.25f}, {"CUTOFF", 2800.0f}, {"RESONANCE", 0.25f},
      {"FILTER_ENV", 0.4f}, {"KEY_TRACK", 0.5f}, {"PAN", -0.2f},
      {"WAVE_B", 2.0f}, {"ATTACK_B", 0.01f}, {"DECAY_B", 0.4f},
      {"SUSTAIN_B", 0.6f}, {"RELEASE_B", 0.25f}, {"CUTOFF_B", 3500.0f},
      {"RESONANCE_B", 0.25f}, {"TUNE_B", 7.0f}, {"FILTER_ENV_B", 0.5f},
      {"KEY_TRACK_B", 0.5f}, {"PAN_B", 0.2f}, {"MIX", 0.75f},
      {"MIX_DEPTH", 0.25f}, {"MIX_RATE", 3.0f}, {"MIX_RANDOM", 0.1f},
      {"TIDE_PITCH", 3.0f}, {"SYNC", 1.0f}, {"VOICE_MODE", 1.0f},
      {"GLIDE", 0.03f}, {"DRIVE", 0.15f}, {"VEL_AMP", 0.6f},
     }},
    {"LEADS", "REED LEAD",
     {
      {"WAVE_A", 5.0f}, {"ATTACK", 0.03f}, {"DECAY", 0.3f}, {"SUSTAIN", 0.6f},
      {"RELEASE", 0.25f}, {"CUTOFF", 1600.0f}, {"RESONANCE", 0.3f},
      {"FILTER_ENV", 0.45f}, {"KEY_TRACK", 0.6f}, {"PAN", -0.2f},
      {"WAVE_B", 6.0f}, {"ATTACK_B", 0.03f}, {"DECAY_B", 0.3f},
      {"SUSTAIN_B", 0.6f}, {"RELEASE_B", 0.25f}, {"CUTOFF_B", 2200.0f},
      {"RESONANCE_B", 0.25f}, {"TUNE_B", 12.0f}, {"FILTER_ENV_B", 0.4f},
      {"KEY_TRACK_B", 0.6f}, {"PAN_B", 0.2f}, {"MIX", 0.4f},
      {"VOICE_MODE", 1.0f}, {"GLIDE", 0.06f}, {"VEL_AMP", 0.6f},
      {"VEL_FILTER", 0.5f},
     }},
    {"LEADS", "DREAM LEAD",
     {
      {"WAVE_A", 1.0f}, {"ATTACK", 0.25f}, {"DECAY", 0.6f}, {"SUSTAIN", 0.8f},
      {"RELEASE", 1.4f}, {"CUTOFF", 3500.0f}, {"RESONANCE", 0.1f},
      {"OVERTONE", 0.35f}, {"OVERTONE_BRIGHT", 0.6f}, {"FILTER_ENV", 0.2f},
      {"KEY_TRACK", 0.6f}, {"PAN", -0.3f}, {"WAVE_B", 0.0f}, {"ATTACK_B", 0.3f},
      {"DECAY_B", 0.6f}, {"SUSTAIN_B", 0.8f}, {"RELEASE_B", 1.6f},
      {"CUTOFF_B", 6000.0f}, {"TUNE_B", 12.0f}, {"PAN_B", 0.3f}, {"MIX", 0.5f},
      {"MIX_DEPTH", 0.2f}, {"MIX_RATE", 2.0f}, {"MIX_RANDOM", 0.25f},
      {"TIDE", 0.3f}, {"TIDE_PITCH", 0.15f}, {"VOICE_MODE", 1.0f},
      {"GLIDE", 0.1f}, {"VEL_AMP", 0.5f}, {"VEL_FILTER", 0.3f},
      {"WANDER", 0.2f}, {"WANDER_TIME", 8.0f},
     }},
    {"LEADS", "DUB LEAD",
     {
      {"WAVE_A", 2.0f}, {"ATTACK", 0.02f}, {"DECAY", 0.4f},
      {"SUSTAIN", 0.7f}, {"RELEASE", 0.35f}, {"CUTOFF", 2200.0f},
      {"RESONANCE", 0.2f}, {"FILTER_ENV", 0.4f}, {"KEY_TRACK", 0.5f},
      {"PAN", -0.2f}, {"WAVE_B", 3.0f}, {"ATTACK_B", 0.02f},
      {"DECAY_B", 0.4f}, {"SUSTAIN_B", 0.65f}, {"RELEASE_B", 0.35f},
      {"CUTOFF_B", 1800.0f}, {"RESONANCE_B", 0.18f}, {"FINE_B", 8.0f},
      {"FILTER_ENV_B", 0.35f}, {"KEY_TRACK_B", 0.5f}, {"PAN_B", 0.2f},
      {"MIX", 0.4f}, {"VOICE_MODE", 1.0f}, {"GLIDE", 0.1f}, {"DRIVE", 0.2f},
      {"VEL_AMP", 0.6f}, {"VEL_FILTER", 0.5f}, {"TAPE_LOOP", 1.0f},
      {"TAPE_AGE", 0.55f}, {"TAPE_WOBBLE", 0.3f}, {"TAPE_MIX", 0.4f},
     }},

    {"PULSE", "TRIPLET RAIN",
     {
      {"WAVE_A", 1.0f}, {"ATTACK", 0.01f}, {"DECAY", 0.9f}, {"SUSTAIN", 0.15f},
      {"RELEASE", 1.4f}, {"CUTOFF", 3000.0f}, {"RESONANCE", 0.1f},
      {"OVERTONE", 0.3f}, {"OVERTONE_BRIGHT", 0.6f}, {"FILTER_ENV", 0.3f},
      {"KEY_TRACK", 0.5f}, {"PAN", -0.7f}, {"WAVE_B", 0.0f},
      {"ATTACK_B", 0.01f}, {"DECAY_B", 0.7f}, {"SUSTAIN_B", 0.1f},
      {"RELEASE_B", 1.2f}, {"CUTOFF_B", 7000.0f}, {"OVERTONE_B", 0.4f},
      {"OVERTONE_BRIGHT_B", 0.8f}, {"TUNE_B", 19.0f}, {"KEY_TRACK_B", 0.5f},
      {"PAN_B", 0.7f}, {"MIX", 0.5f}, {"MIX_DEPTH", 0.5f}, {"MIX_RATE", 7.0f},
      {"MIX_RANDOM", 0.1f}, {"TIDE", 0.3f}, {"VEL_AMP", 0.6f},
      {"VEL_FILTER", 0.4f},
      {"MIX_SPREAD", 0.50f}, {"MIX_SHAPE", 0.40f},
     }},
    {"PULSE", "BREATHING GATE",
     {
      {"WAVE_A", 2.0f}, {"ATTACK", 0.3f}, {"DECAY", 0.6f}, {"SUSTAIN", 0.9f},
      {"RELEASE", 1.0f}, {"CUTOFF", 450.0f}, {"RESONANCE", 0.3f},
      {"FINE", -6.0f}, {"KEY_TRACK", 0.5f}, {"PAN", -0.4f}, {"WAVE_B", 2.0f},
      {"ATTACK_B", 0.3f}, {"DECAY_B", 0.6f}, {"SUSTAIN_B", 0.9f},
      {"RELEASE_B", 1.0f}, {"CUTOFF_B", 3800.0f}, {"RESONANCE_B", 0.2f},
      {"FINE_B", 6.0f}, {"KEY_TRACK_B", 0.5f}, {"PAN_B", 0.4f}, {"MIX", 0.5f},
      {"MIX_DEPTH", 0.5f}, {"MIX_RATE", 5.0f}, {"TIDE", 0.9f}, {"DRIVE", 0.15f},
      {"VEL_AMP", 0.5f}, {"VEL_FILTER", 0.5f},
      {"MIX_SHAPE", 0.50f},
     }},
    {"PULSE", "SYNC SWEEP",
     {
      {"WAVE_A", 2.0f}, {"ATTACK", 0.4f}, {"DECAY", 0.8f}, {"SUSTAIN", 0.9f},
      {"RELEASE", 1.4f}, {"CUTOFF", 1800.0f}, {"RESONANCE", 0.2f},
      {"KEY_TRACK", 0.4f}, {"PAN", -0.3f}, {"WAVE_B", 2.0f}, {"ATTACK_B", 0.5f},
      {"DECAY_B", 0.8f}, {"SUSTAIN_B", 0.9f}, {"RELEASE_B", 1.4f},
      {"CUTOFF_B", 2600.0f}, {"RESONANCE_B", 0.25f}, {"TUNE_B", 7.0f},
      {"KEY_TRACK_B", 0.4f}, {"PAN_B", 0.3f}, {"MIX", 0.65f},
      {"MIX_DEPTH", 0.15f}, {"MIX_RATE", 2.0f}, {"MIX_RANDOM", 0.2f},
      {"TIDE", 0.2f}, {"TIDE_PITCH", 7.0f}, {"SYNC", 1.0f}, {"DRIVE", 0.1f},
      {"VEL_AMP", 0.5f}, {"VEL_FILTER", 0.4f},
      {"MIX_SPREAD", 0.20f},
     }},
    {"PULSE", "WAH GUITAR",
     {
      {"WAVE_A", 2.0f}, {"ATTACK", 0.01f}, {"DECAY", 0.35f},
      {"SUSTAIN", 0.3f}, {"RELEASE", 0.15f}, {"CUTOFF", 700.0f},
      {"RESONANCE", 0.4f}, {"FILTER_TYPE", 2.0f}, {"FILTER_ENV", 0.85f},
      {"KEY_TRACK", 0.5f}, {"PAN", -0.25f}, {"WAVE_B", 5.0f},
      {"ATTACK_B", 0.01f}, {"DECAY_B", 0.3f}, {"SUSTAIN_B", 0.25f},
      {"RELEASE_B", 0.15f}, {"CUTOFF_B", 900.0f}, {"RESONANCE_B", 0.35f},
      {"FILTER_TYPE_B", 2.0f}, {"FINE_B", 6.0f}, {"FILTER_ENV_B", 0.8f},
      {"KEY_TRACK_B", 0.5f}, {"PAN_B", 0.25f}, {"MIX", 0.35f},
      {"DRIVE", 0.1f}, {"VEL_AMP", 0.8f}, {"VEL_FILTER", 0.9f},
     }},
    {"PULSE", "FIVE OVER FOUR",
     {
      // five crossfades in every bar, against the four beats
      {"WAVE_A", 2.0f}, {"ATTACK", 0.02f}, {"DECAY", 0.6f}, {"SUSTAIN", 0.85f},
      {"RELEASE", 0.6f}, {"CUTOFF", 700.0f}, {"RESONANCE", 0.3f},
      {"KEY_TRACK", 0.5f}, {"PAN", -0.6f}, {"WAVE_B", 3.0f},
      {"ATTACK_B", 0.02f}, {"DECAY_B", 0.6f}, {"SUSTAIN_B", 0.85f},
      {"RELEASE_B", 0.6f}, {"CUTOFF_B", 2600.0f}, {"RESONANCE_B", 0.2f},
      {"FILTER_TYPE_B", 1.0f}, {"TUNE_B", 12.0f}, {"KEY_TRACK_B", 0.5f},
      {"PAN_B", 0.6f}, {"MIX", 0.5f}, {"MIX_DEPTH", 0.8f},
      {"RATE_MODE", 1.0f}, {"RATE_CYCLES", 5.0f}, {"RATE_BARS", 1.0f},
      {"MIX_SHAPE", 0.6f}, {"TIDE", 0.4f}, {"MIX_SPREAD", 0.2f},
      {"DRIVE", 0.1f}, {"VEL_AMP", 0.5f}, {"VEL_FILTER", 0.4f},
     }},

    {"ATMOSPHERE", "TAPE GHOSTS",
     {
      {"WAVE_A", 0.0f}, {"ATTACK", 2.5f}, {"DECAY", 1.5f}, {"SUSTAIN", 1.0f},
      {"RELEASE", 4.0f}, {"CUTOFF", 2400.0f}, {"RESONANCE", 0.3f},
      {"OVERTONE", 0.4f}, {"OVERTONE_BALANCE", 0.85f}, {"OVERTONE_COUNT", 5.0f},
      {"NOISE", 0.4f}, {"PAN", -0.5f}, {"WAVE_B", 1.0f}, {"ATTACK_B", 3.0f},
      {"DECAY_B", 1.5f}, {"SUSTAIN_B", 1.0f}, {"RELEASE_B", 4.5f},
      {"CUTOFF_B", 3000.0f}, {"RESONANCE_B", 0.3f}, {"OVERTONE_B", 0.3f},
      {"NOISE_B", 0.35f}, {"TUNE_B", 12.0f}, {"PAN_B", 0.5f}, {"MIX", 0.5f},
      {"MIX_DEPTH", 0.4f}, {"MIX_RATE", 28.0f}, {"MIX_RANDOM", 0.6f},
      {"TIDE", 0.5f}, {"TIDE_PITCH", 0.4f}, {"VEL_AMP", 0.3f},
      {"VEL_FILTER", 0.2f},
      {"MIX_SPREAD", 0.60f}, {"MIX_SHAPE", -0.20f},
      {"TAPE_LOOP", 3.0f}, {"TAPE_AGE", 0.45f}, {"TAPE_WOBBLE", 0.60f}, {"TAPE_MIX", 0.45f},
      {"FERMENT", 0.50f}, {"FERMENT_TIME", 10.0f},
      {"WANDER", 0.35f}, {"WANDER_TIME", 16.0f}, {"WANDER_TEXTURE", 1.0f},
     }},
    {"ATMOSPHERE", "ATTIC DUST",
     {
      {"WAVE_A", 1.0f}, {"ATTACK", 0.02f}, {"DECAY", 2.0f},
      {"SUSTAIN", 0.1f}, {"RELEASE", 2.5f}, {"CUTOFF", 2400.0f},
      {"RESONANCE", 0.3f}, {"FILTER_TYPE", 4.0f}, {"OVERTONE", 0.5f},
      {"OVERTONE_BRIGHT", 0.8f}, {"OVERTONE_COUNT", 6.0f}, {"NOISE", 0.3f},
      {"KEY_TRACK", 0.5f}, {"PAN", -0.4f}, {"WAVE_B", 0.0f},
      {"ATTACK_B", 0.02f}, {"DECAY_B", 1.6f}, {"SUSTAIN_B", 0.05f},
      {"RELEASE_B", 2.2f}, {"CUTOFF_B", 900.0f}, {"FILTER_TYPE_B", 3.0f},
      {"NOISE_B", 0.4f}, {"TUNE_B", 12.0f}, {"FINE_B", -14.0f},
      {"PAN_B", 0.4f}, {"MIX", 0.4f}, {"MIX_DEPTH", 0.3f},
      {"RATE_MODE", 2.0f}, {"RATE_HZ", 0.13f}, {"MIX_RANDOM", 0.6f},
      {"TIDE", 0.3f}, {"TIDE_PITCH", 0.25f}, {"VEL_AMP", 0.7f},
      {"VEL_FILTER", 0.5f},
      {"TAPE_LOOP", 4.0f}, {"TAPE_AGE", 0.40f}, {"TAPE_WOBBLE", 0.60f}, {"TAPE_MIX", 0.40f},
      {"FERMENT", 0.60f}, {"FERMENT_TIME", 6.0f},
     }},
    {"ATMOSPHERE", "WEIGHTLESS",
     {
      {"WAVE_A", 0.0f}, {"ATTACK", 3.2f}, {"DECAY", 2.0f}, {"SUSTAIN", 1.0f},
      {"RELEASE", 5.0f}, {"CUTOFF", 1500.0f}, {"RESONANCE", 0.05f},
      {"FILTER_TYPE", 1.0f}, {"OVERTONE", 0.25f}, {"OVERTONE_BRIGHT", 0.3f},
      {"OVERTONE_COUNT", 4.0f}, {"NOISE", 0.02f}, {"PAN", -0.5f},
      {"WAVE_B", 1.0f}, {"ATTACK_B", 3.6f}, {"DECAY_B", 2.0f},
      {"SUSTAIN_B", 1.0f}, {"RELEASE_B", 5.0f}, {"CUTOFF_B", 2200.0f},
      {"FILTER_TYPE_B", 1.0f}, {"TUNE_B", 12.0f}, {"FINE_B", 4.0f},
      {"PAN_B", 0.5f}, {"MIX", 0.5f}, {"MIX_DEPTH", 0.6f},
      {"RATE_MODE", 1.0f}, {"RATE_CYCLES", 3.0f}, {"RATE_BARS", 4.0f},
      {"MIX_RANDOM", 0.5f}, {"TIDE", 0.6f}, {"TIDE_PITCH", 0.3f},
      {"MIX_SPREAD", 0.8f}, {"VEL_AMP", 0.2f}, {"VEL_FILTER", 0.2f},
      {"TAPE_LOOP", 5.0f}, {"TAPE_AGE", 0.25f}, {"TAPE_WOBBLE", 0.40f}, {"TAPE_MIX", 0.40f},
      {"WANDER", 0.5f}, {"WANDER_TIME", 24.0f}, {"WANDER_TEXTURE", 1.0f},
     }},
    {"ATMOSPHERE", "STATIC RAIN",
     {
      {"WAVE_A", 6.0f}, {"ATTACK", 1.5f}, {"DECAY", 1.0f}, {"SUSTAIN", 0.8f},
      {"RELEASE", 2.5f}, {"CUTOFF", 3500.0f}, {"RESONANCE", 0.5f},
      {"OVERTONE", 0.1f}, {"NOISE", 0.6f}, {"FILTER_ENV", -0.3f},
      {"PAN", -0.6f}, {"WAVE_B", 0.0f}, {"ATTACK_B", 1.8f}, {"DECAY_B", 1.0f},
      {"SUSTAIN_B", 0.8f}, {"RELEASE_B", 2.8f}, {"CUTOFF_B", 4500.0f},
      {"RESONANCE_B", 0.4f}, {"NOISE_B", 0.5f}, {"TUNE_B", 12.0f},
      {"FILTER_ENV_B", -0.3f}, {"PAN_B", 0.6f}, {"MIX", 0.5f},
      {"MIX_DEPTH", 0.3f}, {"MIX_RATE", 24.0f}, {"MIX_RANDOM", 0.7f},
      {"TIDE", 0.4f}, {"VEL_AMP", 0.4f},
      {"MIX_SPREAD", 0.80f}, {"MIX_SHAPE", 0.40f},
     }},
    {"ATMOSPHERE", "FROZEN DRONE",
     {
      // play a chord, press FREEZE and keep playing over the held loop;
      // the tape ages slowly so a frozen pass stays full
      {"WAVE_A", 0.0f}, {"ATTACK", 2.5f}, {"DECAY", 1.5f}, {"SUSTAIN", 1.0f},
      {"RELEASE", 5.0f}, {"CUTOFF", 1400.0f}, {"RESONANCE", 0.1f},
      {"FILTER_TYPE", 1.0f}, {"OVERTONE", 0.3f}, {"OVERTONE_COUNT", 4.0f},
      {"NOISE", 0.05f}, {"PAN", -0.45f}, {"WAVE_B", 2.0f}, {"ATTACK_B", 3.0f},
      {"DECAY_B", 1.5f}, {"SUSTAIN_B", 1.0f}, {"RELEASE_B", 5.0f},
      {"CUTOFF_B", 900.0f}, {"RESONANCE_B", 0.15f}, {"FILTER_TYPE_B", 1.0f},
      {"TUNE_B", 7.0f}, {"FINE_B", 5.0f}, {"PAN_B", 0.45f}, {"MIX", 0.45f},
      {"MIX_DEPTH", 0.3f}, {"RATE_MODE", 0.0f}, {"RATE_DIV", 0.0f},
      {"MIX_RANDOM", 0.3f}, {"TIDE", 0.3f}, {"MIX_SPREAD", 0.5f},
      {"VEL_AMP", 0.2f}, {"VEL_FILTER", 0.2f}, {"TAPE_LOOP", 4.0f},
      {"TAPE_AGE", 0.15f}, {"TAPE_WOBBLE", 0.15f}, {"TAPE_MIX", 0.5f},
      {"WANDER", 0.4f}, {"WANDER_TIME", 40.0f}, {"WANDER_TEXTURE", 1.0f},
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
    {"OVERTONE_BALANCE", 0.2f, 0.8f, false},
    {"OVERTONE_COUNT", 1.0f, 6.0f, true},
    {"NOISE", 0.0f, 0.4f, false},
    {"SUB", 0.0f, 0.5f, false},
    {"THICK_B", 0.0f, 0.6f, false},
    {"OVERTONE_B", 0.0f, 0.6f, false},
    {"OVERTONE_BRIGHT_B", 0.2f, 0.8f, false},
    {"OVERTONE_BALANCE_B", 0.2f, 0.8f, false},
    {"OVERTONE_COUNT_B", 1.0f, 6.0f, true},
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
