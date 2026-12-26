#include "screen.h"

#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <SD.h>
#include <SPI.h>
#include <screen_text.h>
#include <cover_scaler.h>
#include <lgfx/utility/lgfx_qrcode.h>
#include <text.h>

#include <algorithm>
#include <cstring>
#include <vector>

#include "pins.h"
#include "storage.h"

namespace {

// Slowed-down driver: by default it starts at 32 MHz, too fast for Dupont wires.
class SlowST7789 : public Adafruit_ST7789 {
 public:
  using Adafruit_ST7789::Adafruit_ST7789;
  uint32_t initHz = 4000000;

 protected:
  void begin(uint32_t freq) override { Adafruit_ST77xx::begin(freq ? freq : initHz); }
};

SlowST7789 tft(&SPI, PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_RST);

constexpr int BAND_ROWS = 16;  // 7.5 KB at most per transfer: 6 ms at 10 MHz, far from the 90 ms the sound has in advance
uint16_t bandBuf[SCREEN_W * BAND_ROWS];

constexpr int FILE_ROWS = 8;  // cover rows read at once
uint16_t fileBuf[CoverScaler::IN * FILE_ROWS];
CoverScaler scaler;
// Cover pixels under the volume bar: the card is not read again during the animation.
constexpr int UNDER_W = VOLUME_ZONE.x + VOLUME_ZONE.w - COVER.x;
uint16_t under[UNDER_W * VOLUME_ZONE.h];

static_assert(CoverScaler::OUT == COVER.w && CoverScaler::OUT == COVER.h, "cover size");

}  // namespace

void Screen::begin() {
  pinMode(PIN_TFT_BL, OUTPUT);
  digitalWrite(PIN_TFT_BL, LOW);
  tft.init(240, 320);           // starts up at 4 MHz
  tft.setSPISpeed(10000000);    // then 10 MHz: safe with Dupont wires
  tft.setRotation(SCREEN_ROTATION);
  tft.fillScreen(C_BLACK);      // the model, and so its color, is known once the card has been read
  on();
}

void Screen::on() {
  if (on_) return;
  tft.enableSleep(false);
  delay(10);
  digitalWrite(PIN_TFT_BL, HIGH);
  on_ = true;
}

void Screen::off() {
  digitalWrite(PIN_TFT_BL, LOW);
  tft.enableSleep(true);
  on_ = false;
}

void Screen::push(const Band& b) {
  tft.startWrite();
  tft.setAddrWindow(b.x(), b.y(), b.w(), b.h());
  tft.writePixels(b.row(b.y()), (uint32_t)b.w() * b.h());
  tft.endWrite();
  if (idle_) idle_();
}

void Screen::render(const Rect& r, const Scene& scene) {
  for (int y = r.y; y < r.y + r.h; y += BAND_ROWS) {
    Band b(bandBuf, r.x, y, r.w, std::min(BAND_ROWS, r.y + r.h - y));
    scene(b);
    push(b);
  }
}

void Screen::forget() {
  story_ = false;
  hold_ = -1;
  tileId_.clear();
  volumeBox_ = {0, 0, 0, 0};
  volumePos_ = 0;
}

void Screen::showScene(const Scene& scene) {
  forget();
  render({0, 0, SCREEN_W, SCREEN_H}, scene);
}

void Screen::keepUnderVolume(const Band& b) {
  int y0 = std::max(b.y(), VOLUME_ZONE.y), y1 = std::min(b.y() + b.h(), VOLUME_ZONE.y + VOLUME_ZONE.h);
  for (int y = y0; y < y1; y++)  // b starts at the left edge of the cover
    memcpy(under + (y - VOLUME_ZONE.y) * UNDER_W, b.row(y), UNDER_W * sizeof(uint16_t));
}

