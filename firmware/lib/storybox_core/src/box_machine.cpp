#include "box_machine.h"

namespace {
Action act(Action::Kind k, int index = -1, bool fromStart = false) {
  Action a{k};
  a.index = index;
  a.fromStart = fromStart;
  return a;
}
}  // namespace

// A request from the page is recorded during the turn of the loop, so slightly after the time `nowMs`
// taken at the start of the turn: that means "just now", not 49 days ago.
static uint32_t elapsed(uint32_t nowMs, uint32_t sinceMs) {
  int32_t d = (int32_t)(nowMs - sinceMs);
  return d > 0 ? (uint32_t)d : 0;
}

void BoxMachine::showList(std::vector<Action>& out) {
  if (count_ <= 0) {
    mode_ = Mode::Empty;
    index_ = 0;
    out.push_back(act(Action::ShowEmpty));
  } else {
    mode_ = Mode::Browse;
    if (index_ < 0) index_ = 0;
    if (index_ > count_ - 1) index_ = count_ - 1;
    out.push_back(act(Action::ShowBrowse, index_));
  }
}

std::vector<Action> BoxMachine::begin(int storyCount, int lastIndex, uint32_t nowMs) {
  std::vector<Action> out;
  count_ = storyCount < 0 ? 0 : storyCount;
  index_ = lastIndex;
  screenOn_ = true;
  asleep_ = false;
  lastActivityMs_ = nowMs;
  showList(out);
  return out;
}

std::vector<Action> BoxMachine::onButton(Button b, uint32_t nowMs) {
  std::vector<Action> out;
  if (mode_ == Mode::Transfer || asleep_) return out;  // uploading: buttons ignored
  lastActivityMs_ = nowMs;
  if (!screenOn_) {
    // A press turns the screen on AND does its action: a young child would not understand
    // a "lost" press.
    screenOn_ = true;
    out.push_back(act(Action::ScreenOn));
  }
  switch (mode_) {
    case Mode::Empty:
    case Mode::Transfer:
      break;
    case Mode::Wifi:
      if (b == Button::Middle) {
        wifiOpen_ = false;
        out.push_back(act(Action::CloseWifi));
        showList(out);
      }
      break;
    case Mode::Browse:
      // The arrows wrap around in both directions.
      if ((b == Button::Left || b == Button::Right) && count_ > 1) {
        index_ = (index_ + (b == Button::Right ? 1 : count_ - 1)) % count_;
        out.push_back(act(Action::ShowBrowse, index_));
        out.push_back(act(Action::PlayAnnouncement, index_));
      } else if (b == Button::Middle) {
        mode_ = Mode::Playing;
        leftArmed_ = false;
        out.push_back(act(Action::PlayStory, index_));  // resumes where it was
        out.push_back(act(Action::ShowPlaying, index_));
      }
      break;
    case Mode::Playing:
      if (b == Button::Left) {
        // ◀ restarts; a quick second ◀ goes to the previous story, from its beginning.
        bool twice = leftArmed_ && (uint32_t)(nowMs - lastLeftMs_) < DOUBLE_LEFT_MS;
        leftArmed_ = true;
        lastLeftMs_ = nowMs;
        if (twice && count_ > 1) {
          index_ = (index_ + count_ - 1) % count_;
          out.push_back(act(Action::PlayStory, index_, true));
          out.push_back(act(Action::ShowPlaying, index_));
        } else {
          out.push_back(act(Action::PlayStory, index_, true));
        }
      } else if (b == Button::Middle) {
        mode_ = Mode::Browse;
        out.push_back(act(Action::PauseStory, index_));
        out.push_back(act(Action::SavePositions));
        out.push_back(act(Action::ShowBrowse, index_));
      } else if (b == Button::Right && count_ > 1) {
        // Changing story while listening: it starts from the beginning.
        index_ = (index_ + 1) % count_;
        leftArmed_ = false;
        out.push_back(act(Action::PlayStory, index_, true));
        out.push_back(act(Action::ShowPlaying, index_));
      }
      break;
  }
  return out;
}

