#include "volume.h"

void VolumeMapper::setMaxPct(uint8_t maxPct) {
  if (maxPct > 100) maxPct = 100;
  cap_ = (float)(maxPct * 255 / 100);
}

uint8_t VolumeMapper::update(int raw) {
  float target;
  if (raw >= RAW_IMPLAUSIBLE) {
    implausibleRun_++;
  } else {
    implausibleRun_ = 0;
    plausibleSeen_ = true;
  }
  bool unplugged = raw >= RAW_IMPLAUSIBLE && (!plausibleSeen_ || implausibleRun_ >= IMPLAUSIBLE_RUN);
  if (unplugged) {
    target = UNPLUGGED_FRACTION * cap_;
    knob_ = -1;
  } else if (raw >= RAW_IMPLAUSIBLE) {
    target = smooth_;  // single spike: keep the current volume
  } else {
    float f = (float)(raw - RAW_MIN) / (float)(RAW_MAX - RAW_MIN);
    if (f < 0) f = 0;
    if (f > 1) f = 1;
    if (reversed_) f = 1 - f;
    target = f * cap_;
    knob_ = knob_ < 0 ? f : knob_ + ALPHA * (f - knob_);
  }
  if (!started_) {
    smooth_ = target < UNPLUGGED_FRACTION * cap_ ? target : UNPLUGGED_FRACTION * cap_;
    started_ = true;
  }
  smooth_ += ALPHA * (target - smooth_);
  int out = (int)(smooth_ + 0.5f);
  if (out < 0) out = 0;
  if (out > 255) out = 255;
  return (uint8_t)out;
}
