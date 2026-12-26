#include <unity.h>
#include <cover_scaler.h>

#include <vector>

void setUp() {}
void tearDown() {}

static uint16_t be(uint16_t c) { return (uint16_t)(c << 8 | c >> 8); }  // covers are big-endian

struct Result { std::vector<std::vector<uint16_t>> rows; int lastInput = -1; };

template <typename Color>
static Result scale(CoverScaler& s, Color color) {
  Result r;
  s.begin();
  for (int y = 0; y < CoverScaler::IN; y++) {
    uint16_t in[CoverScaler::IN], out[CoverScaler::OUT];
    for (int x = 0; x < CoverScaler::IN; x++) in[x] = be(color(x, y));
    if (s.feed(in, out)) {
      r.rows.emplace_back(out, out + CoverScaler::OUT);
      r.lastInput = y;
    }
  }
  return r;
}

void test_exact_number_of_rows() {
  CoverScaler s;
  for (int pass = 0; pass < 2; pass++) {  // the same object is reused for the next cover
    Result r = scale(s, [](int, int) { return (uint16_t)0; });
    TEST_ASSERT_EQUAL_INT(198, (int)r.rows.size());
    TEST_ASSERT_EQUAL_INT(239, r.lastInput);
  }
}
void test_plain_color_unchanged() {
  CoverScaler s;
  for (uint16_t c : {0x0000, 0xFFFF, 0xF800, 0x07E0, 0x001F, 0x1234, 0x8410})
    for (const auto& row : scale(s, [=](int, int) { return c; }).rows)
      for (uint16_t p : row) TEST_ASSERT_EQUAL_HEX16(c, p);
}
void test_gradients_stay_ordered() {
  CoverScaler s;
  auto h = scale(s, [](int x, int) { return (uint16_t)(x * 31 / 239); }).rows;
  auto v = scale(s, [](int, int y) { return (uint16_t)((y * 63 / 239) << 5); }).rows;
  for (int i = 1; i < 198; i++) {
    TEST_ASSERT_TRUE(h[50][i] >= h[50][i - 1]);
    TEST_ASSERT_TRUE(v[i][50] >= v[i - 1][50]);
  }
  TEST_ASSERT_EQUAL_HEX16(0, h[0][0]);
  TEST_ASSERT_EQUAL_HEX16(31, h[0][197]);
  TEST_ASSERT_EQUAL_HEX16(63 << 5, v[197][0]);
}
void test_thin_line_is_kept() {  // a one-pixel line gets softer but never disappears
  CoverScaler s;
  for (int at : {0, 57, 120, 239}) {
    Result r = scale(s, [=](int x, int) { return (uint16_t)(x == at ? 0x001F : 0); });
    int sum = 0;
    for (uint16_t p : r.rows[100]) sum += p;
    TEST_ASSERT_INT_WITHIN(2, 31 * 33 / 40, sum);
  }
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_exact_number_of_rows);
  RUN_TEST(test_plain_color_unchanged);
  RUN_TEST(test_gradients_stay_ordered);
  RUN_TEST(test_thin_line_is_kept);
  return UNITY_END();
}
