#include <unity.h>
#include <story_list.h>

void setUp() {}
void tearDown() {}

void test_reconcile_keeps_saved_order() {
  auto r = reconcileOrder({"c","a","b"}, {"a","b","c"});
  TEST_ASSERT_TRUE((r == std::vector<std::string>{"c","a","b"}));
}
void test_reconcile_drops_missing_and_appends_new_sorted() {
  auto r = reconcileOrder({"c","x","a"}, {"a","c","e","d"});
  TEST_ASSERT_TRUE((r == std::vector<std::string>{"c","a","d","e"}));
}
void test_reconcile_no_duplicates() {
  auto r = reconcileOrder({"a","a","b"}, {"b","a","b"});
  TEST_ASSERT_TRUE((r == std::vector<std::string>{"a","b"}));
}
void test_reconcile_after_corrupt_json() {
  std::vector<std::string> saved;
  TEST_ASSERT_FALSE(orderFromJson("[\"a\",", saved));
  TEST_ASSERT_TRUE(saved.empty());
  auto r = reconcileOrder(saved, {"b","a"});
  TEST_ASSERT_TRUE((r == std::vector<std::string>{"a","b"}));
}
void test_order_json_roundtrip() {
  std::vector<std::string> out;
  TEST_ASSERT_TRUE(orderFromJson(orderToJson({"a1","b2"}), out));
  TEST_ASSERT_TRUE((out == std::vector<std::string>{"a1","b2"}));
}
void test_order_json_format() {
  TEST_ASSERT_EQUAL_STRING("[\"a1b2c3d4\",\"x\"]", orderToJson({"a1b2c3d4","x"}).c_str());
}
void test_order_json_rejects_non_strings() {
  std::vector<std::string> out;
  TEST_ASSERT_FALSE(orderFromJson("[1,2]", out));
  TEST_ASSERT_TRUE(out.empty());
}
void test_order_json_rejects_non_array() {
  std::vector<std::string> out{"stale"};
  TEST_ASSERT_FALSE(orderFromJson("{\"a\":1}", out));
  TEST_ASSERT_TRUE(out.empty());
}
void test_is_permutation() {
  TEST_ASSERT_TRUE(isPermutation({"a","b"}, {"b","a"}));
  TEST_ASSERT_FALSE(isPermutation({"a","b"}, {"a","a"}));
  TEST_ASSERT_FALSE(isPermutation({"a"}, {"a","b"}));
}
void test_new_story_id_format() {
  TEST_ASSERT_EQUAL_STRING("0000002a", newStoryId(42).c_str());
  TEST_ASSERT_EQUAL_STRING("ffffffff", newStoryId(0xFFFFFFFFu).c_str());
}

void test_valid_story_id() {
  TEST_ASSERT_TRUE(isValidStoryId("0000002a"));
  TEST_ASSERT_TRUE(isValidStoryId("a1b2c3d4"));
  TEST_ASSERT_FALSE(isValidStoryId(""));
  TEST_ASSERT_FALSE(isValidStoryId("A1B2C3D4"));      // capitals: never produced by newStoryId
  TEST_ASSERT_FALSE(isValidStoryId("a1b2c3d"));       // too short
  TEST_ASSERT_FALSE(isValidStoryId("../order"));      // escapes the /stories folder
  TEST_ASSERT_FALSE(isValidStoryId(".tmp-abcd"));
  TEST_ASSERT_FALSE(isValidStoryId("a1b2c3d4/x"));
}
void test_clean_title_trims_and_collapses() {
  TEST_ASSERT_EQUAL_STRING("The wolf", cleanTitle("  The \t wolf \n ").c_str());
}
void test_clean_title_keeps_utf8() {
  TEST_ASSERT_EQUAL_STRING("Zoë’s day 🐺", cleanTitle("Zoë’s day 🐺").c_str());  // check-release: allow
}
void test_clean_title_removes_control_chars() {
  TEST_ASSERT_EQUAL_STRING("ab", cleanTitle(std::string("a\x01\x7f" "b")).c_str());
}
void test_clean_title_cuts_long_titles_on_char_boundary() {
  std::string longTitle;
  for (int i = 0; i < 100; i++) longTitle += "é";  // 200 bytes, check-release: allow
  std::string t = cleanTitle(longTitle);
  TEST_ASSERT_EQUAL_UINT32(120, t.size());          // 60 whole two-byte letters, never half a character
  TEST_ASSERT_EQUAL_STRING("Untitled", cleanTitle("   ").c_str());
}
void test_cover_size_exact() { TEST_ASSERT_TRUE(isValidCoverSize(115200)); }
void test_cover_size_wrong() {
  TEST_ASSERT_FALSE(isValidCoverSize(0));
  TEST_ASSERT_FALSE(isValidCoverSize(115199));
  TEST_ASSERT_FALSE(isValidCoverSize(115201));
}

