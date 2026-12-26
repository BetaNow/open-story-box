// Wiring test of the Open Story Box. Every line of the list turns green once its part works:
// 2" screen, SD card, the three buttons, the volume knob, the Grove cable and the speaker.
// The results are on the 2" screen, on the Cardputer's small screen (which still works when the 2" one
// does not) and in the serial log.
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <M5Unified.h>
#include <SD.h>
#include <SPI.h>
#include <driver/adc.h>
#include <driver/rtc_io.h>
#include <volume.h>
#include <wiring_check.h>

#include "board.h"
#include "pins.h"

namespace {

// Slowed-down driver, like in the firmware: 32 MHz is too fast for Dupont wires.
class SlowST7789 : public Adafruit_ST7789 {
 public:
  using Adafruit_ST7789::Adafruit_ST7789;

 protected:
  void begin(uint32_t freq) override { Adafruit_ST77xx::begin(freq ? freq : 4000000); }
};
SlowST7789 tft(&SPI, PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_RST);

enum Row { SCREEN, CARD, LEFT, MIDDLE, RIGHT, GROVE, KNOB, SOUND, ROWS };
enum class Mark { Todo, Ok, Bad };
struct Line {
  const char* name;
  String text;
  Mark mark = Mark::Todo;
  bool dirty = true;
};
Line lines[ROWS] = {{"Screen"}, {"SD card"}, {"Left"}, {"Middle"}, {"Right"}, {"Grove"}, {"Knob"}, {"Sound"}};

ButtonCheck leftCheck, middleCheck, rightCheck;
KnobCheck knobCheck;
VolumeMapper volume(60, POT_REVERSED);
GroveOrder order = GroveOrder::Unknown;

void set(Row r, Mark mark, const String& text) {
  Line& l = lines[r];
  if (l.mark == mark && l.text == text) return;
  if (l.mark != mark || r != KNOB)  // not one line per step of the knob
    Serial.printf("[TEST] %-7s %-4s %s\n", l.name, mark == Mark::Ok ? "OK" : mark == Mark::Bad ? "BAD" : "...", text.c_str());
  l.mark = mark;
  l.text = text;
  l.dirty = true;
}

void draw() {
  constexpr uint16_t GRAY = 0x8410;
  for (int i = 0; i < ROWS; i++) {
    Line& l = lines[i];
    if (!l.dirty) continue;
    l.dirty = false;
    // 2" screen, 240 × 320
    int y = 40 + i * 34;
    uint16_t c = l.mark == Mark::Ok ? ST77XX_GREEN : l.mark == Mark::Bad ? ST77XX_RED : GRAY;
    tft.fillRect(0, y, 240, 32, ST77XX_BLACK);
    tft.fillCircle(14, y + 10, 7, c);
    tft.setTextSize(2);
    tft.setTextColor(ST77XX_WHITE);
    tft.setCursor(30, y + 3);
    tft.print(l.name);
    tft.setTextSize(1);
    tft.setTextColor(l.mark == Mark::Bad ? ST77XX_RED : 0xC618);
    tft.setCursor(30, y + 22);
    tft.print(l.text);
    // the Cardputer's small screen, 240 × 135
    int sy = 2 + i * 16;
    M5.Display.fillRect(0, sy, 240, 16, TFT_BLACK);
    M5.Display.setTextColor(l.mark == Mark::Ok ? TFT_GREEN : l.mark == Mark::Bad ? TFT_RED : TFT_LIGHTGREY);
    M5.Display.setCursor(2, sy);
    M5.Display.printf("%s: %s", l.name, l.text.c_str());
  }
}

void testScreen() {
  digitalWrite(PIN_TFT_BL, HIGH);
  tft.init(240, 320);
  tft.setSPISpeed(10000000);
  tft.setRotation(2);  // connector at the top, as in the shell
  tft.setTextWrap(false);
  const uint16_t colors[] = {ST77XX_RED, ST77XX_GREEN, ST77XX_BLUE, ST77XX_WHITE};
  const char* names[] = {"RED", "GREEN", "BLUE", "WHITE"};
  tft.setTextSize(5);
  for (int i = 0; i < 4; i++) {
    tft.fillScreen(colors[i]);
    tft.setTextColor(i == 3 ? ST77XX_BLACK : ST77XX_WHITE);
    tft.setCursor(30, 140);
    tft.print(names[i]);
    delay(600);
  }
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextSize(2);
  tft.setTextColor(ST77XX_WHITE);
  tft.setCursor(8, 10);
  tft.print("Wiring test");
  // Nothing comes back from this screen: only the eye can tell.
  set(SCREEN, Mark::Ok, "You can read this: it works");
}

// Reads only: nothing is written on the card.
void testCard() {
  for (uint32_t hz : {20000000, 4000000}) {
    if (SD.begin(PIN_SD_CS, SPI, hz) && SD.cardType() != CARD_NONE) {
      char text[40];
      snprintf(text, sizeof text, "%.1f GB, at %lu MHz", SD.cardSize() / 1e9, (unsigned long)(hz / 1000000));
      return set(CARD, Mark::Ok, text);
    }
    SD.end();
  }
  set(CARD, Mark::Bad, "Not found. Push it in; is it FAT32?");
}

void showButton(Row r, ButtonState s, const char* todo) {
  if (s == ButtonState::Ok) set(r, Mark::Ok, "Works");
  else if (s == ButtonState::Stuck) set(r, Mark::Bad, "Always pressed: check its wires");
  else set(r, Mark::Todo, todo);
}

// The Grove pins are read as voltages, whatever is connected to them.
int readRaw(int pin) { return adc1_get_raw((adc1_channel_t)digitalPinToAnalogChannel(pin)); }

void beginGrove() {
  adc1_config_width(ADC_WIDTH_BIT_12);
  for (int pin : {PIN_BTN_MIDDLE, PIN_POT}) {
    adc1_config_channel_atten((adc1_channel_t)digitalPinToAnalogChannel(pin), ADC_ATTEN_DB_11);
    rtc_gpio_pullup_en((gpio_num_t)pin);
    rtc_gpio_pulldown_dis((gpio_num_t)pin);
  }
}

void testGrove() {
  static GroveOrder seen = GroveOrder::Unknown;
  static uint32_t since = 0;
  static_assert(PIN_BTN_MIDDLE == 1 && PIN_POT == 2, "groveOrder() expects the button on G1 and the knob on G2");
  GroveOrder now = groveOrder(readRaw(PIN_BTN_MIDDLE), readRaw(PIN_POT));
  if (now != seen) {
    seen = now;
    since = millis();
  }
  if (now != GroveOrder::Unknown && millis() - since > 300) order = now;  // a clear reading, held
  Mark mark = order == GroveOrder::Correct ? Mark::Ok : order == GroveOrder::Swapped ? Mark::Bad : Mark::Todo;
  set(GROVE, mark, groveAdvice(order));
}

}  // namespace

