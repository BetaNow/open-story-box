#pragma once
// All the colors of the 2" screen. To change the green or the white: PLASTIC and CARD, nothing else.
#include <cstdint>

struct Rgb { int r, g, b; };

constexpr Rgb PLASTIC = {0x00, 0x3F, 0x02};  // chosen on the real box, next to the shell
constexpr Rgb CARD = {0xED, 0xE7, 0xD8};     // off-white of the cards

constexpr Rgb mixRgb(Rgb a, Rgb b, int pct) {  // pct % of b
  return {a.r + (b.r - a.r) * pct / 100, a.g + (b.g - a.g) * pct / 100, a.b + (b.b - a.b) * pct / 100};
}
constexpr uint16_t rgb565(Rgb c) { return (uint16_t)((c.r & 0xF8) << 8 | (c.g & 0xFC) << 3 | c.b >> 3); }

// A very light green needs darker ink and bar; a very dark green needs lighter empty parts.
constexpr int PLASTIC_LIGHT = PLASTIC.r * 299 + PLASTIC.g * 587 + PLASTIC.b * 114;  // 0 to 255000
constexpr bool LIGHT_PLASTIC = PLASTIC_LIGHT > 135000, DARK_PLASTIC = PLASTIC_LIGHT < 65000;
constexpr Rgb BLACK = {0, 0, 0};
constexpr Rgb INK = mixRgb(PLASTIC, BLACK, LIGHT_PLASTIC ? 72 : 68);
constexpr Rgb FILL = LIGHT_PLASTIC ? mixRgb(PLASTIC, BLACK, 35) : PLASTIC;

constexpr uint16_t C_GREEN = rgb565(PLASTIC);
constexpr uint16_t C_GREEN_EMPTY = rgb565(DARK_PLASTIC ? mixRgb(PLASTIC, CARD, 25) : mixRgb(PLASTIC, BLACK, 35));  // empty parts, on the green
constexpr uint16_t C_CARD = rgb565(CARD);
constexpr uint16_t C_INK = rgb565(INK);                       // text on the card
constexpr uint16_t C_INK_SOFT = rgb565(mixRgb(INK, CARD, 25));  // secondary text
constexpr uint16_t C_FILL = rgb565(FILL);                     // played part of the bar
constexpr uint16_t C_TRACK = rgb565(mixRgb(CARD, FILL, 30));  // rest of the bar
constexpr uint16_t C_RED = rgb565({200, 40, 30});
constexpr uint16_t C_WHITE = 0xFFFF;
constexpr uint16_t C_BLACK = 0x0000;
constexpr uint16_t C_HUD = rgb565({20, 24, 22});      // translucent background of the volume bar
constexpr uint16_t C_HUD_INK = rgb565({26, 42, 32});
