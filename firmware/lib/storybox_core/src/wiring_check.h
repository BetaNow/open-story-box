#pragma once
// Decisions of the wiring test (tools/wiring-test), without the hardware.
#include <cstdint>

// The Grove cable carries the middle button (G1) and the volume knob (G2), but the order of its two
// signal wires changes from one brand to another. Raw readings, 0..4095, both pins pulled up.
enum class GroveOrder { Unknown, Correct, Swapped };
GroveOrder groveOrder(int rawG1, int rawG2);
const char* groveAdvice(GroveOrder o);

enum class ButtonState { Waiting, Ok, Stuck };
class ButtonCheck {
 public:
  ButtonState update(bool pressed, uint32_t nowMs);

 private:
  static constexpr uint32_t PRESS_MS = 30, STUCK_MS = 3000;
  bool releasedSeen_ = false, ok_ = false, last_ = false;
  uint32_t since_ = 0;
};

// True once the knob has been turned to both ends.
class KnobCheck {
 public:
  bool update(int raw);

 private:
  bool low_ = false, high_ = false;
};
