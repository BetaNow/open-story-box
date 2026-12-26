#pragma once
// Fixed wiring.

constexpr int PIN_SPI_SCK = 40;    // EXT 7, shared by the 2" screen and the microSD
constexpr int PIN_SPI_MISO = 39;   // microSD only
constexpr int PIN_SPI_MOSI = 14;   // EXT 9, shared by the 2" screen and the microSD
constexpr int PIN_SD_CS = 12;
constexpr int PIN_TFT_CS = 5;      // EXT 13
constexpr int PIN_TFT_DC = 6;      // EXT 5
constexpr int PIN_TFT_RST = 3;     // EXT 1
constexpr int PIN_TFT_BL = 4;      // EXT 3, backlight
// ◀ and ▶ are swapped to match the way they sit in the shell.
constexpr int PIN_BTN_LEFT = 15;   // ◀ EXT 14, other leg to GND
constexpr int PIN_BTN_RIGHT = 13;  // ▶ EXT 12, other leg to GND
// Grove: the middle button is on G1 and the knob on G2 (measured with the wiring test, which
// detects the order by itself). If the Grove cable is changed, check with tools/wiring-test
// and swap these two lines if needed.
constexpr int PIN_BTN_MIDDLE = 1;  // ● other leg to GND; wakes the box
constexpr int PIN_POT = 2;         // knob (ADC1)
constexpr bool POT_REVERSED = true;  // 5 V is on lug 1 of the knob: clockwise, the voltage goes down
