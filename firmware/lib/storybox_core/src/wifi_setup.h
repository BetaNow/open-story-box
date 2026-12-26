#pragma once
// Setup network open: when to try a WiFi, and when to leave the radio to the phone. A try in
// progress keeps the phone from joining the box and seeing the list of WiFi networks.
#include <cstdint>

enum class WifiProblem { None, Password, Unreachable };
WifiProblem wifiProblem(uint8_t reason);  // reason of a disconnection (esp_wifi_types.h)

class PortalPlan {
 public:
  static constexpr uint32_t EVERY_MS = 30000;  // new try of the saved WiFi, if nobody is there
  static constexpr uint32_t TRY_MS = 8000;     // duration of a try, at most
  // Chosen WiFi: some routers refuse the first tries like a wrong password, then accept 5 s
  // later (measured). So keep trying before saying "not accepted".
  static constexpr uint32_t AGAIN_MS = 4000;
  static constexpr uint32_t CHOSEN_MS = 16000;

  enum Do { Nothing, Connect, Stop, Failed };  // Failed: stop, and say so on screen

  void start(uint32_t nowMs);
  void chosenFailed();  // the WiFi chosen on the phone failed once: keep trying for 16 s
  bool tryingChosen() const { return chosen_; }
  // attemptLost: the current try has just failed.
  Do step(bool saved, bool phoneHere, bool attemptLost, uint32_t nowMs);

 private:
  bool trying_ = false;
  bool chosen_ = false;
  uint32_t startMs_ = 0;  // start of the try
  uint32_t chosenMs_ = 0; // start of the series of tries of the chosen WiFi
  uint32_t lastMs_ = 0;   // end of the last one
};
