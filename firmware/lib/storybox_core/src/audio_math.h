#pragma once
// Calculations on MP3 files: where the sound starts, how far playback has got.
#include <cstddef>
#include <cstdint>

// Total size of the ID3v2 tag at the start of the file (title, cover art...), header included,
// from its first 10 bytes; 0 if there is none.
uint32_t id3TagSize(const uint8_t* header, size_t len);

// Playback progress 0..1, measured on the sound only (without the leading tag):
// a 2 MB cover must not make the bar start at 80 %.
float storyProgress(uint32_t pos, uint32_t audioStart, uint32_t size);

// The decoder has stopped: end of the story only if the file was read (almost) to the end;
// otherwise it is a read error, and the position must be kept.
bool reachedEnd(uint32_t pos, uint32_t size);
