#include <unity.h>
#include <font.h>
#include <text.h>

void setUp() {}
void tearDown() {}

static const Font* const kFonts[] = {&FONT_TITLE, &FONT_BODY, &FONT_SMALL};

void test_every_useful_character_exists() {
  const std::u16string all = u"àâçèéêëîïôûùüÿœæÀÂÇÈÉÊËÎÏÔÛÙÜŸŒÆ«»‘’“”–—…●·°!?.,;:/()%&+-'\""  // check-release: allow
                             u"0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ ";
  for (const Font* f : kFonts)
    for (char16_t c : all) TEST_ASSERT_NOT_NULL_MESSAGE(f->find(c), "missing character");
}
void test_unknown_character_is_null() { TEST_ASSERT_NULL(FONT_TITLE.find(0x4E00)); }
void test_space_has_width_and_no_pixels() {
  const Glyph* g = FONT_TITLE.find(u' ');
  TEST_ASSERT_TRUE(g->advance16 > 0);
  TEST_ASSERT_EQUAL_UINT8(0, g->w);
}
void test_glyphs_fit_in_line() {
  for (const Font* f : kFonts)
    for (uint16_t i = 0; i < f->count; i++) {
      const Glyph& g = f->glyphs[i];
      TEST_ASSERT_TRUE(g.top <= f->ascent);
      TEST_ASSERT_TRUE(g.h - g.top <= f->lineHeight - f->ascent);
    }
}
void test_width() {
  TEST_ASSERT_EQUAL_INT(0, textWidth(FONT_TITLE, u""));
  TEST_ASSERT_INT_WITHIN(10, 278, textWidth(FONT_TITLE, u"The three little kittens"));
  TEST_ASSERT_TRUE(textWidth(FONT_SMALL, u"wolf") < textWidth(FONT_BODY, u"wolf"));
}

static void checkWrap(const Font& f, const std::u16string& text, int width, size_t minLines) {
  auto lines = wrapText(f, text, width);
  TEST_ASSERT_TRUE(lines.size() >= minLines);
  std::u16string kept, wanted;
  for (const auto& l : lines) {
    TEST_ASSERT_TRUE(textWidth(f, l) <= width);
    TEST_ASSERT_TRUE(l.front() != u' ' && l.back() != u' ');
    for (char16_t c : l) if (c != u' ') kept += c;
  }
  for (char16_t c : text) if (c != u' ') wanted += c;
  TEST_ASSERT_TRUE(kept == wanted);  // no letter lost
}
void test_wrap_on_spaces() {
  auto lines = wrapText(FONT_BODY, u"A little grey wolf", textWidth(FONT_BODY, u"A little grey") + 1);
  TEST_ASSERT_EQUAL_INT(2, (int)lines.size());
  TEST_ASSERT_TRUE(lines[0] == u"A little grey");
  TEST_ASSERT_TRUE(lines[1] == u"wolf");
}
void test_wrap_long_text() { checkWrap(FONT_BODY, u"Grown-ups add their stories at this address: http://story-box.local", 200, 3); }
void test_wrap_address_after_punctuation() {
  auto lines = wrapText(FONT_BODY, u"story-box.local", textWidth(FONT_BODY, u"story-box.") + 1);
  TEST_ASSERT_EQUAL_INT(2, (int)lines.size());
  TEST_ASSERT_TRUE(lines[1] == u"local");
}
void test_wrap_word_too_long_is_cut() { checkWrap(FONT_TITLE, u"Antidisestablishmentarianism", 100, 3); }
void test_wrap_absurd_width_still_ends() {
  TEST_ASSERT_EQUAL_INT(3, (int)wrapText(FONT_TITLE, u"abc", 1).size());  // one letter per line, no endless loop
}
void test_wrap_empty() {
  TEST_ASSERT_EQUAL_INT(0, (int)wrapText(FONT_BODY, u"", 200).size());
  TEST_ASSERT_EQUAL_INT(0, (int)wrapText(FONT_BODY, u"   ", 200).size());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_every_useful_character_exists);
  RUN_TEST(test_unknown_character_is_null);
  RUN_TEST(test_space_has_width_and_no_pixels);
  RUN_TEST(test_glyphs_fit_in_line);
  RUN_TEST(test_width);
  RUN_TEST(test_wrap_on_spaces);
  RUN_TEST(test_wrap_long_text);
  RUN_TEST(test_wrap_address_after_punctuation);
  RUN_TEST(test_wrap_word_too_long_is_cut);
  RUN_TEST(test_wrap_absurd_width_still_ends);
  RUN_TEST(test_wrap_empty);
  return UNITY_END();
}
