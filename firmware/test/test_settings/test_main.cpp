#include <unity.h>
#include <settings.h>

void setUp() {}
void tearDown() {}

void test_defaults_on_invalid() { TEST_ASSERT_EQUAL_UINT8(60, settingsFromJson("x").volumeMaxPct); }
void test_clamp_low() { TEST_ASSERT_EQUAL_UINT8(10, settingsFromJson("{\"volumeMaxPct\":3}").volumeMaxPct); }
void test_clamp_high() { TEST_ASSERT_EQUAL_UINT8(100, settingsFromJson("{\"volumeMaxPct\":250}").volumeMaxPct); }
void test_clamp_negative() { TEST_ASSERT_EQUAL_UINT8(10, settingsFromJson("{\"volumeMaxPct\":-5}").volumeMaxPct); }
void test_roundtrip() {
  Settings s; s.volumeMaxPct = 45;
  TEST_ASSERT_EQUAL_STRING("{\"volumeMaxPct\":45}", settingsToJson(s).c_str());
  TEST_ASSERT_EQUAL_UINT8(45, settingsFromJson(settingsToJson(s)).volumeMaxPct);
}
void test_missing_field_default() { TEST_ASSERT_EQUAL_UINT8(60, settingsFromJson("{}").volumeMaxPct); }
void test_wrong_type_default() { TEST_ASSERT_EQUAL_UINT8(60, settingsFromJson("{\"volumeMaxPct\":\"loud\"}").volumeMaxPct); }

void test_update_rejects_invalid_json() { Settings s; s.volumeMaxPct = 45; TEST_ASSERT_FALSE(settingsUpdateFromJson("x", s)); TEST_ASSERT_EQUAL_UINT8(45, s.volumeMaxPct); }
void test_update_rejects_missing_field() { Settings s; s.volumeMaxPct = 45; TEST_ASSERT_FALSE(settingsUpdateFromJson("{}", s)); TEST_ASSERT_EQUAL_UINT8(45, s.volumeMaxPct); }
void test_update_rejects_wrong_type() { Settings s; TEST_ASSERT_FALSE(settingsUpdateFromJson("{\"volumeMaxPct\":\"loud\"}", s)); }
void test_update_rejects_fraction() { Settings s; TEST_ASSERT_FALSE(settingsUpdateFromJson("{\"volumeMaxPct\":55.5}", s)); }
void test_update_rejects_array() { Settings s; TEST_ASSERT_FALSE(settingsUpdateFromJson("[55]", s)); }
void test_update_accepts_and_clamps() { Settings s; TEST_ASSERT_TRUE(settingsUpdateFromJson("{\"volumeMaxPct\":250}", s)); TEST_ASSERT_EQUAL_UINT8(100, s.volumeMaxPct); }
void test_update_accepts_value() { Settings s; TEST_ASSERT_TRUE(settingsUpdateFromJson("{\"volumeMaxPct\":55}", s)); TEST_ASSERT_EQUAL_UINT8(55, s.volumeMaxPct); }

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_defaults_on_invalid);
  RUN_TEST(test_clamp_low);
  RUN_TEST(test_clamp_high);
  RUN_TEST(test_clamp_negative);
  RUN_TEST(test_roundtrip);
  RUN_TEST(test_missing_field_default);
  RUN_TEST(test_wrong_type_default);
  RUN_TEST(test_update_rejects_invalid_json);
  RUN_TEST(test_update_rejects_missing_field);
  RUN_TEST(test_update_rejects_wrong_type);
  RUN_TEST(test_update_rejects_fraction);
  RUN_TEST(test_update_rejects_array);
  RUN_TEST(test_update_accepts_and_clamps);
  RUN_TEST(test_update_accepts_value);
  return UNITY_END();
}
