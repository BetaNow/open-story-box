#pragma once
// Web server of the parents' page (port 80): the compressed page and the /api/... routes.
#include <settings.h>

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "storage.h"

struct AppHooks {
  std::function<void()> transferStart;               // pause, "a grown-up is adding stories" screen
  std::function<void(int)> transferEnd;              // the card changed: number of stories
  std::function<void(const Settings&)> settingsChanged;  // saved on the card: apply them
  std::function<std::vector<StoryInfo>()> stories;   // stories in memory, in order
  std::function<void(const std::string&)> forgetPosition;  // story deleted
  std::function<int()> battery;
  std::function<void()> activity;  // a request from the page (the box does not fall asleep)
  std::function<void()> idle;      // between two chunks of a long transfer: call audio.loop() there
};

void apiBegin(AppHooks& hooks);
void apiLoop();
void apiStop();
