// Open Story Box.
// Assembly: the decision logic is in lib/storybox_core (BoxMachine, Positions, ...),
// this file connects hardware events to the machine and runs its actions.
#include <Arduino.h>
#include <M5Unified.h>
#include <audio_math.h>
#include <box_machine.h>
#include <debounce.h>
#include <positions.h>
#include <settings.h>
#include <volume.h>
#include <volume_hud.h>
#include <wifi_gesture.h>

#include "api.h"
#include "audio_engine.h"
#include "board.h"
#include "inputs.h"
#include "net.h"
#include "pins.h"
#include "power.h"
#include "screen.h"
#include "storage.h"

namespace {

AudioEngine audio;
Screen screen;
BoxMachine machine;
Positions positions;
Settings settings;
VolumeMapper volume(60, POT_REVERSED);
VolumeHud volumeHud;
constexpr uint32_t VOLUME_FRAME_MS = 40;  // 25 frames per second at most: sound comes first
Debouncer dLeft, dRight;
Debouncer dMiddle(500);  // ● : false second press measured 200-250 ms after the real one
bool buttonsArmed = false;  // buttons ignored until they have been released after startup

std::vector<std::string> order;
std::vector<StoryInfo> infos;
bool sdReady = false;
int playingIndex = -1;  // story being played (-1: none)
bool storyFailedPending = false;  // a story could not start
int battery = -1;

AppHooks hooks;
bool apiStarted = false;

WifiGesture wifiGesture;
Debouncer dGesture(0, 20);  // ● for the WiFi gesture: confirmed before dMiddle, whose action can cause a wait
WifiGesture::Event gestureEvent = WifiGesture::None;  // not handled by the loop yet
bool wifiRing = false;          // long-press ring shown
NetStep shownStep = NetStep::Off;  // WiFi step already reflected on screen
WifiProblem shownProblem = WifiProblem::None;
bool wifiClosePending = false;  // turn off after redrawing the screen: closing can take 1 s

// Feed the sound without waiting: only if there is room in the speaker queue. Otherwise, during
// a story, audio.loop() waits 46 ms for that room at every band drawn: the buttons would
// hardly be read while the title scrolls.
void audioIdleNoWait() {
  if (M5.Speaker.isPlaying(0) < 2) audio.loop();
}

// ● is also followed while drawing: a short press starts the story, and its cover was being drawn
// while the finger lifted. The events are handled by the loop.
void followGesture() {
  if (!buttonsArmed) return;
  uint32_t now = millis();
  dGesture.update(readMiddle(), now);
  WifiGesture::Event e = wifiGesture.update(dGesture.pressed(), now);
  if (e != WifiGesture::None) gestureEvent = e;
}

void whileDrawing() {
  audioIdleNoWait();
  followGesture();
}

void loadStories() {
  order = loadOrder();
  infos.clear();
  for (const auto& id : order) infos.push_back(loadInfo(id));
}

Screen::Tile tileFor(int i) {
  Screen::Tile t;
  t.id = infos[i].id;
  t.title = infos[i].title;
  t.hasCover = infos[i].hasCover;
  return t;
}

float progressOf(int i) {
  if (i < 0 || i >= (int)infos.size() || infos[i].audioBytes == 0) return 0;
  uint32_t pos = (i == playingIndex && audio.isPlayingStory()) ? audio.position() : positions.get(order[i]);
  return storyProgress(pos, infos[i].audioStart, infos[i].audioBytes);
}

void showStory(int i, bool playing) {
  screen.showStory(tileFor(i), i, (int)order.size(), battery, playing, progressOf(i), machine.wifiOpen());
}

// The current WiFi step.
void showWifiStep() {
  shownStep = netStep();
  shownProblem = netProblem();
  switch (netStep()) {
    case NetStep::Off:
    case NetStep::Connecting: screen.showConnecting(netSsid()); break;
    case NetStep::JoinBox: screen.showJoinBox(NET_AP_NAME, netPassword(), netProblem()); break;
    case NetStep::ChooseWifi: screen.showChooseWifi(netProblem()); break;
    case NetStep::Ready: screen.showOpenPage(netIp(), NET_PAGE_NAME, netSsid()); break;
  }
}

void savePositions(uint32_t now) {
  if (!sdReady) return;
  uint32_t t0 = millis();
  if (writeTextAtomic(POSITIONS_PATH, positions.toJson())) positions.markSaved(now);
  uint32_t dt = millis() - t0;
  if (dt > 40) Serial.printf("[SD] saving positions was slow: %lu ms\n", (unsigned long)dt);
}

bool valid(int i) { return i >= 0 && i < (int)order.size(); }

void execute(const std::vector<Action>& actions, uint32_t now) {
  for (const Action& a : actions) {
    int i = a.index;
    switch (a.kind) {
      case Action::PlayAnnouncement:
        if (valid(i)) audio.playAnnouncement(order[i]);
        break;
      case Action::PlayStory:
        if (!valid(i)) break;
        if (a.fromStart) positions.reset(order[i], now);
        playingIndex = i;
        positions.setCurrentId(order[i], now);
        if (!audio.playStory(order[i], a.fromStart ? 0 : positions.get(order[i]))) {
          Serial.printf("[SOUND] cannot play %s\n", order[i].c_str());
          storyFailedPending = true;  // back to the list after this batch of actions
        }
        break;
      case Action::PauseStory:
        if (valid(i) && playingIndex == i) {
          audio.pause();
          positions.set(order[i], audio.position(), now);
        }
        playingIndex = -1;
        break;
      case Action::StopAudio:
        audio.stop();
        playingIndex = -1;
        break;
      case Action::ResetPosition:
        if (valid(i)) positions.reset(order[i], now);
        break;
      case Action::ShowBrowse:
        if (valid(i)) {
          positions.setCurrentId(order[i], now);
          showStory(i, false);
        }
        break;
      case Action::ShowPlaying:
        if (valid(i)) showStory(i, true);
        break;
      case Action::ShowEmpty:
        if (sdReady) screen.showEmpty();
        else screen.showNoSd();
        break;
      case Action::OpenWifi:
        wifiClosePending = false;
        netOpen();
        break;
      case Action::CloseWifi:
        wifiClosePending = true;
        break;
      case Action::ShowWifi:
        showWifiStep();
        break;
      case Action::ShowTransfer:
        screen.showTransfer();
        break;
      case Action::ScreenOff:
        screen.off();
        break;
      case Action::ScreenOn:
        screen.on();
        break;
      case Action::SavePositions:
        savePositions(now);
        break;
      case Action::DeepSleep:
        Serial.println("[SLEEP] the box turns off (● to turn it back on)");
        audio.stop();
        savePositions(now);
        screen.off();
        deepSleep();
    }
  }
  if (!actions.empty()) {
    static const char* modes[] = {"Empty", "List", "Playing", "Transfer", "WiFi"};
    Serial.printf("[STATE] %s, story %d/%d (%s), screen %s\n", modes[(int)machine.mode()], machine.current() + 1,
                  (int)order.size(), valid(machine.current()) ? order[machine.current()].c_str() : "-",
                  machine.screenOn() ? "on" : "off");
  }
}

// Redraws the screen of the current state (after the long-press ring, for example).
void refreshScreen() {
  int i = machine.current();
  switch (machine.mode()) {
    case Mode::Empty: sdReady ? screen.showEmpty() : screen.showNoSd(); break;
    case Mode::Browse: if (valid(i)) showStory(i, false); break;
    case Mode::Playing: if (valid(i)) showStory(i, true); break;
    case Mode::Transfer: screen.showTransfer(); break;
    case Mode::Wifi: showWifiStep(); break;
  }
}

// Gesture on ●: ring from one second, opening at five.
void updateWifiGesture(uint32_t now) {
  followGesture();
  WifiGesture::Event event = gestureEvent;
  gestureEvent = WifiGesture::None;
  switch (event) {
    case WifiGesture::RingStart:
      wifiRing = machine.mode() != Mode::Transfer;
      break;
    case WifiGesture::RingCancel:
      if (wifiRing) {
        wifiRing = false;
        refreshScreen();
      }
      break;
    case WifiGesture::Open: {
      wifiRing = false;
      std::vector<Action> actions = machine.onWifiGesture(now);
      if (actions.empty()) refreshScreen();  // an upload started during the press
      execute(actions, now);
      return;
    }
    case WifiGesture::None:
      break;
  }
  static uint32_t lastFrame = 0;
  if (wifiRing && machine.mode() != Mode::Transfer && now - lastFrame >= 60) {
    lastFrame = now;
    screen.showHold(wifiGesture.progress(millis()));
  }
}

void applySettings() {
  volume.setMaxPct(settings.volumeMaxPct);
  volume.setReversed(POT_REVERSED != settings.volumeReversed);
  setSceneModel(settings.model);
  Serial.printf("[SETTINGS] max volume %u%%, knob %s, model %s\n", settings.volumeMaxPct,
                settings.volumeReversed ? "reversed" : "normal", modelId(settings.model));
}

void setupHooks() {
  hooks.transferStart = [] {
    netAwake();
    execute(machine.onTransferStart(millis()), millis());
  };
  hooks.transferEnd = [](int) {
    // The box stays on the same story, even if others were deleted or moved from the page.
    std::string shownId = valid(machine.current()) ? order[machine.current()] : std::string();
    loadStories();
    int index = -1;
    for (int i = 0; i < (int)order.size(); i++)
      if (order[i] == shownId) index = i;
    execute(machine.onTransferEnd((int)order.size(), index, millis()), millis());
  };
  hooks.activity = [] {
    machine.onActivity(millis());
    netAwake();
  };
  // During a long transfer: feed the sound only if there is room (otherwise it would wait).
  hooks.idle = audioIdleNoWait;
  hooks.settingsChanged = [](const Settings& s) {
    bool newModel = s.model != settings.model;
    settings = s;
    applySettings();
    if (!newModel) return;
    screen.forget();
    if (!wifiRing) refreshScreen();  // otherwise the ring redraws itself
  };
  hooks.stories = [] { return infos; };
  hooks.forgetPosition = [](const std::string& id) {
    positions.forget(id, millis());
    savePositions(millis());
  };
  hooks.battery = [] { return battery; };
}

// SD card ready: clean up, read the order, positions and settings, then the list.
void startWithCard(uint32_t now) {
  screen.on();  // the box may have dimmed while waiting for the card
  cleanupTemp();
  loadStories();
  std::string json;
  positions.fromJson(readText(POSITIONS_PATH, json) ? json : std::string());
  positions.markSaved(now);
  settings = readText(SETTINGS_PATH, json) ? settingsFromJson(json) : Settings();
  applySettings();
  int start = positions.current();  // old files: the place
  for (int i = 0; i < (int)order.size(); i++)
    if (order[i] == positions.currentId()) start = i;  // the story itself, wherever it is
  Serial.printf("[BOOT] %u stories, last shown %d\n", (unsigned)order.size(), start + 1);
  execute(machine.begin((int)order.size(), start, now), now);
}

}  // namespace

