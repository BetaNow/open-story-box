#include <unity.h>
#include <audio_math.h>

void setUp() {}
void tearDown() {}

void test_no_tag() {
  const uint8_t h[10] = {0xFF, 0xFB, 0x90, 0, 0, 0, 0, 0, 0, 0};
  TEST_ASSERT_EQUAL_UINT32(0, id3TagSize(h, 10));
}
void test_tag_size_synchsafe() {
  // A large embedded picture: a 2,357,401-byte tag + 10 bytes of header
  const uint8_t h[10] = {'I', 'D', '3', 3, 0, 0, 0x01, 0x0F, 0x7F, 0x19};
  TEST_ASSERT_EQUAL_UINT32(((0x01u << 21) | (0x0Fu << 14) | (0x7Fu << 7) | 0x19u) + 10, id3TagSize(h, 10));
}
void test_tag_with_footer() {
  const uint8_t h[10] = {'I', 'D', '3', 4, 0, 0x10, 0, 0, 0, 100};
  TEST_ASSERT_EQUAL_UINT32(120, id3TagSize(h, 10));
}
void test_short_header() {
  const uint8_t h[3] = {'I', 'D', '3'};
  TEST_ASSERT_EQUAL_UINT32(0, id3TagSize(h, 3));
}
void test_progress_ignores_tag() {
  // 3,000,000-byte file, 2,400,000 of them cover art: at the start of the sound, 0 %, not 80 %.
  TEST_ASSERT_EQUAL_FLOAT(0.0f, storyProgress(2400000, 2400000, 3000000));
  TEST_ASSERT_EQUAL_FLOAT(0.5f, storyProgress(2700000, 2400000, 3000000));
  TEST_ASSERT_EQUAL_FLOAT(1.0f, storyProgress(3000000, 2400000, 3000000));
}
void test_progress_bounds() {
  TEST_ASSERT_EQUAL_FLOAT(0.0f, storyProgress(0, 2400000, 3000000));   // saved position 0
  TEST_ASSERT_EQUAL_FLOAT(1.0f, storyProgress(4000000, 0, 3000000));
  TEST_ASSERT_EQUAL_FLOAT(0.0f, storyProgress(10, 0, 0));
  TEST_ASSERT_EQUAL_FLOAT(0.0f, storyProgress(10, 500, 400));          // inconsistent tag
}

// A read error in the middle of the file is not the end of a story.
void test_reached_end() {
  TEST_ASSERT_TRUE(reachedEnd(1000000, 1000000));
  TEST_ASSERT_TRUE(reachedEnd(995000, 1000000));   // last frames still in the decoder buffer
  TEST_ASSERT_FALSE(reachedEnd(500000, 1000000));  // card error in the middle
  TEST_ASSERT_TRUE(reachedEnd(0, 0));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_reached_end);
  RUN_TEST(test_no_tag);
  RUN_TEST(test_tag_size_synchsafe);
  RUN_TEST(test_tag_with_footer);
  RUN_TEST(test_short_header);
  RUN_TEST(test_progress_ignores_tag);
  RUN_TEST(test_progress_bounds);
  return UNITY_END();
}
