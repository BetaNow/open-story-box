#include <unity.h>
#include <debounce.h>

void setUp() {}
void tearDown() {}

void test_debounce_needs_30ms() {
  Debouncer d; TEST_ASSERT_FALSE(d.update(true, 0)); TEST_ASSERT_FALSE(d.update(true, 29));
  TEST_ASSERT_TRUE(d.update(true, 30)); TEST_ASSERT_FALSE(d.update(true, 60));  // only once
  TEST_ASSERT_TRUE(d.pressed());
}
void test_debounce_ignores_glitch() {
  Debouncer d; d.update(true, 0); d.update(false, 10); TEST_ASSERT_FALSE(d.update(true, 35));
}
void test_debounce_fires_again_after_release() {
  Debouncer d; d.update(true, 0); TEST_ASSERT_TRUE(d.update(true, 30));
  d.update(false, 100); d.update(false, 130); TEST_ASSERT_FALSE(d.pressed());
  d.update(true, 200); TEST_ASSERT_TRUE(d.update(true, 230));
}

// Measured on the box: one press on ● sometimes gave a second press 200 to 250 ms later.
void test_lockout_ignores_second_press_too_soon() {
  Debouncer d(500);
  d.update(true, 0); TEST_ASSERT_TRUE(d.update(true, 30));
  d.update(false, 100); d.update(false, 140);
  d.update(true, 200); TEST_ASSERT_FALSE(d.update(true, 240));  // 210 ms later: ignored
  d.update(false, 300); d.update(false, 340);
  d.update(true, 600); TEST_ASSERT_TRUE(d.update(true, 640));   // more than 500 ms: accepted
}
void test_no_lockout_by_default() {
  Debouncer d;
  d.update(true, 0); TEST_ASSERT_TRUE(d.update(true, 30));
  d.update(false, 100); d.update(false, 140);
  d.update(true, 200); TEST_ASSERT_TRUE(d.update(true, 240));  // quick ◀◀: accepted
}

// After the 5 s WiFi gesture, a bounce on release would close the WiFi straight away.
void test_bounce_after_a_long_hold_is_ignored() {
  Debouncer d(500);
  d.update(true, 0); TEST_ASSERT_TRUE(d.update(true, 30));
  d.update(false, 5200); d.update(false, 5230);
  d.update(true, 5260); TEST_ASSERT_FALSE(d.update(true, 5295));
  d.update(false, 5300); d.update(false, 5330);
  d.update(true, 5900); TEST_ASSERT_TRUE(d.update(true, 5930));  // a real press, afterwards
}
void test_normal_presses_keep_their_rhythm() {  // the lockout still counts from the press
  Debouncer d(500);
  d.update(true, 0); TEST_ASSERT_TRUE(d.update(true, 30));
  d.update(false, 330); d.update(false, 360);
  d.update(true, 540); TEST_ASSERT_TRUE(d.update(true, 570));
}

void test_child_long_press_then_another() {  // a child often holds the button down for a while
  Debouncer d(500);
  d.update(true, 0); TEST_ASSERT_TRUE(d.update(true, 30));
  d.update(false, 900); d.update(false, 930);
  d.update(true, 1200); TEST_ASSERT_TRUE(d.update(true, 1230));
}

// The WiFi gesture must see the press before the button acts: the action draws and causes a wait.
void test_shorter_stable_time_confirms_first() {
  Debouncer action(500), gesture(0, 20);
  action.update(true, 0); gesture.update(true, 1);
  TEST_ASSERT_FALSE(action.update(true, 25)); TEST_ASSERT_TRUE(gesture.update(true, 25));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_shorter_stable_time_confirms_first);
  RUN_TEST(test_child_long_press_then_another);
  RUN_TEST(test_bounce_after_a_long_hold_is_ignored);
  RUN_TEST(test_normal_presses_keep_their_rhythm);
  RUN_TEST(test_lockout_ignores_second_press_too_soon);
  RUN_TEST(test_no_lockout_by_default);
  RUN_TEST(test_debounce_needs_30ms);
  RUN_TEST(test_debounce_ignores_glitch);
  RUN_TEST(test_debounce_fires_again_after_release);
  return UNITY_END();
}
