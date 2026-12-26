#pragma once
// Order of the stories (/order.json): pure logic, tested on the computer.
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Keeps the order of `saved` for the ids present on the card, drops the missing ones,
// appends the new ids sorted alphabetically, without duplicates.
std::vector<std::string> reconcileOrder(const std::vector<std::string>& saved,
                                        const std::vector<std::string>& onDisk);

// ["a1b2c3d4","..."]
std::string orderToJson(const std::vector<std::string>& ids);

// false (and `out` empty) if the JSON is invalid or is not an array of strings.
bool orderFromJson(const std::string& json, std::vector<std::string>& out);

// Same elements, each only once, in any order.
bool isPermutation(const std::vector<std::string>& a, const std::vector<std::string>& b);

// 8 lowercase hexadecimal characters.
std::string newStoryId(uint32_t random32);

// Story id accepted by the box: exactly 8 lowercase hexadecimal characters
// (refuses anything that could get out of the /stories folder).
bool isValidStoryId(const std::string& id);

// Title received from the page: control characters removed, spaces collapsed, 120 bytes at most
// (cut between two UTF-8 characters); empty: "Untitled".
std::string cleanTitle(const std::string& raw);
// The same cleaning with another limit, for the name of the page; may be empty.
std::string cleanLine(const std::string& raw, size_t maxBytes);

// Cover: 240 × 240 RGB565 pixels (cover.rgb).
constexpr uint32_t COVER_BYTES = 240UL * 240UL * 2UL;

// A cover is only accepted if it is exactly COVER_BYTES bytes.
// Header of a raw upload (POST /api/stories/raw): title and sizes of the files that follow.
struct RawStory {
  std::string title;
  size_t audio = 0, announcement = 0, cover = 0;
};
// False if the line is unreadable, has no sound, has a cover of the wrong size, or if the sizes
// do not add up to exactly `bodyBytes`, the bytes that follow the line.
bool rawStoryFromJson(const std::string& line, size_t bodyBytes, RawStory& out);

bool isValidCoverSize(uint64_t bytes);
