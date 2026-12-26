#include "cover_scaler.h"

#include <algorithm>
#include <cstring>

namespace {
// 240 / 198 = 40 / 33: a pixel of the file counts 33 units, a scaled pixel covers 40.
constexpr int IN_UNITS = 33, OUT_UNITS = 40;
static_assert(CoverScaler::IN * IN_UNITS == CoverScaler::OUT * OUT_UNITS, "scaling ratio");
constexpr uint32_t AREA = OUT_UNITS * OUT_UNITS;
}  // namespace

void CoverScaler::begin() {
  left_ = OUT_UNITS;
  memset(r_, 0, sizeof(r_));
  memset(g_, 0, sizeof(g_));
  memset(b_, 0, sizeof(b_));
}

bool CoverScaler::feed(const uint16_t* in, uint16_t* out) {
  int now = std::min(IN_UNITS, left_), next = IN_UNITS - now;  // shares for this row and the next
  bool done = now == left_;
  int i = 0, have = IN_UNITS;  // pixel read, and what is left of it
  for (int j = 0; j < OUT; j++) {
    uint32_t r = 0, g = 0, b = 0;
    for (int need = OUT_UNITS; need > 0;) {
      int part = std::min(need, have);
      uint16_t c = (uint16_t)(in[i] << 8 | in[i] >> 8);
      r += (c >> 11) * part;
      g += (c >> 5 & 63) * part;
      b += (c & 31) * part;
      need -= part;
      have -= part;
      if (have == 0) {
        i++;
        have = IN_UNITS;
      }
    }
    r_[j] += r * now;
    g_[j] += g * now;
    b_[j] += b * now;
    if (!done) continue;
    out[j] = (uint16_t)((r_[j] + AREA / 2) / AREA << 11 | (g_[j] + AREA / 2) / AREA << 5 | (b_[j] + AREA / 2) / AREA);
    r_[j] = r * next;
    g_[j] = g * next;
    b_[j] = b * next;
  }
  left_ = done ? OUT_UNITS - next : left_ - now;
  return done;
}
