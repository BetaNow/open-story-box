#include <unity.h>
#include <scenes.h>
#include <screen_text.h>
#include <text.h>
#include <theme.h>

#include <algorithm>
#include <cmath>
#include <functional>
#include <vector>

constexpr Model MODELS[] = {Model::Classic, Model::Rugby, Model::Football, Model::Space};

void setUp() { setSceneModel(Model::Classic); }
void tearDown() {}

using Scene = std::function<void(Band&)>;
constexpr int W = 240, H = 320;

static std::vector<uint16_t> render(const Scene& scene, int bandH) {
  std::vector<uint16_t> px(W * H, 0);
  for (int y = 0; y < H; y += bandH) {
    int h = H - y < bandH ? H - y : bandH;
    Band b(px.data() + y * W, 0, y, W, h);
    scene(b);
  }
  return px;
}
static StoryView story(const std::string& title) {
  StoryView v;
  v.title = cleanText(title);
  v.number = 14;
  v.total = 32;
  v.progress = 0.38f;
  v.playing = true;
  v.battery = 60;
  return v;
}
static QrBits checker() {
  QrBits q;
  q.size = 29;
  for (int y = 0; y < 29; y++) for (int x = 0; x < 29; x++) if ((x + y) % 2) q.setDark(x, y);
  return q;
}
static std::vector<Scene> allScenes() {
  StoryView longTitle = story("The three little pigs and the really big bad wolf");
  longTitle.titleOffset = 120;
  longTitle.playing = false;
  longTitle.wifiOpen = true;
  longTitle.battery = 8;
  StoryView odd = story("🐺🐺");
  odd.number = 128;
  odd.total = 199;
  odd.progress = 7;
  odd.battery = -1;
  QrBits q = checker();
  return {
      [=](Band& b) { drawStory(b, story("The moon")); },
      [=](Band& b) { drawStory(b, longTitle); },
      [=](Band& b) { drawStory(b, odd); },
      [=](Band& b) { drawMessage(b, ui::NO_SD_TITLE, ui::NO_SD_BODY); },
      [=](Band& b) { drawMessage(b, "", ""); },
      [=](Band& b) { drawHold(b, 0.6f); },
      [=](Band& b) { drawQrStep(b, 1, ui::JOIN_TITLE, q, "WiFi: Open-Story-Box", "Password: 48271935", ""); },
      [=](Band& b) { drawChooseStep(b, WifiProblem::None); },
      [=](Band& b) { drawChooseStep(b, WifiProblem::Password); },
      [=](Band& b) { drawVolume(b, 1, 1, .5f); },
      [=](Band& b) { drawVolume(b, .4f, .6f, .02f); },
  };
}

