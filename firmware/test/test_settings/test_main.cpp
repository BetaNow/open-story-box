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
  TEST_ASSERT_EQUAL_STRING("{\"volumeMaxPct\":45,\"volumeReversed\":false,\"model\":\"classic\",\"name\":\"\"}",
                           settingsToJson(s).c_str());
  TEST_ASSERT_EQUAL_UINT8(45, settingsFromJson(settingsToJson(s)).volumeMaxPct);
}
void test_missing_field_default() { TEST_ASSERT_EQUAL_UINT8(60, settingsFromJson("{}").volumeMaxPct); }
void test_wrong_type_default() { TEST_ASSERT_EQUAL_UINT8(60, settingsFromJson("{\"volumeMaxPct\":\"loud\"}").volumeMaxPct); }

void test_update_rejects_invalid_json() { Settings s; s.volumeMaxPct = 45; TEST_ASSERT_FALSE(settingsUpdateFromJson("x", s)); TEST_ASSERT_EQUAL_UINT8(45, s.volumeMaxPct); }
void test_empty_object_is_refused() { Settings s; s.volumeMaxPct = 45; TEST_ASSERT_FALSE(settingsUpdateFromJson("{}", s)); TEST_ASSERT_EQUAL_UINT8(45, s.volumeMaxPct); }
void test_update_rejects_wrong_type() { Settings s; TEST_ASSERT_FALSE(settingsUpdateFromJson("{\"volumeMaxPct\":\"loud\"}", s)); }
void test_update_rejects_fraction() { Settings s; TEST_ASSERT_FALSE(settingsUpdateFromJson("{\"volumeMaxPct\":55.5}", s)); }
void test_update_rejects_array() { Settings s; TEST_ASSERT_FALSE(settingsUpdateFromJson("[55]", s)); }
void test_update_accepts_and_clamps() { Settings s; TEST_ASSERT_TRUE(settingsUpdateFromJson("{\"volumeMaxPct\":250}", s)); TEST_ASSERT_EQUAL_UINT8(100, s.volumeMaxPct); }
void test_update_accepts_value() { Settings s; TEST_ASSERT_TRUE(settingsUpdateFromJson("{\"volumeMaxPct\":55}", s)); TEST_ASSERT_EQUAL_UINT8(55, s.volumeMaxPct); }

static Settings custom() {
  Settings s;
  s.volumeMaxPct = 45;
  s.volumeReversed = true;
  s.model = Model::Rugby;
  s.name = "Sam";
  return s;
}
static void checkCustom(const Settings& s) {
  TEST_ASSERT_EQUAL_UINT8(45, s.volumeMaxPct);
  TEST_ASSERT_TRUE(s.volumeReversed);
  TEST_ASSERT_EQUAL_STRING("rugby", modelId(s.model));
  TEST_ASSERT_EQUAL_STRING("Sam", s.name.c_str());
}

void test_all_settings_survive_a_restart() { checkCustom(settingsFromJson(settingsToJson(custom()))); }
// A card from the first version only has the volume.
void test_older_file_gets_defaults_for_the_rest() {
  Settings s = settingsFromJson("{\"volumeMaxPct\":45}");
  TEST_ASSERT_EQUAL_UINT8(45, s.volumeMaxPct);
  TEST_ASSERT_FALSE(s.volumeReversed);
  TEST_ASSERT_EQUAL_STRING("classic", modelId(s.model));
  TEST_ASSERT_EQUAL_STRING("", s.name.c_str());
}
void test_unknown_model_falls_back_to_classic_and_keeps_volume() {
  Settings s = settingsFromJson("{\"volumeMaxPct\":45,\"model\":\"castle\",\"name\":7,\"volumeReversed\":\"yes\"}");
  TEST_ASSERT_EQUAL_UINT8(45, s.volumeMaxPct);
  TEST_ASSERT_EQUAL_STRING("classic", modelId(s.model));
  TEST_ASSERT_EQUAL_STRING("", s.name.c_str());
  TEST_ASSERT_FALSE(s.volumeReversed);
}

