#include <unity.h>
#include <wifi_setup.h>

void setUp() {}
void tearDown() {}

using P = PortalPlan;
constexpr bool SAVED = true, PHONE = true, LOST = true;

void test_saved_wifi_retried_every_30_s_when_alone() {
  P p; p.start(1000);
  TEST_ASSERT_EQUAL(P::Nothing, p.step(SAVED, !PHONE, !LOST, 30999));
  TEST_ASSERT_EQUAL(P::Connect, p.step(SAVED, !PHONE, !LOST, 31000));
  TEST_ASSERT_EQUAL(P::Nothing, p.step(SAVED, !PHONE, !LOST, 38999));
  TEST_ASSERT_EQUAL(P::Stop, p.step(SAVED, !PHONE, !LOST, 39000));  // 8 s, no more: the radio is for the phone
  TEST_ASSERT_EQUAL(P::Nothing, p.step(SAVED, !PHONE, !LOST, 68999));
  TEST_ASSERT_EQUAL(P::Connect, p.step(SAVED, !PHONE, !LOST, 69000));
}
void test_retry_stops_as_soon_as_a_phone_joins() {
  P p; p.start(0);
  p.step(SAVED, !PHONE, !LOST, 30000);
  TEST_ASSERT_EQUAL(P::Stop, p.step(SAVED, PHONE, !LOST, 31000));
  TEST_ASSERT_EQUAL(P::Nothing, p.step(SAVED, PHONE, !LOST, 200000));  // nothing else while it is there
}
void test_retry_stops_when_the_attempt_fails() {
  P p; p.start(0);
  p.step(SAVED, !PHONE, !LOST, 30000);
  TEST_ASSERT_EQUAL(P::Stop, p.step(SAVED, !PHONE, LOST, 32000));
}
void test_nothing_to_retry_without_saved_wifi() {
  P p; p.start(0);
  TEST_ASSERT_EQUAL(P::Nothing, p.step(!SAVED, !PHONE, !LOST, 500000));
}
// WiFi chosen on the phone. Measured on the box: some routers refuse the first tries (reason 202,
// like a wrong password) and accept 5 s later. So keep trying before saying "not accepted".
void test_chosen_wifi_is_retried_after_a_refusal() {
  P p; p.start(0);
  p.chosenFailed();
  TEST_ASSERT_TRUE(p.tryingChosen());
  TEST_ASSERT_EQUAL(P::Connect, p.step(SAVED, PHONE, !LOST, 20000));
  TEST_ASSERT_EQUAL(P::Nothing, p.step(SAVED, PHONE, LOST, 21000));  // refused, wait a little
  TEST_ASSERT_EQUAL(P::Nothing, p.step(SAVED, PHONE, LOST, 23999));
  TEST_ASSERT_EQUAL(P::Connect, p.step(SAVED, PHONE, LOST, 24000));
  TEST_ASSERT_EQUAL(P::Nothing, p.step(SAVED, PHONE, !LOST, 24010));
  TEST_ASSERT_TRUE(p.tryingChosen());
}
void test_chosen_wifi_fails_after_16_s() {
  P p; p.start(0);
  p.chosenFailed();
  int connects = 0, failed = 0;
  uint32_t failedAt = 0;
  for (uint32_t t = 20000; t < 60000; t += 10) {
    P::Do d = p.step(SAVED, PHONE, true, t);
    connects += d == P::Connect;
    if (d == P::Failed) { failed++; failedAt = t; }
  }
  TEST_ASSERT_EQUAL_INT(4, connects);
  TEST_ASSERT_EQUAL_INT(1, failed);  // said only once
  TEST_ASSERT_EQUAL_UINT32(36000, failedAt);
  TEST_ASSERT_FALSE(p.tryingChosen());
}
// An attempt still in progress (no refusal, no connection) is not cut off by the next one.
void test_chosen_wifi_slow_attempt_is_left_alone() {
  P p; p.start(0);
  p.chosenFailed();
  p.step(SAVED, !PHONE, !LOST, 20000);
  for (uint32_t t = 20010; t < 36000; t += 10) TEST_ASSERT_EQUAL(P::Nothing, p.step(SAVED, !PHONE, !LOST, t));
  TEST_ASSERT_EQUAL(P::Failed, p.step(SAVED, !PHONE, !LOST, 36000));
  TEST_ASSERT_EQUAL(P::Nothing, p.step(SAVED, !PHONE, !LOST, 65999));
  TEST_ASSERT_EQUAL(P::Connect, p.step(SAVED, !PHONE, !LOST, 66000));
}
void test_start_forgets_everything() {
  P p; p.start(0); p.chosenFailed(); p.start(1000);
  TEST_ASSERT_FALSE(p.tryingChosen());
  TEST_ASSERT_EQUAL(P::Nothing, p.step(SAVED, !PHONE, !LOST, 2000));
}
void test_problem_from_reason() {
  TEST_ASSERT_TRUE(wifiProblem(15) == WifiProblem::Password);
  TEST_ASSERT_TRUE(wifiProblem(202) == WifiProblem::Password);
  TEST_ASSERT_TRUE(wifiProblem(204) == WifiProblem::Password);
  TEST_ASSERT_TRUE(wifiProblem(201) == WifiProblem::Unreachable);
  TEST_ASSERT_TRUE(wifiProblem(2) == WifiProblem::Unreachable);
  TEST_ASSERT_TRUE(wifiProblem(0) == WifiProblem::Unreachable);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_saved_wifi_retried_every_30_s_when_alone);
  RUN_TEST(test_retry_stops_as_soon_as_a_phone_joins);
  RUN_TEST(test_retry_stops_when_the_attempt_fails);
  RUN_TEST(test_nothing_to_retry_without_saved_wifi);
  RUN_TEST(test_chosen_wifi_is_retried_after_a_refusal);
  RUN_TEST(test_chosen_wifi_fails_after_16_s);
  RUN_TEST(test_chosen_wifi_slow_attempt_is_left_alone);
  RUN_TEST(test_start_forgets_everything);
  RUN_TEST(test_problem_from_reason);
  return UNITY_END();
}
