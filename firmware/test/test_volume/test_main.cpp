#include <unity.h>
#include <volume.h>

void setUp() {}
void tearDown() {}

uint8_t settle(VolumeMapper& v, int raw) { uint8_t o = 0; for (int i = 0; i < 100; i++) o = v.update(raw); return o; }
void test_min_is_zero()     { VolumeMapper v(60); TEST_ASSERT_EQUAL_UINT8(0, settle(v, 50)); }
void test_max_is_cap()      { VolumeMapper v(60); TEST_ASSERT_EQUAL_UINT8(153, settle(v, 3500)); }
void test_half()            { VolumeMapper v(100); TEST_ASSERT_UINT8_WITHIN(3, 127, settle(v, 1750)); }
void test_unplugged_is_safe(){ VolumeMapper v(60); TEST_ASSERT_UINT8_WITHIN(1, 46, settle(v, 4095)); }
void test_cap_change_applies(){ VolumeMapper v(60); settle(v, 3500); v.setMaxPct(20); TEST_ASSERT_EQUAL_UINT8(51, settle(v, 3500)); }
// Measured on the box: at full volume the pin reads 3800 to 3944, with spikes.
void test_max_position_noise_is_not_unplugged() {
  VolumeMapper v(60); settle(v, 3900);
  uint8_t o = 0;
  for (int i = 0; i < 100; i++) o = v.update(i % 2 ? 3944 : 3990);
  TEST_ASSERT_EQUAL_UINT8(153, o);
}
void test_single_spike_is_ignored() {
  VolumeMapper v(60); settle(v, 3900);
  uint8_t o = 0;
  for (int i = 0; i < 100; i++) o = v.update(i % 5 == 0 ? 4095 : 3900);
  TEST_ASSERT_EQUAL_UINT8(153, o);
}
void test_unplugged_during_use_drops_to_safe() {
  VolumeMapper v(60); settle(v, 3900);
  TEST_ASSERT_UINT8_WITHIN(1, 46, settle(v, 4095));
}
void test_smoothing_no_jump() {
  VolumeMapper v(100); settle(v, 100);
  uint8_t first = v.update(3400);  // the knob jumps straight to the maximum
  TEST_ASSERT_TRUE(first < 255);
  TEST_ASSERT_TRUE(first > 0);
}

// Knob position, for the on-screen bar: full at the grown-ups' maximum, without depending on it.
void test_knob_follows_the_position_not_the_cap() {
  VolumeMapper v(60);
  settle(v, 1750);
  TEST_ASSERT_FLOAT_WITHIN(.01f, .5f, v.knob());
  v.setMaxPct(20);
  v.update(1750);
  TEST_ASSERT_FLOAT_WITHIN(.01f, .5f, v.knob());
  settle(v, 3900);
  TEST_ASSERT_FLOAT_WITHIN(.001f, 1, v.knob());
}
void test_knob_is_right_from_the_first_reading() {  // otherwise the bar would show at every power-on
  VolumeMapper v(60);
  v.update(3400);
  TEST_ASSERT_FLOAT_WITHIN(.001f, 1, v.knob());
}
void test_knob_unplugged() {
  VolumeMapper v(60);
  TEST_ASSERT_TRUE(v.knob() < 0);  // nothing read yet
  settle(v, 4095);
  TEST_ASSERT_TRUE(v.knob() < 0);
  settle(v, 1750);
  TEST_ASSERT_FLOAT_WITHIN(.01f, .5f, v.knob());
  v.update(4095);  // single spike
  TEST_ASSERT_FLOAT_WITHIN(.01f, .5f, v.knob());
  settle(v, 4095);
  TEST_ASSERT_TRUE(v.knob() < 0);
}

// Knob mounted the other way round in the shell: turning it reads lower and lower.
void test_reversed_ends() {
  VolumeMapper v(60, true);
  TEST_ASSERT_EQUAL_UINT8(153, settle(v, 50));
  TEST_ASSERT_FLOAT_WITHIN(.001f, 1, v.knob());
  TEST_ASSERT_EQUAL_UINT8(0, settle(v, 3900));
  TEST_ASSERT_FLOAT_WITHIN(.001f, 0, v.knob());
}
void test_reversed_quarter() {
  VolumeMapper v(100, true);
  TEST_ASSERT_UINT8_WITHIN(3, 191, settle(v, 925));  // a quarter of the travel: three quarters of the sound
}
void test_reversed_unplugged_is_still_safe() {
  VolumeMapper v(60, true);
  TEST_ASSERT_UINT8_WITHIN(1, 46, settle(v, 4095));
  TEST_ASSERT_TRUE(v.knob() < 0);
}
void test_reversed_spike_at_silence_stays_silent() {
  VolumeMapper v(60, true); settle(v, 3900);
  uint8_t loudest = 0;
  for (int i = 0; i < 100; i++) { uint8_t o = v.update(i % 5 == 0 ? 4095 : 3900); if (o > loudest) loudest = o; }
  TEST_ASSERT_EQUAL_UINT8(0, loudest);
}
// The "reverse the volume knob" setting, changed from the page while the box is on.
void test_reversing_swaps_the_ends() {
  VolumeMapper v(60);
  TEST_ASSERT_EQUAL_UINT8(153, settle(v, VolumeMapper::RAW_MAX));
  v.setReversed(true);
  TEST_ASSERT_EQUAL_UINT8(0, settle(v, VolumeMapper::RAW_MAX));
  TEST_ASSERT_EQUAL_UINT8(153, settle(v, VolumeMapper::RAW_MIN));
  v.setReversed(false);
  TEST_ASSERT_EQUAL_UINT8(0, settle(v, VolumeMapper::RAW_MIN));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_reversing_swaps_the_ends);
  RUN_TEST(test_reversed_ends);
  RUN_TEST(test_reversed_quarter);
  RUN_TEST(test_reversed_unplugged_is_still_safe);
  RUN_TEST(test_reversed_spike_at_silence_stays_silent);
  RUN_TEST(test_knob_follows_the_position_not_the_cap);
  RUN_TEST(test_knob_is_right_from_the_first_reading);
  RUN_TEST(test_knob_unplugged);
  RUN_TEST(test_min_is_zero);
  RUN_TEST(test_max_is_cap);
  RUN_TEST(test_half);
  RUN_TEST(test_unplugged_is_safe);
  RUN_TEST(test_cap_change_applies);
  RUN_TEST(test_max_position_noise_is_not_unplugged);
  RUN_TEST(test_single_spike_is_ignored);
  RUN_TEST(test_unplugged_during_use_drops_to_safe);
  RUN_TEST(test_smoothing_no_jump);
  return UNITY_END();
}
