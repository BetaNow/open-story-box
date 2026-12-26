#pragma once
// Text for the 2" screen and the color of each story.
#include <cstdint>
#include <string>

// UTF-8 -> characters the font can show (font.h): separate accents (file names on a Mac)
// recomposed, non-breaking and repeated spaces reduced to one, emoji and other characters
// missing from the font removed.
std::u16string cleanText(const std::string& utf8);

// RGB565 color of a story: 32-bit FNV-1a of the id, modulo 8, in PALETTE.
// Same calculation in the parents' page (web/lib/names.js).
extern const uint16_t PALETTE[8];
uint16_t colorForId(const std::string& id);
