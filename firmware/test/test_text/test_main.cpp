#include <unity.h>
#include <text.h>

void setUp() {}
void tearDown() {}

// Back to UTF-8, for readable failure messages.
static std::string utf8(const std::u16string& s) {
  std::string o;
  for (char16_t c : s) {
    if (c < 0x80) o += (char)c;
    else if (c < 0x800) { o += (char)(0xC0 | c >> 6); o += (char)(0x80 | (c & 0x3F)); }
    else { o += (char)(0xE0 | c >> 12); o += (char)(0x80 | (c >> 6 & 0x3F)); o += (char)(0x80 | (c & 0x3F)); }
  }
  return o;
}
#define EXPECT_CLEAN(expected, input) TEST_ASSERT_EQUAL_STRING(expected, utf8(cleanText(input)).c_str())

void test_accents_kept() { EXPECT_CLEAN("À l’école, où ça ? Très loin…", "À l’école, où ça ? Très loin…"); }  // check-release: allow
void test_accented_letters_kept() { EXPECT_CLEAN("àâçèêëîïôûùüÿœæÉÈÊÀÇŒ«»–", "àâçèêëîïôûùüÿœæÉÈÊÀÇŒ«»–"); }  // check-release: allow
void test_decomposed_accents_are_composed() {
  // Accented letters written as letter plus combining mark (file names on a Mac)
  EXPECT_CLEAN("été", "e\xCC\x81te\xCC\x81");  // check-release: allow
  EXPECT_CLEAN("Ça", "C\xCC\xA7" "a");  // check-release: allow
}
void test_emoji_removed() { EXPECT_CLEAN("Wolf", "Wolf 🐺"); }
void test_emoji_with_joiner_removed() { EXPECT_CLEAN("Brown bear", "Brown 🐻‍❄️ bear"); }
void test_only_emoji_is_empty() { EXPECT_CLEAN("", "🐺🐺 🐺"); EXPECT_CLEAN("", ""); }
void test_spaces_collapsed() { EXPECT_CLEAN("The wolf", "  The \t  wolf \n "); }
void test_no_break_spaces_are_spaces() { EXPECT_CLEAN("Who ?", "Who\xC2\xA0?"); EXPECT_CLEAN("Who ?", "Who\xE2\x80\xAF?"); }
void test_invalid_utf8_dropped() { EXPECT_CLEAN("ab", "a\xFF" "b"); EXPECT_CLEAN("a", "a\xC3"); }
void test_middle_button_sign_kept() { EXPECT_CLEAN("● to close", "● to close"); }
void test_color_stable() { TEST_ASSERT_EQUAL_HEX16(colorForId("0000002a"), colorForId("0000002a")); }
void test_color_exact() {
  TEST_ASSERT_EQUAL_HEX16(0x07FF, colorForId("0000002a"));  // same value as the JS test (#00ffff)
  TEST_ASSERT_EQUAL_HEX16(0x001F, colorForId("a1b2c3d4"));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_accents_kept);
  RUN_TEST(test_accented_letters_kept);
  RUN_TEST(test_decomposed_accents_are_composed);
  RUN_TEST(test_emoji_removed);
  RUN_TEST(test_emoji_with_joiner_removed);
  RUN_TEST(test_only_emoji_is_empty);
  RUN_TEST(test_spaces_collapsed);
  RUN_TEST(test_no_break_spaces_are_spaces);
  RUN_TEST(test_invalid_utf8_dropped);
  RUN_TEST(test_middle_button_sign_kept);
  RUN_TEST(test_color_stable);
  RUN_TEST(test_color_exact);
  return UNITY_END();
}
