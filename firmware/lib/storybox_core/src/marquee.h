#pragma once
// Title too long: still for 4 s, then it scrolls at 32 px/s until it is back at the start.
#include <cstdint>

constexpr int MARQUEE_GAP = 48;  // gap between the end of the title and its return

// Leftward offset in pixels, always even: regular 2 px steps do not shake.
int marqueeOffset(int textWidth, int viewWidth, uint32_t elapsedMs);

// Scrolling of a title on screen: says when to redraw it.
class Marquee {
 public:
  void start(int textWidth, int viewWidth, uint32_t nowMs);
  bool tick(uint32_t nowMs, bool paused);  // true: offset() has changed; while paused it keeps its place
  int offset() const { return offset_; }

 private:
  int textWidth_ = 0, viewWidth_ = 0, offset_ = 0;
  uint32_t lastMs_ = 0, elapsedMs_ = 0;
};
