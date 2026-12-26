#include "net.h"

#include <ESPmDNS.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include <esp_random.h>

namespace {

constexpr const char* HOSTNAME = "story-box";
constexpr uint32_t CONNECT_TIMEOUT_MS = 15000;
constexpr uint32_t CONNECT_RETRY_MS = 5000;    // during the 15 s: some routers refuse a first try
constexpr uint32_t AWAKE_MS = 20000;

enum class State { Off, Connecting, Portal, Ready };

WiFiManager wm;
State state = State::Off;
char apPassword[9] = "";
uint32_t connectStartMs = 0;
uint32_t lastTryMs = 0;
uint32_t awakeSinceMs = 0;
bool awake = false;
bool mdnsStarted = false;
PortalPlan plan;
void (*chosenHook)() = nullptr;
bool triedNewWifi = false;        // a WiFi has just been chosen on the phone
WifiProblem problem = WifiProblem::None;
volatile uint8_t lastReason = 0;  // last reason the connection failed
volatile bool attemptLost = false;

void startPortal() {
  state = State::Portal;
  // Radio for the phone: no endless retries in the background, PortalPlan decides.
  WiFi.setAutoReconnect(false);
  WiFi.disconnect();
  plan.start(millis());
  wm.startConfigPortal(NET_AP_NAME, apPassword);  // non-blocking: wm.process() in netLoop()
  Serial.printf("[WIFI] setup network \"%s\" open, with a password\n", NET_AP_NAME);
}

void becomeReady() {
  state = State::Ready;
  triedNewWifi = awake = false;
  problem = WifiProblem::None;
  WiFi.setAutoReconnect(true);
  if (wm.getConfigPortalActive()) wm.stopConfigPortal();
  WiFi.setSleep(true);  // power saving: WiFi stays reachable
  if (!mdnsStarted) {
    mdnsStarted = MDNS.begin(HOSTNAME);
    if (mdnsStarted) MDNS.addService("http", "tcp", 80);
  }
  Serial.printf("[WIFI] connected to \"%s\": %s\n", WiFi.SSID().c_str(), netAddress().c_str());
}

void portalLoop() {
  wm.process();  // blocks up to 15 s while trying a WiFi chosen on the phone
  if (WiFi.status() == WL_CONNECTED) return becomeReady();
  if (triedNewWifi) {
    triedNewWifi = false;
    Serial.printf("[WIFI] chosen WiFi: first try failed (reason %u)\n", (unsigned)lastReason);
    WiFi.setAutoReconnect(false);
    WiFi.disconnect();
    plan.chosenFailed();
  }
  if (!wm.getConfigPortalActive()) return startPortal();  // "Exit" tapped on the phone
  switch (plan.step(wm.getWiFiIsSaved(), WiFi.softAPgetStationNum() > 0, attemptLost, millis())) {
    case PortalPlan::Connect:
      Serial.println("[WIFI] trying the saved WiFi again");
      attemptLost = false;
      WiFi.begin();
      break;
    case PortalPlan::Failed:
      problem = wifiProblem(lastReason);
      Serial.printf("[WIFI] chosen WiFi: cannot connect (reason %u)\n", (unsigned)lastReason);
      WiFi.disconnect();
      break;
    case PortalPlan::Stop:
      WiFi.disconnect();
      break;
    case PortalPlan::Nothing:
      break;
  }
}

}  // namespace

