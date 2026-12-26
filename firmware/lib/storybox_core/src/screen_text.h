#pragma once
// Fixed texts of the 2" screen, in one place so that a test can check that each one fits.

namespace ui {

// Message screens: a title and a wrapped body.
constexpr const char* EMPTY_TITLE = "No stories yet";
constexpr const char* EMPTY_BODY = "To add some, press ● once, then hold ● for 5 seconds.";
constexpr const char* TRANSFER_TITLE = "One moment…";
constexpr const char* TRANSFER_BODY = "A grown-up is adding stories.";
constexpr const char* NO_SD_TITLE = "SD card not found";
constexpr const char* NO_SD_BODY = "Ask a grown-up.";
constexpr const char* CONNECTING_TITLE = "Connecting…";
constexpr const char* CONNECTING_BODY = "to your WiFi";  // when the WiFi name is unknown

// Long press.
constexpr const char* HOLD_TITLE = "Keep holding";
constexpr const char* HOLD_BODY = "to open WiFi";

// The three steps.
constexpr const char* JOIN_TITLE = "Join the box";
constexpr const char* JOIN_FAILED_TITLE = "Try again";
constexpr const char* CHOOSE_TOP = "Choose";
constexpr const char* CHOOSE_BOTTOM = "your WiFi";
constexpr const char* PASSWORD_TOP = "Password";
constexpr const char* PASSWORD_BOTTOM = "not accepted";
constexpr const char* UNREACHABLE_TOP = "Connection";
constexpr const char* UNREACHABLE_BOTTOM = "failed";
constexpr const char* CHOOSE_ROWS[4][2] = {{"A page opens", "on your phone"},
                                           {"Tap", "“Configure WiFi”"},
                                           {"Your WiFi, then", "its password"},
                                           {"Tap “Save”", nullptr}};
constexpr const char* PAGE_TITLE = "Open the page";
constexpr const char* ON_YOUR_WIFI = "on your WiFi";  // when the WiFi name is unknown
constexpr const char* CLOSE = "● to close";
constexpr const char* PASSWORD_REFUSED = "Wrong WiFi password";
constexpr const char* WIFI_UNREACHABLE = "Can’t reach that WiFi";

}  // namespace ui