void test_same_pixels_whole_or_in_bands() {
  for (const Scene& s : allScenes()) {
    auto whole = render(s, H);
    TEST_ASSERT_TRUE(whole == render(s, 16));
    TEST_ASSERT_TRUE(whole == render(s, 7));
  }
}
// A piece redrawn on its own must fit exactly into the screen already shown.
void test_same_pixels_in_a_small_window() {
  auto scene = allScenes()[1];
  auto whole = render(scene, H);
  std::vector<uint16_t> part(41 * 13);
  Band b(part.data(), 101, 259, 41, 13);
  scene(b);
  for (int y = 0; y < 13; y++) for (int x = 0; x < 41; x++)
    TEST_ASSERT_EQUAL_HEX16(whole[(259 + y) * W + 101 + x], part[y * 41 + x]);
}
void test_story_colors_and_places() {
  auto px = render(allScenes()[0], H);
  uint16_t background = themeFor(Model::Classic).background;
  TEST_ASSERT_EQUAL_HEX16(background, px[0]);
  TEST_ASSERT_EQUAL_HEX16(background, px[8 * W + 4]);
  TEST_ASSERT_EQUAL_HEX16(themeFor(Model::Classic).card, px[220 * W + 120]);
  TEST_ASSERT_EQUAL_HEX16(background, px[214 * W + 8]);  // rounded corner of the card
}
// Each model paints the screen the color of its shell, on every screen.
void test_every_model_has_its_background() {
  const uint16_t expected[] = {rgb565({0x2C, 0x2F, 0x34}), rgb565({0x00, 0x3F, 0x02}), rgb565({0x16, 0x4A, 0x10}),
                               rgb565({0x12, 0x1A, 0x42})};
  auto scenes = allScenes();
  scenes.resize(scenes.size() - 2);  // the volume bar alone has no background
  for (int i = 0; i < 4; i++) {
    setSceneModel(MODELS[i]);
    TEST_ASSERT_EQUAL_HEX16(expected[i], themeFor(MODELS[i]).background);
    TEST_ASSERT_EQUAL_HEX16(expected[i], sceneTheme().background);
    for (const Scene& s : scenes) TEST_ASSERT_EQUAL_HEX16(expected[i], render(s, H)[0]);
  }
}
// Contrast between two screen colors (WCAG formula).
static float light(uint16_t c) {
  auto lin = [](float v) { return v <= .04045f ? v / 12.92f : std::pow((v + .055f) / 1.055f, 2.4f); };
  return .2126f * lin((c >> 11) / 31.f) + .7152f * lin((c >> 5 & 63) / 63.f) + .0722f * lin((c & 31) / 31.f);
}
static float contrast(uint16_t a, uint16_t b) {
  float x = light(a), y = light(b);
  return (std::max(x, y) + .05f) / (std::min(x, y) + .05f);
}
// WiFi ring and steps: the empty part shows on the background, and the filled part stands out from it.
void test_empty_parts_stand_out() {
  for (Model m : MODELS) {
    const Theme& t = themeFor(m);
    TEST_ASSERT_TRUE_MESSAGE(contrast(t.backgroundEmpty, t.background) > 1.6f, modelId(m));
    TEST_ASSERT_TRUE_MESSAGE(contrast(t.card, t.backgroundEmpty) > 3, modelId(m));
  }
}
// Text on the card: 4.5 is the usual minimum for small text.
void test_text_is_readable_on_every_model() {
  for (Model m : MODELS) {
    const Theme& t = themeFor(m);
    TEST_ASSERT_TRUE_MESSAGE(contrast(t.ink, t.card) > 7, modelId(m));
    TEST_ASSERT_TRUE_MESSAGE(contrast(t.inkSoft, t.card) > 4.5f, modelId(m));
    TEST_ASSERT_TRUE_MESSAGE(contrast(t.fill, t.track) > 3, modelId(m));
    TEST_ASSERT_TRUE_MESSAGE(contrast(t.hudInk, t.card) > 7, modelId(m));
  }
}
// No posts at the ends of the bar: it goes up to the right margin.
void test_bar_reaches_the_right_margin_without_posts() {
  StoryView v = story("The moon");
  v.progress = 0;
  auto px = render([&](Band& b) { drawStory(b, v); }, H);
  for (int y = 254; y < 262; y++)
    for (int x = 90; x < 232; x++) TEST_ASSERT_EQUAL_HEX16(themeFor(Model::Classic).card, px[y * W + x]);
  TEST_ASSERT_EQUAL_HEX16(themeFor(Model::Classic).track, px[268 * W + 217]);
  TEST_ASSERT_EQUAL_HEX16(themeFor(Model::Classic).card, px[268 * W + 221]);
}
void test_ball_moves_with_progress_and_is_clamped() {
  TEST_ASSERT_EQUAL_INT(ballX(0), ballX(-3));
  TEST_ASSERT_EQUAL_INT(ballX(1), ballX(7));
  TEST_ASSERT_EQUAL_INT(54, ballX(0));  // clear of the play triangle
  TEST_ASSERT_EQUAL_INT(206, ballX(1));  // the ball's edge ends below the battery's edge
  TEST_ASSERT_TRUE(ballX(.5f) > ballX(.4f));
}
// Zones redrawn on their own: nothing may change outside them.
static void checkOnlyChangesIn(const StoryView& a, const StoryView& b, const Rect& r) {
  auto pa = render([&](Band& x) { drawStory(x, a); }, H), pb = render([&](Band& x) { drawStory(x, b); }, H);
  TEST_ASSERT_FALSE(pa == pb);
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++)
    if (x < r.x || x >= r.x + r.w || y < r.y || y >= r.y + r.h) TEST_ASSERT_EQUAL_HEX16(pa[y * W + x], pb[y * W + x]);
}
static void checkDirtyZones() {
  StoryView a = story("The three little pigs and the really big bad wolf"), b = a;
  b.progress = .55f;
  checkOnlyChangesIn(a, b, ballZone(ballX(a.progress), ballX(b.progress)));
  b = a;
  b.titleOffset = 40;
  checkOnlyChangesIn(a, b, TITLE_ZONE);
  b = a;
  b.battery = 5;
  b.wifiOpen = true;
  checkOnlyChangesIn(a, b, STATUS_ZONE);
}
void test_dirty_zones_cover_all_changes() {  // each model has its own playback marker
  for (Model m : MODELS) {
    setSceneModel(m);
    checkDirtyZones();
  }
}
// The markers differ, and stay away from the bottom line of the card.
void test_every_model_has_its_marker() {
  std::vector<std::vector<uint16_t>> seen;
  for (Model m : MODELS) {
    setSceneModel(m);
    StoryView v = story("The moon");
    auto px = render([&](Band& b) { drawStory(b, v); }, H);
    std::vector<uint16_t> shape;  // on the card or not: the colors alone are not enough
    Rect r = ballZone(ballX(v.progress), ballX(v.progress));
    for (int y = r.y; y < r.y + r.h; y++)
      for (int x = r.x; x < r.x + r.w; x++) shape.push_back(px[y * W + x] == themeFor(m).card);
    for (const auto& other : seen) TEST_ASSERT_FALSE_MESSAGE(shape == other, modelId(m));
    seen.push_back(shape);
  }
}
void test_volume_zone_contains_the_bar() {
  for (float pos : {0.f, .3f, .72f, 1.f}) for (float size : {.6f, 1.f, 1.04f}) {
    std::vector<uint16_t> px(W * H, 0x0568);
    Band b(px.data(), 0, 0, W, H);
    drawVolume(b, pos, size, .5f);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++)
      if (x < VOLUME_ZONE.x || x >= VOLUME_ZONE.x + VOLUME_ZONE.w || y < VOLUME_ZONE.y || y >= VOLUME_ZONE.y + VOLUME_ZONE.h)
        TEST_ASSERT_EQUAL_HEX16(0x0568, px[y * W + x]);
  }
}
void test_volume_box_is_tight_around_the_bar() {
  for (float pos : {.1f, .3f, .72f, 1.f}) for (float size : {.6f, 1.f, 1.04f}) {
    std::vector<uint16_t> px(W * H, 0x0568);
    Band b(px.data(), 0, 0, W, H);
    drawVolume(b, pos, size, .5f);
    Rect r = volumeBox(pos, size);
    TEST_ASSERT_TRUE(r.x >= 0 && r.w >= 0 && r.w <= 44 && r.h <= 146);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++)
      if (x < r.x || x >= r.x + r.w || y < r.y || y >= r.y + r.h) TEST_ASSERT_EQUAL_HEX16(0x0568, px[y * W + x]);
  }
}
void test_volume_hidden_draws_nothing() {
  std::vector<uint16_t> px(W * H, 0x0568);
  Band b(px.data(), 0, 0, W, H);
  drawVolume(b, 0, .6f, 1);
  for (uint16_t p : px) TEST_ASSERT_EQUAL_HEX16(0x0568, p);
}
void test_hold_zone_covers_ring_growth() {
  auto pa = render([](Band& b) { drawHold(b, .30f); }, H), pb = render([](Band& b) { drawHold(b, .36f); }, H);
  Rect r = holdZone(.30f, .36f);
  TEST_ASSERT_TRUE(r.w < 120 && r.h < 120);
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++)
    if (x < r.x || x >= r.x + r.w || y < r.y || y >= r.y + r.h) TEST_ASSERT_EQUAL_HEX16(pa[y * W + x], pb[y * W + x]);
}
void test_qr_modules_are_square_and_black_on_card() {
  auto px = render(allScenes()[6], H);
  int black = 0;
  for (uint16_t p : px) black += p == 0x0000;
  TEST_ASSERT_EQUAL_INT((29 * 29 / 2) * 25, black);  // 420 squares of 5 × 5
}

