#pragma once
// Volume bar on screen: when the knob is turned it slides in from outside on the left,
// small, then grows once in place; 1.6 s after the last movement it leaves.
// Spring motion: it can be restarted at any time, from where it is.
#include <cstdint>

class VolumeHud {
 public:
  static constexpr float THRESHOLD = 0.03f;    // below: knob noise
  static constexpr uint32_t SHOW_MS = 1600;

  // Knob position (VolumeMapper::knob), at every reading; negative: unplugged.
  void onKnob(float knob, uint32_t nowMs);
  // Advances the animation to nowMs. True if the bar must be redrawn (or erased).
  bool tick(uint32_t nowMs);
  void hide();  // right away, without animation: another screen takes its place

  bool visible() const { return pos_ > 0; }
  float pos() const { return pos_; }     // 0: outside, 1: in place
  float size() const { return size_; }   // scale, 0.6 to 1 (a bit more during the bounce)
  float level() const { return level_; }  // filling 0..1

 private:
  static constexpr float SMALL = 0.6f;
  bool active_ = false;       // a movement happened less than SHOW_MS ago
  uint32_t lastMoveMs_ = 0;
  uint32_t lastTickMs_ = 0;
  float ref_ = -1;            // position at the last movement counted
  float target_ = 0;          // target filling
  float pos_ = 0, posV_ = 0, size_ = SMALL, sizeV_ = 0, level_ = 0;
  float drawnPos_ = 0, drawnSize_ = 0, drawnLevel_ = 0;
};
