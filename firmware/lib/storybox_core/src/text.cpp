#include "text.h"

#include "font.h"

const uint16_t PALETTE[8] = {0xF800, 0xFD20, 0xFFE0, 0x07E0, 0x07FF, 0x001F, 0x781F, 0xF81F};

namespace {

constexpr uint32_t kInvalid = 0xFFFFFFFF;

// Decodes one UTF-8 character; kInvalid for an unreadable byte (advance by one byte).
uint32_t nextCodepoint(const std::string& s, size_t& i) {
  uint8_t c = (uint8_t)s[i++];
  if (c < 0x80) return c;
  int extra;
  uint32_t cp;
  if ((c & 0xE0) == 0xC0) { extra = 1; cp = c & 0x1F; }
  else if ((c & 0xF0) == 0xE0) { extra = 2; cp = c & 0x0F; }
  else if ((c & 0xF8) == 0xF0) { extra = 3; cp = c & 0x07; }
  else return kInvalid;
  if (i + extra > s.size()) return kInvalid;
  for (int k = 0; k < extra; k++) {
    uint8_t cc = (uint8_t)s[i + k];
    if ((cc & 0xC0) != 0x80) return kInvalid;
    cp = (cp << 6) | (cc & 0x3F);
  }
  i += extra;
  return cp;
}

struct Compose { char base; uint32_t mark; uint32_t cp; };

// Combining accents (U+0300 grave, U+0301 acute, U+0302 circumflex, U+0308 diaeresis, U+0327 cedilla).
const Compose kCompose[] = {
  {'a', 0x300, 0xE0}, {'e', 0x300, 0xE8}, {'i', 0x300, 0xEC}, {'o', 0x300, 0xF2}, {'u', 0x300, 0xF9},
  {'A', 0x300, 0xC0}, {'E', 0x300, 0xC8}, {'I', 0x300, 0xCC}, {'O', 0x300, 0xD2}, {'U', 0x300, 0xD9},
  {'a', 0x301, 0xE1}, {'e', 0x301, 0xE9}, {'i', 0x301, 0xED}, {'o', 0x301, 0xF3}, {'u', 0x301, 0xFA},
  {'y', 0x301, 0xFD}, {'A', 0x301, 0xC1}, {'E', 0x301, 0xC9}, {'I', 0x301, 0xCD}, {'O', 0x301, 0xD3},
  {'U', 0x301, 0xDA},
  {'a', 0x302, 0xE2}, {'e', 0x302, 0xEA}, {'i', 0x302, 0xEE}, {'o', 0x302, 0xF4}, {'u', 0x302, 0xFB},
  {'A', 0x302, 0xC2}, {'E', 0x302, 0xCA}, {'I', 0x302, 0xCE}, {'O', 0x302, 0xD4}, {'U', 0x302, 0xDB},
  {'a', 0x308, 0xE4}, {'e', 0x308, 0xEB}, {'i', 0x308, 0xEF}, {'o', 0x308, 0xF6}, {'u', 0x308, 0xFC},
  {'y', 0x308, 0xFF}, {'A', 0x308, 0xC4}, {'E', 0x308, 0xCB}, {'I', 0x308, 0xCF}, {'O', 0x308, 0xD6},
  {'U', 0x308, 0xDC},
  {'c', 0x327, 0xE7}, {'C', 0x327, 0xC7},
};

bool isCombiningMark(uint32_t cp) { return cp >= 0x300 && cp <= 0x36F; }

bool isSpace(uint32_t cp) {
  return cp == ' ' || cp == '\t' || cp == '\n' || cp == '\r' || cp == 0xA0 || cp == 0x202F || cp == 0x2009;
}

}  // namespace

std::u16string cleanText(const std::string& utf8) {
  std::u16string out;
  bool canCompose = false;  // the previous character of the text is the last one written
  size_t i = 0;
  while (i < utf8.size()) {
    uint32_t cp = nextCodepoint(utf8, i);
    if (isCombiningMark(cp)) {
      for (const auto& c : kCompose)
        if (canCompose && (char16_t)c.base == out.back() && c.mark == cp) {
          out.back() = (char16_t)c.cp;
          break;
        }
      canCompose = false;
      continue;
    }
    canCompose = false;
    if (isSpace(cp)) {
      if (!out.empty() && out.back() != u' ') out += u' ';
      continue;
    }
    if (cp > 0xFFFF || !FONT_TITLE.find((uint16_t)cp)) continue;  // emoji, symbol, unreadable byte
    out += (char16_t)cp;
    canCompose = true;
  }
  if (!out.empty() && out.back() == u' ') out.pop_back();
  return out;
}

uint16_t colorForId(const std::string& id) {
  uint32_t h = 2166136261u;
  for (unsigned char c : id) {
    h ^= c;
    h *= 16777619u;
  }
  return PALETTE[h % 8];
}
