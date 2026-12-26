#pragma once
// Scales a 240 × 240 cover down to 198 × 198, row by row, averaging the pixels covered:
// no full image in memory.
#include <cstdint>

class CoverScaler {
 public:
  static constexpr int IN = 240, OUT = 198;
  void begin();
  // Takes one row of the file (big-endian). True if a scaled row is written to `out`.
  bool feed(const uint16_t* in, uint16_t* out);

 private:
  int left_ = 0;  // what the current scaled row is still waiting for
  uint32_t r_[OUT], g_[OUT], b_[OUT];
};
