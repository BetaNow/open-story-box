#pragma once
// The screens of the box (240 × 320), drawn without knowing anything about the hardware.
#include <wifi_setup.h>

#include <cstdint>
#include <string>

#include "band.h"
#include "theme.h"

struct Rect { int x, y, w, h; };

constexpr int SCREEN_W = 240, SCREEN_H = 320;
constexpr Rect COVER = {21, 8, 198, 198};
constexpr int COVER_RADIUS = 18;

// Colors and playback marker of every screen drawn afterwards; Classic to begin with.
void setSceneModel(Model m);
const Theme& sceneTheme();

// A story's screen.
struct StoryView {
  uint16_t coverColor = 0;  // plain tile of stories without a cover
  std::u16string title;     // already through cleanText
  int titleOffset = 0;      // title scrolling (marqueeOffset)
  int number = 0, total = 0;
  float progress = 0;       // 0..1
  bool playing = false;
  int battery = -1;         // %, -1: unknown
  bool wifiOpen = false;
};
void drawStory(Band& b, const StoryView& v);

// Zones to redraw when only one thing changes.
constexpr Rect TITLE_ZONE = {20, 217, 200, 34};
constexpr Rect STATUS_ZONE = {156, 286, 68, 22};
int ballX(float progress);         // center of the playback marker (a ball, a planet…), in pixels
Rect ballZone(int fromX, int toX);  // everything the marker uncovers or covers

// Volume bar, over everything else. pos: 0 (outside) to 1 (in place); size: scale; level: 0..1.
constexpr Rect VOLUME_ZONE = {0, 40, 68, 144};
void drawVolume(Band& b, float pos, float size, float level);
Rect volumeBox(float pos, float size);  // room taken by the bar, inside VOLUME_ZONE

// Text cut and ended with "…" if it is wider than `width` pixels.
std::u16string fitText(const Font& f, const std::u16string& s, int width);

void drawMessage(Band& b, const std::string& title, const std::string& body);

// Opening WiFi.
void drawHold(Band& b, float progress);
Rect holdZone(float from, float to);

struct QrBits {
  static constexpr int MAX = 33;  // version 4
  int size = 0;
  uint8_t bits[(MAX * MAX + 7) / 8] = {};
  bool dark(int x, int y) const { return bits[(y * MAX + x) / 8] >> ((y * MAX + x) % 8) & 1; }
  void setDark(int x, int y) { bits[(y * MAX + x) / 8] |= 1 << ((y * MAX + x) % 8); }
};
void drawQrStep(Band& b, int step, const std::string& title, const QrBits& q, const std::string& line1,
                const std::string& line2, const std::string& foot, bool warn = false);
// Step 1: join the box. After a failure, it is said in red.
void drawJoinStep(Band& b, const QrBits& q, const std::string& apName, const std::string& password,
                  WifiProblem problem);
void drawChooseStep(Band& b, WifiProblem problem);
const char* problemText(WifiProblem p);
