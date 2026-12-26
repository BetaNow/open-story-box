#include "wifi_gesture.h"

WifiGesture::Event WifiGesture::update(bool pressed, uint32_t nowMs) {
  if (pressed && !down_) {
    down_ = true;
    downMs_ = nowMs;
    holding_ = shortSeen_ && (uint32_t)(nowMs - shortMs_) <= GAP_MS;
    shortSeen_ = false;
    return None;
  }
  if (!pressed && ring_) {
    if (!lifted_) {
      lifted_ = true;
      liftMs_ = nowMs;
    }
    if ((uint32_t)(nowMs - liftMs_) < BREAK_MS) return None;
  }
  lifted_ = false;
  if (!pressed && down_) {
    down_ = false;
    shortSeen_ = (uint32_t)(nowMs - downMs_) < SHORT_MS;
    shortMs_ = nowMs;
    holding_ = false;
    bool cancelled = ring_;
    ring_ = false;
    return cancelled ? RingCancel : None;
  }
  if (!down_ || !holding_) return None;
  uint32_t held = nowMs - downMs_;
  if (held >= HOLD_MS) {
    holding_ = ring_ = false;  // nothing more until released
    return Open;
  }
  if (held >= RING_MS && !ring_) {
    ring_ = true;
    return RingStart;
  }
  return None;
}

float WifiGesture::progress(uint32_t nowMs) const {
  uint32_t held = nowMs - downMs_;
  if (held <= RING_MS) return 0;
  float p = (float)(held - RING_MS) / (HOLD_MS - RING_MS);
  return p > 1 ? 1 : p;
}
