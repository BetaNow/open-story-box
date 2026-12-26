// Draws the box's screens on a computer, with the same code as the box (see preview.sh).
#include <band.h>
#include <marquee.h>
#include <scenes.h>
#include <screen_text.h>
#include <text.h>

#include <cstdio>
#include <functional>
#include <vector>

#include "lgfx_qrcode.h"

static std::vector<std::vector<uint16_t>> screens;

static void shot(const std::function<void(Band&)>& scene) {
  std::vector<uint16_t> px(SCREEN_W * SCREEN_H);
  for (int y = 0; y < SCREEN_H; y += 16) {
    Band b(px.data() + y * SCREEN_W, 0, y, SCREEN_W, 16);
    scene(b);
  }
  screens.push_back(px);
}

static QrBits qr(const char* text, int version) {
  QRCode code;
  std::vector<uint8_t> modules(lgfx_qrcode_getBufferSize(version));
  QrBits q;
  if (lgfx_qrcode_initText(&code, modules.data(), version, ECC_LOW, text) < 0) return q;
  q.size = code.size;
  for (int y = 0; y < q.size; y++)
    for (int x = 0; x < q.size; x++)
      if (lgfx_qrcode_getModule(&code, x, y)) q.setDark(x, y);
  return q;
}

int main(int argc, char** argv) {
  Model model = Model::Classic;
  if (argc > 2 && !modelFromId(argv[2], model)) return fprintf(stderr, "unknown model: %s\n", argv[2]), 1;
  setSceneModel(model);
  StoryView v;
  v.title = cleanText("Goldilocks");
  v.coverColor = 0xFFE0;
  v.number = 14;
  v.total = 32;
  v.progress = .38f;
  v.playing = true;
  v.battery = 75;
  shot([&](Band& b) { drawStory(b, v); });
  StoryView l = v;
  l.title = cleanText("The three little pigs and the really big bad wolf");
  l.coverColor = 0xFD20;
  l.wifiOpen = true;
  shot([&](Band& b) { drawStory(b, l); drawVolume(b, 1, 1, .45f); });
  l.titleOffset = marqueeOffset(textWidth(FONT_TITLE, l.title), TITLE_ZONE.w, 9000);
  l.playing = false;
  l.battery = 8;
  l.progress = 1;
  shot([&](Band& b) { drawStory(b, l); drawVolume(b, .55f, .7f, .8f); });
  StoryView n = v;
  n.title = cleanText("🐺🐺");
  n.coverColor = 0x001F;
  n.number = 128;
  n.total = 199;
  n.progress = 0;
  n.battery = 100;
  shot([&](Band& b) { drawStory(b, n); });
  shot([](Band& b) { drawMessage(b, ui::EMPTY_TITLE, ui::EMPTY_BODY); });
  shot([](Band& b) { drawMessage(b, ui::TRANSFER_TITLE, ui::TRANSFER_BODY); });
  shot([](Band& b) { drawMessage(b, ui::NO_SD_TITLE, ui::NO_SD_BODY); });
  shot([](Band& b) { drawMessage(b, ui::CONNECTING_TITLE, ui::CONNECTING_BODY); });
  shot([](Band& b) { drawHold(b, .6f); });
  QrBits join = qr("WIFI:T:WPA;S:Open-Story-Box;P:48271935;;", 3), page = qr("http://192.0.2.42", 2);
  shot([&](Band& b) { drawJoinStep(b, join, "Open-Story-Box", "48271935", WifiProblem::None); });
  shot([&](Band& b) { drawJoinStep(b, join, "Open-Story-Box", "48271935", WifiProblem::Unreachable); });
  shot([](Band& b) { drawChooseStep(b, WifiProblem::None); });
  shot([](Band& b) { drawChooseStep(b, WifiProblem::Password); });
  shot([](Band& b) { drawChooseStep(b, WifiProblem::Unreachable); });
  shot([&](Band& b) { drawQrStep(b, 3, ui::PAGE_TITLE, page, "story-box.local", "on WiFi “Home”", ui::CLOSE); });

  // Sheet: 4 screens per row, PPM format.
  constexpr int COLS = 4, GAP = 12;
  int rows = ((int)screens.size() + COLS - 1) / COLS;
  int w = COLS * (SCREEN_W + GAP) + GAP, h = rows * (SCREEN_H + GAP) + GAP;
  std::vector<uint8_t> out(w * h * 3, 60);
  for (size_t i = 0; i < screens.size(); i++)
    for (int y = 0; y < SCREEN_H; y++)
      for (int x = 0; x < SCREEN_W; x++) {
        uint16_t c = screens[i][y * SCREEN_W + x];
        uint8_t* p = &out[((GAP + (i / COLS) * (SCREEN_H + GAP) + y) * w + GAP + (i % COLS) * (SCREEN_W + GAP) + x) * 3];
        p[0] = (c >> 11) * 255 / 31;
        p[1] = (c >> 5 & 63) * 255 / 63;
        p[2] = (c & 31) * 255 / 31;
      }
  FILE* f = fopen(argc > 1 ? argv[1] : "preview.ppm", "wb");
  if (!f) return 1;
  fprintf(f, "P6\n%d %d\n255\n", w, h);
  fwrite(out.data(), 1, out.size(), f);
  fclose(f);
}
