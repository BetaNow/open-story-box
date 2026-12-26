#include "font.h"

const Glyph* Font::find(uint16_t cp) const {
  int lo = 0, hi = (int)count - 1;
  while (lo <= hi) {
    int mid = (lo + hi) / 2;
    if (glyphs[mid].cp == cp) return &glyphs[mid];
    if (glyphs[mid].cp < cp) lo = mid + 1;
    else hi = mid - 1;
  }
  return nullptr;
}

int textWidth(const Font& f, const std::u16string& text) {
  uint32_t w = 0;
  for (char16_t c : text)
    if (const Glyph* g = f.find(c)) w += g->advance16;
  return (int)((w + 15) / 16);
}

std::vector<std::u16string> wrapText(const Font& f, const std::u16string& text, int maxWidth) {
  std::vector<std::u16string> lines;
  size_t start = 0;
  while (true) {
    while (start < text.size() && text[start] == u' ') start++;
    if (start >= text.size()) return lines;
    uint32_t w = 0;
    size_t end = start, cut = 0;  // cut: last clean break (0: none)
    for (; end < text.size(); end++) {
      const Glyph* g = f.find(text[end]);
      w += g ? g->advance16 : 0;
      if (text[end] == u' ') cut = end;  // the space itself may stick out
      if ((int)((w + 15) / 16) > maxWidth) break;
      char16_t c = text[end];
      if (c == u'/' || c == u'-' || c == u'.') cut = end + 1;
    }
    if (end < text.size()) {
      if (cut > start) end = cut;
      else if (end == start) end = start + 1;  // at least one letter per line
    }
    size_t last = end;
    while (last > start && text[last - 1] == u' ') last--;
    lines.push_back(text.substr(start, last - start));
    start = end;
  }
}
