#include "inputs.h"

#include <Arduino.h>
#include <driver/adc.h>
#include <driver/rtc_io.h>

#include "pins.h"

static adc1_channel_t potChannel() { return (adc1_channel_t)digitalPinToAnalogChannel(PIN_POT); }

void inputsBegin() {
  pinMode(PIN_BTN_LEFT, INPUT_PULLUP);
  pinMode(PIN_BTN_RIGHT, INPUT_PULLUP);
  pinMode(PIN_BTN_MIDDLE, INPUT_PULLUP);
  // Knob: read ADC1 directly (analogRead() would cut the pull-up) with the internal pull-up:
  // when unplugged the pin reads the maximum (4095), which lets VolumeMapper keep a careful
  // volume. When plugged in, the pull-up barely shifts the reading (the knob is far "stronger"
  // than the ~45 kΩ pull-up).
  adc1_config_width(ADC_WIDTH_BIT_12);
  adc1_config_channel_atten(potChannel(), ADC_ATTEN_DB_11);
  rtc_gpio_pullup_en((gpio_num_t)PIN_POT);
  rtc_gpio_pulldown_dis((gpio_num_t)PIN_POT);
}

bool readMiddle() { return digitalRead(PIN_BTN_MIDDLE) == LOW; }

InputSample readInputs() {
  InputSample s;
  s.left = digitalRead(PIN_BTN_LEFT) == LOW;
  s.right = digitalRead(PIN_BTN_RIGHT) == LOW;
  s.middle = readMiddle();
  s.potRaw = adc1_get_raw(potChannel());
  return s;
}
