#include <unity.h>
#include <volume_hud.h>

#include <cmath>

void setUp() {}
void tearDown() {}

constexpr uint32_t FRAME = 40;

struct Sim {
  VolumeHud hud;
  uint32_t now = 1000;
  float knob = .5f;
  float maxJump = 0, maxSize = 0;
  int frames = 0;  // frames actually drawn
  void run(uint32_t ms) {
    for (uint32_t end = now + ms; now < end; now += FRAME) {
      hud.onKnob(knob, now);
      float before = hud.pos();
      if (hud.tick(now)) frames++;
      maxJump = std::fmax(maxJump, std::fabs(hud.pos() - before));
      maxSize = std::fmax(maxSize, hud.size());
    }
  }
};

void test_first_reading_shows_nothing() {
  Sim s;
  s.run(3000);
  TEST_ASSERT_FALSE(s.hud.visible());
  TEST_ASSERT_EQUAL_INT(0, s.frames);
}
void test_noise_shows_nothing() {
  Sim s;
  for (int i = 0; i < 500; i++) {
    s.knob = .5f + (i % 2 ? .02f : -.009f);
    s.run(FRAME);
    TEST_ASSERT_FALSE(s.hud.visible());
  }
}
void test_real_move_slides_in_then_grows() {
  Sim s;
  s.run(200);
  s.knob = .54f;
  s.run(FRAME * 2);
  TEST_ASSERT_TRUE(s.hud.visible());
  TEST_ASSERT_TRUE(s.hud.pos() < .5f);
  TEST_ASSERT_FLOAT_WITHIN(.02f, .6f, s.hud.size());  // small while it slides
  s.run(1000);
  TEST_ASSERT_FLOAT_WITHIN(.01f, 1, s.hud.pos());
  TEST_ASSERT_FLOAT_WITHIN(.01f, 1, s.hud.size());
  TEST_ASSERT_FLOAT_WITHIN(.01f, .54f, s.hud.level());
  TEST_ASSERT_TRUE(s.maxSize > 1.005f && s.maxSize < 1.05f);  // very slight bounce
}
void test_leaves_after_the_last_move() {
  Sim s;
  s.run(200);
  s.knob = .7f;
  s.run(1400);
  TEST_ASSERT_FLOAT_WITHIN(.01f, 1, s.hud.pos());
  s.run(1200);
  TEST_ASSERT_FALSE(s.hud.visible());
  TEST_ASSERT_TRUE(s.hud.pos() == 0);
}
void test_slides_in_every_time() {
  Sim s;
  s.run(200);
  for (int i = 0; i < 10; i++) {
    s.knob = i % 2 ? .3f : .8f;
    s.run(FRAME);
    TEST_ASSERT_TRUE(s.hud.pos() < .3f);  // really starts from outside
    s.run(3000);
    TEST_ASSERT_FALSE(s.hud.visible());
  }
}
void test_turning_again_while_leaving_never_jumps() {
  Sim s;
  s.run(200);
  s.knob = .7f;
  s.run(1720);
  TEST_ASSERT_TRUE(s.hud.pos() > .1f && s.hud.pos() < .95f);
  s.knob = .2f;
  s.run(800);
  TEST_ASSERT_TRUE(s.hud.pos() > .97f);
  TEST_ASSERT_TRUE(s.maxJump < .3f);
}
void test_slow_continuous_turn_stays_visible() {
  Sim s;
  s.knob = 0;
  s.run(200);
  for (int i = 1; i <= 200; i++) {
    s.knob = i / 200.f;
    s.run(FRAME);
    if (i > 30) TEST_ASSERT_TRUE(s.hud.pos() > .9f);
  }
  s.run(400);
  TEST_ASSERT_FLOAT_WITHIN(.01f, 1, s.hud.level());  // full: not stopped at the last threshold
}
void test_still_bar_is_not_redrawn() {
  Sim s;
  s.run(200);
  s.knob = .7f;
  s.run(1000);
  s.frames = 0;
  s.run(400);
  TEST_ASSERT_EQUAL_INT(0, s.frames);
}
void test_unplugged_shows_nothing() {
  Sim s;
  s.run(200);
  s.knob = -1;
  s.run(500);
  TEST_ASSERT_FALSE(s.hud.visible());
  s.knob = .9f;  // plugged back in: a new reference, not a movement
  s.run(500);
  TEST_ASSERT_FALSE(s.hud.visible());
}
void test_hide_is_immediate_and_forgets_the_move() {
  Sim s;
  s.run(200);
  s.knob = .8f;
  s.run(400);
  s.hud.hide();
  TEST_ASSERT_FALSE(s.hud.visible());
  s.run(500);
  TEST_ASSERT_FALSE(s.hud.visible());
}
void test_clock_wrap() {
  Sim s;
  s.now = 0xFFFFFF00u;
  s.hud.onKnob(.5f, s.now);
  s.hud.tick(s.now);
  s.hud.onKnob(.8f, s.now + 100);
  for (uint32_t t = 100; t < 1100; t += FRAME) { s.hud.onKnob(.8f, s.now + t); s.hud.tick(s.now + t); }
  TEST_ASSERT_FLOAT_WITHIN(.01f, 1, s.hud.pos());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_first_reading_shows_nothing);
  RUN_TEST(test_noise_shows_nothing);
  RUN_TEST(test_real_move_slides_in_then_grows);
  RUN_TEST(test_leaves_after_the_last_move);
  RUN_TEST(test_slides_in_every_time);
  RUN_TEST(test_turning_again_while_leaving_never_jumps);
  RUN_TEST(test_slow_continuous_turn_stays_visible);
  RUN_TEST(test_still_bar_is_not_redrawn);
  RUN_TEST(test_unplugged_shows_nothing);
  RUN_TEST(test_hide_is_immediate_and_forgets_the_move);
  RUN_TEST(test_clock_wrap);
  return UNITY_END();
}
