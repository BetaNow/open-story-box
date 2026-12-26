#include "settings.h"

#include <ArduinoJson.h>

uint8_t clampVolumeMaxPct(long pct) {
  if (pct < Settings::VOLUME_MAX_MIN) return Settings::VOLUME_MAX_MIN;
  if (pct > Settings::VOLUME_MAX_MAX) return Settings::VOLUME_MAX_MAX;
  return (uint8_t)pct;
}

std::string settingsToJson(const Settings& s) {
  JsonDocument doc;
  doc["volumeMaxPct"] = s.volumeMaxPct;
  std::string out;
  serializeJson(doc, out);
  return out;
}

Settings settingsFromJson(const std::string& json) {
  Settings s;
  JsonDocument doc;
  if (deserializeJson(doc, json) || !doc.is<JsonObject>()) return s;
  JsonVariant v = doc["volumeMaxPct"];
  if (v.is<long>()) s.volumeMaxPct = clampVolumeMaxPct(v.as<long>());
  return s;
}

bool settingsUpdateFromJson(const std::string& json, Settings& out) {
  JsonDocument doc;
  if (deserializeJson(doc, json) || !doc.is<JsonObject>()) return false;
  JsonVariant v = doc["volumeMaxPct"];
  if (!v.is<long>()) return false;
  out.volumeMaxPct = clampVolumeMaxPct(v.as<long>());
  return true;
}
