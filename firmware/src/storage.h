#pragma once
// microSD card:
//   /stories/<id>/audio.mp3, announcement.wav, cover.rgb (240×240 RGB565), info.json
//   /order.json, /settings.json, /positions.json
#include <cstdint>
#include <string>
#include <story_list.h>  // COVER_BYTES
#include <vector>

constexpr const char* STORIES_DIR = "/stories";
constexpr const char* ORDER_PATH = "/order.json";
constexpr const char* SETTINGS_PATH = "/settings.json";
constexpr const char* POSITIONS_PATH = "/positions.json";

bool storageBegin();  // card at 20 MHz (4 MHz as a fallback); false if absent or unreadable
bool storageOk();

// Called between the operations of a write (each can take 20 to 40 ms on the card):
// feed the sound there, otherwise saving positions (~140 ms) leaves a gap every 10 s.
void storageSetIdle(void (*fn)());

bool readText(const char* path, std::string& out);  // false if absent (or larger than 64 KB)
// Writes path.tmp, deletes the old file, renames. If power is cut between the two,
// readText() reads path.tmp back.
bool writeTextAtomic(const char* path, const std::string& text);

std::string storyPath(const std::string& id, const char* file = nullptr);  // /stories/<id>[/file]

// Subfolders of /stories that contain audio.mp3 (except those starting with ".").
std::vector<std::string> scanStoryIds();
// Reads /order.json, reconciles it with the card, rewrites the file if the order changed.
std::vector<std::string> loadOrder();
bool saveOrder(const std::vector<std::string>& ids);

struct StoryInfo {
  std::string id, title;
  bool hasCover = false, hasAnnouncement = false;
  uint32_t audioBytes = 0;
  uint32_t audioStart = 0;  // the sound starts after the ID3 tag (title, cover art)
};
StoryInfo loadInfo(const std::string& id);  // missing title: the id

void cleanupTemp();  // deletes /stories/.tmp-* (interrupted uploads)
bool removeRecursive(const std::string& path);
bool removeStory(const std::string& id);
uint64_t freeBytes();
uint64_t totalBytes();
