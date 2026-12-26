#include <unity.h>
#include <positions.h>

void setUp() {}
void tearDown() {}

void test_unknown_is_zero() { Positions p; TEST_ASSERT_EQUAL_UINT32(0, p.get("a")); }
void test_set_get_reset() {
  Positions p; p.set("a", 5000, 0); TEST_ASSERT_EQUAL_UINT32(5000, p.get("a"));
  p.reset("a", 1); TEST_ASSERT_EQUAL_UINT32(0, p.get("a"));
}
void test_save_cadence_10s() {
  Positions p; p.markSaved(0);
  p.set("a", 1, 1000); TEST_ASSERT_FALSE(p.shouldSave(9999));
  TEST_ASSERT_TRUE(p.shouldSave(10000));
  p.markSaved(10000); TEST_ASSERT_FALSE(p.shouldSave(30000));  // nothing changed
}
void test_dirty_flag() {
  Positions p; TEST_ASSERT_FALSE(p.dirty());
  p.set("a", 1, 0); TEST_ASSERT_TRUE(p.dirty());
  p.markSaved(0); TEST_ASSERT_FALSE(p.dirty());
  p.setCurrent(2, 0); TEST_ASSERT_TRUE(p.dirty());
}
void test_json_roundtrip_and_corrupt() {
  Positions p; p.set("a", 7, 0); p.set("b", 9, 0); p.setCurrent(1, 0);
  Positions q; TEST_ASSERT_TRUE(q.fromJson(p.toJson()));
  TEST_ASSERT_EQUAL_UINT32(9, q.get("b")); TEST_ASSERT_EQUAL_INT(1, q.current());
  Positions r; TEST_ASSERT_FALSE(r.fromJson("{oops")); TEST_ASSERT_EQUAL_UINT32(0, r.get("a"));
  TEST_ASSERT_EQUAL_INT(-1, r.current());
}
void test_corrupt_json_clears_previous() {
  Positions p; p.set("a", 7, 0); p.setCurrent(3, 0);
  TEST_ASSERT_FALSE(p.fromJson("[1,2]"));
  TEST_ASSERT_EQUAL_UINT32(0, p.get("a"));
  TEST_ASSERT_EQUAL_INT(-1, p.current());
}
void test_current_absent_is_minus_one() {
  Positions p; TEST_ASSERT_TRUE(p.fromJson("{\"a\":3}"));
  TEST_ASSERT_EQUAL_INT(-1, p.current());
  TEST_ASSERT_EQUAL_UINT32(3, p.get("a"));
}
void test_forget_removes() { Positions p; p.set("a", 3, 0); p.forget("a", 1); TEST_ASSERT_EQUAL_UINT32(0, p.get("a")); }

// The story on screen is remembered by its id, not by its place.
void test_current_id_roundtrip() {
  Positions p; p.setCurrentId("a1b2c3d4", 0);
  TEST_ASSERT_TRUE(p.dirty());
  Positions q; TEST_ASSERT_TRUE(q.fromJson(p.toJson()));
  TEST_ASSERT_EQUAL_STRING("a1b2c3d4", q.currentId().c_str());
}
void test_old_files_keep_their_index() {
  Positions p; TEST_ASSERT_TRUE(p.fromJson("{\"_current\":2,\"a\":5}"));
  TEST_ASSERT_EQUAL_STRING("", p.currentId().c_str());
  TEST_ASSERT_EQUAL_INT(2, p.current());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_current_id_roundtrip);
  RUN_TEST(test_old_files_keep_their_index);
  RUN_TEST(test_unknown_is_zero);
  RUN_TEST(test_set_get_reset);
  RUN_TEST(test_save_cadence_10s);
  RUN_TEST(test_dirty_flag);
  RUN_TEST(test_json_roundtrip_and_corrupt);
  RUN_TEST(test_corrupt_json_clears_previous);
  RUN_TEST(test_current_absent_is_minus_one);
  RUN_TEST(test_forget_removes);
  return UNITY_END();
}
