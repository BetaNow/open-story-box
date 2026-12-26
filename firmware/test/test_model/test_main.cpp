#include <unity.h>
#include <model.h>

void setUp() {}
void tearDown() {}

void test_every_model_has_an_id_that_reads_back() {
  const char* ids[] = {"classic", "rugby", "football", "space"};
  Model models[] = {Model::Classic, Model::Rugby, Model::Football, Model::Space};
  for (int i = 0; i < 4; i++) {
    TEST_ASSERT_EQUAL_STRING(ids[i], modelId(models[i]));
    Model back = models[(i + 1) % 4];
    TEST_ASSERT_TRUE(modelFromId(ids[i], back));
    TEST_ASSERT_TRUE(back == models[i]);
  }
}
void test_unknown_ids_change_nothing() {
  Model m = Model::Space;
  for (const char* id : {"", "Rugby", "rugby ", "castle"}) TEST_ASSERT_FALSE_MESSAGE(modelFromId(id, m), id);
  TEST_ASSERT_TRUE(m == Model::Space);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_every_model_has_an_id_that_reads_back);
  RUN_TEST(test_unknown_ids_change_nothing);
  return UNITY_END();
}
