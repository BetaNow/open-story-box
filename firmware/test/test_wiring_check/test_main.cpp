#include <unity.h>
#include <wiring_check.h>

void setUp() {}
void tearDown() {}

// Readings measured on the first box: 3240 for a released button (pulled up), about 1800 for the knob
// in the middle, 0 for a pressed button.
void test_grove_order() {
  TEST_ASSERT_TRUE(groveOrder(3240, 1800) == GroveOrder::Correct);  // button on G1, knob on G2
  TEST_ASSERT_TRUE(groveOrder(1800, 3240) == GroveOrder::Swapped);
}
void test_grove_order_needs_a_clear_reading() {
  TEST_ASSERT_TRUE(groveOrder(3240, 3240) == GroveOrder::Unknown);  // knob at the end, or unplugged
  TEST_ASSERT_TRUE(groveOrder(3240, 0) == GroveOrder::Unknown);     // knob at the other end
  TEST_ASSERT_TRUE(groveOrder(0, 1800) == GroveOrder::Unknown);     // button being pressed
  TEST_ASSERT_TRUE(groveOrder(1800, 1800) == GroveOrder::Unknown);
}
void test_grove_advice_says_what_to_do() {
  TEST_ASSERT_EQUAL_STRING("OK", groveAdvice(GroveOrder::Correct));
  TEST_ASSERT_EQUAL_STRING("Swap the two Grove signal wires", groveAdvice(GroveOrder::Swapped));
  TEST_ASSERT_EQUAL_STRING("Turn the knob to the middle", groveAdvice(GroveOrder::Unknown));
}

void test_button_is_ok_once_released_then_pressed() {
  ButtonCheck b;
  TEST_ASSERT_TRUE(b.update(false, 0) == ButtonState::Waiting);
  TEST_ASSERT_TRUE(b.update(true, 1000) == ButtonState::Waiting);  // a spike is not a press
  TEST_ASSERT_TRUE(b.update(true, 1040) == ButtonState::Ok);
  TEST_ASSERT_TRUE(b.update(false, 1100) == ButtonState::Ok);      // stays done
}
void test_button_pressed_since_the_start_is_stuck() {  // wires touching each other, or on the wrong legs
  ButtonCheck b;
  TEST_ASSERT_TRUE(b.update(true, 0) == ButtonState::Waiting);
  TEST_ASSERT_TRUE(b.update(true, 2900) == ButtonState::Waiting);
  TEST_ASSERT_TRUE(b.update(true, 3000) == ButtonState::Stuck);
  TEST_ASSERT_TRUE(b.update(false, 3100) == ButtonState::Waiting);  // repaired while the box is on
  b.update(true, 4000);
  TEST_ASSERT_TRUE(b.update(true, 4040) == ButtonState::Ok);
}

void test_knob_is_ok_once_both_ends_were_reached() {
  KnobCheck k;
  TEST_ASSERT_FALSE(k.update(1800));
  TEST_ASSERT_FALSE(k.update(3500));
  TEST_ASSERT_FALSE(k.update(500));
  TEST_ASSERT_TRUE(k.update(80));
  TEST_ASSERT_TRUE(k.update(1800));  // stays done
}
void test_unplugged_knob_never_passes() {
  KnobCheck k;
  k.update(60);
  TEST_ASSERT_FALSE(k.update(4095));  // pulled up, nothing connected
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_grove_order);
  RUN_TEST(test_grove_order_needs_a_clear_reading);
  RUN_TEST(test_grove_advice_says_what_to_do);
  RUN_TEST(test_button_is_ok_once_released_then_pressed);
  RUN_TEST(test_button_pressed_since_the_start_is_stuck);
  RUN_TEST(test_knob_is_ok_once_both_ends_were_reached);
  RUN_TEST(test_unplugged_knob_never_passes);
  return UNITY_END();
}
