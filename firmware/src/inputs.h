#pragma once
// ◀ ● ▶ buttons and volume knob.

struct InputSample {
  bool left, middle, right;  // true = pressed
  int potRaw;                // 0..4095
};

void inputsBegin();         // ◀ ▶ ● with internal pull-ups; knob on an 11 dB ADC, internal pull-up
InputSample readInputs();
bool readMiddle();          // ● alone, fast: also read while drawing