void test_fit_text() {
  TEST_ASSERT_TRUE(fitText(FONT_SMALL, u"House", 200) == u"House");
  TEST_ASSERT_TRUE(fitText(FONT_SMALL, u"", 200) == u"");
  std::u16string cut = fitText(FONT_SMALL, u"A very, very, very long WiFi name indeed", 120);
  TEST_ASSERT_TRUE(cut.back() == u'…' && cut.size() > 5);
  TEST_ASSERT_TRUE(textWidth(FONT_SMALL, cut) <= 120);
}
void test_long_wifi_name_stays_in_card() {
  auto px = render([](Band& b) { drawQrStep(b, 3, ui::PAGE_TITLE, QrBits(), "story-box.local",
                                            "on WiFi “Network-MMMMMMMMMMMMMMMMMMMMMM”", ""); }, H);
  for (int y = 255; y < 280; y++) {
    TEST_ASSERT_EQUAL_HEX16(themeFor(Model::Classic).card, px[y * W + 12]);
    TEST_ASSERT_EQUAL_HEX16(themeFor(Model::Classic).card, px[y * W + 227]);
  }
}

// Failed connection: shown in red on steps 1 and 2, without leaving the card.
int redPixels(const std::vector<uint16_t>& px, int y0, int y1) {
  int n = 0;
  for (int i = y0 * W; i < y1 * W; i++) n += px[i] == C_RED;
  return n;
}
void test_problem_is_red_on_both_steps() {
  for (WifiProblem p : {WifiProblem::None, WifiProblem::Password, WifiProblem::Unreachable}) {
    auto join = render([=](Band& b) { drawJoinStep(b, QrBits(), "Open-Story-Box", "48271935", p); }, H);
    auto choose = render([=](Band& b) { drawChooseStep(b, p); }, H);
    bool red = p != WifiProblem::None;
    TEST_ASSERT_EQUAL(red, redPixels(join, 35, 75) > 50);
    TEST_ASSERT_EQUAL(red, redPixels(join, 280, 305) > 50);
    TEST_ASSERT_EQUAL(red, redPixels(choose, 35, 100) > 50);
    for (int y = 40; y < 300; y++) TEST_ASSERT_EQUAL_HEX16(themeFor(Model::Classic).card, join[y * W + 12]);
  }
}
void test_problem_texts_are_not_cut() {
  for (WifiProblem p : {WifiProblem::Password, WifiProblem::Unreachable})
    TEST_ASSERT_TRUE(textWidth(FONT_SMALL, cleanText(problemText(p))) <= 212);
}

