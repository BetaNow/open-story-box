#include "scenes.h"

#include <algorithm>
#include <cmath>

#include "marquee.h"
#include "screen_text.h"
#include "text.h"

namespace {

Model model = Model::Classic;

constexpr float PI_F = 3.14159265f;
constexpr int BAR_Y = 268, BALL_FROM = 54, BALL_TO = 206, BAR_END = 220;

void card(Band& b, int y, int h) { b.roundRect(8, y, 224, h, 18, sceneTheme().card); }

void centered(Band& b, const Font& f, int baseline, const std::u16string& s, uint16_t c) {
  std::u16string t = fitText(f, s, 212);  // always inside the card
  b.text(f, (SCREEN_W - textWidth(f, t)) / 2, baseline, t, c);
}

void title(Band& b, const StoryView& v) {
  int tw = textWidth(FONT_TITLE, v.title), x = TITLE_ZONE.x - v.titleOffset, base = 244;
  Band t = b.clipped(TITLE_ZONE.x, TITLE_ZONE.y, TITLE_ZONE.w, TITLE_ZONE.h);
  if (tw <= TITLE_ZONE.w) {
    t.text(FONT_TITLE, TITLE_ZONE.x, base, v.title, sceneTheme().ink);
    return;
  }
  int fadeL = std::min(16, v.titleOffset);
  t.text(FONT_TITLE, x, base, v.title, sceneTheme().ink, fadeL, 16);
  t.text(FONT_TITLE, x + tw + MARQUEE_GAP, base, v.title, sceneTheme().ink, fadeL, 16);
}

void playPause(Band& b, bool playing) {
  if (playing) {
    const float tri[] = {23, 263, 23, 273, 32.2f, 268};
    b.polygon(tri, 3, 2, sceneTheme().ink);
  } else {
    b.roundRect(21, 261, 5, 14, 2.5f, sceneTheme().ink);
    b.roundRect(30, 261, 5, 14, 2.5f, sceneTheme().ink);
  }
}

// The marker that shows how far the story is: all of it stays inside ballZone().
void marker(Band& b, float x, float y) {
  const Theme& t = sceneTheme();
  constexpr float TILT = -0.35f;
  switch (model) {
    case Model::Classic:  // a knob
      b.ellipse(x, y, 12.5f, 12.5f, 0, t.card);
      b.ellipse(x, y, 10, 10, 0, t.ink);
      b.ellipse(x, y, 4, 4, 0, t.card);
      break;
    case Model::Rugby: {  // a rugby ball and its lace
      b.ellipse(x, y, 16.5f, 11.5f, TILT, t.card);
      b.ellipse(x, y, 14, 9, TILT, t.ink);
      b.ellipse(x, y, 12, 7, TILT, C_WHITE);
      float s = std::sin(TILT), k = std::cos(TILT);
      auto lace = [&](float x0, float y0, float x1, float y1) {
        b.line(x + x0 * k - y0 * s, y + x0 * s + y0 * k, x + x1 * k - y1 * s, y + x1 * s + y1 * k, 1.6f, t.ink);
      };
      lace(-6, 0, 6, 0);
      for (float d : {-3.5f, 0.f, 3.5f}) lace(d, -2.4f, d, 2.4f);
      break;
    }
    case Model::Football: {  // a soccer ball: one black patch and its five seams
      b.ellipse(x, y, 13.5f, 13.5f, 0, t.card);
      b.ellipse(x, y, 11.5f, 11.5f, 0, t.ink);
      b.ellipse(x, y, 9.8f, 9.8f, 0, C_WHITE);
      float patch[10];
      for (int i = 0; i < 5; i++) {
        float a = -PI_F / 2 + i * 2 * PI_F / 5, c = std::cos(a), s = std::sin(a);
        patch[2 * i] = x + 3.8f * c;
        patch[2 * i + 1] = y + 3.8f * s;
        b.line(patch[2 * i], patch[2 * i + 1], x + 9.5f * c, y + 9.5f * s, 1.5f, t.ink);
      }
      b.polygon(patch, 5, 1, t.ink);
      break;
    }
    case Model::Space:  // a planet and its ring
      b.ellipse(x, y, 12, 12, 0, t.card);
      b.ellipse(x, y, 17.5f, 7, TILT, t.card);
      b.ellipse(x, y, 15.5f, 4.6f, TILT, t.ink);
      b.ellipse(x, y, 12.6f, 2.6f, TILT, t.card);
      b.ellipse(x, y, 9, 9, 0, C_ORANGE);
      break;
  }
}

// Playback bar: the marker moves up to the right edge.
void player(Band& b, float progress) {
  int bx = ballX(progress);
  b.roundRect(BALL_FROM - 6, BAR_Y - 4, BAR_END - BALL_FROM + 6, 8, 4, sceneTheme().track);
  b.roundRect(BALL_FROM - 6, BAR_Y - 4, bx - BALL_FROM + 12, 8, 4, sceneTheme().fill);
  marker(b, bx, BAR_Y);
}

void battery(Band& b, int pct) {
  constexpr int X = 188, Y = 289;
  uint16_t c = pct >= 0 && pct < 15 ? C_RED : sceneTheme().ink;
  b.roundRect(X, Y, 28, 15, 5.5f, c);
  b.roundRect(X + 2, Y + 2, 24, 11, 3.5f, sceneTheme().card);
  b.roundRect(X + 29, Y + 5, 3, 5, 1.5f, c);
  if (pct > 0) b.roundRect(X + 4, Y + 4, std::max(3, 20 * std::min(pct, 100) / 100), 7, 2, c);
}

// WiFi waves: a dot and `n` arcs above it.
void wifiSign(Band& b, float cx, float cy, float step, int n, float width, uint16_t c) {
  for (int i = 1; i <= n; i++) b.arc(cx, cy, i * step, width, -PI_F * .75f, -PI_F * .25f, c);
  b.ellipse(cx, cy, width * .75f, width * .75f, 0, c);
}

// Progress through the three steps, at the top of the screen.
void stepBars(Band& b, int step) {
  for (int i = 0; i < 3; i++) b.roundRect(16 + i * 71, 12, 66, 6, 3, i < step ? sceneTheme().card : sceneTheme().backgroundEmpty);
}

constexpr float RING_X = 120, RING_Y = 108, RING_R = 78, RING_W = 14;

}  // namespace

