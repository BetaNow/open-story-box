#include <unity.h>
#include <marquee.h>

void setUp() {}
void tearDown() {}

// A 272 px title in 200: (272 + 48) / 32 = 10 s of scrolling after a 4 s wait.
void test_short_title_never_moves() {
  for (uint32_t t = 0; t < 60000; t += 777) TEST_ASSERT_EQUAL_INT(0, marqueeOffset(200, 200, t));
}
void test_waits_four_seconds() {
  TEST_ASSERT_EQUAL_INT(0, marqueeOffset(272, 200, 0));
  TEST_ASSERT_EQUAL_INT(0, marqueeOffset(272, 200, 3999));
}
void test_speed_is_32_px_per_second() {
  TEST_ASSERT_EQUAL_INT(32, marqueeOffset(272, 200, 5000));
  TEST_ASSERT_EQUAL_INT(160, marqueeOffset(272, 200, 9000));
}
void test_moves_by_two_pixels() {
  int last = 0;
  for (uint32_t t = 4000; t < 13990; t += 5) {
    int o = marqueeOffset(272, 200, t);
    TEST_ASSERT_TRUE(o == last || o == last + 2);
    last = o;
  }
  TEST_ASSERT_EQUAL_INT(318, last);  // the whole title and the gap have gone by
}
void test_starts_again() {
  TEST_ASSERT_EQUAL_INT(0, marqueeOffset(272, 200, 14000));
  TEST_ASSERT_EQUAL_INT(0, marqueeOffset(272, 200, 17999));
  TEST_ASSERT_EQUAL_INT(32, marqueeOffset(272, 200, 19000));
}
void test_long_after_no_overflow() { TEST_ASSERT_TRUE(marqueeOffset(272, 200, 0xFFFFFFFFu) <= 320); }

// The title on screen: when to redraw it, and the pause while the volume bar is there.
void test_title_redraws_only_when_it_moves() {
  Marquee m; m.start(400, 200, 1000);
  TEST_ASSERT_FALSE(m.tick(1000, false));
  TEST_ASSERT_FALSE(m.tick(4900, false));  // still for 4 s
  TEST_ASSERT_TRUE(m.tick(6000, false));   // 1 s of scrolling
  TEST_ASSERT_EQUAL_INT(32, m.offset());
  TEST_ASSERT_FALSE(m.tick(6010, false));
}
void test_short_title_is_never_redrawn() {
  Marquee m; m.start(150, 200, 0);
  for (uint32_t t = 0; t < 60000; t += 50) TEST_ASSERT_FALSE(m.tick(t, false));
  TEST_ASSERT_EQUAL_INT(0, m.offset());
}
void test_pause_keeps_the_place() {
  Marquee m; m.start(400, 200, 0);
  m.tick(5000, false);
  TEST_ASSERT_EQUAL_INT(32, m.offset());
  for (uint32_t t = 5000; t <= 9000; t += 50) TEST_ASSERT_FALSE(m.tick(t, true));
  TEST_ASSERT_FALSE(m.tick(9000, false));  // it resumes from where it was, without a jump
  TEST_ASSERT_TRUE(m.tick(10000, false));
  TEST_ASSERT_EQUAL_INT(64, m.offset());
}
void test_start_goes_back_to_the_beginning() {
  Marquee m; m.start(400, 200, 0);
  m.tick(6000, false);
  m.start(400, 200, 6000);
  TEST_ASSERT_EQUAL_INT(0, m.offset());
  TEST_ASSERT_FALSE(m.tick(9900, false));
}
void test_title_clock_wrap() {
  Marquee m; m.start(400, 200, 0xFFFFFFFFu - 999);
  TEST_ASSERT_TRUE(m.tick(4000, false));  // 5 s later
  TEST_ASSERT_EQUAL_INT(32, m.offset());
}

// The loop keeps the time of its start: the screen may have been redrawn a bit later.
void test_tick_slightly_before_start() {
  Marquee m; m.start(400, 200, 1300);
  TEST_ASSERT_FALSE(m.tick(1000, false));
  TEST_ASSERT_EQUAL_INT(0, m.offset());
  TEST_ASSERT_FALSE(m.tick(4900, false));
  TEST_ASSERT_TRUE(m.tick(6300, false));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_tick_slightly_before_start);
  RUN_TEST(test_title_redraws_only_when_it_moves);
  RUN_TEST(test_short_title_is_never_redrawn);
  RUN_TEST(test_pause_keeps_the_place);
  RUN_TEST(test_start_goes_back_to_the_beginning);
  RUN_TEST(test_title_clock_wrap);
  RUN_TEST(test_short_title_never_moves);
  RUN_TEST(test_waits_four_seconds);
  RUN_TEST(test_speed_is_32_px_per_second);
  RUN_TEST(test_moves_by_two_pixels);
  RUN_TEST(test_starts_again);
  RUN_TEST(test_long_after_no_overflow);
  return UNITY_END();
}
