#pragma once
// All the colors of the 2" screen. Each model has one color of its own, that of its shell
// (see theme.cpp); the others are derived from it.
#include <cstdint>

#include "model.h"

struct Rgb { int r, g, b; };
constexpr uint16_t rgb565(Rgb c) { return (uint16_t)((c.r & 0xF8) << 8 | (c.g & 0xFC) << 3 | c.b >> 3); }

struct Theme {
  uint16_t background;       // around the cover and the cards
  uint16_t backgroundEmpty;  // empty parts, on the background
  uint16_t card;             // off-white of the cards
  uint16_t ink;              // text on the card
  uint16_t inkSoft;          // secondary text
  uint16_t fill;             // played part of the bar
  uint16_t track;            // rest of the bar
  uint16_t hudInk;           // speaker, on the filled part of the volume bar
};
const Theme& themeFor(Model m);

// The same on every model.
constexpr uint16_t C_RED = rgb565({200, 40, 30});
constexpr uint16_t C_ORANGE = rgb565({245, 138, 44});
constexpr uint16_t C_WHITE = 0xFFFF;
constexpr uint16_t C_BLACK = 0x0000;
constexpr uint16_t C_HUD = rgb565({20, 24, 22});  // translucent background of the volume bar