void setSceneModel(Model m) { model = m; }
const Theme& sceneTheme() { return themeFor(model); }

std::u16string fitText(const Font& f, const std::u16string& s, int width) {
  if (textWidth(f, s) <= width) return s;
  std::u16string t = s;
  while (!t.empty() && textWidth(f, t + u'…') > width) t.pop_back();
  return t + u'…';
}

int ballX(float progress) {
  float p = std::min(1.f, std::max(0.f, progress));
  return BALL_FROM + (int)(p * (BALL_TO - BALL_FROM) + 0.5f);
}

Rect ballZone(int fromX, int toX) {
  int x0 = std::min(fromX, toX) - 18, x1 = std::max(fromX, toX) + 18;
  return {x0, BAR_Y - 14, x1 - x0, 28};
}

void drawStory(Band& b, const StoryView& v) {
  b.fill(sceneTheme().background);
  b.roundRect(COVER.x, COVER.y, COVER.w, COVER.h, COVER_RADIUS, v.coverColor);
  card(b, 214, 98);
  title(b, v);
  playPause(b, v.playing);
  player(b, v.progress);
  int x = b.text(FONT_SMALL, 20, 302, cleanText(std::to_string(v.number)), sceneTheme().ink);
  b.text(FONT_SMALL, x, 302, u" / " + cleanText(std::to_string(v.total)), sceneTheme().inkSoft);
  if (v.wifiOpen) wifiSign(b, 170, 302, 5.5f, 2, 2.6f, sceneTheme().ink);
  battery(b, v.battery);
}

constexpr float HUD_W = 36, HUD_H = 136, HUD_Y = 112;
static float hudX(float pos) { return -24 + pos * 72; }

