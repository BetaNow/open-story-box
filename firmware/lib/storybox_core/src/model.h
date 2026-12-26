#pragma once
// The four box models: each has its own shell, and its own colors on the screen.
#include <cstdint>
#include <string>

enum class Model : uint8_t { Classic, Rugby, Football, Space };

const char* modelId(Model m);  // name used in /settings.json and by the page
bool modelFromId(const std::string& id, Model& out);  // false, and `out` unchanged, if unknown
