#pragma once
// Anti-aliased font of the 2" screen: Nunito extra-bold, converted by tools/build_font.py.
#include <cstdint>
#include <string>
#include <vector>

struct Glyph {
  uint16_t cp;         // Unicode character
  uint32_t offset;     // start of its pixels in Font::alpha (4 bits per pixel, no row padding)
  uint8_t w, h;
  int8_t left, top;    // left edge from the pen, top edge above the baseline
  uint16_t advance16;  // pen advance, in 1/16 of a pixel
};

struct Font {
  uint8_t ascent, lineHeight;  // heights of the tallest letters (accents and descenders included)
  uint16_t count;
  const Glyph* glyphs;  // sorted by cp
  const uint8_t* alpha;
  const Glyph* find(uint16_t cp) const;  // nullptr if missing
};

extern const Font FONT_TITLE;  // 26 px
extern const Font FONT_BODY;   // 18 px
extern const Font FONT_SMALL;  // 16 px

// Width in pixels, rounded up. A character missing from the font does not count.
int textWidth(const Font& f, const std::u16string& text);

// Splits a text (already through cleanText) into lines of at most `maxWidth` pixels:
// after a space (dropped), "/", "-" or "." if possible, otherwise in the middle of a word.
std::vector<std::u16string> wrapText(const Font& f, const std::u16string& text, int maxWidth);
