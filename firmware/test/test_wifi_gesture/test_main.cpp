#include <unity.h>
#include <wifi_gesture.h>

#include <string>

void setUp() {}
void tearDown() {}

// Replays presses and records the events: "R" ring, "C" cancelled, "O" open.
struct Hand {
  WifiGesture g;
  uint32_t now = 5000;
  std::string log;
  void step(bool pressed, uint32_t ms) {
    for (uint32_t end = now + ms; now != end; now += 10) {
      switch (g.update(pressed, now)) {
        case WifiGesture::RingStart: log += "R"; break;
        case WifiGesture::RingCancel: log += "C"; break;
        case WifiGesture::Open: log += "O"; break;
        case WifiGesture::None: break;
      }
    }
  }
  void press(uint32_t ms) { step(true, ms); }
  void wait(uint32_t ms) { step(false, ms); }
};
#define EXPECT_LOG(expected, hand) TEST_ASSERT_EQUAL_STRING(expected, (hand).log.c_str())

void test_short_then_long_opens_once() {
  Hand h; h.wait(100); h.press(200); h.wait(300); h.press(9000); h.wait(3000);
  EXPECT_LOG("RO", h);
}
void test_long_alone_never_opens() {
  Hand h; h.wait(100); h.press(20000); h.wait(100);
  EXPECT_LOG("", h);
}
void test_short_presses_do_nothing() {
  Hand h;
  for (int i = 0; i < 20; i++) { h.press(150); h.wait(250); }
  EXPECT_LOG("", h);
}
void test_released_too_early_cancels() {
  Hand h; h.press(200); h.wait(300); h.press(3000); h.wait(5000);
  EXPECT_LOG("RC", h);
}
void test_hold_under_one_second_shows_nothing() {
  Hand h; h.press(200); h.wait(300); h.press(900); h.wait(1000);
  EXPECT_LOG("", h);
}
void test_after_cancel_a_long_press_is_not_enough() {
  Hand h; h.press(200); h.wait(300); h.press(3000); h.wait(300); h.press(8000);
  EXPECT_LOG("RC", h);
}
void test_too_slow_between_presses() {
  Hand h; h.press(200); h.wait(2100); h.press(8000); h.wait(100);
  EXPECT_LOG("", h);
}
void test_first_press_too_long() {
  Hand h; h.press(700); h.wait(300); h.press(8000);
  EXPECT_LOG("", h);
}
void test_two_shorts_then_long_opens() {
  Hand h; h.press(200); h.wait(300); h.press(200); h.wait(300); h.press(6000);
  EXPECT_LOG("RO", h);
}
// False second press of ●, 200 to 250 ms after the real one: never an opening without a 5 s hold.
void test_bounce_does_not_open() {
  Hand h; h.press(150); h.wait(60); h.press(40); h.wait(5000);
  EXPECT_LOG("", h);
  Hand k; k.press(150); k.wait(60); k.press(40); k.wait(300); k.press(6000);
  EXPECT_LOG("RO", k);
}
void test_can_open_again() {
  Hand h; h.press(200); h.wait(300); h.press(6000); h.wait(1000); h.press(200); h.wait(300); h.press(6000);
  EXPECT_LOG("RORO", h);
}
void test_progress() {
  WifiGesture g;
  g.update(true, 0); g.update(false, 200); g.update(true, 500);
  g.update(true, 1500);
  TEST_ASSERT_FLOAT_WITHIN(.01f, 0, g.progress(1500));
  TEST_ASSERT_FLOAT_WITHIN(.01f, .5f, g.progress(3500));
  TEST_ASSERT_FLOAT_WITHIN(.01f, 1, g.progress(5500));
  TEST_ASSERT_FLOAT_WITHIN(.01f, 1, g.progress(60000));
}
void test_clock_wrap() {
  Hand h; h.now = 0xFFFFFFFFu - 2999; h.press(200); h.wait(300); h.press(6000);
  EXPECT_LOG("RO", h);
}

// The button contact may drop for an instant during the 5 seconds.
void test_brief_break_during_the_ring_is_forgiven() {
  Hand h; h.press(200); h.wait(300); h.press(3000); h.wait(100); h.press(2500);
  EXPECT_LOG("RO", h);
}
void test_break_too_long_cancels_once() {
  Hand h; h.press(200); h.wait(300); h.press(3000); h.wait(200); h.press(6000);
  EXPECT_LOG("RC", h);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_brief_break_during_the_ring_is_forgiven);
  RUN_TEST(test_break_too_long_cancels_once);
  RUN_TEST(test_short_then_long_opens_once);
  RUN_TEST(test_long_alone_never_opens);
  RUN_TEST(test_short_presses_do_nothing);
  RUN_TEST(test_released_too_early_cancels);
  RUN_TEST(test_hold_under_one_second_shows_nothing);
  RUN_TEST(test_after_cancel_a_long_press_is_not_enough);
  RUN_TEST(test_too_slow_between_presses);
  RUN_TEST(test_first_press_too_long);
  RUN_TEST(test_two_shorts_then_long_opens);
  RUN_TEST(test_bounce_does_not_open);
  RUN_TEST(test_can_open_again);
  RUN_TEST(test_progress);
  RUN_TEST(test_clock_wrap);
  return UNITY_END();
}
