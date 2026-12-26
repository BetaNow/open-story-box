#pragma once
// Gesture that opens WiFi, on ●: one short press, then a press held for 5 seconds.
#include <cstdint>

class WifiGesture {
 public:
  static constexpr uint32_t SHORT_MS = 600;     // a short press lasts less than this
  static constexpr uint32_t GAP_MS = 2000;      // and the long press starts at most this long after
  static constexpr uint32_t RING_MS = 1000;     // the ring appears
  static constexpr uint32_t HOLD_MS = 5000;     // WiFi opens
  static constexpr uint32_t BREAK_MS = 150;     // contact lost for less than this during the ring: forgiven

  enum Event { None, RingStart, RingCancel, Open };  // each returned only once

  // `pressed`: debounced state of ● (Debouncer::pressed), at every pass.
  Event update(bool pressed, uint32_t nowMs);
  float progress(uint32_t nowMs) const;  // filling of the ring, 0..1

 private:
  bool down_ = false;
  uint32_t downMs_ = 0;
  bool shortSeen_ = false;  // a short press has just happened
  uint32_t shortMs_ = 0;    // when it was released
  bool holding_ = false;    // this press follows a short one: it can open WiFi
  bool ring_ = false;
  bool lifted_ = false;     // ring shown, contact lost since liftMs_
  uint32_t liftMs_ = 0;
};