bool Screen::drawCoverFile(const Tile& t) {
  File f = SD.open(storyPath(t.id, "cover.rgb").c_str(), FILE_READ);
  bool ok = f && f.size() == COVER_BYTES;
  scaler.begin();
  int y = 0;     // next scaled row
  int left = 0;  // file rows in fileBuf not used yet
  while (ok && y < COVER.h) {
    int rows = std::min(BAND_ROWS, COVER.h - y);
    Band b(bandBuf, COVER.x, COVER.y + y, COVER.w, rows);
    for (int n = 0; n < rows;) {
      if (left == 0) {
        // Read the card then write the screen, never at the same time: same SPI bus.
        ok = f.read((uint8_t*)fileBuf, sizeof(fileBuf)) == sizeof(fileBuf);
        if (!ok) break;
        left = FILE_ROWS;
      }
      const uint16_t* row = fileBuf + (FILE_ROWS - left) * CoverScaler::IN;
      left--;
      if (scaler.feed(row, b.row(COVER.y + y + n))) n++;
    }
    if (!ok) break;
    b.outsideRoundRect(COVER.x, COVER.y, COVER.w, COVER.h, COVER_RADIUS, sceneTheme().background);
    keepUnderVolume(b);
    push(b);
    y += rows;
  }
  if (f) f.close();
  return ok;
}

void Screen::drawCover(const Tile& t) {
  uint32_t t0 = millis();
  if (!t.hasCover || !drawCoverFile(t)) {
    render(COVER, [this](Band& b) {
      drawStory(b, view_);
      keepUnderVolume(b);
    });
  }
  lastTileMs_ = millis() - t0;
}

void Screen::showStory(const Tile& t, int index, int count, int batteryPct, bool playing, float progress,
                       bool wifiOpen) {
  bool sameTile = story_ && tileId_ == t.id && tileCover_ == t.hasCover;
  view_.coverColor = colorForId(t.id);
  view_.title = cleanText(t.title);
  view_.titleOffset = 0;
  view_.number = index + 1;
  view_.total = count;
  view_.progress = progress;
  view_.playing = playing;
  view_.battery = batteryPct;
  view_.wifiOpen = wifiOpen;
  Scene scene = [this](Band& b) { drawStory(b, view_); };
  if (!story_) {  // the background around the cover
    render({0, 0, SCREEN_W, COVER.y}, scene);
    render({0, COVER.y, COVER.x, COVER.h}, scene);
    render({COVER.x + COVER.w, COVER.y, SCREEN_W - COVER.x - COVER.w, COVER.h}, scene);
  }
  if (!sameTile) drawCover(t);
  render({0, COVER.y + COVER.h, SCREEN_W, SCREEN_H - COVER.y - COVER.h}, scene);
  story_ = true;
  hold_ = -1;
  tileId_ = t.id;
  tileCover_ = t.hasCover;
  marquee_.start(textWidth(FONT_TITLE, view_.title), TITLE_ZONE.w, millis());
  // Volume knob being turned: the new cover has just painted over the bar.
  if (!sameTile && volumePos_ > 0) updateVolume(volumePos_, volumeSize_, volumeLevel_);
}

void Screen::updateVolume(float pos, float size, float level) {
  if (!story_) return;
  Rect box = volumeBox(pos, size), old = volumeBox_;
  volumeBox_ = box;
  volumePos_ = pos;
  volumeSize_ = size;
  volumeLevel_ = level;
  if (old.w > 0 && box.w > 0) {  // in one go: the old place and the new one
    int x0 = std::min(old.x, box.x), y0 = std::min(old.y, box.y);
    int x1 = std::max(old.x + old.w, box.x + box.w), y1 = std::max(old.y + old.h, box.y + box.h);
    box = {x0, y0, x1 - x0, y1 - y0};
  } else if (old.w > 0) {
    box = old;
  }
  if (box.w <= 0) return;
  render(box, [&](Band& b) {
    b.fill(sceneTheme().background);
    int x0 = std::max(b.x(), COVER.x), n = b.x() + b.w() - x0;
    for (int y = b.y(); n > 0 && y < b.y() + b.h(); y++)
      memcpy(b.row(y) + (x0 - b.x()), under + (y - VOLUME_ZONE.y) * UNDER_W + (x0 - COVER.x), n * sizeof(uint16_t));
    drawVolume(b, pos, size, level);
  });
}

