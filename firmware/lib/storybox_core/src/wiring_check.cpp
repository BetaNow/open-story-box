#include "wiring_check.h"

#include "volume.h"

GroveOrder groveOrder(int rawG1, int rawG2) {
  // A released button reads about 3240 on the box; the knob covers the whole range.
  auto released = [](int raw) { return raw >= 2900; };
  auto middle = [](int raw) { return raw > 400 && raw < 2900; };
  if (released(rawG1) && middle(rawG2)) return GroveOrder::Correct;
  if (released(rawG2) && middle(rawG1)) return GroveOrder::Swapped;
  return GroveOrder::Unknown;
}

const char* groveAdvice(GroveOrder o) {
  switch (o) {
    case GroveOrder::Correct: return "OK";
    case GroveOrder::Swapped: return "Swap the two Grove signal wires";
    case GroveOrder::Unknown: break;
  }
  return "Turn the knob to the middle";
}

ButtonState ButtonCheck::update(bool pressed, uint32_t nowMs) {
  if (pressed != last_) {
    last_ = pressed;
    since_ = nowMs;
  }
  if (!pressed) releasedSeen_ = true;
  if (pressed && releasedSeen_ && nowMs - since_ >= PRESS_MS) ok_ = true;
  if (ok_) return ButtonState::Ok;
  return pressed && !releasedSeen_ && nowMs - since_ >= STUCK_MS ? ButtonState::Stuck : ButtonState::Waiting;
}

bool KnobCheck::update(int raw) {
  // a little before both ends: knobs are not all the same
  if (raw <= 300) low_ = true;
  if (raw >= 3000 && raw < VolumeMapper::RAW_IMPLAUSIBLE) high_ = true;
  return low_ && high_;
}
