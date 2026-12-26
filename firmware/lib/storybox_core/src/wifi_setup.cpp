#include "wifi_setup.h"

WifiProblem wifiProblem(uint8_t reason) {
  // 15 and 204: handshake timeout, 202: refusal. 2 is vaguer (sometimes passing).
  bool password = reason == 15 || reason == 202 || reason == 204;
  return password ? WifiProblem::Password : WifiProblem::Unreachable;
}

void PortalPlan::start(uint32_t nowMs) {
  trying_ = chosen_ = false;
  lastMs_ = nowMs;
}

void PortalPlan::chosenFailed() {
  chosen_ = true;
  trying_ = false;
}

PortalPlan::Do PortalPlan::step(bool saved, bool phoneHere, bool attemptLost, uint32_t nowMs) {
  if (chosen_) {
    if (!trying_) {
      trying_ = true;
      chosenMs_ = startMs_ = nowMs;
      return Connect;
    }
    if ((uint32_t)(nowMs - chosenMs_) >= CHOSEN_MS) {
      trying_ = chosen_ = false;
      lastMs_ = nowMs;
      return Failed;
    }
    if (attemptLost && (uint32_t)(nowMs - startMs_) >= AGAIN_MS) {
      startMs_ = nowMs;
      return Connect;
    }
    return Nothing;
  }
  if (trying_) {
    if (!attemptLost && !phoneHere && (uint32_t)(nowMs - startMs_) < TRY_MS) return Nothing;
    trying_ = false;
    lastMs_ = nowMs;
    return Stop;
  }
  if (saved && !phoneHere && (uint32_t)(nowMs - lastMs_) >= EVERY_MS) {
    trying_ = true;
    startMs_ = nowMs;
    return Connect;
  }
  return Nothing;
}