void setup() {
  boardBegin();  // the same startup as the box
  M5.Display.wakeup();
  M5.Display.setBrightness(120);
  M5.Display.setRotation(1);
  M5.Display.setTextSize(1);
  M5.Display.fillScreen(TFT_BLACK);
  Serial.println("\n=== Open Story Box: wiring test ===");
  beginGrove();
  testCard();  // a first time before the 2" screen touches the shared wires: tells which one is at fault
  testScreen();
  set(SOUND, Mark::Todo, "Press a button: you hear a note");
}

void loop() {
  uint32_t now = millis();
  bool left = digitalRead(PIN_BTN_LEFT) == LOW, right = digitalRead(PIN_BTN_RIGHT) == LOW;
  bool middle = order != GroveOrder::Swapped && readRaw(PIN_BTN_MIDDLE) < 400;
  int raw = readRaw(PIN_POT);

  static bool started = false;
  if (!started) {
    started = true;
    pinMode(PIN_BTN_LEFT, INPUT_PULLUP);
    pinMode(PIN_BTN_RIGHT, INPUT_PULLUP);
    return;
  }

  showButton(LEFT, leftCheck.update(left, now), "Press the left button");
  showButton(RIGHT, rightCheck.update(right, now), "Press the right button");
  testGrove();
  // Until the order of the Grove wires is known, the knob could pass for the middle button.
  if (order == GroveOrder::Correct) {
    showButton(MIDDLE, middleCheck.update(middle, now), "Press the middle button");
    M5.Speaker.setVolume(volume.update(raw));
    char text[48];
    int percent = volume.knob() < 0 ? 0 : (int)(volume.knob() * 100 + .5f);
    bool ok = knobCheck.update(raw);
    snprintf(text, sizeof text, ok ? "%d%%. Clockwise must be louder" : "%d%%. Turn it both ways, to the end", percent);
    set(KNOB, ok ? Mark::Ok : Mark::Todo, text);
  } else {
    M5.Speaker.setVolume(60);
    set(MIDDLE, Mark::Todo, "After the Grove line");
    set(KNOB, Mark::Todo, "After the Grove line");
  }

  static bool wasPressed = false;
  bool pressed = left || middle || right;
  if (pressed && !wasPressed) {
    M5.Speaker.tone(left ? 523 : middle ? 659 : 784, 250);
    set(SOUND, Mark::Ok, "If you heard the note, it works");
  }
  wasPressed = pressed;

  // A card pushed in later is found too.
  static uint32_t lastCard = 0;
  if (lines[CARD].mark != Mark::Ok && now - lastCard >= 3000) {
    testCard();
    lastCard = millis();
  }

  static uint32_t lastDraw = 0;
  if (now - lastDraw >= 100) {
    lastDraw = now;
    draw();
  }
  delay(5);
}
