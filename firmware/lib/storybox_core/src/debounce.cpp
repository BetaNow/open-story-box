#include "debounce.h"

bool Debouncer::update(bool rawPressed, uint32_t nowMs) {
  if (rawPressed != lastRaw_) {
    lastRaw_ = rawPressed;
    changedAt_ = nowMs;
  }
  if ((uint32_t)(nowMs - changedAt_) >= stableMs_ && rawPressed != pressed_) {
    pressed_ = rawPressed;
    if (!rawPressed) {
      if (fired_ && (uint32_t)(nowMs - lastFireMs_) >= LONG_MS) lastFireMs_ = nowMs;
      return false;
    }
    if (lockoutMs_ && fired_ && (uint32_t)(nowMs - lastFireMs_) < lockoutMs_) return false;
    fired_ = true;
    lastFireMs_ = nowMs;
    return true;
  }
  return false;
}
