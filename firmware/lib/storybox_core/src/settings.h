#pragma once
// Settings chosen on the page (/settings.json): {"volumeMaxPct":60}
#include <cstdint>
#include <string>

struct Settings {
  static constexpr uint8_t VOLUME_MAX_MIN = 10;
  static constexpr uint8_t VOLUME_MAX_MAX = 100;
  uint8_t volumeMaxPct = 60;  // default chosen for young ears
};

std::string settingsToJson(const Settings& s);

// Default values if the JSON is invalid or a field is missing;
// volumeMaxPct limited to 10..100.
Settings settingsFromJson(const std::string& json);

// Update from the page (PUT /api/settings): strict. False, and `out` unchanged,
// if the JSON is unreadable, is not an object, or if volumeMaxPct is missing or is not
// an integer; otherwise volumeMaxPct is limited to 10..100 and the function returns true.
bool settingsUpdateFromJson(const std::string& json, Settings& out);

uint8_t clampVolumeMaxPct(long pct);