void setup() {
  boardBegin();
  inputsBegin();
  screen.begin();
  screen.setIdle(whileDrawing);
  storageSetIdle(audioIdleNoWait);
  audio.begin();
  battery = batteryPercent();
  Serial.printf("\n=== Open Story Box %s ===\n[BOOT] %s\n", FW_VERSION, bootReason());
  sdReady = storageBegin();
  if (sdReady) startWithCard(millis());
  else screen.showNoSd();  // no restart loop: the card is tried again every 5 s
  setupHooks();
  netBegin([] {
    if (machine.mode() == Mode::Wifi && !wifiRing) screen.showConnecting("");
  });  // WiFi off: the gesture on ● opens it
  if (netTakeOpenRequest()) execute(machine.openWifiQuietly(millis()), millis());
}

void loop() {
  uint32_t now = millis();
  static uint32_t lastLoop = now, longestLoop = 0;  // a turn that is too long = lost presses
  longestLoop = std::max(longestLoop, now - lastLoop);
  lastLoop = now;
  audio.loop();

  InputSample in = readInputs();
  audio.setVolume(volume.update(in.potRaw));
  volumeHud.onKnob(volume.knob(), now);
  if (!screen.isOn() || !screen.showsStory()) {
    if (volumeHud.visible()) screen.updateVolume(0, 0, 0);  // screen off with the bar out: erase it
    volumeHud.hide();  // turning the volume does not wake the screen
  } else {
    static uint32_t lastFrame = 0;
    if (now - lastFrame >= VOLUME_FRAME_MS) {
      lastFrame = now;
      if (volumeHud.tick(now)) screen.updateVolume(volumeHud.pos(), volumeHud.size(), volumeHud.level());
    }
  }

  // WiFi and the parents' page also work without an SD card (the page then shows a banner).
  netLoop();
  if (netReady() && !apiStarted) {
    apiStarted = true;
    apiBegin(hooks);
  }
  if (apiStarted) apiLoop();
  if (wifiClosePending) {
    wifiClosePending = false;
    if (apiStarted) apiStop();
    apiStarted = false;
    netClose();
  }
  if (netStep() != shownStep || netProblem() != shownProblem) {
    shownStep = netStep();
    shownProblem = netProblem();
    if (machine.wifiOpen()) machine.onActivity(now);  // someone is making progress: the delay starts again
    if (machine.mode() == Mode::Wifi && !wifiRing) showWifiStep();
  }

  if (Serial.available()) {
    int c = Serial.read();
    if (c == 'w') netForgetWifi();  // test bench: forget the saved WiFi
    if (c == 'o') execute(machine.onWifiGesture(now), now);  // same as the gesture on ●
    if (c == 'v') {
      Serial.printf("[SOUND] sound gaps %lu, playing %s, longest turn %lu ms\n", (unsigned long)audio.underruns(),
                    audio.isPlayingStory() ? "yes" : "no", (unsigned long)longestLoop);
      longestLoop = 0;
    }
    // Automated tests from a computer: simulated presses on ◀ ● ▶.
    if (sdReady && (c == 'l' || c == 'm' || c == 'r')) {
      Serial.printf("[BUTTON %lu] %s (serial)\n", (unsigned long)now, c == 'l' ? "left" : c == 'm' ? "middle" : "right");
      execute(machine.onButton(c == 'l' ? Button::Left : c == 'm' ? Button::Middle : Button::Right, now), now);
    }
  }

  static uint32_t lastBattery = 0;
  if (now - lastBattery >= 30000) {
    lastBattery = now;
    battery = batteryPercent();
    // Sign of life for the serial monitor (which often misses the startup messages).
    Serial.printf("[ALIVE] %lu s since startup (%s), battery %d%%, free memory %u, sound gaps %lu, WiFi: %s\n",
                  (unsigned long)(now / 1000), bootReason(), battery, (unsigned)ESP.getFreeHeap(),
                  (unsigned long)audio.underruns(), netStatus().c_str());
  }

  if (screen.isOn()) screen.updateStatus(battery, machine.wifiOpen());
  screen.updateTitle(now);

  if (!sdReady) {  // the rest works too: the WiFi gesture allows an update without a card
    static uint32_t lastTry = 0;
    if (now - lastTry >= 5000) {
      lastTry = now;
      sdReady = storageBegin();
      if (sdReady) startWithCard(now);
    }
  }

  if (!buttonsArmed) {
    buttonsArmed = !in.left && !in.middle && !in.right;
  } else {
    followGesture();  // before the button actions
    if (dLeft.update(in.left, now)) {
      Serial.printf("[BUTTON %lu] left\n", (unsigned long)now);
      execute(machine.onButton(Button::Left, now), now);
    }
    if (dMiddle.update(in.middle, now)) {
      Serial.printf("[BUTTON %lu] middle\n", (unsigned long)now);
      execute(machine.onButton(Button::Middle, now), now);
    }
    if (dRight.update(in.right, now)) {
      Serial.printf("[BUTTON %lu] right\n", (unsigned long)now);
      execute(machine.onButton(Button::Right, now), now);
    }
    updateWifiGesture(now);
  }

  if (storyFailedPending || audio.storyFailed()) {
    storyFailedPending = false;
    if (valid(playingIndex)) positions.set(order[playingIndex], audio.position(), now);  // keep the place
    playingIndex = -1;
    execute(machine.onStoryFailed(now), now);
  }

  if (audio.storyFinished()) {
    Serial.printf("[SOUND %lu] end of story %d\n", (unsigned long)now, playingIndex + 1);
    if (valid(playingIndex)) positions.reset(order[playingIndex], now);
    playingIndex = -1;
    execute(machine.onStoryEnded(now), now);
  }

  static uint32_t lastSecond = 0;
  if (now - lastSecond >= 1000) {
    lastSecond = now;
    if (valid(playingIndex) && audio.isPlayingStory()) {
      positions.set(order[playingIndex], audio.position(), now);
      if (screen.isOn()) screen.updateProgress(progressOf(playingIndex));
    }
    if (positions.shouldSave(now)) savePositions(now);
    execute(machine.onTick(now), now);
  }

}