Rect volumeBox(float pos, float size) {
  if (pos <= 0) return {0, 0, 0, 0};
  float hw = HUD_W / 2 * size + 1, hh = HUD_H / 2 * size + 1, cx = hudX(pos);
  int x0 = std::max(VOLUME_ZONE.x, (int)std::floor(cx - hw)), x1 = std::min(VOLUME_ZONE.x + VOLUME_ZONE.w, (int)std::ceil(cx + hw));
  int y0 = std::max(VOLUME_ZONE.y, (int)std::floor(HUD_Y - hh));
  int y1 = std::min(VOLUME_ZONE.y + VOLUME_ZONE.h, (int)std::ceil(HUD_Y + hh));
  return {x0, y0, std::max(0, x1 - x0), y1 - y0};
}

void drawVolume(Band& b, float pos, float size, float level) {
  if (pos <= 0) return;
  constexpr float W = HUD_W, H = HUD_H;
  float cx = hudX(pos), cy = HUD_Y;
  auto X = [=](float v) { return cx + (v - W / 2) * size; };
  auto Y = [=](float v) { return cy + (v - H / 2) * size; };
  auto pill = [&](Band& to, uint16_t c, float alpha) { to.roundRect(X(0), Y(0), W * size, H * size, W / 2 * size, c, alpha); };
  level = std::min(1.f, std::max(0.f, level));
  int split = (int)std::lround(Y(H * (1 - level)));  // above: empty; below: filled
  Band top = b.clipped(0, 0, SCREEN_W, split), bottom = b.clipped(0, split, SCREEN_W, SCREEN_H);
  pill(top, C_HUD, .62f);
  pill(bottom, sceneTheme().card, 1);

  uint16_t c = level > .18f ? sceneTheme().hudInk : C_WHITE;
  float y = H - 19, a = 9;
  const float speaker[] = {X(a), Y(y - 3), X(a + 4), Y(y - 3), X(a + 9), Y(y - 7),
                           X(a + 9), Y(y + 7), X(a + 4), Y(y + 3), X(a), Y(y + 3)};
  b.polygon(speaker, 6, size, c);
  if (level > .02f) b.arc(X(a + 9), Y(y), 5 * size, 2 * size, -.8f, .8f, c);
  if (level > .5f) b.arc(X(a + 9), Y(y), 9 * size, 2 * size, -.8f, .8f, c);
}

void drawMessage(Band& b, const std::string& title, const std::string& body) {
  constexpr int PAD = 24, TITLE_STEP = 32, BODY_STEP = 24, GAP = 10;
  auto titleLines = wrapText(FONT_TITLE, cleanText(title), 200), bodyLines = wrapText(FONT_BODY, cleanText(body), 196);
  int h = 2 * PAD + (int)titleLines.size() * TITLE_STEP + GAP + (int)bodyLines.size() * BODY_STEP;
  int y = (SCREEN_H - h) / 2;
  b.fill(sceneTheme().background);
  card(b, y, h);
  y += PAD;
  for (const auto& l : titleLines) {
    centered(b, FONT_TITLE, y + 24, l, sceneTheme().ink);
    y += TITLE_STEP;
  }
  y += GAP;
  for (const auto& l : bodyLines) {
    centered(b, FONT_BODY, y + 17, l, sceneTheme().inkSoft);
    y += BODY_STEP;
  }
}

void drawHold(Band& b, float progress) {
  b.fill(sceneTheme().background);
  b.arc(RING_X, RING_Y, RING_R, RING_W, -PI_F, PI_F, sceneTheme().backgroundEmpty);
  if (progress > 0)
    b.arc(RING_X, RING_Y, RING_R, RING_W, -PI_F / 2, -PI_F / 2 + 2 * PI_F * std::min(1.f, progress), sceneTheme().card);
  wifiSign(b, RING_X, RING_Y + 24, 14, 3, 7, sceneTheme().card);
  card(b, 214, 98);
  centered(b, FONT_TITLE, 257, cleanText(ui::HOLD_TITLE), sceneTheme().ink);
  centered(b, FONT_BODY, 287, cleanText(ui::HOLD_BODY), sceneTheme().inkSoft);
}

