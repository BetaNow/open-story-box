#include "marquee.h"

int marqueeOffset(int textWidth, int viewWidth, uint32_t elapsedMs) {
  constexpr uint32_t HOLD_MS = 4000, PX_PER_S = 32;
  if (textWidth <= viewWidth) return 0;
  uint32_t cycle = HOLD_MS + (uint32_t)(textWidth + MARQUEE_GAP) * 1000 / PX_PER_S;
  uint32_t t = elapsedMs % cycle;
  if (t < HOLD_MS) return 0;
  return (int)((t - HOLD_MS) * PX_PER_S / 1000) & ~1;
}

void Marquee::start(int textWidth, int viewWidth, uint32_t nowMs) {
  textWidth_ = textWidth;
  viewWidth_ = viewWidth;
  offset_ = 0;
  lastMs_ = nowMs;
  elapsedMs_ = 0;
}

bool Marquee::tick(uint32_t nowMs, bool paused) {
  int32_t dt = (int32_t)(nowMs - lastMs_);
  if (dt > 0) {  // the loop's time may be slightly before that of start()
    if (!paused) elapsedMs_ += dt;
    lastMs_ = nowMs;
  }
  int o = marqueeOffset(textWidth_, viewWidth_, elapsedMs_);
  if (o == offset_) return false;
  offset_ = o;
  return true;
}
