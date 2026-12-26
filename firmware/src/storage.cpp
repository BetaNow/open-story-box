#include "storage.h"

#include <ArduinoJson.h>
#include <SD.h>
#include <SPI.h>
#include <audio_math.h>
#include <story_list.h>

#include "pins.h"

static bool sdOk = false;
static void (*idleFn)() = nullptr;

void storageSetIdle(void (*fn)()) { idleFn = fn; }

static void idle() {
  if (idleFn) idleFn();
}

bool storageBegin() {
  const uint32_t freqs[] = {20000000, 4000000};
  for (uint32_t f : freqs) {
    if (SD.begin(PIN_SD_CS, SPI, f)) {
      sdOk = SD.cardType() != CARD_NONE;
      if (sdOk) {
        Serial.printf("[SD] card OK at %lu MHz, %.1f GB\n", (unsigned long)(f / 1000000),
                      SD.cardSize() / 1e9);
        if (!SD.exists(STORIES_DIR)) SD.mkdir(STORIES_DIR);
        return true;
      }
    }
    SD.end();
  }
  Serial.println("[SD] card not found (missing, not pushed in, or G39 held by a badly seated module?)");
  sdOk = false;
  return false;
}

bool storageOk() { return sdOk; }

static bool readFile(const char* path, std::string& out) {
  if (!SD.exists(path)) return false;  // avoids an error message from the library
  File f = SD.open(path, FILE_READ);
  if (!f || f.isDirectory()) return false;
  size_t n = f.size();
  if (n > 64 * 1024) { f.close(); return false; }
  out.resize(n);
  size_t got = n ? f.read((uint8_t*)&out[0], n) : 0;
  f.close();
  out.resize(got);
  return got == n;
}

bool readText(const char* path, std::string& out) {
  out.clear();
  if (!sdOk) return false;
  if (readFile(path, out)) return true;
  std::string tmp = std::string(path) + ".tmp";  // power cut between the delete and the rename
  return readFile(tmp.c_str(), out);
}

bool writeTextAtomic(const char* path, const std::string& text) {
  if (!sdOk) return false;
  std::string tmp = std::string(path) + ".tmp";
  File f = SD.open(tmp.c_str(), FILE_WRITE);
  if (!f) return false;
  idle();
  size_t n = f.write((const uint8_t*)text.data(), text.size());
  f.close();
  idle();
  if (n != text.size()) {
    SD.remove(tmp.c_str());
    return false;
  }
  if (SD.exists(path)) SD.remove(path);
  idle();
  bool ok = SD.rename(tmp.c_str(), path);
  idle();
  return ok;
}

std::string storyPath(const std::string& id, const char* file) {
  std::string p = std::string(STORIES_DIR) + "/" + id;
  if (file) p += std::string("/") + file;
  return p;
}

// Names (not paths) of the entries of a folder.
static std::vector<std::pair<std::string, bool>> listDir(const std::string& path) {
  std::vector<std::pair<std::string, bool>> out;
  File dir = SD.open(path.c_str());
  if (!dir || !dir.isDirectory()) return out;
  while (true) {
    File f = dir.openNextFile();
    if (!f) break;
    std::string name = f.name();
    size_t slash = name.find_last_of('/');
    if (slash != std::string::npos) name = name.substr(slash + 1);
    out.push_back({name, f.isDirectory()});
    f.close();
  }
  dir.close();
  return out;
}

std::vector<std::string> scanStoryIds() {
  std::vector<std::string> ids;
  if (!sdOk) return ids;
  for (const auto& e : listDir(STORIES_DIR)) {
    if (!e.second || e.first.empty() || e.first[0] == '.') continue;
    if (SD.exists(storyPath(e.first, "audio.mp3").c_str())) ids.push_back(e.first);
  }
  return ids;
}

bool saveOrder(const std::vector<std::string>& ids) { return writeTextAtomic(ORDER_PATH, orderToJson(ids)); }

std::vector<std::string> loadOrder() {
  std::vector<std::string> saved;
  std::string json;
  bool valid = readText(ORDER_PATH, json) && orderFromJson(json, saved);
  if (!valid) Serial.println("[SD] /order.json missing or damaged: order rebuilt from the folders");
  std::vector<std::string> order = reconcileOrder(saved, scanStoryIds());
  if (!valid || order != saved) saveOrder(order);
  return order;
}

StoryInfo loadInfo(const std::string& id) {
  StoryInfo info;
  info.id = id;
  info.title = id;
  std::string json;
  if (readText(storyPath(id, "info.json").c_str(), json)) {
    JsonDocument doc;
    if (!deserializeJson(doc, json) && doc["title"].is<const char*>()) {
      std::string t = doc["title"].as<const char*>();
      if (!t.empty()) info.title = t;
    }
  }
  std::string coverPath = storyPath(id, "cover.rgb");
  if (SD.exists(coverPath.c_str())) {
    File cover = SD.open(coverPath.c_str(), FILE_READ);
    info.hasCover = cover && cover.size() == COVER_BYTES;
    cover.close();
  }
  info.hasAnnouncement = SD.exists(storyPath(id, "announcement.wav").c_str());
  File audio = SD.open(storyPath(id, "audio.mp3").c_str(), FILE_READ);
  if (audio) {
    info.audioBytes = audio.size();
    uint8_t h[10];
    size_t got = audio.read(h, sizeof h);
    info.audioStart = id3TagSize(h, got);
    audio.close();
  }
  return info;
}

bool removeRecursive(const std::string& path) {
  File f = SD.open(path.c_str());
  if (!f) return true;
  bool isDir = f.isDirectory();
  f.close();
  if (!isDir) return SD.remove(path.c_str());
  for (const auto& e : listDir(path)) removeRecursive(path + "/" + e.first);  // list first, then delete
  return SD.rmdir(path.c_str());
}

void cleanupTemp() {
  if (!sdOk) return;
  for (const auto& e : listDir(STORIES_DIR)) {
    if (e.first.rfind(".tmp-", 0) == 0) {
      Serial.printf("[SD] interrupted upload cleaned up: %s\n", e.first.c_str());
      removeRecursive(std::string(STORIES_DIR) + "/" + e.first);
    }
  }
}

bool removeStory(const std::string& id) {
  if (!sdOk || id.empty() || id[0] == '.' || id.find('/') != std::string::npos) return false;
  return removeRecursive(storyPath(id));
}

uint64_t totalBytes() { return sdOk ? SD.totalBytes() : 0; }

uint64_t freeBytes() {
  return sdOk ? SD.totalBytes() - SD.usedBytes() : 0;
}
