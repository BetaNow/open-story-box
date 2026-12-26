#pragma once
// Button debounce: a press is confirmed once it has been stable for 30 ms.
#include <cstdint>

class Debouncer {
 public:
  static constexpr uint32_t STABLE_MS = 30;
  static constexpr uint32_t LONG_MS = 2000;

  // lockoutMs > 0: a new press less than lockoutMs after the previous one is ignored
  // (● button: a press sometimes gave a false second press 200 to 250 ms later). After a press
  // longer than LONG_MS (WiFi gesture), the lockout restarts from the release.
  explicit Debouncer(uint32_t lockoutMs = 0, uint32_t stableMs = STABLE_MS) : lockoutMs_(lockoutMs), stableMs_(stableMs) {}

  // true only once, when the press is confirmed.
  bool update(bool rawPressed, uint32_t nowMs);
  bool pressed() const { return pressed_; }

 private:
  bool lastRaw_ = false;
  bool pressed_ = false;
  uint32_t changedAt_ = 0;
  uint32_t lockoutMs_, stableMs_;
  bool fired_ = false;
  uint32_t lastFireMs_ = 0;
};
