#include "theme.h"

namespace {

constexpr Rgb CARD = {0xED, 0xE7, 0xD8}, BLACK = {0, 0, 0};

constexpr Rgb mixRgb(Rgb a, Rgb b, int pct) {  // pct % of b
  return {a.r + (b.r - a.r) * pct / 100, a.g + (b.g - a.g) * pct / 100, a.b + (b.b - a.b) * pct / 100};
}

// A very light shell needs darker ink and bar; a very dark one needs lighter empty parts.
constexpr Theme makeTheme(Rgb plastic, Rgb hudInk) {
  int brightness = plastic.r * 299 + plastic.g * 587 + plastic.b * 114;  // 0 to 255000
  bool light = brightness > 135000, dark = brightness < 65000;
  Rgb ink = mixRgb(plastic, BLACK, light ? 72 : 68);
  Rgb fill = light ? mixRgb(plastic, BLACK, 35) : plastic;
  return {rgb565(plastic),
          rgb565(dark ? mixRgb(plastic, CARD, 25) : mixRgb(plastic, BLACK, 35)),
          rgb565(CARD),
          rgb565(ink),
          rgb565(mixRgb(ink, CARD, 25)),
          rgb565(fill),
          rgb565(mixRgb(CARD, fill, 30)),
          rgb565(hudInk)};
}

// To change the color of a model: its first value here, nothing else. The rugby green was chosen
// on a real box, next to the shell: the screen shows colors lighter than a computer does.
constexpr Theme THEMES[] = {
    makeTheme({0x2C, 0x2F, 0x34}, {32, 34, 38}),  // classic
    makeTheme({0x00, 0x3F, 0x02}, {26, 42, 32}),  // rugby
    makeTheme({0x16, 0x4A, 0x10}, {26, 42, 32}),  // football
    makeTheme({0x12, 0x1A, 0x42}, {20, 26, 52}),  // space
};

}  // namespace

const Theme& themeFor(Model m) { return THEMES[(int)m]; }
