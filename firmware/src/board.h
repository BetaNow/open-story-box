#pragma once
// Board startup: forced model, Cardputer's small screen off, speaker, SPI bus.

// Forced board_M5CardputerADV model (auto-detection took it for a bare StampS3),
// Cardputer's small screen off, speaker started, SPI bus shared by the 2" screen and the SD card,
// screen and card CS idle, 2" screen backlight off.
void boardBegin();

// Cause of the last start, for the log: "power on", "woken by the button", ...
const char* bootReason();
