#include "api.h"

#include <ArduinoJson.h>
#include <SD.h>
#include <Update.h>
#include <WebServer.h>
#include <lwip/sockets.h>
#include <settings.h>
#include <story_list.h>
#include <uri/UriBraces.h>

#include "generated/web_page.h"
#include "net.h"

namespace {

WebServer server(80);
AppHooks* hooks = nullptr;

constexpr uint64_t SPARE_BYTES = 1024ULL * 1024ULL;  // always leave 1 MB free
constexpr uint32_t STALLED_UPLOAD_MS = 30000;        // upload gone quiet: given up

// ---------- Responses ----------
void sendJson(int code, const JsonDocument& doc) {
  String out;
  serializeJson(doc, out);
  server.send(code, "application/json; charset=utf-8", out);
}

void sendError(int code, const std::string& message) {
  JsonDocument d;
  d["error"] = message;
  sendJson(code, d);
}

void sendOk() { server.send(200, "application/json", "{\"ok\":true}"); }

// ---------- Transfer (the box pauses and shows the transfer screen) ----------
bool transferActive = false;

void beginTransfer() {
  if (transferActive) return;
  transferActive = true;
  if (hooks->transferStart) hooks->transferStart();
}

void endTransfer() {
  if (!transferActive) return;
  transferActive = false;
  int n = storageOk() ? (int)loadOrder().size() : 0;
  if (hooks->transferEnd) hooks->transferEnd(n);
}

// A dead connection (locked phone, lost WiFi) is detected in about 10 s instead of waiting
// forever in the middle of an upload.
void enableKeepAlive() {
  WiFiClient c = server.client();
  int one = 1, idle = 5, interval = 2, count = 3;
  c.setSocketOption(SOL_SOCKET, SO_KEEPALIVE, &one, sizeof one);
  c.setSocketOption(IPPROTO_TCP, TCP_KEEPIDLE, &idle, sizeof idle);
  c.setSocketOption(IPPROTO_TCP, TCP_KEEPINTVL, &interval, sizeof interval);
  c.setSocketOption(IPPROTO_TCP, TCP_KEEPCNT, &count, sizeof count);
}

std::string idArg() { return std::string(server.pathArg(0).c_str()); }

bool storyExists(const std::string& id) {
  return isValidStoryId(id) && SD.exists(storyPath(id, "audio.mp3").c_str());
}

// ---------- File uploads (multipart) ----------
struct Upload {
  bool started = false;
  std::string id;      // story concerned
  std::string dir;     // folder to write into
  File file;
  std::string title;   // raw upload only (otherwise: form field)
  std::string part;    // current field: audio, announcement, cover
  std::string error;   // message for the grown-ups; empty = all is well
  int code = 200;
  bool audioDone = false, announcementDone = false, coverDone = false;
  uint32_t lastActivityMs = 0;
};
Upload up;
uint32_t rawWriteMs = 0;  // raw upload: time spent writing, for the log

void resetUpload() {
  if (up.file) up.file.close();
  up = Upload();
}

void failUpload(int code, const char* message) {
  if (up.error.empty()) {
    up.error = message;
    up.code = code;
  }
  if (up.file) up.file.close();
}

// Deletes what was written and ends the transfer (upload refused or interrupted).
void abandonUpload() {
  if (up.file) up.file.close();
  if (!up.dir.empty() && up.dir.find("/.tmp-") != std::string::npos) removeRecursive(up.dir);
  endTransfer();
}

std::string uniqueNewId() {
  std::string id;
  do {
    id = newStoryId(esp_random());
  } while (SD.exists(storyPath(id).c_str()));
  return id;
}

// First file of a request: checks, temporary folder, transfer.
// Empty `existingId`: new story.
void startUpload(const std::string& existingId) {
  resetUpload();
  up.started = true;
  up.lastActivityMs = millis();
  if (!storageOk()) return failUpload(503, "SD card not found in the box");
  if (!existingId.empty() && !storyExists(existingId)) return failUpload(404, "Story not found");
  uint64_t free = freeBytes();
  uint64_t len = (uint64_t)(server.clientContentLength() > 0 ? server.clientContentLength() : 0);
  if (len + SPARE_BYTES > free) return failUpload(507, "The card is full");
  enableKeepAlive();
  up.id = existingId.empty() ? uniqueNewId() : existingId;
  up.dir = std::string(STORIES_DIR) + "/.tmp-" + up.id;
  removeRecursive(up.dir);
  if (!SD.mkdir(up.dir.c_str())) return failUpload(500, "Couldn’t write to the card");
  beginTransfer();
}

const char* fileForPart(const std::string& part) {
  if (part == "audio") return "audio.mp3";
  if (part == "announcement") return "announcement.wav";
  if (part == "cover") return "cover.rgb";
  return nullptr;
}

// Fields written to the card depend on the request; the others are ignored.
enum PartFlag : uint8_t { PART_AUDIO = 1, PART_ANNOUNCEMENT = 2, PART_COVER = 4 };
constexpr uint8_t NEW_STORY_PARTS = PART_AUDIO | PART_ANNOUNCEMENT | PART_COVER;

uint8_t flagForPart(const std::string& part) {
  if (part == "audio") return PART_AUDIO;
  if (part == "announcement") return PART_ANNOUNCEMENT;
  if (part == "cover") return PART_COVER;
  return 0;
}

void handleUploadChunk(const std::string& existingId, uint8_t allowedParts) {
  HTTPUpload& u = server.upload();
  if (u.status == UPLOAD_FILE_START && !up.started) startUpload(existingId);
  up.lastActivityMs = millis();
  switch (u.status) {
    case UPLOAD_FILE_START: {
      up.part = u.name.c_str();
      const char* name = fileForPart(up.part);
      if (!up.error.empty() || !name || !(allowedParts & flagForPart(up.part))) return;
      up.file = SD.open((up.dir + "/" + name).c_str(), FILE_WRITE);
      if (!up.file) failUpload(500, "Couldn’t write to the card");
      break;
    }
    case UPLOAD_FILE_WRITE:
      if (up.error.empty() && up.file && up.file.write(u.buf, u.currentSize) != u.currentSize) {
        failUpload(507, "The card is full");
      }
      break;
    case UPLOAD_FILE_END:
      if (up.file) {
        up.file.close();
        if (up.error.empty() && u.totalSize > 0) {
          if (up.part == "audio") up.audioDone = true;
          if (up.part == "announcement") up.announcementDone = true;
          if (up.part == "cover") up.coverDone = true;
        }
      }
      break;
    case UPLOAD_FILE_ABORTED:
      // The library will not call the end of the request: clean up right away.
      Serial.println("[API] upload interrupted: partial files deleted");
      failUpload(400, "Upload interrupted");
      abandonUpload();
      resetUpload();
      break;
  }
}

// Size of a file on the card; 0 if it does not open.
uint64_t fileSize(const std::string& path) {
  File f = SD.open(path.c_str(), FILE_READ);
  if (!f) return 0;
  uint64_t n = f.size();
  f.close();
  return n;
}

// The cover must be exactly 240 × 240 RGB565 pixels, otherwise it is ignored.
void dropBadCover(const std::string& dir) {
  std::string p = dir + "/cover.rgb";
  if (!SD.exists(p.c_str())) return;
  if (!isValidCoverSize(fileSize(p))) SD.remove(p.c_str());
}

bool writeInfo(const std::string& dir, const std::string& title) {
  JsonDocument d;
  d["title"] = cleanTitle(title);
  std::string json;
  serializeJson(d, json);
  return writeTextAtomic((dir + "/info.json").c_str(), json);
}

// POST /api/stories: end of the request.
void finishNewStory() {
  if (!up.started) return sendError(400, "No file received");
  if (up.error.empty() && !up.audioDone) failUpload(400, "The audio file is missing");
  if (!up.error.empty()) {
    std::string msg = up.error;
    int code = up.code;
    abandonUpload();
    resetUpload();
    return sendError(code, msg);
  }
  dropBadCover(up.dir);
  std::string finalDir = storyPath(up.id);
  std::string title = up.title.empty() ? std::string(server.arg("title").c_str()) : up.title;
  if (!writeInfo(up.dir, title) || !SD.rename(up.dir.c_str(), finalDir.c_str())) {
    abandonUpload();
    resetUpload();
    return sendError(500, "Couldn’t write to the card");
  }
  loadOrder();  // the new story is added at the end of /order.json
  Serial.printf("[API] story added: %s\n", up.id.c_str());
  JsonDocument d;
  d["id"] = up.id;
  resetUpload();
  endTransfer();
  sendJson(200, d);
}

// ---------- Raw upload of a story: POST /api/stories/raw ----------
// The library reads a form byte by byte: 50 s for 9 MB. Here the whole body is read in large
// blocks, from RAW_START on: 19 s. The body: one JSON line {"title", "audio", "announcement", "cover"}
// (sizes in bytes, 0 = absent), then the files end to end in that order.
constexpr size_t RAW_BLOCK = 16 * 1024;       // a multiple of the card's sector size
constexpr uint32_t RAW_SILENCE_MS = 15000;    // nothing more received: the upload is dead

struct RawBody {
  WiFiClient client;
  size_t left;   // bytes of the body not read yet
  bool dead = false;

