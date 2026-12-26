#include "settings.h"

#include <ArduinoJson.h>

#include "story_list.h"

uint8_t clampVolumeMaxPct(long pct) {
  if (pct < Settings::VOLUME_MAX_MIN) return Settings::VOLUME_MAX_MIN;
  if (pct > Settings::VOLUME_MAX_MAX) return Settings::VOLUME_MAX_MAX;
  return (uint8_t)pct;
}

std::string settingsToJson(const Settings& s) {
  JsonDocument doc;
  doc["volumeMaxPct"] = s.volumeMaxPct;
  doc["volumeReversed"] = s.volumeReversed;
  doc["model"] = modelId(s.model);
  doc["name"] = s.name;
  std::string out;
  serializeJson(doc, out);
  return out;
}

// Copies the valid settings of `doc`. known: settings present; wrong: those with a wrong value.
static void readSettings(JsonDocument& doc, Settings& s, int& known, int& wrong) {
  known = wrong = 0;
  JsonObject o = doc.as<JsonObject>();
  auto present = [&](const char* key, bool valid) {
    if (!o[key].isUnbound()) {
      known++;
      if (!valid) wrong++;
    }
    return valid;
  };
  JsonVariant pct = o["volumeMaxPct"], reversed = o["volumeReversed"], model = o["model"], name = o["name"];
  if (present("volumeMaxPct", pct.is<long>())) s.volumeMaxPct = clampVolumeMaxPct(pct.as<long>());
  if (present("volumeReversed", reversed.is<bool>())) s.volumeReversed = reversed.as<bool>();
  present("model", model.is<const char*>() && modelFromId(model.as<const char*>(), s.model));
  if (present("name", name.is<const char*>())) s.name = cleanLine(name.as<const char*>(), NAME_MAX_BYTES);
}

Settings settingsFromJson(const std::string& json) {
  Settings s;
  JsonDocument doc;
  if (deserializeJson(doc, json) || !doc.is<JsonObject>()) return s;
  int known, wrong;
  readSettings(doc, s, known, wrong);
  return s;
}

bool settingsUpdateFromJson(const std::string& json, Settings& out) {
  JsonDocument doc;
  if (deserializeJson(doc, json) || !doc.is<JsonObject>()) return false;
  Settings s = out;
  int known, wrong;
  readSettings(doc, s, known, wrong);
  if (known == 0 || wrong > 0) return false;
  out = s;
  return true;
}
