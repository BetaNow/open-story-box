#pragma once
// 2" screen (ST7789, 240 × 320): sends the drawings of scenes.h in bands, no full image in
// memory. Each small change redraws only its zone.
#include <marquee.h>
#include <scenes.h>

#include <cstdint>
#include <functional>
#include <string>

// Orientation: 0 = portrait, connector at the bottom; 2 = connector at the top, as in the shell.
constexpr uint8_t SCREEN_ROTATION = 2;

class Screen {
 public:
  struct Tile {
    std::string id, title;
    bool hasCover = false;
  };

  void begin();
  void on();   // backlight on
  void off();  // backlight off, screen asleep
  bool isOn() const { return on_; }

  // Called between two chunks of a long drawing (cover): call audio.loop() there.
  void setIdle(void (*fn)()) { idle_ = fn; }

  // A story's screen; `playing` picks the icon. Same story as before: only the card changes.
  void showStory(const Tile& t, int index, int count, int batteryPct, bool playing, float progress, bool wifiOpen);
  void updateProgress(float progress);                // redraws only the ball
  void updateStatus(int batteryPct, bool wifiOpen);   // redraws only the battery and the WiFi sign

  void updateTitle(uint32_t nowMs);                   // scrolls a title that is too long

  // Volume bar, over the cover (VolumeHud); pos = 0: erase it.
  void updateVolume(float pos, float size, float level);
  bool showsStory() const { return story_; }

  void forget();  // the next drawing covers the whole screen (after a change of colors)

  void showEmpty();
  void showTransfer();
  void showNoSd();

  // Opening WiFi: a ring during the long press, then the steps.
  void showHold(float progress);  // called in a loop, redraws only what changed
  void showConnecting(const std::string& ssid);
  void showJoinBox(const std::string& apName, const std::string& password, WifiProblem problem);
  void showChooseWifi(WifiProblem problem);
  void showOpenPage(const std::string& ip, const std::string& name, const std::string& ssid);

  uint32_t lastTileMs() const { return lastTileMs_; }  // duration of the last cover drawing

 private:
  using Scene = std::function<void(Band&)>;
  void render(const Rect& r, const Scene& scene);
  void push(const Band& b);
  void showScene(const Scene& scene);  // the whole screen, in place of a story
  void showMessage(const std::string& title, const std::string& body);
  void drawCover(const Tile& t);
  void keepUnderVolume(const Band& b);  // keeps the part of the cover that the volume bar will hide
  bool drawCoverFile(const Tile& t);  // false: file missing, truncated or unreadable

  bool on_ = false;
  void (*idle_)() = nullptr;
  bool story_ = false;     // the screen shows a story
  float hold_ = -1;        // filling of the ring shown (-1: no ring)
  std::string tileId_;     // story whose cover is shown
  bool tileCover_ = false;
  StoryView view_;         // what a story's screen shows
  Marquee marquee_;        // scrolling of its title
  Rect volumeBox_ = {0, 0, 0, 0};  // where the volume bar is drawn right now
  float volumePos_ = 0, volumeSize_ = 0, volumeLevel_ = 0;
  uint32_t lastTileMs_ = 0;
};
