#include <unity.h>
#include <band.h>
#include <font.h>

#include <cstring>
#include <vector>

void setUp() {}
void tearDown() {}

constexpr uint16_t BG = 0x1234, INK = 0xF81F, CANARY = 0xDEAD;

// A band of w × h placed at (x, y), surrounded by guard cells.
struct Sheet {
  int x, y, w, h;
  std::vector<uint16_t> px;
  Band band;
  Sheet(int x_, int y_, int w_, int h_)
      : x(x_), y(y_), w(w_), h(h_), px(w_ * h_ + 64, CANARY), band(px.data() + 32, x_, y_, w_, h_) { band.fill(BG); }
  uint16_t at(int sx, int sy) const { return px[32 + (sy - y) * w + sx - x]; }
  bool intact() const {
    for (int i = 0; i < 32; i++) if (px[i] != CANARY || px[px.size() - 1 - i] != CANARY) return false;
    return true;
  }
  int changed() const { int n = 0; for (int i = 0; i < w * h; i++) n += px[32 + i] != BG; return n; }
};

void test_blend_ends_are_exact() {
  TEST_ASSERT_EQUAL_HEX16(BG, blend565(BG, INK, 0));
  TEST_ASSERT_EQUAL_HEX16(INK, blend565(BG, INK, 32));
  TEST_ASSERT_EQUAL_HEX16(0x7BEF, blend565(0x0000, 0xFFFF, 16) & 0x7BEF);
}
void test_round_rect() {
  Sheet s(0, 0, 60, 40);
  s.band.roundRect(10, 5, 40, 30, 10, INK);
  TEST_ASSERT_EQUAL_HEX16(INK, s.at(30, 20));
  TEST_ASSERT_EQUAL_HEX16(INK, s.at(10, 20));  // right edge, sharp
  TEST_ASSERT_EQUAL_HEX16(INK, s.at(49, 20));
  TEST_ASSERT_EQUAL_HEX16(INK, s.at(30, 5));
  TEST_ASSERT_EQUAL_HEX16(BG, s.at(9, 20));
  TEST_ASSERT_EQUAL_HEX16(BG, s.at(50, 20));
  TEST_ASSERT_EQUAL_HEX16(BG, s.at(10, 5));    // rounded corner
  TEST_ASSERT_EQUAL_HEX16(BG, s.at(49, 34));
}
void test_round_rect_translucent() {
  Sheet s(0, 0, 20, 20);
  s.band.roundRect(0, 0, 20, 20, 0, INK, 0.5f);
  TEST_ASSERT_EQUAL_HEX16(blend565(BG, INK, 16), s.at(10, 10));
}
void test_radius_larger_than_half_is_a_pill() {
  Sheet s(0, 0, 40, 10);
  s.band.roundRect(0, 0, 40, 8, 99, INK);
  TEST_ASSERT_EQUAL_HEX16(BG, s.at(0, 0));
  TEST_ASSERT_EQUAL_HEX16(INK, s.at(20, 0));
}
void test_empty_shapes_draw_nothing() {
  Sheet s(0, 0, 20, 20);
  s.band.roundRect(5, 5, 0, 10, 3, INK);
  s.band.roundRect(5, 5, -4, 10, 3, INK);
  TEST_ASSERT_EQUAL_INT(0, s.changed());
}
void test_ellipse_and_rotation() {
  Sheet s(0, 0, 60, 60);
  s.band.ellipse(30, 30, 20, 6, 1.5707963f, INK);  // turned a quarter turn: upright
  TEST_ASSERT_EQUAL_HEX16(INK, s.at(30, 14));
  TEST_ASSERT_EQUAL_HEX16(BG, s.at(14, 30));
}
void test_line_has_round_ends() {
  Sheet s(0, 0, 40, 20);
  s.band.line(10, 10, 30, 10, 6, INK);
  TEST_ASSERT_EQUAL_HEX16(INK, s.at(20, 8));
  TEST_ASSERT_EQUAL_HEX16(INK, s.at(8, 10));  // the end sticks out by one radius
  TEST_ASSERT_EQUAL_HEX16(BG, s.at(7, 7));
  TEST_ASSERT_EQUAL_HEX16(BG, s.at(20, 5));
}
void test_arc_quarter() {
  Sheet s(0, 0, 60, 60);
  s.band.arc(30, 30, 20, 4, 0, 1.5707963f, INK);  // from the right down to the bottom
  TEST_ASSERT_EQUAL_HEX16(INK, s.at(43, 43));
  TEST_ASSERT_EQUAL_HEX16(BG, s.at(15, 15));
  TEST_ASSERT_EQUAL_HEX16(BG, s.at(30, 30));
}
void test_arc_full_turn() {
  Sheet s(0, 0, 60, 60);
  s.band.arc(30, 30, 20, 4, -1.5707963f, -1.5707963f + 6.2831853f, INK);
  TEST_ASSERT_EQUAL_HEX16(INK, s.at(10, 30));
  TEST_ASSERT_EQUAL_HEX16(INK, s.at(49, 30));
  TEST_ASSERT_EQUAL_HEX16(INK, s.at(30, 49));
}
void test_polygon() {
  Sheet s(0, 0, 40, 40);
  const float tri[] = {10, 10, 10, 30, 30, 20};
  s.band.polygon(tri, 3, 0, INK);
  TEST_ASSERT_EQUAL_HEX16(INK, s.at(15, 20));
  TEST_ASSERT_EQUAL_HEX16(BG, s.at(28, 12));
  TEST_ASSERT_EQUAL_HEX16(BG, s.at(8, 20));
  s.band.polygon(tri, 3, 3, INK);  // widened by 3 px, round corners
  TEST_ASSERT_EQUAL_HEX16(INK, s.at(8, 20));
}
void test_outside_round_rect_only_touches_corners() {
  Sheet s(0, 0, 40, 40);
  s.band.outsideRoundRect(5, 5, 30, 30, 10, INK);
  TEST_ASSERT_EQUAL_HEX16(INK, s.at(5, 5));
  TEST_ASSERT_EQUAL_HEX16(INK, s.at(34, 34));
  TEST_ASSERT_EQUAL_HEX16(BG, s.at(20, 5));
  TEST_ASSERT_EQUAL_HEX16(BG, s.at(20, 20));
  TEST_ASSERT_EQUAL_HEX16(BG, s.at(2, 2));  // outside the rectangle: untouched
}
void test_text_draws_and_stays_in_clip() {
  Sheet s(0, 0, 100, 40);
  s.band.clipped(20, 0, 30, 40).text(FONT_TITLE, 5, 28, u"Mmmmmm", INK);
  bool inside = false;
  for (int y = 0; y < 40; y++)
    for (int x = 0; x < 100; x++) {
      if (x < 20 || x >= 50) TEST_ASSERT_EQUAL_HEX16(BG, s.at(x, y));
      else inside |= s.at(x, y) == INK;
    }
  TEST_ASSERT_TRUE(inside);
}
void test_text_returns_end_and_skips_unknown() {
  Sheet s(0, 0, 100, 40);
  int end = s.band.text(FONT_BODY, 10, 20, u"ab", INK);
  TEST_ASSERT_INT_WITHIN(1, 10 + textWidth(FONT_BODY, u"ab"), end);
  Sheet t(0, 0, 100, 40);
  TEST_ASSERT_EQUAL_INT(end, t.band.text(FONT_BODY, 10, 20, u"a\u4E00b", INK));
  TEST_ASSERT_TRUE(s.px == t.px);
}
void test_text_fades_at_edges() {
  Sheet s(0, 0, 100, 40);
  s.band.text(FONT_TITLE, 0, 28, u"MMMMMMMMM", INK, 16, 16);
  int left = 0, middle = 0;
  for (int y = 0; y < 40; y++) { left += s.at(0, y) == INK; for (int x = 40; x < 60; x++) middle += s.at(x, y) == INK; }
  TEST_ASSERT_EQUAL_INT(0, left);
  TEST_ASSERT_TRUE(middle > 0);
}
// Anything beyond the band is clipped, on all four sides.
void test_nothing_outside_the_band() {
  Sheet s(50, 60, 17, 16);
  for (int dx : {-40, 0, 40}) for (int dy : {-40, 0, 40}) {
    const float tri[] = {40.f + dx, 50.f + dy, 90.f + dx, 60.f + dy, 60.f + dx, 90.f + dy};
    s.band.roundRect(45 + dx, 55 + dy, 30, 30, 8, INK);
    s.band.ellipse(58 + dx, 68 + dy, 20, 10, .5f, INK);
    s.band.line(40 + dx, 50 + dy, 90 + dx, 90 + dy, 5, INK);
    s.band.arc(58 + dx, 68 + dy, 12, 5, 0, 6.2831853f, INK);
    s.band.polygon(tri, 3, 2, INK);
    s.band.text(FONT_TITLE, 45 + dx, 75 + dy, u"Loup", INK, 8, 8);
    s.band.outsideRoundRect(45 + dx, 55 + dy, 30, 30, 8, INK);
  }
  TEST_ASSERT_TRUE(s.intact());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_blend_ends_are_exact);
  RUN_TEST(test_round_rect);
  RUN_TEST(test_round_rect_translucent);
  RUN_TEST(test_radius_larger_than_half_is_a_pill);
  RUN_TEST(test_empty_shapes_draw_nothing);
  RUN_TEST(test_ellipse_and_rotation);
  RUN_TEST(test_line_has_round_ends);
  RUN_TEST(test_arc_quarter);
  RUN_TEST(test_arc_full_turn);
  RUN_TEST(test_polygon);
  RUN_TEST(test_outside_round_rect_only_touches_corners);
  RUN_TEST(test_text_draws_and_stays_in_clip);
  RUN_TEST(test_text_returns_end_and_skips_unknown);
  RUN_TEST(test_text_fades_at_edges);
  RUN_TEST(test_nothing_outside_the_band);
  return UNITY_END();
}