  // Reads exactly `n` bytes (fewer if the connection dies).
  size_t read(uint8_t* to, size_t n) {
    size_t got = 0;
    uint32_t last = millis();
    if (n > left) n = left;
    while (got < n && !dead) {
      int r = client.available() > 0 ? client.read(to + got, n - got) : 0;
      if (r > 0) {
        got += r;
        last = millis();
      } else if (!client.connected() || millis() - last > RAW_SILENCE_MS) {
        dead = true;
      } else {
        delay(1);
      }
    }
    left -= got;
    return got;
  }
};

bool readRawHeader(RawBody& body, RawStory& story) {
  std::string line;
  uint8_t c;
  while (line.size() < 1024 && body.read(&c, 1) == 1) {
    if (c == '\n') return rawStoryFromJson(line, body.left, story);
    line += (char)c;
  }
  return false;
}

// One file of the story, block by block. Even after an error its bytes are read: otherwise the
// browser would lose the response.
void receiveRawPart(RawBody& body, uint8_t* buf, const char* part, size_t size) {
  if (size && up.error.empty()) {
    up.file = SD.open((up.dir + "/" + fileForPart(part)).c_str(), FILE_WRITE);
    if (!up.file) failUpload(500, "Couldn’t write to the card");
  }
  while (size && !body.dead) {
    size_t n = body.read(buf, size < RAW_BLOCK ? size : RAW_BLOCK);
    size -= n;
    uint32_t t0 = millis();
    if (!body.dead && up.error.empty() && up.file.write(buf, n) != n) failUpload(507, "The card is full");
    rawWriteMs += millis() - t0;
  }
  if (up.file) up.file.close();
}

void handleRawStory() {
  HTTPRaw& raw = server.raw();
  if (raw.status != RAW_START) return;
  size_t total = server.clientContentLength() > 0 ? server.clientContentLength() : 0;
  uint32_t startMs = millis();
  rawWriteMs = 0;
  startUpload("");
  RawBody body{server.client(), total};
  RawStory story;
  if (!readRawHeader(body, story)) failUpload(400, "The upload couldn’t be read");
  uint8_t* buf = (uint8_t*)malloc(RAW_BLOCK);
  if (!buf) {
    failUpload(500, "Not enough memory");
    body.dead = true;
  } else {
    up.title = story.title;
    receiveRawPart(body, buf, "audio", story.audio);
    receiveRawPart(body, buf, "announcement", story.announcement);
    receiveRawPart(body, buf, "cover", story.cover);
    while (body.left && !body.dead) body.read(buf, RAW_BLOCK);  // unreadable header: drain the rest
    free(buf);
  }
  raw.totalSize = total;  // everything is read: the library has nothing left to read
  if (body.dead) {
    Serial.println("[API] raw upload interrupted: partial files deleted");
    abandonUpload();
    resetUpload();
    return;
  }
  up.audioDone = story.audio > 0;
  Serial.printf("[API] raw upload: %u bytes in %lu ms, %lu of them writing to the card\n", (unsigned)total,
                (unsigned long)(millis() - startMs), (unsigned long)rawWriteMs);
}

// POST /api/stories/{id}/announcement: end of the request (replaced by a voice recording).
void finishAnnouncement() {
  if (!up.started) return sendError(400, "No file received");
  if (up.error.empty() && !up.announcementDone) failUpload(400, "The announcement file is missing");
  if (!up.error.empty()) {
    std::string msg = up.error;
    int code = up.code;
    abandonUpload();
    resetUpload();
    return sendError(code, msg);
  }
  std::string src = up.dir + "/announcement.wav";
  std::string dst = storyPath(up.id, "announcement.wav");
  SD.remove(dst.c_str());
  bool ok = SD.rename(src.c_str(), dst.c_str());
  removeRecursive(up.dir);
  resetUpload();
  endTransfer();
  if (!ok) return sendError(500, "Couldn’t write to the card");
  sendOk();
}

// POST /api/stories/{id}/cover: end of the request (cover chosen on the page). Any size other
// than 240 × 240 RGB565 pixels is refused and the old cover stays.
void finishCover() {
  if (!up.started) return sendError(400, "Invalid cover");
  if (up.error.empty() && !up.coverDone) failUpload(400, "Invalid cover");
  std::string src = up.dir + "/cover.rgb";
  if (up.error.empty() && !isValidCoverSize(fileSize(src))) failUpload(400, "Invalid cover");
  if (!up.error.empty()) {
    std::string msg = up.error;
    int code = up.code;
    abandonUpload();
    resetUpload();
    return sendError(code, msg);
  }
  std::string dst = storyPath(up.id, "cover.rgb");
  SD.remove(dst.c_str());
  bool ok = SD.rename(src.c_str(), dst.c_str());
  removeRecursive(up.dir);
  resetUpload();
  endTransfer();  // reads the list again (hasCover true); the screen redraws the cover
  if (!ok) return sendError(500, "Couldn’t write to the card");
  Serial.printf("[API] cover replaced: %s\n", idArg().c_str());
  sendOk();
}

// ---------- Program update ----------
std::string updateError;

void handleUpdateChunk() {
  HTTPUpload& u = server.upload();
  switch (u.status) {
    case UPLOAD_FILE_START:
      updateError.clear();
      enableKeepAlive();
      beginTransfer();
      Serial.printf("[UPDATE] receiving %s\n", u.filename.c_str());
      if (!Update.begin(UPDATE_SIZE_UNKNOWN)) updateError = "Not enough room for the update";
      break;
    case UPLOAD_FILE_WRITE:
      if (updateError.empty() && Update.write(u.buf, u.currentSize) != u.currentSize) {
        updateError = "Something went wrong during the update";
      }
      break;
    case UPLOAD_FILE_END:
      if (updateError.empty() && !Update.end(true)) updateError = "That isn’t a valid update file";
      break;
    case UPLOAD_FILE_ABORTED:
      Update.abort();
      updateError = "Upload interrupted";
      endTransfer();
      break;
  }
}

void finishUpdate() {
  if (!updateError.empty() || !Update.isFinished()) {
    if (Update.isRunning()) Update.abort();
    endTransfer();
    return sendError(500, updateError.empty() ? "The update didn’t finish" : updateError);
  }
  JsonDocument d;
  d["ok"] = true;
  d["message"] = "Update done. The box is restarting.";
  sendJson(200, d);
  Serial.println("[UPDATE] done, restarting");
  netRequestOpenAfterRestart();  // the page waits for the box to answer
  delay(800);
  ESP.restart();
}

// ---------- Simple routes ----------
void handleRoot() {
  server.sendHeader("Content-Encoding", "gzip");
  server.sendHeader("Cache-Control", "no-cache");
  // In small pieces, like the covers: with the tutorial pictures, sending the page in one block
  // would cut the sound of the story being played.
  server.setContentLength(WEB_PAGE_GZ_LEN);
  server.send(200, "text/html; charset=utf-8", "");
  WiFiClient client = server.client();
  for (size_t sent = 0; sent < WEB_PAGE_GZ_LEN && client.connected();) {
    size_t n = WEB_PAGE_GZ_LEN - sent < 1460 ? WEB_PAGE_GZ_LEN - sent : 1460;
    if (client.write(WEB_PAGE_GZ + sent, n) != n) break;
    sent += n;
    if (hooks->idle) hooks->idle();
  }
}

void handleInfo() {
  JsonDocument d;
  d["version"] = FW_VERSION;
  d["battery"] = hooks->battery ? hooks->battery() : -1;
  d["sdOk"] = storageOk();
  d["freeBytes"] = (uint64_t)freeBytes();
  d["totalBytes"] = (uint64_t)totalBytes();
  d["address"] = netAddress();
  sendJson(200, d);
}

void handleStories() {
  JsonDocument d;
  JsonArray arr = d.to<JsonArray>();
  if (hooks->stories) {
    for (const StoryInfo& s : hooks->stories()) {
      JsonObject o = arr.add<JsonObject>();
      o["id"] = s.id;
      o["title"] = s.title;
      o["hasCover"] = s.hasCover;
      o["hasAnnouncement"] = s.hasAnnouncement;
      o["audioBytes"] = s.audioBytes;
    }
  }
  sendJson(200, d);
}

// Sends a file (cover, announcement) in small pieces: between two of them the story being played
// keeps being decoded (otherwise a 115 KB cover would cut the sound for a second).
void streamStoryFile(const char* file, const char* type) {
  std::string id = idArg();
  if (!storageOk()) return sendError(503, "SD card not found in the box");
  std::string p = storyPath(id, file);
  if (!isValidStoryId(id) || !SD.exists(p.c_str())) return sendError(404, "File not found");
  File f = SD.open(p.c_str(), FILE_READ);
  if (!f) return sendError(500, "Couldn’t read the file");
  server.setContentLength(f.size());
  server.send(200, type, "");
  WiFiClient client = server.client();
  static uint8_t buf[1460];
  while (client.connected()) {
    size_t n = f.read(buf, sizeof buf);
    if (n == 0) break;
    if (client.write(buf, n) != n) break;
    if (hooks->idle) hooks->idle();
  }
  f.close();
}

bool readJsonBody(JsonDocument& doc) {
  return !deserializeJson(doc, server.arg("plain").c_str());
}

void handleTitle() {
  std::string id = idArg();
  if (!storageOk()) return sendError(503, "SD card not found in the box");
  if (!storyExists(id)) return sendError(404, "Story not found");
  JsonDocument body;
  if (!readJsonBody(body) || !body["title"].is<const char*>()) return sendError(400, "Title missing");
  beginTransfer();
  bool ok = writeInfo(storyPath(id), body["title"].as<const char*>());
  endTransfer();
  if (!ok) return sendError(500, "Couldn’t write to the card");
  sendOk();
}

void handleDelete() {
  std::string id = idArg();
  if (!storageOk()) return sendError(503, "SD card not found in the box");
  if (!isValidStoryId(id) || !SD.exists(storyPath(id).c_str())) return sendError(404, "Story not found");
  beginTransfer();  // pauses: the deleted story might be the one playing
  bool ok = removeStory(id);
  if (hooks->forgetPosition) hooks->forgetPosition(id);
  endTransfer();    // reads the card again and rewrites /order.json without it
  if (!ok) return sendError(500, "Couldn’t delete the story");
  Serial.printf("[API] story deleted: %s\n", id.c_str());
  sendOk();
}

void handleOrder() {
  if (!storageOk()) return sendError(503, "SD card not found in the box");
  std::vector<std::string> wanted;
  if (!orderFromJson(server.arg("plain").c_str(), wanted)) return sendError(400, "Invalid order");
  if (!isPermutation(wanted, loadOrder())) return sendError(400, "The list has changed. Reload the page.");
  beginTransfer();
  bool ok = saveOrder(wanted);
  endTransfer();
  if (!ok) return sendError(500, "Couldn’t write to the card");
  sendOk();
}

Settings currentSettings() {
  std::string json;
  return readText(SETTINGS_PATH, json) ? settingsFromJson(json) : Settings();
}

void handleGetSettings() { server.send(200, "application/json", settingsToJson(currentSettings()).c_str()); }

void handlePutSettings() {
  if (!storageOk()) return sendError(503, "SD card not found in the box");
  Settings s = currentSettings();
  // An unreadable body, or a wrong value, must never write a default setting.
  if (!settingsUpdateFromJson(server.arg("plain").c_str(), s)) return sendError(400, "Invalid setting");
  std::string json = settingsToJson(s);
  if (!writeTextAtomic(SETTINGS_PATH, json)) return sendError(500, "Couldn’t write to the card");
  server.send(200, "application/json", json.c_str());  // before the hook, which may redraw the whole screen
  if (hooks->settingsChanged) hooks->settingsChanged(s);
}

// Every request from the page counts as activity: the box does not fall asleep while it is being used.
WebServer::THandlerFunction tracked(void (*fn)()) {
  return [fn] {
    if (hooks->activity) hooks->activity();
    fn();
  };
}

}  // namespace