Rect holdZone(float from, float to) {
  float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
  for (int i = 0; i <= 32; i++) {
    float a = -PI_F / 2 + 2 * PI_F * (from + (to - from) * i / 32);
    float x = RING_X + RING_R * std::cos(a), y = RING_Y + RING_R * std::sin(a);
    x0 = std::min(x0, x);
    x1 = std::max(x1, x);
    y0 = std::min(y0, y);
    y1 = std::max(y1, y);
  }
  constexpr float M = RING_W / 2 + 3;
  int ix = (int)std::floor(x0 - M), iy = (int)std::floor(y0 - M);
  return {ix, iy, (int)std::ceil(x1 + M) - ix, (int)std::ceil(y1 + M) - iy};
}

void drawQrStep(Band& b, int step, const std::string& title, const QrBits& q, const std::string& line1,
                const std::string& line2, const std::string& foot, bool warn) {
  b.fill(sceneTheme().background);
  stepBars(b, step);
  card(b, 30, 282);
  centered(b, FONT_TITLE, 63, cleanText(title), warn ? C_RED : sceneTheme().ink);
  if (q.size > 0) {
    int px = 150 / q.size, side = px * q.size, x0 = (SCREEN_W - side) / 2, y0 = 78 + (150 - side) / 2;
    for (int y = 0; y < q.size; y++)
      for (int x = 0; x < q.size; x++)
        if (q.dark(x, y)) b.clipped(x0 + x * px, y0 + y * px, px, px).fill(C_BLACK);
  }
  centered(b, FONT_SMALL, 250, cleanText(line1), sceneTheme().ink);
  centered(b, FONT_SMALL, 272, cleanText(line2), sceneTheme().ink);
  centered(b, FONT_SMALL, 298, cleanText(foot), warn ? C_RED : sceneTheme().inkSoft);
}

const char* problemText(WifiProblem p) {
  return p == WifiProblem::Password ? ui::PASSWORD_REFUSED : ui::WIFI_UNREACHABLE;
}

void drawJoinStep(Band& b, const QrBits& q, const std::string& apName, const std::string& password,
                  WifiProblem problem) {
  bool failed = problem != WifiProblem::None;
  drawQrStep(b, 1, failed ? ui::JOIN_FAILED_TITLE : ui::JOIN_TITLE, q, "WiFi: " + apName, "Password: " + password,
             failed ? problemText(problem) : ui::CLOSE, failed);
}

void drawChooseStep(Band& b, WifiProblem problem) {
  b.fill(sceneTheme().background);
  stepBars(b, 2);
  card(b, 30, 282);
  bool failed = problem != WifiProblem::None, password = problem == WifiProblem::Password;
  const char* top = !failed ? ui::CHOOSE_TOP : password ? ui::PASSWORD_TOP : ui::UNREACHABLE_TOP;
  const char* bottom = !failed ? ui::CHOOSE_BOTTOM : password ? ui::PASSWORD_BOTTOM : ui::UNREACHABLE_BOTTOM;
  centered(b, FONT_TITLE, 62, cleanText(top), failed ? C_RED : sceneTheme().ink);
  centered(b, FONT_TITLE, 91, cleanText(bottom), failed ? C_RED : sceneTheme().ink);
  int y = 106;
  for (int i = 0; i < 4; i++) {
    int lines = ui::CHOOSE_ROWS[i][1] ? 2 : 1, h = lines * 21;
    b.ellipse(36, y + h / 2.f + 1, 13, 13, 0, sceneTheme().ink);
    std::u16string n = cleanText(std::to_string(i + 1));
    b.text(FONT_SMALL, 36 - textWidth(FONT_SMALL, n) / 2, y + h / 2 + 7, n, sceneTheme().card);
    for (int k = 0; k < lines; k++) b.text(FONT_BODY, 58, y + 17 + k * 21, cleanText(ui::CHOOSE_ROWS[i][k]), sceneTheme().ink);
    y += h + 9;
  }
}
