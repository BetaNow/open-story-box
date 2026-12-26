#include "positions.h"

#include <ArduinoJson.h>

static const char* const kCurrentKey = "_current";
static const char* const kCurrentIdKey = "_currentId";

uint32_t Positions::get(const std::string& id) const {
  auto it = pos_.find(id);
  return it == pos_.end() ? 0 : it->second;
}

void Positions::set(const std::string& id, uint32_t byteOffset, uint32_t) {
  if (byteOffset == 0) {
    if (pos_.erase(id)) dirty_ = true;
    return;
  }
  auto it = pos_.find(id);
  if (it == pos_.end() || it->second != byteOffset) {
    pos_[id] = byteOffset;
    dirty_ = true;
  }
}

void Positions::reset(const std::string& id, uint32_t nowMs) { set(id, 0, nowMs); }

void Positions::forget(const std::string& id, uint32_t nowMs) { set(id, 0, nowMs); }

bool Positions::shouldSave(uint32_t nowMs) const {
  return dirty_ && (uint32_t)(nowMs - lastSaveMs_) >= SAVE_EVERY_MS;
}

void Positions::markSaved(uint32_t nowMs) {
  dirty_ = false;
  lastSaveMs_ = nowMs;
}

std::string Positions::toJson() const {
  JsonDocument doc;
  JsonObject obj = doc.to<JsonObject>();
  if (current_ >= 0) obj[kCurrentKey] = current_;
  if (!currentId_.empty()) obj[kCurrentIdKey] = currentId_;
  for (const auto& kv : pos_) obj[kv.first] = kv.second;
  std::string out;
  serializeJson(doc, out);
  return out;
}

bool Positions::fromJson(const std::string& json) {
  pos_.clear();
  current_ = -1;
  currentId_.clear();
  JsonDocument doc;
  if (deserializeJson(doc, json) || !doc.is<JsonObject>()) return false;
  for (JsonPair kv : doc.as<JsonObject>()) {
    std::string key = kv.key().c_str();
    if (key == kCurrentKey) {
      if (kv.value().is<int>()) current_ = kv.value().as<int>();
    } else if (key == kCurrentIdKey) {
      if (kv.value().is<const char*>()) currentId_ = kv.value().as<const char*>();
    } else if (kv.value().is<uint32_t>()) {
      uint32_t v = kv.value().as<uint32_t>();
      if (v) pos_[key] = v;
    }
  }
  return true;
}

void Positions::setCurrentId(const std::string& id, uint32_t) {
  if (id != currentId_) {
    currentId_ = id;
    dirty_ = true;
  }
}

void Positions::setCurrent(int index, uint32_t) {
  if (index != current_) {
    current_ = index;
    dirty_ = true;
  }
}