void Screen::updateProgress(float progress) {
  if (!story_) return;
  int from = ballX(view_.progress), to = ballX(progress);
  view_.progress = progress;
  if (from != to) render(ballZone(from, to), [this](Band& b) { drawStory(b, view_); });
}

void Screen::updateTitle(uint32_t nowMs) {
  if (!story_) return;
  // One animation at a time: sound comes first.
  if (!marquee_.tick(nowMs, !on_ || volumePos_ > 0)) return;
  view_.titleOffset = marquee_.offset();
  render(TITLE_ZONE, [this](Band& b) { drawStory(b, view_); });
}

void Screen::updateStatus(int batteryPct, bool wifiOpen) {
  if (!story_ || (view_.battery == batteryPct && view_.wifiOpen == wifiOpen)) return;
  view_.battery = batteryPct;
  view_.wifiOpen = wifiOpen;
  render(STATUS_ZONE, [this](Band& b) { drawStory(b, view_); });
}

void Screen::showMessage(const std::string& title, const std::string& body) {
  showScene([&](Band& b) { drawMessage(b, title, body); });
}

void Screen::showEmpty() {
  showMessage(ui::EMPTY_TITLE, ui::EMPTY_BODY);
}

void Screen::showTransfer() { showMessage(ui::TRANSFER_TITLE, ui::TRANSFER_BODY); }

void Screen::showNoSd() { showMessage(ui::NO_SD_TITLE, ui::NO_SD_BODY); }

void Screen::showHold(float progress) {
  float from = hold_;
  if (from < 0) showScene([=](Band& b) { drawHold(b, progress); });
  else if (progress > from) render(holdZone(from, progress), [=](Band& b) { drawHold(b, progress); });
  hold_ = progress;
}

void Screen::showConnecting(const std::string& ssid) {
  showMessage(ui::CONNECTING_TITLE, cleanText(ssid).empty() ? std::string(ui::CONNECTING_BODY) : "to “" + ssid + "”");
}

// QR code: version 3 at most (53 characters), enough for the box's network and for its address.
static QrBits qrFor(const std::string& text) {
  QrBits q;
  uint8_t version = text.size() <= 32 ? 2 : 3;
  std::vector<uint8_t> modules(lgfx_qrcode_getBufferSize(version));
  QRCode code;
  if (text.size() > 53 || lgfx_qrcode_initText(&code, modules.data(), version, ECC_LOW, text.c_str()) < 0) return q;
  q.size = code.size;
  for (int y = 0; y < q.size; y++)
    for (int x = 0; x < q.size; x++)
      if (lgfx_qrcode_getModule(&code, x, y)) q.setDark(x, y);
  return q;
}

void Screen::showJoinBox(const std::string& apName, const std::string& password, WifiProblem problem) {
  QrBits q = qrFor("WIFI:T:WPA;S:" + apName + ";P:" + password + ";;");
  showScene([&](Band& b) { drawJoinStep(b, q, apName, password, problem); });
}

void Screen::showChooseWifi(WifiProblem problem) {
  showScene([=](Band& b) { drawChooseStep(b, problem); });
}

void Screen::showOpenPage(const std::string& ip, const std::string& name, const std::string& ssid) {
  QrBits q = qrFor("http://" + ip);
  std::string where = cleanText(ssid).empty() ? std::string(ui::ON_YOUR_WIFI) : "on WiFi “" + ssid + "”";
  showScene([&](Band& b) { drawQrStep(b, 3, ui::PAGE_TITLE, q, name, where, ui::CLOSE); });
}