void netBegin(void (*onChosen)()) {
  chosenHook = onChosen;
  // Log: why the connection fails (201 = network not found, 15/202/204 = password...).
  WiFi.onEvent([](arduino_event_id_t, arduino_event_info_t info) {
    uint8_t reason = info.wifi_sta_disconnected.reason;
    Serial.printf("[WIFI] disconnected, reason %u\n", (unsigned)reason);
    if (reason == WIFI_REASON_ASSOC_LEAVE) return;  // the box itself hung up
    lastReason = reason;
    attemptLost = true;
  }, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  wm.setConfigPortalBlocking(false);
  wm.setSaveConnectTimeout(15);  // wrong password: wait 15 s, not 60
  wm.setPreSaveConfigCallback([] {
    triedNewWifi = true;
    problem = WifiProblem::None;
    lastReason = 0;
    WiFi.setAutoReconnect(true);  // flaky network: WiFi keeps retrying during the 15 s
    if (chosenHook) chosenHook();
  });
  wm.setTitle("Open Story Box");
  wm.setHostname(HOSTNAME);
  wm.setShowInfoUpdate(false);  // no update through the portal: only through the page
  static const char* menu[] = {"wifi", "exit"};
  wm.setMenu(menu, 2);
}

void netOpen() {
  if (state != State::Off) return;
  triedNewWifi = false;
  problem = WifiProblem::None;
  lastReason = 0;
  WiFi.mode(WIFI_STA);
  // Radio on: it is what makes esp_random() truly unpredictable.
  snprintf(apPassword, sizeof(apPassword), "%08lu", (unsigned long)(esp_random() % 100000000));
  WiFi.setHostname(HOSTNAME);
  WiFi.setAutoReconnect(true);
  if (!wm.getWiFiIsSaved()) return startPortal();
  state = State::Connecting;
  connectStartMs = lastTryMs = millis();
  WiFi.begin();  // saved WiFi, without waiting
  Serial.printf("[WIFI] connecting to the saved WiFi \"%s\"...\n", netSsid().c_str());
}

void netClose() {
  if (state == State::Off) return;
  state = State::Off;
  WiFi.setAutoReconnect(false);  // otherwise a pending failure could turn the radio back on
  if (mdnsStarted) MDNS.end();
  mdnsStarted = false;
  if (wm.getConfigPortalActive()) wm.stopConfigPortal();
  WiFi.disconnect(true);  // keeps the saved WiFi
  WiFi.mode(WIFI_OFF);
  Serial.printf("[WIFI] closed, free memory %u\n", (unsigned)ESP.getFreeHeap());
}

void netLoop() {
  switch (state) {
    case State::Off:
      if (WiFi.getMode() != WIFI_OFF) WiFi.mode(WIFI_OFF);  // closed means closed
      break;
    case State::Connecting:
      if (WiFi.status() == WL_CONNECTED) {
        becomeReady();
      } else if (millis() - connectStartMs > CONNECT_TIMEOUT_MS) {
        Serial.printf("[WIFI] cannot connect: %s\n",
                      wifiProblem(lastReason) == WifiProblem::Password ? "password refused" : "saved WiFi not found");
        startPortal();
      } else if (millis() - lastTryMs >= CONNECT_RETRY_MS) {
        lastTryMs = millis();
        WiFi.begin();  // new try (WiFi does not retry by itself after a refusal)
      }
      break;
    case State::Portal:
      portalLoop();
      break;
    case State::Ready:
      if (awake && millis() - awakeSinceMs > AWAKE_MS) {
        awake = false;
        WiFi.setSleep(true);  // back to power saving
      }
      break;
  }
}

void netAwake() {
  awakeSinceMs = millis();
  if (!awake && state == State::Ready) {
    awake = true;
    // Without power saving the page is served much faster: less time taken from the sound.
    WiFi.setSleep(false);
  }
}

NetStep netStep() {
  switch (state) {
    case State::Off: return NetStep::Off;
    case State::Connecting: return NetStep::Connecting;
    case State::Portal:
      if (plan.tryingChosen()) return NetStep::Connecting;
      return WiFi.softAPgetStationNum() > 0 ? NetStep::ChooseWifi : NetStep::JoinBox;
    case State::Ready: return NetStep::Ready;
  }
  return NetStep::Off;
}

bool netReady() { return state == State::Ready; }
WifiProblem netProblem() { return problem; }
std::string netPassword() { return apPassword; }
std::string netSsid() { return state == State::Off ? "" : wm.getWiFiSSID().c_str(); }
std::string netIp() { return WiFi.localIP().toString().c_str(); }

std::string netAddress() {
  std::string a = std::string("http://") + NET_PAGE_NAME;
  if (state == State::Ready && WiFi.status() == WL_CONNECTED) a += " (" + netIp() + ")";
  return a;
}

std::string netStatus() {
  switch (state) {
    case State::Off: return "closed";
    case State::Connecting: return "connecting to the saved WiFi";
    case State::Portal: return std::string("setup (saved WiFi: ") + (wm.getWiFiIsSaved() ? "yes)" : "no)");
    case State::Ready:
      return "connected to " + netSsid() + " (" + netIp() + (WiFi.status() == WL_CONNECTED ? ")" : ", LOST)");
  }
  return "?";
}

void netForgetWifi() {
  Serial.println("[WIFI] WiFi forgotten, restarting");
  WiFi.mode(WIFI_STA);  // the radio must be on to erase it
  wm.resetSettings();
  delay(200);
  ESP.restart();
}

void netRequestOpenAfterRestart() {
  Preferences p;
  if (!p.begin("storybox", false)) return;
  p.putBool("reopen", true);
  p.end();
}

bool netTakeOpenRequest() {
  Preferences p;
  if (!p.begin("storybox", false)) return false;
  bool open = p.getBool("reopen", false);
  if (open) p.putBool("reopen", false);
  // New program: an older one may not have been able to leave the request.
  if (p.getString("version", "") != FW_VERSION) {
    p.putString("version", FW_VERSION);
    open = true;
  }
  p.end();
  return open;
}
