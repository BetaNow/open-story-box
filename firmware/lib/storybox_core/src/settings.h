#pragma once
// Settings chosen on the page (/settings.json):
// {"volumeMaxPct":60,"volumeReversed":false,"model":"classic","name":""}
#include <cstdint>
#include <string>

#include "model.h"

constexpr size_t NAME_MAX_BYTES = 40;

struct Settings {
  static constexpr uint8_t VOLUME_MAX_MIN = 10;
  static constexpr uint8_t VOLUME_MAX_MAX = 100;
  uint8_t volumeMaxPct = 60;    // default chosen for young ears
  bool volumeReversed = false;  // the knob turns the other way round from the usual wiring
  Model model = Model::Classic;
  std::string name;             // shown on the page only, may be empty
};

std::string settingsToJson(const Settings& s);

// File read from the card: tolerant. Any missing or wrong value gets its default, the others are kept.
Settings settingsFromJson(const std::string& json);

// Update from the page (PUT /api/settings): one or more settings, the others do not change.
// Strict: false, and `out` unchanged, if the JSON is unreadable, is not an object, has no known
// setting, or if one of them has a wrong value.
// In both cases volumeMaxPct is limited to 10..100, and the name is cleaned and cut to
// NAME_MAX_BYTES between two characters.
bool settingsUpdateFromJson(const std::string& json, Settings& out);

uint8_t clampVolumeMaxPct(long pct);