// The page sends one setting at a time.
void test_partial_update_keeps_other_fields() {
  Settings s = custom();
  TEST_ASSERT_TRUE(settingsUpdateFromJson("{\"model\":\"space\"}", s));
  TEST_ASSERT_EQUAL_STRING("space", modelId(s.model));
  s.model = Model::Rugby;
  checkCustom(s);
  TEST_ASSERT_TRUE(settingsUpdateFromJson("{\"volumeReversed\":false}", s));
  TEST_ASSERT_FALSE(s.volumeReversed);
  s.volumeReversed = true;
  checkCustom(s);
  TEST_ASSERT_TRUE(settingsUpdateFromJson("{\"name\":\"\"}", s));
  TEST_ASSERT_EQUAL_STRING("", s.name.c_str());
  s.name = "Sam";
  checkCustom(s);
}
void test_unknown_keys_alone_are_refused() {
  Settings s = custom();
  TEST_ASSERT_FALSE(settingsUpdateFromJson("{\"color\":\"red\"}", s));
  checkCustom(s);
}
// One wrong value refuses everything, including the valid ones sent with it.
void test_wrong_type_leaves_settings_unchanged() {
  for (const char* json : {"{\"volumeMaxPct\":20,\"model\":3}", "{\"volumeMaxPct\":20,\"model\":\"castle\"}",
                           "{\"volumeMaxPct\":20,\"volumeReversed\":1}", "{\"volumeMaxPct\":20,\"name\":null}",
                           "{\"name\":\"Lou\",\"volumeMaxPct\":\"20\"}"}) {
    Settings s = custom();
    TEST_ASSERT_FALSE_MESSAGE(settingsUpdateFromJson(json, s), json);
    checkCustom(s);
  }
}
void test_name_is_trimmed_and_cut_between_characters() {
  Settings s;
  TEST_ASSERT_TRUE(settingsUpdateFromJson("{\"name\":\"  O'Neil \\n \"}", s));
  TEST_ASSERT_EQUAL_STRING("O'Neil", s.name.c_str());
  std::string letters(39, 'a');
  TEST_ASSERT_TRUE(settingsUpdateFromJson("{\"name\":\"" + letters + "é\"}", s));  // 41 bytes
  TEST_ASSERT_EQUAL_STRING(letters.c_str(), s.name.c_str());
  TEST_ASSERT_TRUE(settingsUpdateFromJson("{\"name\":\"<b>x</b>\"}", s));  // the page shows it as text
  TEST_ASSERT_EQUAL_STRING("<b>x</b>", s.name.c_str());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_all_settings_survive_a_restart);
  RUN_TEST(test_older_file_gets_defaults_for_the_rest);
  RUN_TEST(test_unknown_model_falls_back_to_classic_and_keeps_volume);
  RUN_TEST(test_partial_update_keeps_other_fields);
  RUN_TEST(test_unknown_keys_alone_are_refused);
  RUN_TEST(test_wrong_type_leaves_settings_unchanged);
  RUN_TEST(test_name_is_trimmed_and_cut_between_characters);
  RUN_TEST(test_defaults_on_invalid);
  RUN_TEST(test_clamp_low);
  RUN_TEST(test_clamp_high);
  RUN_TEST(test_clamp_negative);
  RUN_TEST(test_roundtrip);
  RUN_TEST(test_missing_field_default);
  RUN_TEST(test_wrong_type_default);
  RUN_TEST(test_update_rejects_invalid_json);
  RUN_TEST(test_empty_object_is_refused);
  RUN_TEST(test_update_rejects_wrong_type);
  RUN_TEST(test_update_rejects_fraction);
  RUN_TEST(test_update_rejects_array);
  RUN_TEST(test_update_accepts_and_clamps);
  RUN_TEST(test_update_accepts_value);
  return UNITY_END();
}