void test_raw_story_header() {
  RawStory r;
  TEST_ASSERT_TRUE(rawStoryFromJson("{\"title\":\"The \\\"grey\\\" wolf 🐺\",\"audio\":100,\"announcement\":20,\"cover\":115200}", 115320, r));
  TEST_ASSERT_EQUAL_STRING("The \"grey\" wolf 🐺", r.title.c_str());
  TEST_ASSERT_EQUAL(100, r.audio);
  TEST_ASSERT_EQUAL(20, r.announcement);
  TEST_ASSERT_EQUAL(115200, r.cover);
  TEST_ASSERT_TRUE(rawStoryFromJson("{\"title\":\"\",\"audio\":5,\"announcement\":0,\"cover\":0}", 5, r));
  TEST_ASSERT_EQUAL(0, r.cover);
}
void test_raw_story_header_refused() {
  RawStory r;
  const char* bad[] = {
    "", "not json", "{}", "{\"title\":\"x\",\"audio\":5}",
    "{\"title\":\"x\",\"audio\":0,\"announcement\":5,\"cover\":0}",         // no sound
    "{\"title\":\"x\",\"audio\":4,\"announcement\":0,\"cover\":0}",         // wrong sizes
    "{\"title\":\"x\",\"audio\":-5,\"announcement\":10,\"cover\":0}",
    "{\"title\":\"x\",\"audio\":\"5\",\"announcement\":0,\"cover\":0}",
    "{\"title\":3,\"audio\":5,\"announcement\":0,\"cover\":0}",
    "{\"title\":\"x\",\"audio\":2,\"announcement\":0,\"cover\":3}",         // cover of the wrong size
    "{\"title\":\"x\",\"audio\":4294967295,\"announcement\":6,\"cover\":0}",  // sum that would overflow
  };
  for (const char* line : bad) TEST_ASSERT_FALSE_MESSAGE(rawStoryFromJson(line, 5, r), line);
}
int main() {
  UNITY_BEGIN();
  RUN_TEST(test_valid_story_id);
  RUN_TEST(test_clean_title_trims_and_collapses);
  RUN_TEST(test_clean_title_keeps_utf8);
  RUN_TEST(test_clean_title_removes_control_chars);
  RUN_TEST(test_clean_title_cuts_long_titles_on_char_boundary);
  RUN_TEST(test_reconcile_keeps_saved_order);
  RUN_TEST(test_reconcile_drops_missing_and_appends_new_sorted);
  RUN_TEST(test_reconcile_no_duplicates);
  RUN_TEST(test_reconcile_after_corrupt_json);
  RUN_TEST(test_order_json_roundtrip);
  RUN_TEST(test_order_json_format);
  RUN_TEST(test_order_json_rejects_non_strings);
  RUN_TEST(test_order_json_rejects_non_array);
  RUN_TEST(test_is_permutation);
  RUN_TEST(test_new_story_id_format);
  RUN_TEST(test_raw_story_header);
  RUN_TEST(test_raw_story_header_refused);
  RUN_TEST(test_cover_size_exact);
  RUN_TEST(test_cover_size_wrong);
  return UNITY_END();
}
