#include "story_list.h"

#include <ArduinoJson.h>

#include <algorithm>
#include <cstdio>
#include <set>

std::vector<std::string> reconcileOrder(const std::vector<std::string>& saved,
                                        const std::vector<std::string>& onDisk) {
  std::set<std::string> present(onDisk.begin(), onDisk.end());
  std::set<std::string> placed;
  std::vector<std::string> out;
  for (const auto& id : saved) {
    if (present.count(id) && placed.insert(id).second) out.push_back(id);
  }
  std::vector<std::string> added;
  for (const auto& id : present) {  // std::set: already sorted, no duplicates
    if (!placed.count(id)) added.push_back(id);
  }
  out.insert(out.end(), added.begin(), added.end());
  return out;
}

std::string orderToJson(const std::vector<std::string>& ids) {
  JsonDocument doc;
  JsonArray arr = doc.to<JsonArray>();
  for (const auto& id : ids) arr.add(id);
  std::string out;
  serializeJson(doc, out);
  return out;
}

bool orderFromJson(const std::string& json, std::vector<std::string>& out) {
  out.clear();
  JsonDocument doc;
  if (deserializeJson(doc, json)) return false;
  if (!doc.is<JsonArray>()) return false;
  std::vector<std::string> ids;
  for (JsonVariant v : doc.as<JsonArray>()) {
    if (!v.is<const char*>()) return false;
    ids.push_back(v.as<const char*>());
  }
  out = std::move(ids);
  return true;
}

bool isPermutation(const std::vector<std::string>& a, const std::vector<std::string>& b) {
  if (a.size() != b.size()) return false;
  std::vector<std::string> sa(a), sb(b);
  std::sort(sa.begin(), sa.end());
  std::sort(sb.begin(), sb.end());
  if (std::adjacent_find(sa.begin(), sa.end()) != sa.end()) return false;  // duplicate
  return sa == sb;
}

std::string newStoryId(uint32_t random32) {
  char buf[9];
  snprintf(buf, sizeof buf, "%08x", (unsigned)random32);
  return buf;
}

bool isValidStoryId(const std::string& id) {
  if (id.size() != 8) return false;
  for (char ch : id) {
    if (!((ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f'))) return false;
  }
  return true;
}

std::string cleanLine(const std::string& raw, size_t maxBytes) {
  std::string out;
  bool space = false;
  for (unsigned char ch : raw) {
    if (ch < 0x20 || ch == 0x7F) {
      if (ch == '\t' || ch == '\n' || ch == '\r') space = true;
      continue;
    }
    if (ch == ' ') {
      space = true;
      continue;
    }
    if (space && !out.empty()) out += ' ';
    space = false;
    out += (char)ch;
  }
  if (out.size() > maxBytes) {
    size_t cut = maxBytes;
    while (cut > 0 && ((unsigned char)out[cut] & 0xC0) == 0x80) cut--;  // start of a character
    out.resize(cut);
    while (!out.empty() && out.back() == ' ') out.pop_back();
  }
  return out;
}

std::string cleanTitle(const std::string& raw) {
  std::string out = cleanLine(raw, 120);
  return out.empty() ? std::string("Untitled") : out;
}

bool isValidCoverSize(uint64_t bytes) { return bytes == COVER_BYTES; }

bool rawStoryFromJson(const std::string& line, size_t bodyBytes, RawStory& out) {
  JsonDocument d;
  if (deserializeJson(d, line) || !d["title"].is<const char*>()) return false;
  uint64_t sizes[3] = {0, 0, 0};
  const char* names[3] = {"audio", "announcement", "cover"};
  uint64_t sum = 0;
  for (int i = 0; i < 3; i++) {
    if (!d[names[i]].is<uint32_t>()) return false;
    sum += sizes[i] = d[names[i]].as<uint32_t>();
  }
  if (sizes[0] == 0 || sum != bodyBytes) return false;
  if (sizes[2] != 0 && !isValidCoverSize(sizes[2])) return false;
  out.title = d["title"].as<const char*>();
  out.audio = (size_t)sizes[0];
  out.announcement = (size_t)sizes[1];
  out.cover = (size_t)sizes[2];
  return true;
}
