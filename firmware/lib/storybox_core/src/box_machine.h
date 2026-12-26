#pragma once
// State machine of the box: receives events (buttons, end of story, uploads from the page,
// passing time) and returns the actions to run. No hardware here.
#include <cstdint>
#include <vector>

enum class Mode { Empty, Browse, Playing, Transfer, Wifi };  // Wifi: connection steps on screen
enum class Button { Left, Middle, Right };

struct Action {
  enum Kind { PlayAnnouncement, PlayStory, PauseStory, StopAudio, ResetPosition,
              ShowBrowse, ShowPlaying, ShowEmpty, ShowTransfer,
              ScreenOff, ScreenOn, SavePositions, DeepSleep,
              OpenWifi, CloseWifi, ShowWifi };
  Kind kind;
  int index = -1;
  bool fromStart = false;
};

// Daytime sleep: in list/pause with no press. Never during a story.
// Can be shortened for a test: -DSTORYBOX_SCREEN_OFF_MS=15000 -DSTORYBOX_SLEEP_MS=30000
#ifndef STORYBOX_SCREEN_OFF_MS
#define STORYBOX_SCREEN_OFF_MS (15UL * 60 * 1000)
#endif
#ifndef STORYBOX_SLEEP_MS
#define STORYBOX_SLEEP_MS (30UL * 60 * 1000)
#endif
constexpr uint32_t SCREEN_OFF_MS = STORYBOX_SCREEN_OFF_MS;
constexpr uint32_t SLEEP_MS      = STORYBOX_SLEEP_MS;
// WiFi closes by itself after the last request from the page (same duration: idleMs, web/lib/box.js). -DSTORYBOX_WIFI_OPEN_MS=30000
#ifndef STORYBOX_WIFI_OPEN_MS
#define STORYBOX_WIFI_OPEN_MS (25UL * 60 * 1000)
#endif
constexpr uint32_t WIFI_OPEN_MS = STORYBOX_WIFI_OPEN_MS;  // less than SLEEP_MS: WiFi closes before sleep
// While playing, a second ◀ less than 3 s after the previous one goes to the previous story.
constexpr uint32_t DOUBLE_LEFT_MS = 3000;

class BoxMachine {
 public:
  std::vector<Action> begin(int storyCount, int lastIndex, uint32_t nowMs);
  std::vector<Action> onButton(Button b, uint32_t nowMs);
  std::vector<Action> onStoryEnded(uint32_t nowMs);
  std::vector<Action> onTransferStart(uint32_t nowMs);
  std::vector<Action> onTransferEnd(int storyCount, uint32_t nowMs);
  // `index`: new place of the story shown before the transfer (-1: unknown).
  std::vector<Action> onTransferEnd(int storyCount, int index, uint32_t nowMs);
  // The story could not be read (unreadable file, memory): back to the list.
  std::vector<Action> onStoryFailed(uint32_t nowMs);
  // Someone is using the page: the box does not sleep and WiFi stays open.
  void onActivity(uint32_t nowMs) { lastActivityMs_ = wifiActivityMs_ = nowMs; }
  // Gesture on ●: opens WiFi (if it is not) and shows the steps. ● closes it.
  std::vector<Action> onWifiGesture(uint32_t nowMs);
  // Opens WiFi without changing the screen (at the restart that follows an update).
  std::vector<Action> openWifiQuietly(uint32_t nowMs);
  std::vector<Action> onTick(uint32_t nowMs);

  Mode mode() const { return mode_; }
  int current() const { return index_; }
  bool screenOn() const { return screenOn_; }
  bool wifiOpen() const { return wifiOpen_; }

 private:
  void showList(std::vector<Action>& out);  // List or Empty, depending on the number of stories

  Mode mode_ = Mode::Empty;
  int count_ = 0;
  int index_ = 0;
  bool screenOn_ = true;
  bool asleep_ = false;
  uint32_t lastActivityMs_ = 0;
  bool wifiOpen_ = false;
  uint32_t wifiActivityMs_ = 0;
  bool leftArmed_ = false;  // a ◀ happened during this playback
  uint32_t lastLeftMs_ = 0;
};