std::vector<Action> BoxMachine::onWifiGesture(uint32_t nowMs) {
  std::vector<Action> out;
  if (mode_ == Mode::Transfer || asleep_) return out;
  if (!screenOn_) {
    screenOn_ = true;
    out.push_back(act(Action::ScreenOn));
  }
  if (mode_ == Mode::Playing) {
    out.push_back(act(Action::PauseStory, index_));
    out.push_back(act(Action::SavePositions));
  }
  if (!wifiOpen_) out.push_back(act(Action::OpenWifi));
  wifiOpen_ = true;
  onActivity(nowMs);
  mode_ = Mode::Wifi;
  out.push_back(act(Action::ShowWifi));
  return out;
}

std::vector<Action> BoxMachine::openWifiQuietly(uint32_t nowMs) {
  std::vector<Action> out;
  if (wifiOpen_) return out;
  wifiOpen_ = true;
  onActivity(nowMs);
  out.push_back(act(Action::OpenWifi));
  return out;
}

std::vector<Action> BoxMachine::onStoryEnded(uint32_t nowMs) {
  std::vector<Action> out;
  if (mode_ != Mode::Playing) return out;
  lastActivityMs_ = nowMs;
  out.push_back(act(Action::ResetPosition, index_));
  if (index_ < count_ - 1) {
    index_++;
    leftArmed_ = false;
    out.push_back(act(Action::PlayStory, index_, true));
    out.push_back(act(Action::ShowPlaying, index_));
  } else {
    // End of the last story: back to the list on the first one, without announcement.
    mode_ = Mode::Browse;
    index_ = 0;
    out.push_back(act(Action::StopAudio));
    out.push_back(act(Action::ShowBrowse, index_));
  }
  return out;
}

std::vector<Action> BoxMachine::onTransferStart(uint32_t nowMs) {
  std::vector<Action> out;
  if (mode_ == Mode::Transfer) return out;
  lastActivityMs_ = nowMs;
  asleep_ = false;
  if (!screenOn_) {
    screenOn_ = true;
    out.push_back(act(Action::ScreenOn));
  }
  if (mode_ == Mode::Playing) {
    out.push_back(act(Action::PauseStory, index_));
    out.push_back(act(Action::SavePositions));
  }
  mode_ = Mode::Transfer;
  out.push_back(act(Action::ShowTransfer));
  return out;
}

std::vector<Action> BoxMachine::onTransferEnd(int storyCount, uint32_t nowMs) {
  return onTransferEnd(storyCount, -1, nowMs);
}

std::vector<Action> BoxMachine::onTransferEnd(int storyCount, int index, uint32_t nowMs) {
  std::vector<Action> out;
  if (mode_ != Mode::Transfer) return out;
  onActivity(nowMs);
  count_ = storyCount < 0 ? 0 : storyCount;
  if (index >= 0) index_ = index;  // the same story, at its new place
  showList(out);
  return out;
}

std::vector<Action> BoxMachine::onStoryFailed(uint32_t nowMs) {
  std::vector<Action> out;
  if (mode_ != Mode::Playing) return out;
  lastActivityMs_ = nowMs;
  mode_ = Mode::Browse;
  out.push_back(act(Action::StopAudio));
  out.push_back(act(Action::ShowBrowse, index_));
  return out;
}

std::vector<Action> BoxMachine::onTick(uint32_t nowMs) {
  std::vector<Action> out;
  if (wifiOpen_ && mode_ != Mode::Transfer && elapsed(nowMs, wifiActivityMs_) >= WIFI_OPEN_MS) {
    wifiOpen_ = false;
    out.push_back(act(Action::CloseWifi));
    if (mode_ == Mode::Wifi) showList(out);
  }
  if (asleep_ || (mode_ != Mode::Browse && mode_ != Mode::Empty)) return out;
  uint32_t idle = elapsed(nowMs, lastActivityMs_);
  if (idle >= SLEEP_MS) {
    asleep_ = true;
    out.push_back(act(Action::SavePositions));
    out.push_back(act(Action::DeepSleep));
  } else if (idle >= SCREEN_OFF_MS && screenOn_) {
    screenOn_ = false;
    out.push_back(act(Action::ScreenOff));
  }
  return out;
}
