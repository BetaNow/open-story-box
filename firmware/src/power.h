#pragma once
// Battery and deep sleep.

int batteryPercent();  // 0..100 (-1 if unknown)

// G4 backlight off and held, speaker stopped, then deep sleep.
// The middle button wakes it (PIN_BTN_MIDDLE low): the box restarts.
[[noreturn]] void deepSleep();
