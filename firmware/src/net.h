#pragma once
// WiFi of the box: off by default, opened on request (gesture on ●), knows nothing about the screen.
#include <wifi_setup.h>

#include <string>

constexpr const char* NET_AP_NAME = "Open-Story-Box";         // setup network
constexpr const char* NET_PAGE_NAME = "story-box.local";      // parents' page

// How far the opening has got; each step has its screen.
enum class NetStep {
  Off,         // radio off
  Connecting,  // saved WiFi: in the background, 15 s at most; or new tries of the chosen WiFi
  JoinBox,     // WiFi unknown or not found: setup network, waiting for a phone
  ChooseWifi,  // a phone has joined the box: choosing the home WiFi
  Ready,       // on the home WiFi
};

// Prepares everything, radio off. onChosen: a WiFi has just been chosen on the phone; right after, the
// box stops responding while it tries (15 s at most), so this is the time to say it on screen.
void netBegin(void (*onChosen)());
void netOpen();   // turns WiFi on; a new setup password every time
void netClose();  // turns everything off (up to 1 s if the setup network is open)
void netLoop();

NetStep netStep();
bool netReady();             // on the home WiFi
WifiProblem netProblem();    // why the WiFi chosen on the phone did not work
std::string netPassword();   // password of the setup network: 8 digits
std::string netSsid();       // saved home WiFi
std::string netIp();
std::string netAddress();    // "http://story-box.local (192.0.2.42)"
std::string netStatus();     // for the log
void netAwake();             // the page is using the box: no WiFi power saving for 20 s
void netForgetWifi();        // forgets the saved WiFi then restarts (serial command "w")

// After an update from the page, the page waits for the box to answer: WiFi must reopen once.
void netRequestOpenAfterRestart();
bool netTakeOpenRequest();   // true only once: requested before the restart, or new program
