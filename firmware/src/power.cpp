#include "power.h"

#include <M5Unified.h>
#include <driver/gpio.h>
#include <driver/rtc_io.h>
#include <esp_sleep.h>

#include "pins.h"

int batteryPercent() {
  int v = M5.Power.getBatteryLevel();
  if (v < 0) return -1;
  return v > 100 ? 100 : v;
}

void deepSleep() {
  digitalWrite(PIN_TFT_BL, LOW);
  gpio_hold_en((gpio_num_t)PIN_TFT_BL);  // the backlight stays off during sleep
  gpio_deep_sleep_hold_en();
  M5.Speaker.end();

  // Wait for the middle button to be released, otherwise the box would wake up right away.
  uint32_t t0 = millis();
  while (digitalRead(PIN_BTN_MIDDLE) == LOW && millis() - t0 < 3000) delay(10);

  rtc_gpio_init((gpio_num_t)PIN_BTN_MIDDLE);
  rtc_gpio_set_direction((gpio_num_t)PIN_BTN_MIDDLE, RTC_GPIO_MODE_INPUT_ONLY);
  rtc_gpio_pullup_en((gpio_num_t)PIN_BTN_MIDDLE);
  rtc_gpio_pulldown_dis((gpio_num_t)PIN_BTN_MIDDLE);
  esp_sleep_enable_ext0_wakeup((gpio_num_t)PIN_BTN_MIDDLE, 0);
  Serial.flush();
  esp_deep_sleep_start();
}
