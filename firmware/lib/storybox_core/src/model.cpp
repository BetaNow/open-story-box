#include "model.h"

static const char* const IDS[] = {"classic", "rugby", "football", "space"};  // order of the enum

const char* modelId(Model m) { return IDS[(int)m]; }

bool modelFromId(const std::string& id, Model& out) {
  for (int i = 0; i < 4; i++) {
    if (id != IDS[i]) continue;
    out = (Model)i;
    return true;
  }
  return false;
}
