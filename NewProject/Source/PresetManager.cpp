/*
  ==============================================================================

    PresetManager.cpp

  ==============================================================================
*/

#include "PresetManager.h"
#include "MixModulation.h"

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
    {"SUNRISE", "SUNLIT FIELD",
     {
       {"WAVE_A", 1.0f}, {"ATTACK", 1.4f}, {"DECAY", 1.0f}, {"SUSTAIN", 0.85f},
       {"RELEASE", 3.6f}, {"CUTOFF", 4200.0f}, {"RESONANCE", 0.08f},
       {"OVERTONE", 0.4f}, {"OVERTONE_BRIGHT", 0.75f}, {"OVERTONE_COUNT", 6.0f},
       {"PAN", -0.35f}, {"WAVE_B", 0.0f}, {"ATTACK_B", 1.7f}, {"DECAY_B", 1.0f},
       {"SUSTAIN_B", 0.8f}, {"RELEASE_B", 3.8f}, {"CUTOFF_B", 5000.0f},
       {"OVERTONE_B", 0.3f}, {"OVERTONE_BRIGHT_B", 0.7f}, {"TUNE_B", 7.0f},
       {"PAN_B", 0.35f}, {"MIX", 0.45f}, {"MIX_DEPTH", 0.3f}, {"MIX_RATE", 2.0f},
       {"MIX_RANDOM", 0.3f}, {"TIDE", 0.35f}, {"VEL_AMP", 0.4f},
       {"VEL_FILTER", 0.25f},
       {"MIX_SPREAD", 0.45f}, {"MIX_SHAPE", 0.20f},
     }},
    {"SUNRISE", "BLOOM",
     {
       {"WAVE_A", 1.0f}, {"ATTACK", 2.4f}, {"DECAY", 2.0f}, {"SUSTAIN", 0.9f},
       {"RELEASE", 3.5f}, {"CUTOFF", 2200.0f}, {"RESONANCE", 0.2f},
       {"FILTER_TYPE", 3.0f}, {"OVERTONE", 0.4f}, {"OVERTONE_BRIGHT", 0.5f},
       {"FILTER_ENV", -0.55f}, {"PAN", -0.35f}, {"WAVE_B", 1.0f},
       {"ATTACK_B", 2.8f}, {"DECAY_B", 2.0f}, {"SUSTAIN_B", 0.9f},
       {"RELEASE_B", 3.8f}, {"CUTOFF_B", 1800.0f}, {"RESONANCE_B", 0.18f},
       {"FILTER_TYPE_B", 3.0f}, {"TUNE_B", -12.0f}, {"FINE_B", 5.0f},
       {"FILTER_ENV_B", -0.5f}, {"PAN_B", 0.35f}, {"MIX", 0.5f},
       {"MIX_DEPTH", 0.2f}, {"MIX_RATE", 0.0f}, {"MIX_RANDOM", 0.3f},
       {"TIDE", 0.35f}, {"MIX_SPREAD", 0.4f}, {"VEL_AMP", 0.5f},
       {"VEL_FILTER", 0.5f},
     }},
    {"SUNRISE", "PAPER AIR",
     {
       {"WAVE_A", 1.0f}, {"ATTACK", 1.2f}, {"DECAY", 1.0f}, {"SUSTAIN", 0.85f},
       {"RELEASE", 2.5f}, {"CUTOFF", 1300.0f}, {"RESONANCE", 0.15f},
       {"FILTER_TYPE", 3.0f}, {"OVERTONE", 0.4f}, {"OVERTONE_BRIGHT", 0.6f},
       {"NOISE", 0.08f}, {"FINE", -6.0f}, {"PAN", -0.4f}, {"WAVE_B", 0.0f},
       {"ATTACK_B", 1.6f}, {"DECAY_B", 1.0f}, {"SUSTAIN_B", 0.8f},
       {"RELEASE_B", 2.8f}, {"CUTOFF_B", 800.0f}, {"RESONANCE_B", 0.1f},
       {"FILTER_TYPE_B", 3.0f}, {"NOISE_B", 0.12f}, {"TUNE_B", 12.0f},
       {"FINE_B", 6.0f}, {"PAN_B", 0.4f}, {"MIX", 0.5f}, {"MIX_DEPTH", 0.3f},
       {"MIX_RATE", 1.0f}, {"MIX_RANDOM", 0.25f}, {"TIDE", 0.4f},
       {"MIX_SPREAD", 0.4f}, {"VEL_AMP", 0.4f}, {"VEL_FILTER", 0.3f},
     }},
    {"SUNRISE", "SILK DUST",
     {
       {"WAVE_A", 1.0f}, {"ATTACK", 0.9f}, {"DECAY", 1.2f}, {"SUSTAIN", 0.8f},
       {"RELEASE", 2.2f}, {"CUTOFF", 450.0f}, {"RESONANCE", 0.12f},
       {"FILTER_TYPE", 3.0f}, {"OVERTONE", 0.5f}, {"OVERTONE_BRIGHT", 0.7f},
       {"OVERTONE_COUNT", 6.0f}, {"NOISE", 0.2f}, {"PAN", -0.5f},
       {"WAVE_B", 1.0f}, {"ATTACK_B", 1.1f}, {"DECAY_B", 1.2f},
       {"SUSTAIN_B", 0.7f}, {"RELEASE_B", 2.4f}, {"CUTOFF_B", 550.0f},
       {"RESONANCE_B", 0.1f}, {"FILTER_TYPE_B", 3.0f}, {"OVERTONE_B", 0.4f},
       {"OVERTONE_BRIGHT_B", 0.7f}, {"NOISE_B", 0.18f}, {"FINE_B", 9.0f},
       {"PAN_B", 0.5f}, {"MIX", 0.45f}, {"MIX_DEPTH", 0.25f},
       {"MIX_RATE", 8.0f}, {"MIX_RANDOM", 0.4f}, {"TIDE", 0.3f},
       {"MIX_SPREAD", 0.5f}, {"VEL_AMP", 0.5f}, {"VEL_FILTER", 0.4f},
       {"TAPE_LOOP", 4.0f}, {"TAPE_AGE", 0.35f}, {"TAPE_WOBBLE", 0.30f}, {"TAPE_MIX", 0.30f},
     }},
    {"SUNRISE", "THIN GLASS",
     {
       {"WAVE_A", 1.0f}, {"ATTACK", 0.02f}, {"DECAY", 0.8f}, {"SUSTAIN", 0.5f},
       {"RELEASE", 1.5f}, {"CUTOFF", 300.0f}, {"RESONANCE", 0.3f},
       {"FILTER_TYPE", 3.0f}, {"OVERTONE", 0.6f}, {"OVERTONE_BRIGHT", 0.8f},
       {"OVERTONE_COUNT", 6.0f}, {"KEY_TRACK", 0.5f}, {"WAVE_B", 0.0f},
       {"ATTACK_B", 0.02f}, {"DECAY_B", 0.8f}, {"SUSTAIN_B", 0.5f},
       {"RELEASE_B", 1.5f}, {"CUTOFF_B", 450.0f}, {"RESONANCE_B", 0.2f},
       {"FILTER_TYPE_B", 3.0f}, {"OVERTONE_B", 0.3f},
       {"OVERTONE_BRIGHT_B", 0.8f}, {"TUNE_B", 12.0f}, {"FINE_B", 4.0f},
       {"KEY_TRACK_B", 0.5f}, {"MIX", 0.4f}, {"MIX_DEPTH", 0.15f},
       {"MIX_RATE", 5.0f}, {"MIX_RANDOM", 0.1f}, {"VEL_AMP", 0.6f},
       {"VEL_FILTER", 0.5f},
     }},
   {"SUNRISE", "FIRST LIGHT",
     {
      {"WAVE_A", 2.0f}, {"ATTACK", 1.8f}, {"DECAY", 1.2f},
      {"SUSTAIN", 0.85f}, {"RELEASE", 3.2f}, {"CUTOFF", 3800.0f},
      {"RESONANCE", 0.1f}, {"FILTER_TYPE", 1.0f}, {"OVERTONE", 0.35f},
      {"OVERTONE_BRIGHT", 0.8f}, {"OVERTONE_COUNT", 6.0f},
      {"FILTER_ENV", 0.25f}, {"KEY_TRACK", 0.5f}, {"PAN", -0.4f},
      {"WAVE_B", 1.0f}, {"ATTACK_B", 2.1f}, {"DECAY_B", 1.2f},
      {"SUSTAIN_B", 0.8f}, {"RELEASE_B", 3.4f}, {"CUTOFF_B", 6500.0f},
      {"OVERTONE_B", 0.3f}, {"OVERTONE_BRIGHT_B", 0.85f}, {"TUNE_B", 12.0f},
      {"FINE_B", 6.0f}, {"KEY_TRACK_B", 0.5f}, {"PAN_B", 0.4f},
      {"MIX", 0.45f}, {"MIX_DEPTH", 0.25f}, {"RATE_MODE", 1.0f},
      {"RATE_CYCLES", 3.0f}, {"RATE_BARS", 3.0f}, {"MIX_RANDOM", 0.3f},
      {"TIDE", 0.35f}, {"MIX_SPREAD", 0.5f}, {"VEL_AMP", 0.4f},
      {"VEL_FILTER", 0.3f},
     }},
   {"SUNRISE", "MORNING DEW",
     {
      {"WAVE_A", 0.0f}, {"ATTACK", 0.01f}, {"DECAY", 1.4f},
      {"SUSTAIN", 0.15f}, {"RELEASE", 1.6f}, {"CUTOFF", 7000.0f},
      {"RESONANCE", 0.1f}, {"OVERTONE", 0.5f}, {"OVERTONE_BRIGHT", 0.85f},
      {"OVERTONE_BALANCE", 0.8f}, {"OVERTONE_COUNT", 6.0f},
      {"FILTER_ENV", 0.3f}, {"KEY_TRACK", 0.6f}, {"PAN", -0.5f},
      {"WAVE_B", 1.0f}, {"ATTACK_B", 0.01f}, {"DECAY_B", 1.0f},
      {"SUSTAIN_B", 0.1f}, {"RELEASE_B", 1.4f}, {"CUTOFF_B", 9000.0f},
      {"TUNE_B", 19.0f}, {"FINE_B", 5.0f}, {"KEY_TRACK_B", 0.6f},
      {"PAN_B", 0.5f}, {"MIX", 0.4f}, {"MIX_DEPTH", 0.2f},
      {"RATE_MODE", 0.0f}, {"RATE_DIV", 6.0f}, {"RATE_FEEL", 2.0f},
      {"MIX_SHAPE", 0.4f}, {"MIX_SPREAD", 0.6f}, {"TIDE_PITCH", 0.15f},
      {"VEL_AMP", 0.8f}, {"VEL_FILTER", 0.6f},
     }},
   {"SUNRISE", "GOLDEN HOUR",
     {
      {"WAVE_A", 2.0f}, {"ATTACK", 1.2f}, {"DECAY", 1.0f}, {"SUSTAIN", 0.8f},
      {"RELEASE", 2.8f}, {"CUTOFF", 3000.0f}, {"RESONANCE", 0.15f},
      {"OVERTONE", 0.25f}, {"OVERTONE_BRIGHT", 0.7f},
      {"OVERTONE_COUNT", 5.0f}, {"FILTER_ENV", 0.4f}, {"KEY_TRACK", 0.4f},
      {"FINE", -7.0f}, {"PAN", -0.3f}, {"WAVE_B", 5.0f}, {"ATTACK_B", 1.4f},
      {"DECAY_B", 1.0f}, {"SUSTAIN_B", 0.8f}, {"RELEASE_B", 3.0f},
      {"CUTOFF_B", 2600.0f}, {"RESONANCE_B", 0.15f}, {"FINE_B", 7.0f},
      {"KEY_TRACK_B", 0.4f}, {"PAN_B", 0.3f}, {"MIX", 0.5f},
      {"MIX_DEPTH", 0.3f}, {"RATE_MODE", 0.0f}, {"RATE_DIV", 2.0f},
      {"MIX_RANDOM", 0.2f}, {"TIDE", 0.45f}, {"MIX_SPREAD", 0.4f},
      {"MIX_SHAPE", 0.15f}, {"DRIVE", 0.12f}, {"VEL_AMP", 0.5f},
      {"VEL_FILTER", 0.4f},
     }},
    {"DREAMY", "VELVET NEBULA",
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
     }},
    {"DREAMY", "SLOW ORBIT",
     {
       {"WAVE_A", 0.0f}, {"ATTACK", 3.5f}, {"DECAY", 1.8f}, {"SUSTAIN", 0.88f},
       {"RELEASE", 4.8f}, {"CUTOFF", 950.0f}, {"RESONANCE", 0.22f},
       {"OVERTONE", 0.14f}, {"OVERTONE_BRIGHT", 0.3f},
       {"OVERTONE_BALANCE", 0.55f}, {"OVERTONE_COUNT", 4.0f}, {"NOISE", 0.025f},
       {"PAN", -0.6f}, {"WAVE_B", 2.0f}, {"ATTACK_B", 2.2f}, {"DECAY_B", 2.6f},
       {"SUSTAIN_B", 0.72f}, {"RELEASE_B", 4.2f}, {"CUTOFF_B", 2400.0f},
       {"RESONANCE_B", 0.16f}, {"OVERTONE_B", 0.24f},
       {"OVERTONE_BRIGHT_B", 0.48f}, {"OVERTONE_BALANCE_B", 0.38f},
       {"NOISE_B", 0.012f}, {"PAN_B", 0.6f}, {"MIX", 0.42f},
       {"MIX_DEPTH", 0.28f}, {"MIX_RATE", 8.0f}, {"MIX_RANDOM", 0.38f},
       {"TIDE", 0.55f}, {"VEL_AMP", 0.45f}, {"VEL_FILTER", 0.72f},
       {"MIX_SPREAD", 0.40f},
       {"TAPE_LOOP", 4.0f}, {"TAPE_AGE", 0.35f}, {"TAPE_WOBBLE", 0.20f}, {"TAPE_MIX", 0.35f},
     }},
    {"DREAMY", "SOLINA DREAM",
     {
       {"WAVE_A", 2.0f}, {"ATTACK", 0.7f}, {"DECAY", 0.8f}, {"SUSTAIN", 0.9f},
       {"RELEASE", 2.2f}, {"CUTOFF", 3200.0f}, {"RESONANCE", 0.08f},
       {"OVERTONE", 0.2f}, {"OVERTONE_BRIGHT", 0.4f}, {"FINE", -11.0f},
       {"KEY_TRACK", 0.3f}, {"PAN", -0.4f}, {"WAVE_B", 2.0f}, {"ATTACK_B", 0.7f},
       {"DECAY_B", 0.8f}, {"SUSTAIN_B", 0.9f}, {"RELEASE_B", 2.2f},
       {"CUTOFF_B", 3300.0f}, {"RESONANCE_B", 0.08f}, {"OVERTONE_B", 0.2f},
       {"OVERTONE_BRIGHT_B", 0.4f}, {"FINE_B", 11.0f}, {"KEY_TRACK_B", 0.3f},
       {"PAN_B", 0.4f}, {"MIX", 0.5f}, {"MIX_DEPTH", 0.12f}, {"MIX_RATE", 5.0f},
       {"MIX_RANDOM", 0.15f}, {"MIX_SPREAD", 0.9f}, {"TIDE", 0.1f},
       {"TIDE_PITCH", 0.12f},
       {"DRIVE", 0.08f}, {"VEL_AMP", 0.4f}, {"VEL_FILTER", 0.25f},
     }},
    {"DREAMY", "MOSS PAD",
     {
       {"WAVE_A", 2.0f}, {"ATTACK", 2.0f}, {"DECAY", 1.6f}, {"SUSTAIN", 0.85f},
       {"RELEASE", 3.5f}, {"CUTOFF", 2800.0f}, {"RESONANCE", 0.1f},
       {"FILTER_TYPE", 1.0f}, {"OVERTONE", 0.15f}, {"OVERTONE_BRIGHT", 0.3f},
       {"FINE", -7.0f}, {"PAN", -0.4f}, {"WAVE_B", 1.0f}, {"ATTACK_B", 2.4f},
       {"DECAY_B", 1.6f}, {"SUSTAIN_B", 0.8f}, {"RELEASE_B", 3.8f},
       {"CUTOFF_B", 2200.0f}, {"RESONANCE_B", 0.1f}, {"FILTER_TYPE_B", 1.0f},
       {"NOISE_B", 0.02f}, {"FINE_B", 7.0f}, {"PAN_B", 0.4f}, {"MIX", 0.5f},
       {"MIX_DEPTH", 0.25f}, {"MIX_RATE", 0.0f}, {"MIX_RANDOM", 0.3f},
       {"TIDE", 0.4f}, {"MIX_SPREAD", 0.5f}, {"VEL_AMP", 0.5f},
       {"VEL_FILTER", 0.6f},
     }},
    {"DREAMY", "WOOL STRINGS",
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
     }},
    {"DREAMY", "STRING WASH",
     {
       {"WAVE_A", 2.0f}, {"ATTACK", 0.9f}, {"DECAY", 0.8f}, {"SUSTAIN", 0.85f},
       {"RELEASE", 1.8f}, {"CUTOFF", 2200.0f}, {"RESONANCE", 0.1f},
       {"OVERTONE", 0.15f}, {"OVERTONE_BRIGHT", 0.3f}, {"NOISE", 0.02f},
       {"FINE", -14.0f}, {"FILTER_ENV", 0.25f}, {"KEY_TRACK", 0.4f},
       {"PAN", -0.5f}, {"WAVE_B", 2.0f}, {"ATTACK_B", 0.9f}, {"DECAY_B", 0.8f},
       {"SUSTAIN_B", 0.85f}, {"RELEASE_B", 1.8f}, {"CUTOFF_B", 2200.0f},
       {"RESONANCE_B", 0.1f}, {"OVERTONE_B", 0.15f}, {"OVERTONE_BRIGHT_B", 0.3f},
       {"NOISE_B", 0.02f}, {"FINE_B", 14.0f}, {"FILTER_ENV_B", 0.25f},
       {"KEY_TRACK_B", 0.4f}, {"PAN_B", 0.5f}, {"MIX", 0.5f},
       {"MIX_DEPTH", 0.15f}, {"MIX_RATE", 28.0f}, {"MIX_RANDOM", 0.2f},
       {"TIDE", 0.15f}, {"TIDE_PITCH", 0.2f}, {"VEL_AMP", 0.5f},
       {"VEL_FILTER", 0.3f},
       {"MIX_SPREAD", 0.70f},
       {"TAPE_LOOP", 5.0f}, {"TAPE_AGE", 0.30f}, {"TAPE_WOBBLE", 0.25f}, {"TAPE_MIX", 0.35f},
     }},
    {"DREAMY", "TWIN MOONS",
     {
       {"WAVE_A", 1.0f}, {"ATTACK", 1.4f}, {"DECAY", 1.2f}, {"SUSTAIN", 0.9f},
       {"RELEASE", 3.2f}, {"CUTOFF", 2600.0f}, {"RESONANCE", 0.12f},
       {"OVERTONE", 0.25f}, {"OVERTONE_BRIGHT", 0.45f}, {"OVERTONE_COUNT", 5.0f},
       {"KEY_TRACK", 0.3f}, {"PAN", -0.9f}, {"WAVE_B", 0.0f}, {"ATTACK_B", 1.8f},
       {"DECAY_B", 1.2f}, {"SUSTAIN_B", 0.85f}, {"RELEASE_B", 3.6f},
       {"CUTOFF_B", 6000.0f}, {"OVERTONE_B", 0.2f}, {"OVERTONE_BRIGHT_B", 0.5f},
       {"TUNE_B", 12.0f}, {"FINE_B", 5.0f}, {"KEY_TRACK_B", 0.3f},
       {"PAN_B", 0.9f}, {"MIX", 0.5f}, {"MIX_DEPTH", 0.5f}, {"MIX_RATE", 1.0f},
       {"MIX_RANDOM", 0.15f}, {"MIX_SPREAD", 0.5f}, {"TIDE", 0.25f},
       {"VEL_AMP", 0.4f}, {"VEL_FILTER", 0.3f},
       {"MIX_SHAPE", 0.20f},
       {"TAPE_LOOP", 4.0f}, {"TAPE_AGE", 0.35f}, {"TAPE_WOBBLE", 0.30f}, {"TAPE_MIX", 0.30f},
     }},
   {"DREAMY", "LULLABY",
     {
      {"WAVE_A", 1.0f}, {"ATTACK", 1.5f}, {"DECAY", 1.0f},
      {"SUSTAIN", 0.85f}, {"RELEASE", 3.0f}, {"CUTOFF", 2000.0f},
      {"RESONANCE", 0.05f}, {"FILTER_TYPE", 1.0f}, {"OVERTONE", 0.15f},
      {"OVERTONE_BRIGHT", 0.3f}, {"OVERTONE_COUNT", 4.0f}, {"NOISE", 0.02f},
      {"PAN", -0.35f}, {"WAVE_B", 0.0f}, {"ATTACK_B", 1.8f},
      {"DECAY_B", 1.0f}, {"SUSTAIN_B", 0.85f}, {"RELEASE_B", 3.2f},
      {"CUTOFF_B", 2600.0f}, {"FILTER_TYPE_B", 1.0f}, {"TUNE_B", 12.0f},
      {"FINE_B", 5.0f}, {"PAN_B", 0.35f}, {"MIX", 0.4f},
      {"MIX_DEPTH", 0.25f}, {"RATE_MODE", 0.0f}, {"RATE_DIV", 3.0f},
      {"RATE_FEEL", 1.0f}, {"TIDE", 0.2f}, {"MIX_SPREAD", 0.4f},
      {"VEL_AMP", 0.3f}, {"VEL_FILTER", 0.2f},
     }},
    {"TENDER", "WARM KEYS",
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
    {"TENDER", "PILLOW KEYS",
     {
       {"WAVE_A", 1.0f}, {"ATTACK", 0.01f}, {"DECAY", 0.9f}, {"SUSTAIN", 0.4f},
       {"RELEASE", 1.0f}, {"CUTOFF", 2400.0f}, {"RESONANCE", 0.06f},
       {"FILTER_TYPE", 1.0f}, {"FILTER_ENV", 0.25f}, {"KEY_TRACK", 0.5f},
       {"WAVE_B", 0.0f}, {"ATTACK_B", 0.01f}, {"DECAY_B", 0.7f},
       {"SUSTAIN_B", 0.3f}, {"RELEASE_B", 0.9f}, {"CUTOFF_B", 3500.0f},
       {"RESONANCE_B", 0.05f}, {"FILTER_TYPE_B", 1.0f}, {"TUNE_B", 12.0f},
       {"FINE_B", 3.0f}, {"KEY_TRACK_B", 0.5f}, {"MIX", 0.35f},
       {"MIX_DEPTH", 0.0f}, {"VEL_AMP", 0.7f}, {"VEL_FILTER", 0.6f},
     }},
    {"TENDER", "GLASS BELL",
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
    {"TENDER", "SHIMMER PLUCK",
     {
       {"WAVE_A", 1.0f}, {"ATTACK", 0.01f}, {"DECAY", 0.7f}, {"SUSTAIN", 0.0f},
       {"RELEASE", 0.6f}, {"CUTOFF", 2600.0f}, {"RESONANCE", 0.15f},
       {"OVERTONE", 0.25f}, {"OVERTONE_BRIGHT", 0.6f}, {"OVERTONE_COUNT", 5.0f},
       {"FILTER_ENV", 0.5f}, {"KEY_TRACK", 0.6f}, {"PAN", -0.5f},
       {"WAVE_B", 6.0f}, {"ATTACK_B", 0.01f}, {"DECAY_B", 0.5f},
       {"SUSTAIN_B", 0.0f}, {"RELEASE_B", 0.5f}, {"CUTOFF_B", 4200.0f},
       {"RESONANCE_B", 0.2f}, {"TUNE_B", 12.0f}, {"FINE_B", 6.0f},
       {"FILTER_ENV_B", 0.4f}, {"KEY_TRACK_B", 0.6f}, {"PAN_B", 0.5f},
       {"MIX", 0.4f}, {"MIX_DEPTH", 0.25f}, {"MIX_RATE", 21.0f},
       {"MIX_RANDOM", 0.1f}, {"TIDE", 0.3f}, {"VEL_AMP", 0.7f},
       {"VEL_FILTER", 0.6f},
       {"MIX_SPREAD", 0.60f},
       {"TAPE_LOOP", 1.0f}, {"TAPE_AGE", 0.50f}, {"TAPE_WOBBLE", 0.20f}, {"TAPE_MIX", 0.30f},
     }},
    {"TENDER", "WOOD PLUCK",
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
    {"TENDER", "DUSK FLUTE",
     {
       {"WAVE_A", 0.0f}, {"ATTACK", 0.12f}, {"DECAY", 0.4f}, {"SUSTAIN", 0.8f},
       {"RELEASE", 0.7f}, {"CUTOFF", 2600.0f}, {"RESONANCE", 0.12f},
       {"FILTER_TYPE", 1.0f}, {"OVERTONE", 0.2f}, {"OVERTONE_BRIGHT", 0.35f},
       {"OVERTONE_BALANCE", 0.8f}, {"OVERTONE_COUNT", 3.0f}, {"NOISE", 0.07f},
       {"KEY_TRACK", 0.6f}, {"WAVE_B", 1.0f}, {"ATTACK_B", 0.14f},
       {"DECAY_B", 0.4f}, {"SUSTAIN_B", 0.75f}, {"RELEASE_B", 0.7f},
       {"CUTOFF_B", 2000.0f}, {"RESONANCE_B", 0.1f}, {"FILTER_TYPE_B", 1.0f},
       {"NOISE_B", 0.06f}, {"TUNE_B", 12.0f}, {"FINE_B", 5.0f},
       {"KEY_TRACK_B", 0.6f}, {"MIX", 0.6f}, {"MIX_DEPTH", 0.15f},
       {"MIX_RATE", 29.0f}, {"MIX_RANDOM", 0.3f}, {"VOICE_MODE", 1.0f},
       {"GLIDE", 0.12f}, {"VEL_AMP", 0.6f}, {"VEL_FILTER", 0.4f},
     }},
   {"TENDER", "MUSIC BOX",
     {
      {"WAVE_A", 0.0f}, {"ATTACK", 0.01f}, {"DECAY", 1.8f},
      {"SUSTAIN", 0.0f}, {"RELEASE", 1.6f}, {"CUTOFF", 8000.0f},
      {"RESONANCE", 0.1f}, {"OVERTONE", 0.5f}, {"OVERTONE_BRIGHT", 0.9f},
      {"OVERTONE_BALANCE", 0.85f}, {"OVERTONE_COUNT", 6.0f},
      {"FILTER_ENV", 0.2f}, {"KEY_TRACK", 0.6f}, {"PAN", -0.3f},
      {"WAVE_B", 1.0f}, {"ATTACK_B", 0.01f}, {"DECAY_B", 1.2f},
      {"SUSTAIN_B", 0.0f}, {"RELEASE_B", 1.4f}, {"CUTOFF_B", 9000.0f},
      {"TUNE_B", 12.0f}, {"FINE_B", 9.0f}, {"KEY_TRACK_B", 0.6f},
      {"PAN_B", 0.3f}, {"MIX", 0.35f}, {"MIX_DEPTH", 0.15f},
      {"RATE_MODE", 0.0f}, {"RATE_DIV", 5.0f}, {"RATE_FEEL", 1.0f},
      {"VEL_AMP", 0.8f}, {"VEL_FILTER", 0.6f},
       {"TAPE_LOOP", 2.0f}, {"TAPE_AGE", 0.45f}, {"TAPE_WOBBLE", 0.30f}, {"TAPE_MIX", 0.35f},
     }},
   {"TENDER", "FELT PIANO",
     {
      {"WAVE_A", 1.0f}, {"ATTACK", 0.01f}, {"DECAY", 1.4f},
      {"SUSTAIN", 0.12f}, {"RELEASE", 0.6f}, {"CUTOFF", 1800.0f},
      {"RESONANCE", 0.05f}, {"OVERTONE", 0.25f}, {"OVERTONE_BRIGHT", 0.35f},
      {"OVERTONE_BALANCE", 0.3f}, {"OVERTONE_COUNT", 3.0f},
      {"FILTER_ENV", 0.5f}, {"KEY_TRACK", 0.5f}, {"PAN", -0.2f},
      {"WAVE_B", 0.0f}, {"ATTACK_B", 0.01f}, {"DECAY_B", 1.0f},
      {"SUSTAIN_B", 0.1f}, {"RELEASE_B", 0.5f}, {"CUTOFF_B", 1400.0f},
      {"FINE_B", 3.0f}, {"FILTER_ENV_B", 0.3f}, {"KEY_TRACK_B", 0.5f},
      {"PAN_B", 0.2f}, {"MIX", 0.3f}, {"NOISE", 0.01f}, {"VEL_AMP", 0.9f},
      {"VEL_FILTER", 0.8f},
     }},
    {"STEADY", "TONEWHEEL",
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
    {"STEADY", "RHODES DUST",
     {
      {"WAVE_A", 1.0f}, {"ATTACK", 0.01f}, {"DECAY", 1.6f},
      {"SUSTAIN", 0.25f}, {"RELEASE", 0.7f}, {"CUTOFF", 3200.0f},
      {"RESONANCE", 0.06f}, {"OVERTONE", 0.35f}, {"OVERTONE_BRIGHT", 0.6f},
      {"OVERTONE_BALANCE", 0.75f}, {"OVERTONE_COUNT", 4.0f},
      {"FILTER_ENV", 0.35f}, {"KEY_TRACK", 0.5f}, {"PAN", -0.3f},
      {"WAVE_B", 0.0f}, {"ATTACK_B", 0.01f}, {"DECAY_B", 0.45f},
      {"SUSTAIN_B", 0.0f}, {"RELEASE_B", 0.4f}, {"CUTOFF_B", 5500.0f},
      {"OVERTONE_B", 0.3f}, {"OVERTONE_BRIGHT_B", 0.7f}, {"TUNE_B", 12.0f},
      {"FINE_B", 4.0f}, {"KEY_TRACK_B", 0.5f}, {"PAN_B", 0.3f},
      {"MIX", 0.38f}, {"VEL_AMP", 0.7f}, {"VEL_FILTER", 0.7f},
      {"NOISE", 0.01f}, {"TAPE_LOOP", 1.0f}, {"TAPE_AGE", 0.55f},
      {"TAPE_WOBBLE", 0.5f}, {"TAPE_MIX", 0.2f},
     }},
    {"STEADY", "SOFT STRINGS",
     {
      {"WAVE_A", 2.0f}, {"ATTACK", 0.7f}, {"DECAY", 1.0f}, {"SUSTAIN", 0.9f},
      {"RELEASE", 1.3f}, {"CUTOFF", 1900.0f}, {"RESONANCE", 0.08f},
      {"FILTER_TYPE", 1.0f}, {"OVERTONE", 0.15f}, {"OVERTONE_BRIGHT", 0.4f},
      {"OVERTONE_COUNT", 4.0f}, {"PAN", -0.5f}, {"WAVE_B", 2.0f},
      {"ATTACK_B", 0.9f}, {"DECAY_B", 1.0f}, {"SUSTAIN_B", 0.9f},
      {"RELEASE_B", 1.4f}, {"CUTOFF_B", 2300.0f}, {"RESONANCE_B", 0.08f},
      {"FILTER_TYPE_B", 1.0f}, {"FINE_B", 9.0f}, {"PAN_B", 0.5f},
      {"MIX", 0.5f}, {"VEL_AMP", 0.35f}, {"VEL_FILTER", 0.4f},
     }},
    {"STEADY", "GLASS HARP",
     {
      {"WAVE_A", 0.0f}, {"ATTACK", 0.5f}, {"DECAY", 1.0f}, {"SUSTAIN", 1.0f},
      {"RELEASE", 1.8f}, {"CUTOFF", 7000.0f}, {"OVERTONE", 0.5f},
      {"OVERTONE_BRIGHT", 0.75f}, {"OVERTONE_COUNT", 3.0f}, {"PAN", -0.4f},
      {"WAVE_B", 0.0f}, {"ATTACK_B", 0.9f}, {"DECAY_B", 1.0f},
      {"SUSTAIN_B", 1.0f}, {"RELEASE_B", 2.2f}, {"CUTOFF_B", 7500.0f},
      {"OVERTONE_B", 0.4f}, {"OVERTONE_BRIGHT_B", 0.8f},
      {"OVERTONE_COUNT_B", 3.0f}, {"TUNE_B", 12.0f}, {"FINE_B", 5.0f},
      {"PAN_B", 0.4f}, {"MIX", 0.55f}, {"VEL_AMP", 0.4f},
      {"VEL_FILTER", 0.3f}, {"TAPE_LOOP", 4.0f}, {"TAPE_AGE", 0.3f},
      {"TAPE_WOBBLE", 0.3f}, {"TAPE_MIX", 0.3f},
     }},
    {"STEADY", "PLUCK GARDEN",
     {
      {"WAVE_A", 1.0f}, {"ATTACK", 0.01f}, {"DECAY", 0.4f},
      {"SUSTAIN", 0.0f}, {"RELEASE", 0.5f}, {"CUTOFF", 1300.0f},
      {"RESONANCE", 0.12f}, {"OVERTONE", 0.2f}, {"OVERTONE_BRIGHT", 0.5f},
      {"FILTER_ENV", 0.6f}, {"KEY_TRACK", 0.6f}, {"PAN", -0.35f},
      {"WAVE_B", 6.0f}, {"ATTACK_B", 0.01f}, {"DECAY_B", 0.28f},
      {"SUSTAIN_B", 0.0f}, {"RELEASE_B", 0.4f}, {"CUTOFF_B", 1700.0f},
      {"RESONANCE_B", 0.1f}, {"TUNE_B", 12.0f}, {"FILTER_ENV_B", 0.55f},
      {"KEY_TRACK_B", 0.6f}, {"PAN_B", 0.35f}, {"MIX", 0.4f},
      {"VEL_AMP", 0.6f}, {"VEL_FILTER", 0.7f}, {"TAPE_LOOP", 2.0f},
      {"TAPE_AGE", 0.5f}, {"TAPE_WOBBLE", 0.2f}, {"TAPE_MIX", 0.3f},
     }},
    {"STEADY", "FAT BASS",
     {
      {"WAVE_A", 2.0f}, {"ATTACK", 0.01f}, {"DECAY", 0.5f},
      {"SUSTAIN", 0.7f}, {"RELEASE", 0.2f}, {"CUTOFF", 520.0f},
      {"RESONANCE", 0.22f}, {"FILTER_ENV", 0.5f}, {"KEY_TRACK", 0.4f},
      {"PAN", -0.1f}, {"WAVE_B", 3.0f}, {"ATTACK_B", 0.01f},
      {"DECAY_B", 0.5f}, {"SUSTAIN_B", 0.7f}, {"RELEASE_B", 0.2f},
      {"CUTOFF_B", 450.0f}, {"RESONANCE_B", 0.2f}, {"TUNE_B", -12.0f},
      {"FINE_B", 6.0f}, {"FILTER_ENV_B", 0.4f}, {"KEY_TRACK_B", 0.4f},
      {"PAN_B", 0.1f}, {"MIX", 0.4f}, {"VOICE_MODE", 1.0f}, {"GLIDE", 0.05f},
      {"DRIVE", 0.25f}, {"VEL_AMP", 0.5f}, {"VEL_FILTER", 0.5f},
     }},
    {"STEADY", "SUB TONE",
     {
      {"WAVE_A", 0.0f}, {"ATTACK", 0.02f}, {"DECAY", 0.6f},
      {"SUSTAIN", 0.9f}, {"RELEASE", 0.25f}, {"CUTOFF", 800.0f},
      {"OVERTONE", 0.12f}, {"OVERTONE_BRIGHT", 0.2f},
      {"OVERTONE_COUNT", 2.0f}, {"WAVE_B", 1.0f}, {"ATTACK_B", 0.02f},
      {"DECAY_B", 0.6f}, {"SUSTAIN_B", 0.8f}, {"RELEASE_B", 0.25f},
      {"CUTOFF_B", 600.0f}, {"TUNE_B", 12.0f}, {"FINE_B", 2.0f},
      {"MIX", 0.25f}, {"VOICE_MODE", 1.0f}, {"GLIDE", 0.04f},
      {"DRIVE", 0.1f}, {"VEL_AMP", 0.3f},
     }},
    {"STEADY", "CLEAN LEAD",
     {
      {"WAVE_A", 2.0f}, {"ATTACK", 0.02f}, {"DECAY", 0.4f},
      {"SUSTAIN", 0.75f}, {"RELEASE", 0.25f}, {"CUTOFF", 2800.0f},
      {"RESONANCE", 0.15f}, {"FILTER_ENV", 0.3f}, {"KEY_TRACK", 0.6f},
      {"PAN", -0.15f}, {"WAVE_B", 3.0f}, {"ATTACK_B", 0.02f},
      {"DECAY_B", 0.4f}, {"SUSTAIN_B", 0.7f}, {"RELEASE_B", 0.25f},
      {"CUTOFF_B", 2400.0f}, {"RESONANCE_B", 0.12f}, {"FINE_B", 6.0f},
      {"FILTER_ENV_B", 0.3f}, {"KEY_TRACK_B", 0.6f}, {"PAN_B", 0.15f},
      {"MIX", 0.4f}, {"VOICE_MODE", 1.0f}, {"GLIDE", 0.07f},
      {"VEL_AMP", 0.6f}, {"VEL_FILTER", 0.5f},
     }},
    {"STEADY", "SYNC BITE",
     {
      {"WAVE_A", 2.0f}, {"ATTACK", 0.01f}, {"DECAY", 0.5f},
      {"SUSTAIN", 0.7f}, {"RELEASE", 0.3f}, {"CUTOFF", 2600.0f},
      {"RESONANCE", 0.2f}, {"FILTER_ENV", 0.4f}, {"KEY_TRACK", 0.5f},
      {"PAN", -0.2f}, {"WAVE_B", 2.0f}, {"ATTACK_B", 0.01f},
      {"DECAY_B", 0.5f}, {"SUSTAIN_B", 0.7f}, {"RELEASE_B", 0.3f},
      {"CUTOFF_B", 3400.0f}, {"RESONANCE_B", 0.2f}, {"TUNE_B", 9.0f},
      {"FILTER_ENV_B", 0.4f}, {"KEY_TRACK_B", 0.5f}, {"PAN_B", 0.2f},
      {"MIX", 0.55f}, {"SYNC", 1.0f}, {"VEL_AMP", 0.55f},
      {"VEL_FILTER", 0.7f}, {"DRIVE", 0.15f},
     }},
    {"STEADY", "CLARINET",
     {
      {"WAVE_A", 3.0f}, {"ATTACK", 0.06f}, {"DECAY", 0.4f},
      {"SUSTAIN", 0.8f}, {"RELEASE", 0.3f}, {"CUTOFF", 1700.0f},
      {"RESONANCE", 0.1f}, {"FILTER_TYPE", 1.0f}, {"OVERTONE", 0.35f},
      {"OVERTONE_BRIGHT", 0.4f}, {"OVERTONE_BALANCE", 0.9f},
      {"OVERTONE_COUNT", 5.0f}, {"FILTER_ENV", 0.2f}, {"KEY_TRACK", 0.6f},
      {"PAN", -0.2f}, {"WAVE_B", 1.0f}, {"ATTACK_B", 0.08f},
      {"DECAY_B", 0.4f}, {"SUSTAIN_B", 0.8f}, {"RELEASE_B", 0.3f},
      {"CUTOFF_B", 2200.0f}, {"TUNE_B", 12.0f}, {"FINE_B", 5.0f},
      {"FILTER_ENV_B", 0.2f}, {"KEY_TRACK_B", 0.6f}, {"PAN_B", 0.2f},
      {"MIX", 0.6f}, {"NOISE", 0.02f}, {"VEL_AMP", 0.5f},
      {"VEL_FILTER", 0.5f},
     }},
    {"STEADY", "BREATH VEIL",
     {
      {"WAVE_A", 1.0f}, {"ATTACK", 1.3f}, {"DECAY", 1.5f}, {"SUSTAIN", 0.9f},
      {"RELEASE", 2.5f}, {"CUTOFF", 1800.0f}, {"RESONANCE", 0.1f},
      {"FILTER_TYPE", 1.0f}, {"OVERTONE", 0.2f}, {"OVERTONE_BRIGHT", 0.4f},
      {"NOISE", 0.25f}, {"PAN", -0.5f}, {"WAVE_B", 0.0f}, {"ATTACK_B", 1.8f},
      {"DECAY_B", 1.5f}, {"SUSTAIN_B", 0.9f}, {"RELEASE_B", 2.8f},
      {"CUTOFF_B", 2600.0f}, {"NOISE_B", 0.2f}, {"TUNE_B", 12.0f},
      {"PAN_B", 0.5f}, {"MIX", 0.5f}, {"VEL_AMP", 0.3f},
      {"VEL_FILTER", 0.3f}, {"TAPE_LOOP", 4.0f}, {"TAPE_AGE", 0.35f},
      {"TAPE_WOBBLE", 0.4f}, {"TAPE_MIX", 0.35f},
       {"FERMENT", 0.35f}, {"FERMENT_TIME", 12.0f},
     }},
    {"STEADY", "LOOP BLOOM",
     {
      {"WAVE_A", 0.0f}, {"ATTACK", 2.0f}, {"DECAY", 2.0f}, {"SUSTAIN", 1.0f},
      {"RELEASE", 3.5f}, {"CUTOFF", 2200.0f}, {"OVERTONE", 0.35f},
      {"OVERTONE_BRIGHT", 0.5f}, {"OVERTONE_COUNT", 4.0f}, {"PAN", -0.45f},
      {"WAVE_B", 2.0f}, {"ATTACK_B", 2.5f}, {"DECAY_B", 2.0f},
      {"SUSTAIN_B", 0.9f}, {"RELEASE_B", 3.8f}, {"CUTOFF_B", 1200.0f},
      {"RESONANCE_B", 0.1f}, {"FILTER_TYPE_B", 1.0f}, {"TUNE_B", 7.0f},
      {"FINE_B", 5.0f}, {"PAN_B", 0.45f}, {"MIX", 0.55f}, {"VEL_AMP", 0.25f},
      {"VEL_FILTER", 0.3f}, {"TAPE_LOOP", 5.0f}, {"TAPE_AGE", 0.15f},
      {"TAPE_WOBBLE", 0.5f}, {"TAPE_MIX", 0.5f},
     }},
    {"VOICES", "HALO CHOIR",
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
     }},
    {"VOICES", "GLASS CHOIR",
     {
       {"WAVE_A", 1.0f}, {"ATTACK", 1.6f}, {"DECAY", 1.0f}, {"SUSTAIN", 0.85f},
       {"RELEASE", 3.2f}, {"CUTOFF", 3000.0f}, {"RESONANCE", 0.1f},
       {"OVERTONE", 0.55f}, {"OVERTONE_BRIGHT", 0.6f},
       {"OVERTONE_BALANCE", 0.7f}, {"OVERTONE_COUNT", 5.0f}, {"PAN", -0.3f},
       {"WAVE_B", 0.0f}, {"ATTACK_B", 1.9f}, {"DECAY_B", 1.0f},
       {"SUSTAIN_B", 0.8f}, {"RELEASE_B", 3.6f}, {"CUTOFF_B", 6000.0f},
       {"OVERTONE_B", 0.3f}, {"OVERTONE_BRIGHT_B", 0.6f},
       {"OVERTONE_BALANCE_B", 0.7f}, {"OVERTONE_COUNT_B", 4.0f},
       {"TUNE_B", 12.0f}, {"PAN_B", 0.3f}, {"MIX", 0.55f}, {"MIX_DEPTH", 0.25f},
       {"MIX_RATE", 8.0f}, {"MIX_RANDOM", 0.25f}, {"TIDE", 0.3f},
       {"VEL_AMP", 0.4f}, {"VEL_FILTER", 0.3f},
       {"MIX_SPREAD", 0.60f}, {"MIX_SHAPE", 0.30f},
       {"TAPE_LOOP", 5.0f}, {"TAPE_AGE", 0.30f}, {"TAPE_WOBBLE", 0.30f}, {"TAPE_MIX", 0.30f},
     }},
    {"VOICES", "PHONE CHOIR",
     {
       {"WAVE_A", 1.0f}, {"ATTACK", 1.6f}, {"DECAY", 1.4f}, {"SUSTAIN", 0.85f},
       {"RELEASE", 3.0f}, {"CUTOFF", 1200.0f}, {"RESONANCE", 0.3f},
       {"FILTER_TYPE", 2.0f}, {"OVERTONE", 0.5f}, {"OVERTONE_BRIGHT", 0.5f},
       {"OVERTONE_BALANCE", 0.85f}, {"OVERTONE_COUNT", 4.0f}, {"PAN", -0.45f},
       {"WAVE_B", 0.0f}, {"ATTACK_B", 1.9f}, {"DECAY_B", 1.4f},
       {"SUSTAIN_B", 0.8f}, {"RELEASE_B", 3.2f}, {"CUTOFF_B", 1500.0f},
       {"RESONANCE_B", 0.3f}, {"FILTER_TYPE_B", 2.0f}, {"OVERTONE_B", 0.5f},
       {"OVERTONE_BRIGHT_B", 0.5f}, {"OVERTONE_BALANCE_B", 0.85f},
       {"OVERTONE_COUNT_B", 4.0f}, {"TUNE_B", 12.0f}, {"FINE_B", 5.0f},
       {"PAN_B", 0.45f}, {"MIX", 0.5f}, {"MIX_DEPTH", 0.25f},
       {"MIX_RATE", 9.0f}, {"MIX_RANDOM", 0.3f}, {"TIDE", 0.4f},
       {"MIX_SPREAD", 0.5f}, {"VEL_AMP", 0.4f}, {"VEL_FILTER", 0.4f},
     }},
    {"VOICES", "VOWEL DRIFT",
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
    {"VOICES", "VOICE AND VEIL",
     {
       {"WAVE_A", 2.0f}, {"ATTACK", 1.0f}, {"DECAY", 1.0f}, {"SUSTAIN", 0.9f},
       {"RELEASE", 2.2f}, {"CUTOFF", 1000.0f}, {"RESONANCE", 0.3f},
       {"FILTER_TYPE", 2.0f}, {"OVERTONE", 0.2f}, {"OVERTONE_BRIGHT", 0.4f},
       {"PAN", -0.4f}, {"WAVE_B", 1.0f}, {"ATTACK_B", 1.4f}, {"DECAY_B", 1.0f},
       {"SUSTAIN_B", 0.85f}, {"RELEASE_B", 2.6f}, {"CUTOFF_B", 3000.0f},
       {"RESONANCE_B", 0.15f}, {"FILTER_TYPE_B", 3.0f}, {"NOISE_B", 0.15f},
       {"FINE_B", 7.0f}, {"PAN_B", 0.4f}, {"MIX", 0.5f}, {"MIX_DEPTH", 0.3f},
       {"MIX_RATE", 17.0f}, {"MIX_RANDOM", 0.3f}, {"TIDE", 0.6f},
       {"MIX_SPREAD", 0.5f}, {"VEL_AMP", 0.4f}, {"VEL_FILTER", 0.4f},
     }},
   {"VOICES", "BREATH CHOIR",
     {
      {"WAVE_A", 1.0f}, {"ATTACK", 1.6f}, {"DECAY", 1.2f}, {"SUSTAIN", 0.8f},
      {"RELEASE", 2.8f}, {"CUTOFF", 1000.0f}, {"RESONANCE", 0.3f},
      {"FILTER_TYPE", 2.0f}, {"OVERTONE", 0.35f}, {"OVERTONE_BRIGHT", 0.4f},
      {"OVERTONE_BALANCE", 0.8f}, {"NOISE", 0.18f}, {"PAN", -0.5f},
      {"WAVE_B", 0.0f}, {"ATTACK_B", 2.0f}, {"DECAY_B", 1.2f},
      {"SUSTAIN_B", 0.8f}, {"RELEASE_B", 3.0f}, {"CUTOFF_B", 1800.0f},
      {"RESONANCE_B", 0.25f}, {"FILTER_TYPE_B", 2.0f}, {"NOISE_B", 0.12f},
      {"TUNE_B", 12.0f}, {"FINE_B", 6.0f}, {"PAN_B", 0.5f}, {"MIX", 0.5f},
      {"MIX_DEPTH", 0.3f}, {"RATE_MODE", 1.0f}, {"RATE_CYCLES", 5.0f},
      {"RATE_BARS", 3.0f}, {"MIX_RANDOM", 0.35f}, {"TIDE", 0.6f},
      {"MIX_SPREAD", 0.6f}, {"VEL_AMP", 0.3f}, {"VEL_FILTER", 0.3f},
     }},
   {"VOICES", "DEEP CHANT",
     {
      {"WAVE_A", 2.0f}, {"ATTACK", 0.9f}, {"DECAY", 1.0f}, {"SUSTAIN", 0.9f},
      {"RELEASE", 1.8f}, {"CUTOFF", 520.0f}, {"RESONANCE", 0.06f},
      {"FILTER_TYPE", 2.0f}, {"OVERTONE", 0.1f}, {"OVERTONE_BRIGHT", 0.3f},
      {"OVERTONE_BALANCE", 0.75f}, {"OVERTONE_COUNT", 4.0f},
      {"NOISE", 0.04f}, {"TUNE", -12.0f}, {"KEY_TRACK", 0.6f},
      {"PAN", -0.3f}, {"WAVE_B", 1.0f}, {"ATTACK_B", 1.1f},
      {"DECAY_B", 1.0f}, {"SUSTAIN_B", 0.9f}, {"RELEASE_B", 2.0f},
      {"CUTOFF_B", 360.0f}, {"RESONANCE_B", 0.06f}, {"FILTER_TYPE_B", 2.0f},
      {"TUNE_B", -12.0f}, {"FINE_B", 4.0f}, {"KEY_TRACK_B", 0.6f},
      {"PAN_B", 0.3f}, {"MIX", 0.5f}, {"MIX_DEPTH", 0.15f},
      {"RATE_MODE", 0.0f}, {"RATE_DIV", 2.0f}, {"TIDE", 0.5f},
      {"VEL_AMP", 0.4f}, {"VEL_FILTER", 0.3f},
     }},
   {"VOICES", "OOH AND AAH",
     {
      {"WAVE_A", 1.0f}, {"ATTACK", 1.0f}, {"DECAY", 1.0f}, {"SUSTAIN", 0.9f},
      {"RELEASE", 2.4f}, {"CUTOFF", 650.0f}, {"RESONANCE", 0.3f},
      {"FILTER_TYPE", 2.0f}, {"OVERTONE", 0.3f}, {"OVERTONE_BRIGHT", 0.4f},
      {"NOISE", 0.03f}, {"KEY_TRACK", 0.5f}, {"PAN", -0.4f},
      {"WAVE_B", 2.0f}, {"ATTACK_B", 1.2f}, {"DECAY_B", 1.0f},
      {"SUSTAIN_B", 0.9f}, {"RELEASE_B", 2.6f}, {"CUTOFF_B", 1300.0f},
      {"RESONANCE_B", 0.3f}, {"FILTER_TYPE_B", 2.0f}, {"OVERTONE_B", 0.25f},
      {"OVERTONE_BRIGHT_B", 0.45f}, {"NOISE_B", 0.03f}, {"FINE_B", 5.0f},
      {"KEY_TRACK_B", 0.5f}, {"PAN_B", 0.4f}, {"MIX", 0.5f},
      {"MIX_DEPTH", 0.9f}, {"RATE_MODE", 0.0f}, {"RATE_DIV", 3.0f},
      {"MIX_RANDOM", 0.25f}, {"MIX_SHAPE", 0.5f}, {"MIX_SPREAD", 0.4f},
      {"VEL_AMP", 0.4f}, {"VEL_FILTER", 0.3f},
     }},
    {"DRIFT", "TIDAL BREATH",
     {
       {"WAVE_A", 1.0f}, {"ATTACK", 3.5f}, {"DECAY", 2.0f}, {"SUSTAIN", 1.0f},
       {"RELEASE", 5.0f}, {"CUTOFF", 600.0f}, {"RESONANCE", 0.2f},
       {"OVERTONE", 0.5f}, {"OVERTONE_BRIGHT", 0.5f}, {"OVERTONE_COUNT", 6.0f},
       {"NOISE", 0.06f}, {"PAN", -0.35f}, {"WAVE_B", 2.0f}, {"ATTACK_B", 3.8f},
       {"DECAY_B", 2.0f}, {"SUSTAIN_B", 1.0f}, {"RELEASE_B", 5.0f},
       {"CUTOFF_B", 500.0f}, {"RESONANCE_B", 0.2f}, {"OVERTONE_B", 0.3f},
       {"OVERTONE_BRIGHT_B", 0.4f}, {"NOISE_B", 0.05f}, {"TUNE_B", 12.0f},
       {"PAN_B", 0.35f}, {"MIX", 0.5f}, {"MIX_DEPTH", 0.15f}, {"MIX_RATE", 1.0f},
       {"MIX_RANDOM", 0.2f}, {"MIX_SPREAD", 0.6f}, {"TIDE", 0.8f},
       {"TIDE_PITCH", 0.2f},
       {"VEL_AMP", 0.2f}, {"VEL_FILTER", 0.2f},
       {"MIX_SHAPE", 0.35f},
     }},
    {"DRIFT", "SYNC HORIZON",
     {
       {"WAVE_A", 2.0f}, {"ATTACK", 3.0f}, {"DECAY", 2.0f}, {"SUSTAIN", 1.0f},
       {"RELEASE", 5.0f}, {"CUTOFF", 700.0f}, {"RESONANCE", 0.2f},
       {"NOISE", 0.03f}, {"PAN", -0.45f}, {"WAVE_B", 2.0f}, {"ATTACK_B", 3.5f},
       {"DECAY_B", 2.0f}, {"SUSTAIN_B", 1.0f}, {"RELEASE_B", 5.0f},
       {"CUTOFF_B", 1500.0f}, {"RESONANCE_B", 0.2f}, {"NOISE_B", 0.03f},
       {"TUNE_B", 7.0f}, {"FINE_B", 3.0f}, {"PAN_B", 0.45f}, {"MIX", 0.55f},
       {"MIX_DEPTH", 0.3f}, {"MIX_RATE", 0.0f}, {"MIX_RANDOM", 0.4f},
       {"TIDE", 0.3f}, {"TIDE_PITCH", 4.0f}, {"SYNC", 1.0f}, {"VEL_AMP", 0.2f},
       {"VEL_FILTER", 0.2f},
       {"MIX_SPREAD", 0.35f}, {"MIX_SHAPE", 0.30f},
     }},
    {"DRIFT", "HOLLOW SWEEP",
     {
       {"WAVE_A", 2.0f}, {"ATTACK", 1.2f}, {"DECAY", 1.2f}, {"SUSTAIN", 0.9f},
       {"RELEASE", 2.4f}, {"CUTOFF", 900.0f}, {"RESONANCE", 0.5f},
       {"FILTER_TYPE", 4.0f}, {"FILTER_ENV", 0.3f}, {"PAN", -0.4f},
       {"WAVE_B", 2.0f}, {"ATTACK_B", 1.4f}, {"DECAY_B", 1.2f},
       {"SUSTAIN_B", 0.9f}, {"RELEASE_B", 2.6f}, {"CUTOFF_B", 1400.0f},
       {"RESONANCE_B", 0.5f}, {"FILTER_TYPE_B", 4.0f}, {"FINE_B", 8.0f},
       {"FILTER_ENV_B", 0.25f}, {"PAN_B", 0.4f}, {"MIX", 0.5f},
       {"MIX_DEPTH", 0.3f}, {"MIX_RATE", 2.0f}, {"MIX_RANDOM", 0.2f},
       {"TIDE", 0.8f}, {"MIX_SPREAD", 0.4f}, {"VEL_AMP", 0.4f},
       {"VEL_FILTER", 0.4f},
     }},
    {"DRIFT", "WARBLE PAD",
     {
       {"WAVE_A", 2.0f}, {"ATTACK", 0.8f}, {"DECAY", 1.0f}, {"SUSTAIN", 0.85f},
       {"RELEASE", 2.0f}, {"CUTOFF", 1100.0f}, {"RESONANCE", 0.15f},
       {"OVERTONE", 0.1f}, {"NOISE", 0.05f}, {"FINE", -7.0f}, {"PAN", -0.5f},
       {"WAVE_B", 1.0f}, {"ATTACK_B", 0.9f}, {"DECAY_B", 1.0f},
       {"SUSTAIN_B", 0.85f}, {"RELEASE_B", 2.2f}, {"CUTOFF_B", 1500.0f},
       {"RESONANCE_B", 0.15f}, {"NOISE_B", 0.05f}, {"FINE_B", 7.0f},
       {"PAN_B", 0.5f}, {"MIX", 0.5f}, {"MIX_DEPTH", 0.12f}, {"MIX_RATE", 23.0f},
       {"MIX_RANDOM", 0.5f}, {"TIDE", 0.15f}, {"TIDE_PITCH", 0.3f},
       {"DRIVE", 0.1f}, {"VEL_AMP", 0.4f}, {"VEL_FILTER", 0.3f},
       {"MIX_SPREAD", 0.70f}, {"MIX_SHAPE", -0.40f},
     }},
    {"DRIFT", "FOG CROSSFADE",
     {
       {"WAVE_A", 2.0f}, {"ATTACK", 1.6f}, {"DECAY", 1.2f}, {"SUSTAIN", 0.9f},
       {"RELEASE", 3.0f}, {"CUTOFF", 800.0f}, {"RESONANCE", 0.2f},
       {"FILTER_TYPE", 0.0f}, {"PAN", -0.5f}, {"WAVE_B", 1.0f},
       {"ATTACK_B", 1.8f}, {"DECAY_B", 1.2f}, {"SUSTAIN_B", 0.85f},
       {"RELEASE_B", 3.2f}, {"CUTOFF_B", 1500.0f}, {"RESONANCE_B", 0.2f},
       {"FILTER_TYPE_B", 3.0f}, {"OVERTONE_B", 0.4f},
       {"OVERTONE_BRIGHT_B", 0.6f}, {"FINE_B", 8.0f}, {"PAN_B", 0.5f},
       {"MIX", 0.5f}, {"MIX_DEPTH", 0.85f}, {"MIX_RATE", 1.0f},
       {"MIX_RANDOM", 0.1f}, {"TIDE", 0.3f}, {"MIX_SPREAD", 0.4f},
       {"MIX_SHAPE", 0.2f}, {"VEL_AMP", 0.4f}, {"VEL_FILTER", 0.4f},
     }},
    {"DRIFT", "LOW AND AIR",
     {
       {"WAVE_A", 2.0f}, {"ATTACK", 1.2f}, {"DECAY", 1.0f}, {"SUSTAIN", 0.9f},
       {"RELEASE", 2.5f}, {"CUTOFF", 500.0f}, {"RESONANCE", 0.15f},
       {"FILTER_TYPE", 0.0f}, {"TUNE", -12.0f}, {"PAN", -0.3f},
       {"WAVE_B", 0.0f}, {"ATTACK_B", 1.6f}, {"DECAY_B", 1.0f},
       {"SUSTAIN_B", 0.8f}, {"RELEASE_B", 2.8f}, {"CUTOFF_B", 1800.0f},
       {"RESONANCE_B", 0.1f}, {"FILTER_TYPE_B", 3.0f}, {"NOISE_B", 0.2f},
       {"TUNE_B", 12.0f}, {"PAN_B", 0.3f}, {"MIX", 0.5f}, {"MIX_DEPTH", 0.25f},
       {"MIX_RATE", 1.0f}, {"MIX_RANDOM", 0.3f}, {"TIDE", 0.5f},
       {"MIX_SPREAD", 0.4f}, {"VEL_AMP", 0.4f}, {"VEL_FILTER", 0.4f},
     }},
    {"DRIFT", "WARM HOLLOW",
     {
       {"WAVE_A", 1.0f}, {"ATTACK", 1.4f}, {"DECAY", 1.2f}, {"SUSTAIN", 0.9f},
       {"RELEASE", 2.8f}, {"CUTOFF", 1800.0f}, {"RESONANCE", 0.1f},
       {"FILTER_TYPE", 1.0f}, {"OVERTONE", 0.15f}, {"OVERTONE_BRIGHT", 0.3f},
       {"PAN", -0.4f}, {"WAVE_B", 2.0f}, {"ATTACK_B", 1.8f}, {"DECAY_B", 1.2f},
       {"SUSTAIN_B", 0.85f}, {"RELEASE_B", 3.0f}, {"CUTOFF_B", 1100.0f},
       {"RESONANCE_B", 0.5f}, {"FILTER_TYPE_B", 4.0f}, {"FINE_B", 6.0f},
       {"PAN_B", 0.4f}, {"MIX", 0.5f}, {"MIX_DEPTH", 0.3f}, {"MIX_RATE", 0.0f},
       {"MIX_RANDOM", 0.3f}, {"TIDE", 0.7f}, {"MIX_SPREAD", 0.5f},
       {"VEL_AMP", 0.4f}, {"VEL_FILTER", 0.5f},
     }},
   {"DRIFT", "WEIGHTLESS",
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
     }},
    {"GHOSTS", "TAPE GHOSTS",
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
     }},
    {"GHOSTS", "GHOST BELLS",
     {
       {"WAVE_A", 0.0f}, {"ATTACK", 0.01f}, {"DECAY", 2.5f}, {"SUSTAIN", 0.0f},
       {"RELEASE", 3.0f}, {"CUTOFF", 7000.0f}, {"RESONANCE", 0.05f},
       {"OVERTONE", 0.6f}, {"OVERTONE_BRIGHT", 0.8f}, {"OVERTONE_COUNT", 6.0f},
       {"PAN", -0.7f}, {"WAVE_B", 0.0f}, {"ATTACK_B", 0.01f}, {"DECAY_B", 1.8f},
       {"SUSTAIN_B", 0.0f}, {"RELEASE_B", 2.5f}, {"CUTOFF_B", 8000.0f},
       {"OVERTONE_B", 0.4f}, {"OVERTONE_BRIGHT_B", 0.8f},
       {"OVERTONE_COUNT_B", 6.0f}, {"TUNE_B", 19.0f}, {"PAN_B", 0.7f},
       {"MIX", 0.5f}, {"MIX_DEPTH", 0.35f}, {"MIX_RATE", 20.0f},
       {"MIX_RANDOM", 0.5f}, {"TIDE", 0.3f}, {"VEL_FILTER", 0.4f},
       {"MIX_SPREAD", 0.70f}, {"MIX_SHAPE", 0.30f},
       {"TAPE_LOOP", 2.0f}, {"TAPE_AGE", 0.30f}, {"TAPE_WOBBLE", 0.30f}, {"TAPE_MIX", 0.40f},
     }},
    {"GHOSTS", "STATIC RAIN",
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
    {"GHOSTS", "HISS BLANKET",
     {
       {"WAVE_A", 1.0f}, {"ATTACK", 1.5f}, {"DECAY", 2.0f}, {"SUSTAIN", 0.7f},
       {"RELEASE", 3.0f}, {"CUTOFF", 450.0f}, {"RESONANCE", 0.1f},
       {"FILTER_TYPE", 3.0f}, {"OVERTONE", 0.4f}, {"OVERTONE_BRIGHT", 0.7f},
       {"NOISE", 0.35f}, {"PAN", -0.3f}, {"WAVE_B", 1.0f}, {"ATTACK_B", 1.8f},
       {"DECAY_B", 2.0f}, {"SUSTAIN_B", 0.6f}, {"RELEASE_B", 3.2f},
       {"CUTOFF_B", 600.0f}, {"RESONANCE_B", 0.08f}, {"FILTER_TYPE_B", 3.0f},
       {"OVERTONE_B", 0.3f}, {"OVERTONE_BRIGHT_B", 0.7f}, {"NOISE_B", 0.3f},
       {"FINE_B", -8.0f}, {"PAN_B", 0.3f}, {"MIX", 0.5f}, {"MIX_DEPTH", 0.35f},
       {"MIX_RATE", 26.0f}, {"MIX_RANDOM", 0.5f}, {"TIDE", 0.5f},
       {"MIX_SPREAD", 0.7f}, {"VEL_AMP", 0.3f}, {"VEL_FILTER", 0.3f},
     }},
    {"GHOSTS", "RADIO PAD",
     {
       {"WAVE_A", 1.0f}, {"ATTACK", 1.4f}, {"DECAY", 1.2f}, {"SUSTAIN", 0.85f},
       {"RELEASE", 2.6f}, {"CUTOFF", 1400.0f}, {"RESONANCE", 0.2f},
       {"FILTER_TYPE", 2.0f}, {"OVERTONE", 0.4f}, {"OVERTONE_BRIGHT", 0.6f},
       {"NOISE", 0.03f}, {"FINE", -6.0f}, {"PAN", -0.4f}, {"WAVE_B", 3.0f},
       {"ATTACK_B", 1.6f}, {"DECAY_B", 1.2f}, {"SUSTAIN_B", 0.8f},
       {"RELEASE_B", 2.8f}, {"CUTOFF_B", 2200.0f}, {"RESONANCE_B", 0.2f},
       {"FILTER_TYPE_B", 2.0f}, {"FINE_B", 7.0f}, {"PAN_B", 0.4f},
       {"MIX", 0.5f}, {"MIX_DEPTH", 0.3f}, {"MIX_RATE", 2.0f},
       {"MIX_RANDOM", 0.2f}, {"TIDE", 0.6f}, {"MIX_SPREAD", 0.4f},
       {"VEL_AMP", 0.5f}, {"VEL_FILTER", 0.5f},
       {"TAPE_LOOP", 3.0f}, {"TAPE_AGE", 0.50f}, {"TAPE_WOBBLE", 0.50f}, {"TAPE_MIX", 0.40f},
       {"FERMENT", 0.45f}, {"FERMENT_TIME", 4.0f},
     }},
    {"GHOSTS", "PHASE CLOUD",
     {
       {"WAVE_A", 2.0f}, {"ATTACK", 1.6f}, {"DECAY", 1.5f}, {"SUSTAIN", 0.9f},
       {"RELEASE", 3.0f}, {"CUTOFF", 1500.0f}, {"RESONANCE", 0.6f},
       {"FILTER_TYPE", 4.0f}, {"NOISE", 0.02f}, {"FINE", -9.0f},
       {"PAN", -0.5f}, {"WAVE_B", 2.0f}, {"ATTACK_B", 1.8f}, {"DECAY_B", 1.5f},
       {"SUSTAIN_B", 0.9f}, {"RELEASE_B", 3.2f}, {"CUTOFF_B", 1500.0f},
       {"RESONANCE_B", 0.6f}, {"FILTER_TYPE_B", 4.0f}, {"NOISE_B", 0.02f},
       {"FINE_B", 9.0f}, {"PAN_B", 0.5f}, {"MIX", 0.5f}, {"MIX_DEPTH", 0.2f},
       {"MIX_RATE", 0.0f}, {"MIX_RANDOM", 0.3f}, {"TIDE", 1.0f},
       {"MIX_SPREAD", 0.6f}, {"VEL_AMP", 0.4f}, {"VEL_FILTER", 0.3f},
     }},
   {"GHOSTS", "LOST SIGNAL",
     {
      {"WAVE_A", 2.0f}, {"ATTACK", 0.8f}, {"DECAY", 1.0f}, {"SUSTAIN", 0.7f},
      {"RELEASE", 2.5f}, {"CUTOFF", 2200.0f}, {"RESONANCE", 0.25f},
      {"FILTER_TYPE", 2.0f}, {"OVERTONE", 0.2f}, {"NOISE", 0.4f},
      {"PAN", -0.5f}, {"WAVE_B", 3.0f}, {"ATTACK_B", 1.2f},
      {"DECAY_B", 1.0f}, {"SUSTAIN_B", 0.7f}, {"RELEASE_B", 2.8f},
      {"CUTOFF_B", 3400.0f}, {"RESONANCE_B", 0.25f}, {"FILTER_TYPE_B", 2.0f},
      {"NOISE_B", 0.3f}, {"TUNE_B", 7.0f}, {"PAN_B", 0.5f}, {"MIX", 0.5f},
      {"MIX_DEPTH", 0.5f}, {"RATE_MODE", 2.0f}, {"RATE_HZ", 0.35f},
      {"MIX_RANDOM", 0.8f}, {"MIX_SHAPE", -0.6f}, {"TIDE", 0.5f},
      {"TIDE_PITCH", 0.5f}, {"MIX_SPREAD", 0.7f}, {"VEL_AMP", 0.3f},
      {"VEL_FILTER", 0.2f},
     }},
   {"GHOSTS", "ATTIC DUST",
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
    {"NIGHTFALL", "SUBTERRANEAN",
     {
       {"WAVE_A", 0.0f}, {"ATTACK", 4.0f}, {"DECAY", 2.0f}, {"SUSTAIN", 1.0f},
       {"RELEASE", 5.0f}, {"CUTOFF", 520.0f}, {"RESONANCE", 0.15f},
       {"OVERTONE", 0.2f}, {"OVERTONE_BRIGHT", 0.15f}, {"OVERTONE_COUNT", 3.0f},
       {"NOISE", 0.04f}, {"FILTER_ENV", 0.25f}, {"PAN", -0.3f}, {"WAVE_B", 1.0f},
       {"ATTACK_B", 4.0f}, {"DECAY_B", 2.0f}, {"SUSTAIN_B", 1.0f},
       {"RELEASE_B", 5.0f}, {"CUTOFF_B", 420.0f}, {"RESONANCE_B", 0.12f},
       {"OVERTONE_B", 0.15f}, {"OVERTONE_BRIGHT_B", 0.1f},
       {"OVERTONE_COUNT_B", 3.0f}, {"NOISE_B", 0.04f}, {"TUNE_B", -12.0f},
       {"FINE_B", 6.0f}, {"FILTER_ENV_B", 0.25f}, {"PAN_B", 0.3f}, {"MIX", 0.5f},
       {"MIX_DEPTH", 0.35f}, {"MIX_RATE", 0.0f}, {"MIX_RANDOM", 0.3f},
       {"TIDE", 0.4f}, {"VEL_AMP", 0.2f}, {"VEL_FILTER", 0.2f},
       {"MIX_SPREAD", 0.40f}, {"MIX_SHAPE", 0.30f},
     }},
    {"NIGHTFALL", "FIFTH DRONE",
     {
       {"WAVE_A", 2.0f}, {"ATTACK", 3.5f}, {"DECAY", 2.0f}, {"SUSTAIN", 1.0f},
       {"RELEASE", 5.0f}, {"CUTOFF", 700.0f}, {"RESONANCE", 0.2f},
       {"OVERTONE", 0.2f}, {"OVERTONE_BRIGHT", 0.25f},
       {"OVERTONE_BALANCE", 0.35f}, {"NOISE", 0.03f}, {"FINE", 5.0f},
       {"FILTER_ENV", 0.3f}, {"PAN", -0.5f}, {"WAVE_B", 2.0f},
       {"ATTACK_B", 3.5f}, {"DECAY_B", 2.0f}, {"SUSTAIN_B", 1.0f},
       {"RELEASE_B", 5.0f}, {"CUTOFF_B", 650.0f}, {"RESONANCE_B", 0.2f},
       {"OVERTONE_B", 0.2f}, {"OVERTONE_BRIGHT_B", 0.25f},
       {"OVERTONE_BALANCE_B", 0.35f}, {"NOISE_B", 0.03f}, {"TUNE_B", 7.0f},
       {"FINE_B", -6.0f}, {"FILTER_ENV_B", 0.3f}, {"PAN_B", 0.5f}, {"MIX", 0.5f},
       {"MIX_DEPTH", 0.45f}, {"MIX_RATE", 17.0f}, {"MIX_RANDOM", 0.35f},
       {"TIDE", 0.5f}, {"VEL_AMP", 0.2f}, {"VEL_FILTER", 0.2f},
       {"MIX_SPREAD", 0.50f},
     }},
    {"NIGHTFALL", "OCEAN FLOOR",
     {
       {"WAVE_A", 2.0f}, {"ATTACK", 4.0f}, {"DECAY", 2.0f}, {"SUSTAIN", 0.9f},
       {"RELEASE", 5.0f}, {"CUTOFF", 350.0f}, {"RESONANCE", 0.3f},
       {"OVERTONE", 0.2f}, {"OVERTONE_BRIGHT", 0.2f}, {"NOISE", 0.08f},
       {"FILTER_ENV", 0.7f}, {"PAN", -0.25f}, {"WAVE_B", 5.0f},
       {"ATTACK_B", 4.5f}, {"DECAY_B", 2.0f}, {"SUSTAIN_B", 0.9f},
       {"RELEASE_B", 5.0f}, {"CUTOFF_B", 300.0f}, {"RESONANCE_B", 0.3f},
       {"NOISE_B", 0.06f}, {"TUNE_B", 12.0f}, {"FILTER_ENV_B", 0.7f},
       {"PAN_B", 0.25f}, {"MIX", 0.5f}, {"MIX_DEPTH", 0.4f}, {"MIX_RATE", 25.0f},
       {"MIX_RANDOM", 0.35f}, {"TIDE", 0.5f}, {"VEL_AMP", 0.2f},
       {"VEL_FILTER", 0.2f},
       {"MIX_SPREAD", 0.50f}, {"MIX_SHAPE", 0.30f},
       {"TAPE_LOOP", 5.0f}, {"TAPE_AGE", 0.20f}, {"TAPE_WOBBLE", 0.40f}, {"TAPE_MIX", 0.35f},
     }},
    {"NIGHTFALL", "ABYSS",
     {
       {"WAVE_A", 0.0f}, {"ATTACK", 0.6f}, {"DECAY", 1.0f}, {"SUSTAIN", 1.0f},
       {"RELEASE", 2.5f}, {"CUTOFF", 220.0f}, {"OVERTONE", 0.15f},
       {"OVERTONE_BRIGHT", 0.1f}, {"OVERTONE_COUNT", 3.0f}, {"NOISE", 0.03f},
       {"KEY_TRACK", 0.3f}, {"WAVE_B", 1.0f}, {"ATTACK_B", 0.8f},
       {"DECAY_B", 1.0f}, {"SUSTAIN_B", 1.0f}, {"RELEASE_B", 3.0f},
       {"CUTOFF_B", 200.0f}, {"TUNE_B", -12.0f}, {"KEY_TRACK_B", 0.3f},
       {"MIX", 0.45f}, {"MIX_DEPTH", 0.2f}, {"MIX_RATE", 1.0f}, {"TIDE", 0.3f},
       {"DRIVE", 0.08f}, {"VEL_AMP", 0.4f}, {"VEL_FILTER", 0.2f},
       {"MIX_SPREAD", 0.30f}, {"MIX_SHAPE", 0.20f},
     }},
    {"NIGHTFALL", "VACUUM PAD",
     {
       {"WAVE_A", 1.0f}, {"ATTACK", 3.0f}, {"DECAY", 2.0f}, {"SUSTAIN", 0.85f},
       {"RELEASE", 4.0f}, {"CUTOFF", 600.0f}, {"RESONANCE", 0.4f},
       {"FILTER_TYPE", 4.0f}, {"OVERTONE", 0.25f}, {"OVERTONE_BRIGHT", 0.5f},
       {"PAN", -0.4f}, {"WAVE_B", 2.0f}, {"ATTACK_B", 3.4f}, {"DECAY_B", 2.0f},
       {"SUSTAIN_B", 0.8f}, {"RELEASE_B", 4.4f}, {"CUTOFF_B", 1000.0f},
       {"RESONANCE_B", 0.4f}, {"FILTER_TYPE_B", 4.0f}, {"NOISE_B", 0.03f},
       {"TUNE_B", -12.0f}, {"FINE_B", 6.0f}, {"PAN_B", 0.4f}, {"MIX", 0.5f},
       {"MIX_DEPTH", 0.3f}, {"MIX_RATE", 0.0f}, {"MIX_RANDOM", 0.3f},
       {"TIDE", 0.6f}, {"MIX_SPREAD", 0.5f}, {"VEL_AMP", 0.3f},
       {"VEL_FILTER", 0.4f},
       {"TAPE_LOOP", 4.0f}, {"TAPE_AGE", 0.30f}, {"TAPE_WOBBLE", 0.30f}, {"TAPE_MIX", 0.30f},
     }},
    {"NIGHTFALL", "SUB AND NOTCH",
     {
       {"WAVE_A", 0.0f}, {"ATTACK", 0.8f}, {"DECAY", 1.0f}, {"SUSTAIN", 0.9f},
       {"RELEASE", 2.0f}, {"CUTOFF", 400.0f}, {"RESONANCE", 0.1f},
       {"FILTER_TYPE", 0.0f}, {"TUNE", -12.0f}, {"PAN", -0.2f},
       {"WAVE_B", 2.0f}, {"ATTACK_B", 1.0f}, {"DECAY_B", 1.0f},
       {"SUSTAIN_B", 0.85f}, {"RELEASE_B", 2.4f}, {"CUTOFF_B", 1200.0f},
       {"RESONANCE_B", 0.55f}, {"FILTER_TYPE_B", 4.0f}, {"FINE_B", 6.0f},
       {"FILTER_ENV_B", 0.25f}, {"PAN_B", 0.4f}, {"MIX", 0.45f},
       {"MIX_DEPTH", 0.3f}, {"MIX_RATE", 2.0f}, {"MIX_RANDOM", 0.2f},
       {"TIDE", 0.8f}, {"MIX_SPREAD", 0.4f}, {"VEL_AMP", 0.5f},
       {"VEL_FILTER", 0.4f},
     }},
    {"NIGHTFALL", "HOLLOW TONE",
     {
       {"WAVE_A", 6.0f}, {"ATTACK", 3.0f}, {"DECAY", 1.5f}, {"SUSTAIN", 1.0f},
       {"RELEASE", 4.5f}, {"CUTOFF", 900.0f}, {"RESONANCE", 0.25f},
       {"OVERTONE", 0.3f}, {"OVERTONE_BALANCE", 0.8f}, {"OVERTONE_COUNT", 4.0f},
       {"KEY_TRACK", 0.3f}, {"PAN", -0.4f}, {"WAVE_B", 5.0f}, {"ATTACK_B", 3.4f},
       {"DECAY_B", 1.5f}, {"SUSTAIN_B", 1.0f}, {"RELEASE_B", 4.5f},
       {"CUTOFF_B", 1100.0f}, {"RESONANCE_B", 0.2f}, {"OVERTONE_B", 0.3f},
       {"OVERTONE_BALANCE_B", 0.8f}, {"OVERTONE_COUNT_B", 4.0f},
       {"TUNE_B", 12.0f}, {"FINE_B", 8.0f}, {"KEY_TRACK_B", 0.3f},
       {"PAN_B", 0.4f}, {"MIX", 0.4f}, {"MIX_DEPTH", 0.3f}, {"MIX_RATE", 27.0f},
       {"MIX_RANDOM", 0.25f}, {"TIDE", 0.3f}, {"VEL_AMP", 0.25f},
       {"VEL_FILTER", 0.2f},
       {"MIX_SPREAD", 0.40f}, {"MIX_SHAPE", 0.40f},
     }},
   {"NIGHTFALL", "EVENT HORIZON",
     {
      {"WAVE_A", 0.0f}, {"ATTACK", 4.5f}, {"DECAY", 2.0f}, {"SUSTAIN", 1.0f},
      {"RELEASE", 5.0f}, {"CUTOFF", 380.0f}, {"RESONANCE", 0.2f},
      {"OVERTONE", 0.3f}, {"OVERTONE_BRIGHT", 0.15f},
      {"OVERTONE_BALANCE", 0.3f}, {"OVERTONE_COUNT", 3.0f}, {"NOISE", 0.05f},
      {"TUNE", -12.0f}, {"PAN", -0.25f}, {"WAVE_B", 2.0f},
      {"ATTACK_B", 5.0f}, {"DECAY_B", 2.0f}, {"SUSTAIN_B", 1.0f},
      {"RELEASE_B", 5.0f}, {"CUTOFF_B", 250.0f}, {"RESONANCE_B", 0.3f},
      {"TUNE_B", -12.0f}, {"FINE_B", 5.0f}, {"PAN_B", 0.25f}, {"MIX", 0.55f},
      {"MIX_DEPTH", 0.5f}, {"RATE_MODE", 1.0f}, {"RATE_CYCLES", 1.0f},
      {"RATE_BARS", 4.0f}, {"MIX_SHAPE", 0.3f}, {"TIDE", 0.8f},
      {"TIDE_PITCH", -0.6f}, {"MIX_RANDOM", 0.3f}, {"MIX_SPREAD", 0.3f},
      {"VEL_AMP", 0.2f}, {"VEL_FILTER", 0.2f},
       {"TAPE_LOOP", 5.0f}, {"TAPE_AGE", 0.25f}, {"TAPE_WOBBLE", 0.40f}, {"TAPE_MIX", 0.40f},
     }},
    {"HEARTBEAT", "PULSE GARDEN",
     {
       {"WAVE_A", 1.0f}, {"ATTACK", 0.6f}, {"DECAY", 0.8f}, {"SUSTAIN", 0.9f},
       {"RELEASE", 1.2f}, {"CUTOFF", 1400.0f}, {"RESONANCE", 0.15f},
       {"OVERTONE", 0.2f}, {"OVERTONE_BRIGHT", 0.35f}, {"OVERTONE_COUNT", 4.0f},
       {"KEY_TRACK", 0.3f}, {"PAN", -0.6f}, {"WAVE_B", 6.0f}, {"ATTACK_B", 0.6f},
       {"DECAY_B", 0.8f}, {"SUSTAIN_B", 0.9f}, {"RELEASE_B", 1.2f},
       {"CUTOFF_B", 3800.0f}, {"RESONANCE_B", 0.2f}, {"TUNE_B", 12.0f},
       {"KEY_TRACK_B", 0.3f}, {"PAN_B", 0.6f}, {"MIX", 0.5f},
       {"MIX_DEPTH", 0.5f}, {"MIX_RATE", 22.0f}, {"MIX_RANDOM", 0.1f},
       {"TIDE", 0.4f}, {"VEL_AMP", 0.5f}, {"VEL_FILTER", 0.4f},
       {"MIX_SPREAD", 0.30f}, {"MIX_SHAPE", 0.50f},
     }},
    {"HEARTBEAT", "TRIPLET RAIN",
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
    {"HEARTBEAT", "BREATHING GATE",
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
    {"HEARTBEAT", "SCATTER",
     {
       {"WAVE_A", 4.0f}, {"ATTACK", 0.05f}, {"DECAY", 0.5f}, {"SUSTAIN", 0.7f},
       {"RELEASE", 1.2f}, {"CUTOFF", 1600.0f}, {"RESONANCE", 0.3f},
       {"FILTER_ENV", 0.3f}, {"KEY_TRACK", 0.5f}, {"PAN", -0.9f},
       {"WAVE_B", 5.0f}, {"ATTACK_B", 0.05f}, {"DECAY_B", 0.5f},
       {"SUSTAIN_B", 0.7f}, {"RELEASE_B", 1.2f}, {"CUTOFF_B", 2800.0f},
       {"RESONANCE_B", 0.25f}, {"TUNE_B", 12.0f}, {"FINE_B", 4.0f},
       {"FILTER_ENV_B", 0.3f}, {"KEY_TRACK_B", 0.5f}, {"PAN_B", 0.9f},
       {"MIX", 0.5f}, {"MIX_DEPTH", 0.5f}, {"MIX_RATE", 24.0f},
       {"MIX_RANDOM", 1.0f}, {"TIDE", 0.6f}, {"DRIVE", 0.15f}, {"VEL_AMP", 0.6f},
       {"VEL_FILTER", 0.5f},
       {"MIX_SPREAD", 0.90f},
     }},
    {"HEARTBEAT", "HEARTBEAT",
     {
       {"WAVE_A", 0.0f}, {"ATTACK", 0.3f}, {"DECAY", 0.8f}, {"SUSTAIN", 1.0f},
       {"RELEASE", 1.5f}, {"CUTOFF", 380.0f}, {"RESONANCE", 0.2f},
       {"OVERTONE", 0.25f}, {"OVERTONE_BRIGHT", 0.2f}, {"OVERTONE_COUNT", 3.0f},
       {"KEY_TRACK", 0.3f}, {"PAN", -0.2f}, {"WAVE_B", 1.0f}, {"ATTACK_B", 0.3f},
       {"DECAY_B", 0.8f}, {"SUSTAIN_B", 1.0f}, {"RELEASE_B", 1.5f},
       {"CUTOFF_B", 1400.0f}, {"RESONANCE_B", 0.2f}, {"FINE_B", 6.0f},
       {"KEY_TRACK_B", 0.3f}, {"PAN_B", 0.2f}, {"MIX", 0.5f},
       {"MIX_DEPTH", 0.5f}, {"MIX_RATE", 4.0f}, {"MIX_RANDOM", 0.05f},
       {"TIDE", 0.7f}, {"DRIVE", 0.1f}, {"VEL_AMP", 0.5f}, {"VEL_FILTER", 0.3f},
       {"MIX_SHAPE", -0.60f},
     }},
    {"HEARTBEAT", "SYNC SWEEP",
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
    {"HEARTBEAT", "GLASS COMB",
     {
       {"WAVE_A", 3.0f}, {"ATTACK", 0.03f}, {"DECAY", 0.9f}, {"SUSTAIN", 0.6f},
       {"RELEASE", 1.6f}, {"CUTOFF", 3000.0f}, {"RESONANCE", 0.55f},
       {"FILTER_TYPE", 4.0f}, {"OVERTONE", 0.0f}, {"OVERTONE_BRIGHT", 0.7f},
       {"OVERTONE_COUNT", 6.0f}, {"KEY_TRACK", 0.6f}, {"WAVE_B", 6.0f},
       {"ATTACK_B", 0.03f}, {"DECAY_B", 0.9f}, {"SUSTAIN_B", 0.6f},
       {"RELEASE_B", 1.6f}, {"CUTOFF_B", 4200.0f}, {"RESONANCE_B", 0.55f},
       {"FILTER_TYPE_B", 4.0f}, {"OVERTONE_B", 0.0f},
       {"OVERTONE_BRIGHT_B", 0.8f}, {"OVERTONE_COUNT_B", 6.0f},
       {"TUNE_B", 12.0f}, {"FINE_B", 5.0f}, {"KEY_TRACK_B", 0.6f},
       {"MIX", 0.5f}, {"MIX_DEPTH", 0.35f}, {"MIX_RATE", 13.0f},
       {"MIX_RANDOM", 0.2f}, {"TIDE", 0.6f}, {"VEL_AMP", 0.6f},
       {"VEL_FILTER", 0.5f},
     }},
   {"HEARTBEAT", "NIGHT RUN",
     {
      {"WAVE_A", 6.0f}, {"ATTACK", 0.01f}, {"DECAY", 0.3f},
      {"SUSTAIN", 0.6f}, {"RELEASE", 0.25f}, {"CUTOFF", 2200.0f},
      {"RESONANCE", 0.3f}, {"FILTER_ENV", 0.5f}, {"KEY_TRACK", 0.5f},
      {"PAN", -0.3f}, {"WAVE_B", 5.0f}, {"ATTACK_B", 0.01f},
      {"DECAY_B", 0.3f}, {"SUSTAIN_B", 0.5f}, {"RELEASE_B", 0.25f},
      {"CUTOFF_B", 600.0f}, {"RESONANCE_B", 0.3f}, {"TUNE_B", -12.0f},
      {"KEY_TRACK_B", 0.5f}, {"PAN_B", 0.3f}, {"MIX", 0.5f},
      {"MIX_DEPTH", 0.9f}, {"RATE_MODE", 0.0f}, {"RATE_DIV", 7.0f},
      {"MIX_SHAPE", 0.8f}, {"TIDE", 0.6f}, {"DRIVE", 0.15f},
      {"VEL_AMP", 0.7f}, {"VEL_FILTER", 0.6f},
     }},
    {"GROOVE", "CLAV FUNK",
     {
       {"WAVE_A", 6.0f}, {"ATTACK", 0.01f}, {"DECAY", 0.28f}, {"SUSTAIN", 0.1f},
       {"RELEASE", 0.12f}, {"CUTOFF", 1800.0f}, {"RESONANCE", 0.4f},
       {"FILTER_ENV", 0.7f}, {"KEY_TRACK", 0.6f}, {"PAN", -0.2f},
       {"WAVE_B", 4.0f}, {"ATTACK_B", 0.01f}, {"DECAY_B", 0.15f},
       {"SUSTAIN_B", 0.0f}, {"RELEASE_B", 0.1f}, {"CUTOFF_B", 2200.0f},
       {"RESONANCE_B", 0.3f}, {"TUNE_B", 12.0f}, {"FILTER_ENV_B", 0.5f},
       {"KEY_TRACK_B", 0.6f}, {"PAN_B", 0.2f}, {"MIX", 0.3f}, {"DRIVE", 0.1f},
       {"VEL_AMP", 0.8f}, {"VEL_FILTER", 0.7f},
     }},
    {"GROOVE", "SOUL STAB",
     {
       {"WAVE_A", 3.0f}, {"ATTACK", 0.01f}, {"DECAY", 0.25f}, {"SUSTAIN", 0.6f},
       {"RELEASE", 0.15f}, {"CUTOFF", 2600.0f}, {"RESONANCE", 0.2f},
       {"OVERTONE", 0.2f}, {"OVERTONE_BALANCE", 0.8f}, {"FILTER_ENV", 0.4f},
       {"KEY_TRACK", 0.5f}, {"PAN", -0.25f}, {"WAVE_B", 5.0f},
       {"ATTACK_B", 0.01f}, {"DECAY_B", 0.25f}, {"SUSTAIN_B", 0.5f},
       {"RELEASE_B", 0.15f}, {"CUTOFF_B", 2800.0f}, {"RESONANCE_B", 0.2f},
       {"FINE_B", 9.0f}, {"PAN_B", 0.25f}, {"MIX", 0.45f}, {"DRIVE", 0.1f},
       {"VEL_AMP", 0.7f}, {"VEL_FILTER", 0.6f},
     }},
    {"GROOVE", "SWIRL KEYS",
     {
       {"WAVE_A", 3.0f}, {"ATTACK", 0.01f}, {"DECAY", 0.6f},
       {"SUSTAIN", 0.35f}, {"RELEASE", 0.9f}, {"CUTOFF", 2500.0f},
       {"RESONANCE", 0.55f}, {"FILTER_TYPE", 4.0f}, {"FILTER_ENV", -0.4f},
       {"KEY_TRACK", 0.5f}, {"WAVE_B", 1.0f}, {"ATTACK_B", 0.01f},
       {"DECAY_B", 0.6f}, {"SUSTAIN_B", 0.3f}, {"RELEASE_B", 0.9f},
       {"CUTOFF_B", 1800.0f}, {"RESONANCE_B", 0.5f}, {"FILTER_TYPE_B", 4.0f},
       {"TUNE_B", 12.0f}, {"FINE_B", 4.0f}, {"FILTER_ENV_B", -0.3f},
       {"KEY_TRACK_B", 0.5f}, {"MIX", 0.4f}, {"MIX_DEPTH", 0.2f},
       {"MIX_RATE", 6.0f}, {"TIDE", 0.5f}, {"VEL_AMP", 0.7f},
       {"VEL_FILTER", 0.6f},
     }},
    {"GROOVE", "SOFT BRASS",
     {
       {"WAVE_A", 2.0f}, {"ATTACK", 0.18f}, {"DECAY", 0.5f},
       {"SUSTAIN", 0.75f}, {"RELEASE", 0.6f}, {"CUTOFF", 1500.0f},
       {"RESONANCE", 0.1f}, {"FILTER_TYPE", 1.0f}, {"FINE", -6.0f},
       {"FILTER_ENV", 0.5f}, {"KEY_TRACK", 0.5f}, {"WAVE_B", 2.0f},
       {"ATTACK_B", 0.2f}, {"DECAY_B", 0.5f}, {"SUSTAIN_B", 0.75f},
       {"RELEASE_B", 0.6f}, {"CUTOFF_B", 1800.0f}, {"RESONANCE_B", 0.1f},
       {"FILTER_TYPE_B", 1.0f}, {"TUNE_B", -12.0f}, {"FINE_B", 6.0f},
       {"FILTER_ENV_B", 0.45f}, {"KEY_TRACK_B", 0.5f}, {"MIX", 0.5f},
       {"MIX_DEPTH", 0.1f}, {"MIX_RATE", 4.0f}, {"DRIVE", 0.1f},
       {"VEL_AMP", 0.7f}, {"VEL_FILTER", 0.6f},
     }},
   {"GROOVE", "ORGAN SKANK",
     {
      {"WAVE_A", 3.0f}, {"ATTACK", 0.01f}, {"DECAY", 0.1f},
      {"SUSTAIN", 0.9f}, {"RELEASE", 0.08f}, {"CUTOFF", 3200.0f},
      {"RESONANCE", 0.1f}, {"FILTER_TYPE", 1.0f}, {"OVERTONE", 0.45f},
      {"OVERTONE_BRIGHT", 0.6f}, {"OVERTONE_BALANCE", 0.8f},
      {"OVERTONE_COUNT", 4.0f}, {"KEY_TRACK", 0.6f}, {"PAN", -0.2f},
      {"WAVE_B", 1.0f}, {"ATTACK_B", 0.01f}, {"DECAY_B", 0.1f},
      {"SUSTAIN_B", 0.85f}, {"RELEASE_B", 0.08f}, {"CUTOFF_B", 4500.0f},
      {"TUNE_B", 12.0f}, {"FINE_B", 3.0f}, {"KEY_TRACK_B", 0.6f},
      {"PAN_B", 0.2f}, {"MIX", 0.4f}, {"MIX_DEPTH", 0.15f},
      {"RATE_MODE", 2.0f}, {"RATE_HZ", 5.5f}, {"MIX_SPREAD", 0.8f},
      {"DRIVE", 0.2f}, {"VEL_AMP", 0.2f}, {"VEL_FILTER", 0.1f},
     }},
   {"GROOVE", "BRASS HIT",
     {
      {"WAVE_A", 2.0f}, {"ATTACK", 0.04f}, {"DECAY", 0.35f},
      {"SUSTAIN", 0.55f}, {"RELEASE", 0.25f}, {"CUTOFF", 900.0f},
      {"RESONANCE", 0.15f}, {"OVERTONE", 0.15f}, {"FILTER_ENV", 0.8f},
      {"KEY_TRACK", 0.5f}, {"PAN", -0.2f}, {"WAVE_B", 2.0f},
      {"ATTACK_B", 0.06f}, {"DECAY_B", 0.35f}, {"SUSTAIN_B", 0.5f},
      {"RELEASE_B", 0.25f}, {"CUTOFF_B", 1100.0f}, {"RESONANCE_B", 0.15f},
      {"FINE_B", 9.0f}, {"FILTER_ENV_B", 0.7f}, {"KEY_TRACK_B", 0.5f},
      {"PAN_B", 0.2f}, {"MIX", 0.5f}, {"DRIVE", 0.25f}, {"VEL_AMP", 0.8f},
      {"VEL_FILTER", 0.9f},
     }},
   {"GROOVE", "DISCO STRINGS",
     {
      {"WAVE_A", 2.0f}, {"ATTACK", 0.35f}, {"DECAY", 0.8f},
      {"SUSTAIN", 0.85f}, {"RELEASE", 0.55f}, {"CUTOFF", 3600.0f},
      {"RESONANCE", 0.05f}, {"FILTER_TYPE", 1.0f}, {"OVERTONE", 0.2f},
      {"OVERTONE_BRIGHT", 0.5f}, {"OVERTONE_COUNT", 4.0f},
      {"FILTER_ENV", 0.2f}, {"KEY_TRACK", 0.5f}, {"FINE", -9.0f},
      {"PAN", -0.55f}, {"WAVE_B", 2.0f}, {"ATTACK_B", 0.4f},
      {"DECAY_B", 0.8f}, {"SUSTAIN_B", 0.85f}, {"RELEASE_B", 0.6f},
      {"CUTOFF_B", 3800.0f}, {"FILTER_TYPE_B", 1.0f}, {"FINE_B", 9.0f},
      {"KEY_TRACK_B", 0.5f}, {"PAN_B", 0.55f}, {"MIX", 0.5f},
      {"MIX_DEPTH", 0.12f}, {"RATE_MODE", 2.0f}, {"RATE_HZ", 0.6f},
      {"MIX_SPREAD", 0.7f}, {"TIDE", 0.2f}, {"DRIVE", 0.05f},
      {"VEL_AMP", 0.5f}, {"VEL_FILTER", 0.3f},
     }},
   {"GROOVE", "WAH GUITAR",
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
    {"GROUND", "DUSTY BASS",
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
    {"GROUND", "FUNK BASS",
     {
       {"WAVE_A", 4.0f}, {"ATTACK", 0.01f}, {"DECAY", 0.18f}, {"SUSTAIN", 0.15f},
       {"RELEASE", 0.1f}, {"CUTOFF", 320.0f}, {"RESONANCE", 0.5f},
       {"FILTER_ENV", 0.9f}, {"KEY_TRACK", 0.3f}, {"WAVE_B", 3.0f},
       {"ATTACK_B", 0.01f}, {"DECAY_B", 0.2f}, {"SUSTAIN_B", 0.2f},
       {"RELEASE_B", 0.1f}, {"CUTOFF_B", 260.0f}, {"RESONANCE_B", 0.3f},
       {"TUNE_B", -12.0f}, {"FILTER_ENV_B", 0.7f}, {"MIX", 0.3f},
       {"VOICE_MODE", 1.0f}, {"DRIVE", 0.25f}, {"VEL_AMP", 0.7f},
       {"VEL_FILTER", 0.6f},
     }},
    {"GROUND", "ACID LINE",
     {
       {"ATTACK", 0.01f}, {"DECAY", 0.16f}, {"SUSTAIN", 0.18f},
       {"RELEASE", 0.12f}, {"CUTOFF", 380.0f}, {"RESONANCE", 0.72f},
       {"OVERTONE", 0.3f}, {"OVERTONE_BRIGHT", 0.65f}, {"NOISE", 0.03f},
       {"WAVE_B", 3.0f}, {"ATTACK_B", 0.01f}, {"DECAY_B", 0.12f},
       {"SUSTAIN_B", 0.0f}, {"RELEASE_B", 0.1f}, {"CUTOFF_B", 700.0f},
       {"RESONANCE_B", 0.5f}, {"OVERTONE_B", 0.12f}, {"OVERTONE_COUNT_B", 4.0f},
       {"NOISE_B", 0.02f}, {"MIX", 0.25f}, {"VOICE_MODE", 1.0f},
       {"GLIDE", 0.06f}, {"DRIVE", 0.3f},
     }},
    {"GROUND", "WOBBLE BASS",
     {
       {"WAVE_A", 2.0f}, {"ATTACK", 0.01f}, {"DECAY", 0.3f}, {"SUSTAIN", 0.8f},
       {"RELEASE", 0.15f}, {"CUTOFF", 260.0f}, {"RESONANCE", 0.4f},
       {"KEY_TRACK", 0.3f}, {"WAVE_B", 3.0f}, {"ATTACK_B", 0.01f},
       {"DECAY_B", 0.3f}, {"SUSTAIN_B", 0.8f}, {"RELEASE_B", 0.15f},
       {"CUTOFF_B", 1800.0f}, {"RESONANCE_B", 0.45f}, {"TUNE_B", -12.0f},
       {"KEY_TRACK_B", 0.3f}, {"MIX", 0.5f}, {"MIX_DEPTH", 0.5f},
       {"MIX_RATE", 11.0f}, {"TIDE", 1.0f}, {"VOICE_MODE", 1.0f},
       {"GLIDE", 0.05f}, {"DRIVE", 0.35f}, {"VEL_AMP", 0.6f},
       {"VEL_FILTER", 0.3f},
     }},
    {"GROUND", "SYNC GROWL",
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
    {"GROUND", "NOTCH GROWL",
     {
       {"WAVE_A", 2.0f}, {"ATTACK", 0.01f}, {"DECAY", 0.3f}, {"SUSTAIN", 0.8f},
       {"RELEASE", 0.2f}, {"CUTOFF", 220.0f}, {"RESONANCE", 0.6f},
       {"FILTER_TYPE", 4.0f}, {"TUNE", -12.0f}, {"FILTER_ENV", 0.4f},
       {"KEY_TRACK", 0.4f}, {"WAVE_B", 3.0f}, {"ATTACK_B", 0.01f},
       {"DECAY_B", 0.3f}, {"SUSTAIN_B", 0.8f}, {"RELEASE_B", 0.2f},
       {"CUTOFF_B", 400.0f}, {"RESONANCE_B", 0.55f}, {"FILTER_TYPE_B", 4.0f},
       {"TUNE_B", -12.0f}, {"FINE_B", 5.0f}, {"KEY_TRACK_B", 0.4f},
       {"MIX", 0.5f}, {"MIX_DEPTH", 0.4f}, {"MIX_RATE", 11.0f}, {"TIDE", 0.9f},
       {"VOICE_MODE", 1.0f}, {"GLIDE", 0.05f}, {"DRIVE", 0.3f},
       {"VEL_AMP", 0.6f}, {"VEL_FILTER", 0.3f},
     }},
    {"GROUND", "COTTON SUB",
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
   {"GROUND", "ROUND BASS",
     {
      {"WAVE_A", 0.0f}, {"ATTACK", 0.02f}, {"DECAY", 0.5f},
      {"SUSTAIN", 0.8f}, {"RELEASE", 0.25f}, {"CUTOFF", 700.0f},
      {"RESONANCE", 0.05f}, {"OVERTONE", 0.15f}, {"OVERTONE_BRIGHT", 0.2f},
      {"OVERTONE_COUNT", 3.0f}, {"FILTER_ENV", 0.3f}, {"KEY_TRACK", 0.3f},
      {"WAVE_B", 1.0f}, {"ATTACK_B", 0.02f}, {"DECAY_B", 0.5f},
      {"SUSTAIN_B", 0.85f}, {"RELEASE_B", 0.25f}, {"CUTOFF_B", 500.0f},
      {"TUNE_B", -12.0f}, {"KEY_TRACK_B", 0.3f}, {"MIX", 0.55f},
      {"VOICE_MODE", 1.0f}, {"GLIDE", 0.05f}, {"DRIVE", 0.18f},
      {"VEL_AMP", 0.6f}, {"VEL_FILTER", 0.5f},
     }},
    {"SPOTLIGHT", "MINI LEAD",
     {
       {"WAVE_A", 2.0f}, {"ATTACK", 0.01f}, {"DECAY", 0.35f}, {"SUSTAIN", 0.6f},
       {"RELEASE", 0.2f}, {"CUTOFF", 900.0f}, {"RESONANCE", 0.35f},
       {"FILTER_ENV", 0.6f}, {"KEY_TRACK", 0.5f}, {"WAVE_B", 6.0f},
       {"ATTACK_B", 0.01f}, {"DECAY_B", 0.35f}, {"SUSTAIN_B", 0.6f},
       {"RELEASE_B", 0.2f}, {"CUTOFF_B", 1100.0f}, {"RESONANCE_B", 0.3f},
       {"FINE_B", 7.0f}, {"FILTER_ENV_B", 0.5f}, {"KEY_TRACK_B", 0.5f},
       {"MIX", 0.45f}, {"VOICE_MODE", 1.0f}, {"GLIDE", 0.08f}, {"DRIVE", 0.2f},
     }},
    {"SPOTLIGHT", "SYNC LEAD",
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
    {"SPOTLIGHT", "DREAM LEAD",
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
     }},
    {"SPOTLIGHT", "REED LEAD",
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
    {"SPOTLIGHT", "SAW SOLO",
     {
       {"WAVE_A", 2.0f}, {"ATTACK", 0.02f}, {"DECAY", 0.3f}, {"SUSTAIN", 0.7f},
       {"RELEASE", 0.4f}, {"CUTOFF", 2400.0f}, {"RESONANCE", 0.25f},
       {"FINE", -8.0f}, {"FILTER_ENV", 0.5f}, {"KEY_TRACK", 0.7f},
       {"PAN", -0.5f}, {"WAVE_B", 2.0f}, {"ATTACK_B", 0.02f}, {"DECAY_B", 0.3f},
       {"SUSTAIN_B", 0.7f}, {"RELEASE_B", 0.4f}, {"CUTOFF_B", 2400.0f},
       {"RESONANCE_B", 0.25f}, {"FINE_B", 8.0f}, {"FILTER_ENV_B", 0.5f},
       {"KEY_TRACK_B", 0.7f}, {"PAN_B", 0.5f}, {"MIX", 0.5f},
       {"MIX_DEPTH", 0.15f}, {"MIX_RATE", 5.0f}, {"MIX_RANDOM", 0.1f},
       {"DRIVE", 0.15f}, {"VEL_AMP", 0.6f},
       {"MIX_SPREAD", 0.40f},
     }},
    {"SPOTLIGHT", "TIN WHISTLE",
     {
       {"WAVE_A", 0.0f}, {"ATTACK", 0.08f}, {"DECAY", 0.3f}, {"SUSTAIN", 0.8f},
       {"RELEASE", 0.5f}, {"CUTOFF", 900.0f}, {"RESONANCE", 0.35f},
       {"FILTER_TYPE", 2.0f}, {"OVERTONE", 0.7f}, {"OVERTONE_BRIGHT", 0.8f},
       {"OVERTONE_BALANCE", 0.7f}, {"OVERTONE_COUNT", 6.0f},
       {"KEY_TRACK", 0.8f}, {"WAVE_B", 1.0f}, {"ATTACK_B", 0.1f},
       {"DECAY_B", 0.3f}, {"SUSTAIN_B", 0.75f}, {"RELEASE_B", 0.5f},
       {"CUTOFF_B", 1400.0f}, {"RESONANCE_B", 0.3f}, {"FILTER_TYPE_B", 2.0f},
       {"OVERTONE_B", 0.4f}, {"OVERTONE_BRIGHT_B", 0.8f}, {"NOISE_B", 0.05f},
       {"TUNE_B", 12.0f}, {"FINE_B", 6.0f}, {"KEY_TRACK_B", 0.8f},
       {"MIX", 0.5f}, {"MIX_DEPTH", 0.15f}, {"MIX_RATE", 29.0f},
       {"MIX_RANDOM", 0.2f}, {"VOICE_MODE", 1.0f}, {"GLIDE", 0.1f},
       {"VEL_AMP", 0.6f}, {"VEL_FILTER", 0.4f},
     }},
    {"SPOTLIGHT", "DUAL REED",
     {
       {"WAVE_A", 5.0f}, {"ATTACK", 0.05f}, {"DECAY", 0.4f},
       {"SUSTAIN", 0.75f}, {"RELEASE", 0.5f}, {"CUTOFF", 900.0f},
       {"RESONANCE", 0.3f}, {"FILTER_TYPE", 2.0f}, {"KEY_TRACK", 0.6f},
       {"PAN", -0.35f}, {"WAVE_B", 1.0f}, {"ATTACK_B", 0.06f},
       {"DECAY_B", 0.4f}, {"SUSTAIN_B", 0.7f}, {"RELEASE_B", 0.5f},
       {"CUTOFF_B", 1700.0f}, {"RESONANCE_B", 0.3f}, {"FILTER_TYPE_B", 2.0f},
       {"TUNE_B", 7.0f}, {"FINE_B", 5.0f}, {"KEY_TRACK_B", 0.6f},
       {"PAN_B", 0.35f}, {"MIX", 0.5f}, {"MIX_DEPTH", 0.2f},
       {"MIX_RATE", 5.0f}, {"MIX_RANDOM", 0.15f}, {"TIDE", 0.4f},
       {"VEL_AMP", 0.7f}, {"VEL_FILTER", 0.6f},
     }},
    {"SPOTLIGHT", "NASAL REED",
     {
       {"WAVE_A", 5.0f}, {"ATTACK", 0.04f}, {"DECAY", 0.4f},
       {"SUSTAIN", 0.75f}, {"RELEASE", 0.5f}, {"CUTOFF", 900.0f},
       {"RESONANCE", 0.3f}, {"FILTER_TYPE", 2.0f}, {"FILTER_ENV", 0.25f},
       {"KEY_TRACK", 0.6f}, {"WAVE_B", 2.0f}, {"ATTACK_B", 0.05f},
       {"DECAY_B", 0.4f}, {"SUSTAIN_B", 0.7f}, {"RELEASE_B", 0.5f},
       {"CUTOFF_B", 1300.0f}, {"RESONANCE_B", 0.3f}, {"FILTER_TYPE_B", 2.0f},
       {"FINE_B", 8.0f}, {"FILTER_ENV_B", 0.2f}, {"KEY_TRACK_B", 0.6f},
       {"MIX", 0.45f}, {"MIX_DEPTH", 0.1f}, {"MIX_RATE", 4.0f},
       {"VEL_AMP", 0.7f}, {"VEL_FILTER", 0.6f},
     }},
    {"SPOTLIGHT", "DUB LEAD",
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
