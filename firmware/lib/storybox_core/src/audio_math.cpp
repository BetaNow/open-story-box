#include "audio_math.h"

uint32_t id3TagSize(const uint8_t* h, size_t len) {
  if (len < 10 || h[0] != 'I' || h[1] != 'D' || h[2] != '3') return 0;
  uint32_t n = ((uint32_t)(h[6] & 0x7F) << 21) | ((uint32_t)(h[7] & 0x7F) << 14) |
               ((uint32_t)(h[8] & 0x7F) << 7) | (uint32_t)(h[9] & 0x7F);
  n += 10;
  if (h[5] & 0x10) n += 10;  // ID3v2.4 footer
  return n;
}

bool reachedEnd(uint32_t pos, uint32_t size) {
  return size == 0 || (uint64_t)pos + 8192 >= size;
}

float storyProgress(uint32_t pos, uint32_t audioStart, uint32_t size) {
  if (size == 0 || audioStart >= size) return 0.0f;
  if (pos <= audioStart) return 0.0f;
  if (pos >= size) return 1.0f;
  return (float)(pos - audioStart) / (float)(size - audioStart);
}
