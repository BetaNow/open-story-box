#include "volume_hud.h"

#include <algorithm>
#include <cmath>

namespace {
// Damped spring: angular frequency w (rad/s), damping z (1: no bounce).
void spring(float& p, float& v, float to, float w, float z, float dt) {
  v += ((to - p) * w * w - 2 * z * w * v) * dt;
  p += v * dt;
}
}  // namespace

void VolumeHud::onKnob(float knob, uint32_t nowMs) {
  if (knob < 0) {
    ref_ = -1;
    return;
  }
  if (ref_ < 0) {  // first reading: a reference, not a movement
    ref_ = knob;
    return;
  }
  if (std::fabs(knob - ref_) >= THRESHOLD) {
    ref_ = knob;
    active_ = true;
    lastMoveMs_ = nowMs;
    if (pos_ <= 0) level_ = knob;
  }
  if (active_) target_ = knob;  // also follows very small movements, down to 0 and up to full
}

bool VolumeHud::tick(uint32_t nowMs) {
  uint32_t ms = std::min<uint32_t>(nowMs - lastTickMs_, 64);
  lastTickMs_ = nowMs;
  if (active_ && (uint32_t)(nowMs - lastMoveMs_) >= SHOW_MS) active_ = false;
  if (!active_ && pos_ <= 0) return false;

  int steps = std::max<int>(1, ms / 4);
  float dt = ms / 1000.f / steps;
  for (int i = 0; i < steps; i++) {
    bool grown = active_ && pos_ > 0.72f;  // almost in place: it grows
    spring(pos_, posV_, active_ ? 1 : 0, active_ ? 15 : 13, 1, dt);
    spring(size_, sizeV_, grown ? 1 : SMALL, active_ ? 17 : 14, active_ ? 0.55f : 1, dt);
    level_ += (target_ - level_) * std::min(1.f, dt * 22);
  }
  if (!active_ && pos_ < 0.01f) {
    hide();
    return true;  // last frame: erase it
  }
  pos_ = std::min(1.f, std::max(0.f, pos_));
  // Less than half a pixel of change: nothing to redraw.
  if (std::fabs(pos_ - drawnPos_) * 72 < 0.5f && std::fabs(size_ - drawnSize_) * 68 < 0.5f &&
      std::fabs(level_ - drawnLevel_) * 136 < 0.5f)
    return false;
  drawnPos_ = pos_;
  drawnSize_ = size_;
  drawnLevel_ = level_;
  return true;
}

void VolumeHud::hide() {
  active_ = false;
  pos_ = posV_ = sizeV_ = 0;
  size_ = SMALL;
  drawnPos_ = 0;
}