// Every fixed screen text fits its place: nothing is cut, no word is broken, no character is missing.
static void fitsLine(const Font& f, const char* s, int width) {
  size_t chars = 0;
  for (const char* p = s; *p; p++) chars += (*p & 0xC0) != 0x80;
  std::u16string t = cleanText(s);
  TEST_ASSERT_EQUAL_MESSAGE(chars, t.size(), s);
  TEST_ASSERT_TRUE_MESSAGE(fitText(f, t, width) == t, s);
}
// Same widths as drawMessage: wrapped at 200 and 196 px, in a card that stays on screen.
static size_t wrappedLines(const Font& f, const char* s, int width) {
  auto lines = wrapText(f, cleanText(s), width);
  std::u16string joined;
  for (const auto& l : lines) {
    TEST_ASSERT_TRUE_MESSAGE(fitText(f, l, 212) == l, s);
    if (!joined.empty()) joined += u' ';
    joined += l;
  }
  TEST_ASSERT_TRUE_MESSAGE(joined == cleanText(s), s);
  return lines.size();
}
void test_english_texts_fit() {
  const char* messages[][2] = {{ui::EMPTY_TITLE, ui::EMPTY_BODY},
                               {ui::TRANSFER_TITLE, ui::TRANSFER_BODY},
                               {ui::NO_SD_TITLE, ui::NO_SD_BODY},
                               {ui::CONNECTING_TITLE, ui::CONNECTING_BODY}};
  for (const auto& m : messages) {
    size_t title = wrappedLines(FONT_TITLE, m[0], 200), body = wrappedLines(FONT_BODY, m[1], 196);
    TEST_ASSERT_TRUE_MESSAGE(2 * 24 + title * 32 + 10 + body * 24 <= 320, m[0]);
  }
  fitsLine(FONT_TITLE, ui::HOLD_TITLE, 212);
  fitsLine(FONT_BODY, ui::HOLD_BODY, 212);
  for (const char* s : {ui::JOIN_TITLE, ui::JOIN_FAILED_TITLE, ui::PAGE_TITLE, ui::CHOOSE_TOP, ui::CHOOSE_BOTTOM,
                        ui::PASSWORD_TOP, ui::PASSWORD_BOTTOM, ui::UNREACHABLE_TOP, ui::UNREACHABLE_BOTTOM})
    fitsLine(FONT_TITLE, s, 212);
  for (const char* s : {"WiFi: Open-Story-Box", "Password: 00000000", "story-box.local", ui::ON_YOUR_WIFI, ui::CLOSE,
                        problemText(WifiProblem::Password), problemText(WifiProblem::Unreachable)})
    fitsLine(FONT_SMALL, s, 212);
  for (const auto& row : ui::CHOOSE_ROWS)  // from x = 58 to the edge of the card
    for (const char* s : row)
      if (s) fitsLine(FONT_BODY, s, 168);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_english_texts_fit);
  RUN_TEST(test_problem_is_red_on_both_steps);
  RUN_TEST(test_problem_texts_are_not_cut);
  RUN_TEST(test_fit_text);
  RUN_TEST(test_long_wifi_name_stays_in_card);
  RUN_TEST(test_same_pixels_whole_or_in_bands);
  RUN_TEST(test_same_pixels_in_a_small_window);
  RUN_TEST(test_story_colors_and_places);
  RUN_TEST(test_every_model_has_its_background);
  RUN_TEST(test_every_model_has_its_marker);
  RUN_TEST(test_text_is_readable_on_every_model);
  RUN_TEST(test_empty_parts_stand_out);
  RUN_TEST(test_bar_reaches_the_right_margin_without_posts);
  RUN_TEST(test_ball_moves_with_progress_and_is_clamped);
  RUN_TEST(test_dirty_zones_cover_all_changes);
  RUN_TEST(test_volume_zone_contains_the_bar);
  RUN_TEST(test_volume_box_is_tight_around_the_bar);
  RUN_TEST(test_volume_hidden_draws_nothing);
  RUN_TEST(test_hold_zone_covers_ring_growth);
  RUN_TEST(test_qr_modules_are_square_and_black_on_card);
  return UNITY_END();
}