void apiBegin(AppHooks& h) {
  hooks = &h;
  static bool routesAdded = false;
  if (routesAdded) {  // restarted after the setup network: routes already registered
    server.begin();
    return;
  }
  routesAdded = true;
  server.on("/", HTTP_GET, tracked(handleRoot));
  server.on("/api/info", HTTP_GET, tracked(handleInfo));
  server.on("/api/stories", HTTP_GET, tracked(handleStories));
  server.on("/api/stories", HTTP_POST, tracked(finishNewStory), [] { handleUploadChunk("", NEW_STORY_PARTS); });
  server.on("/api/stories/raw", HTTP_POST, tracked(finishNewStory), handleRawStory);
  server.on(UriBraces("/api/stories/{}/cover"), HTTP_GET,
            tracked([] { streamStoryFile("cover.rgb", "application/octet-stream"); }));
  server.on(UriBraces("/api/stories/{}/cover"), HTTP_POST, tracked(finishCover),
            [] { handleUploadChunk(idArg(), PART_COVER); });
  server.on(UriBraces("/api/stories/{}/announcement"), HTTP_GET,
            tracked([] { streamStoryFile("announcement.wav", "audio/wav"); }));
  server.on(UriBraces("/api/stories/{}/announcement"), HTTP_POST, tracked(finishAnnouncement),
            [] { handleUploadChunk(idArg(), PART_ANNOUNCEMENT); });
  server.on(UriBraces("/api/stories/{}/title"), HTTP_POST, tracked(handleTitle));
  server.on(UriBraces("/api/stories/{}"), HTTP_DELETE, tracked(handleDelete));
  server.on("/api/order", HTTP_PUT, tracked(handleOrder));
  server.on("/api/settings", HTTP_GET, tracked(handleGetSettings));
  server.on("/api/settings", HTTP_PUT, tracked(handlePutSettings));
  server.on("/api/update", HTTP_POST, tracked(finishUpdate), handleUpdateChunk);
  server.onNotFound([] { sendError(404, "Page not found"); });
  server.begin();
  Serial.println("[API] parents' page server started");
}

void apiStop() {
  server.stop();  // frees port 80 for the setup network
}

void apiLoop() {
  server.handleClient();
  // An upload that started and then went quiet (without the library saying so) is given up.
  if (up.started && transferActive && millis() - up.lastActivityMs > STALLED_UPLOAD_MS) {
    Serial.println("[API] nothing received for 30 s: upload given up");
    abandonUpload();
    resetUpload();
  }
}
