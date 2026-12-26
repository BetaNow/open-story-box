#include "board.h"

#include <M5Unified.h>
#include <SPI.h>
#include <driver/gpio.h>
#include <driver/rtc_io.h>
#include <esp_sleep.h>

#include "pins.h"

void boardBegin() {
  // Waking from deep sleep: release the pins held during sleep.
  gpio_hold_dis((gpio_num_t)PIN_TFT_BL);
  gpio_deep_sleep_hold_dis();
  rtc_gpio_deinit((gpio_num_t)PIN_BTN_MIDDLE);  // G2 was used to wake up: back to a normal GPIO

  pinMode(PIN_TFT_BL, OUTPUT);
  digitalWrite(PIN_TFT_BL, LOW);  // 2" screen stays black until it is ready

  auto cfg = M5.config();
  cfg.serial_baudrate = 115200;
  cfg.internal_spk = true;
  cfg.internal_mic = false;
  cfg.internal_imu = false;  // the motion sensor is not used
  cfg.fallback_board = m5::board_t::board_M5CardputerADV;
  m5gfx::detect_config_t detect;
  detect.fixed_board = m5gfx::board_t::board_M5CardputerADV;
  M5.Display.setDetectConfig(detect);
  M5.begin(cfg);

  // The Cardputer's small screen is hidden inside the shell: off.
  M5.Display.setBrightness(0);
  M5.Display.sleep();

  M5.Speaker.begin();

  // Shared SPI bus: every CS idle before starting.
  pinMode(PIN_SD_CS, OUTPUT);
  digitalWrite(PIN_SD_CS, HIGH);
  pinMode(PIN_TFT_CS, OUTPUT);
  digitalWrite(PIN_TFT_CS, HIGH);
  SPI.begin(PIN_SPI_SCK, PIN_SPI_MISO, PIN_SPI_MOSI, -1);
}

const char* bootReason() {
  switch (esp_sleep_get_wakeup_cause()) {
    case ESP_SLEEP_WAKEUP_EXT0: return "woken by the middle button";
    case ESP_SLEEP_WAKEUP_UNDEFINED: break;
    default: return "woken (other cause)";
  }
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON: return "power on";
    case ESP_RST_SW: return "software restart";
    case ESP_RST_PANIC: return "CRASH then restart";
    case ESP_RST_BROWNOUT: return "voltage too low (battery?)";
    case ESP_RST_TASK_WDT:
    case ESP_RST_INT_WDT:
    case ESP_RST_WDT: return "watchdog (program stuck)";
    default: return "restart";
  }
}
