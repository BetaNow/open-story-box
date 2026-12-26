#include <unity.h>
#include <box_machine.h>

#include <string>

void setUp() {}
void tearDown() {}

// Describes the exact list of actions: "ShowBrowse(1),PlayAnnouncement(1)"; ",start" if fromStart.
static std::string describe(const std::vector<Action>& actions) {
  static const char* names[] = {"PlayAnnouncement", "PlayStory", "PauseStory", "StopAudio", "ResetPosition",
                                "ShowBrowse", "ShowPlaying", "ShowEmpty", "ShowTransfer",
                                "ScreenOff", "ScreenOn", "SavePositions", "DeepSleep",
                                "OpenWifi", "CloseWifi", "ShowWifi"};
  std::string s;
  for (const auto& a : actions) {
    if (!s.empty()) s += ",";
    s += names[a.kind];
    if (a.index >= 0 || a.fromStart) {
      s += "(";
      if (a.index >= 0) s += std::to_string(a.index);
      if (a.fromStart) s += ",start";
      s += ")";
    }
  }
  return s;
}
#define EXPECT_ACTIONS(expected, actions) TEST_ASSERT_EQUAL_STRING(expected, describe(actions).c_str())

void test_begin_empty() {
  BoxMachine m;
  EXPECT_ACTIONS("ShowEmpty", m.begin(0, 3, 0));
  TEST_ASSERT_TRUE(m.mode() == Mode::Empty);
}
void test_begin_clamps_last_index() {
  BoxMachine m;
  EXPECT_ACTIONS("ShowBrowse(2)", m.begin(3, 9, 0));
  TEST_ASSERT_TRUE(m.mode() == Mode::Browse);
  TEST_ASSERT_EQUAL_INT(2, m.current());
}
void test_begin_unknown_index_is_first() {
  BoxMachine m;
  EXPECT_ACTIONS("ShowBrowse(0)", m.begin(3, -1, 0));
  TEST_ASSERT_EQUAL_INT(0, m.current());
}
void test_browse_next_announces() {
  BoxMachine m; m.begin(3, 0, 0);
  EXPECT_ACTIONS("ShowBrowse(1),PlayAnnouncement(1)", m.onButton(Button::Right, 10));
  TEST_ASSERT_EQUAL_INT(1, m.current());
  EXPECT_ACTIONS("ShowBrowse(0),PlayAnnouncement(0)", m.onButton(Button::Left, 20));
  TEST_ASSERT_EQUAL_INT(0, m.current());
}
// The buttons wrap around in both directions.
void test_browse_wraps_at_ends() {
  BoxMachine m; m.begin(3, 0, 0);
  EXPECT_ACTIONS("ShowBrowse(2),PlayAnnouncement(2)", m.onButton(Button::Left, 10));
  TEST_ASSERT_EQUAL_INT(2, m.current());
  EXPECT_ACTIONS("ShowBrowse(0),PlayAnnouncement(0)", m.onButton(Button::Right, 20));
  TEST_ASSERT_EQUAL_INT(0, m.current());
}
void test_single_story_arrows_do_nothing() {
  BoxMachine m; m.begin(1, 0, 0);
  EXPECT_ACTIONS("", m.onButton(Button::Left, 10));
  EXPECT_ACTIONS("", m.onButton(Button::Right, 20));
  m.onButton(Button::Middle, 30);
  EXPECT_ACTIONS("", m.onButton(Button::Right, 40));
}
void test_middle_starts_story_with_resume() {
  BoxMachine m; m.begin(3, 1, 0);
  EXPECT_ACTIONS("PlayStory(1),ShowPlaying(1)", m.onButton(Button::Middle, 10));
  TEST_ASSERT_TRUE(m.mode() == Mode::Playing);
}
void test_left_while_playing_restarts() {
  BoxMachine m; m.begin(3, 1, 0); m.onButton(Button::Middle, 10);
  EXPECT_ACTIONS("PlayStory(1,start)", m.onButton(Button::Left, 20));
  TEST_ASSERT_TRUE(m.mode() == Mode::Playing);
  TEST_ASSERT_EQUAL_INT(1, m.current());
}
void test_middle_while_playing_pauses_and_saves() {
  BoxMachine m; m.begin(3, 1, 0); m.onButton(Button::Middle, 10);
  EXPECT_ACTIONS("PauseStory(1),SavePositions,ShowBrowse(1)", m.onButton(Button::Middle, 20));
  TEST_ASSERT_TRUE(m.mode() == Mode::Browse);
}
// Switching to another story while listening starts it from the beginning.
void test_right_while_playing_next_from_start_and_wraps() {
  BoxMachine m; m.begin(2, 0, 0); m.onButton(Button::Middle, 10);
  EXPECT_ACTIONS("PlayStory(1,start),ShowPlaying(1)", m.onButton(Button::Right, 20));
  TEST_ASSERT_EQUAL_INT(1, m.current());
  EXPECT_ACTIONS("PlayStory(0,start),ShowPlaying(0)", m.onButton(Button::Right, 30));
  TEST_ASSERT_EQUAL_INT(0, m.current());
  TEST_ASSERT_TRUE(m.mode() == Mode::Playing);
}
// ◀ restarts; a second ◀ within 3 s goes to the previous story.
void test_second_left_within_3s_goes_previous() {
  BoxMachine m; m.begin(3, 1, 0); m.onButton(Button::Middle, 10);
  EXPECT_ACTIONS("PlayStory(1,start)", m.onButton(Button::Left, 1000));
  EXPECT_ACTIONS("PlayStory(0,start),ShowPlaying(0)", m.onButton(Button::Left, 1000 + DOUBLE_LEFT_MS - 1));
  TEST_ASSERT_EQUAL_INT(0, m.current());
  EXPECT_ACTIONS("PlayStory(0,start)", m.onButton(Button::Left, 1000 + 2 * DOUBLE_LEFT_MS + 10));
}
void test_double_left_on_first_wraps_to_last() {
  BoxMachine m; m.begin(3, 0, 0); m.onButton(Button::Middle, 10);
  m.onButton(Button::Left, 1000);
  EXPECT_ACTIONS("PlayStory(2,start),ShowPlaying(2)", m.onButton(Button::Left, 1500));
}
void test_left_in_browse_is_not_a_double_left() {
  BoxMachine m; m.begin(3, 2, 0);
  m.onButton(Button::Left, 1000);         // List: story 1
  m.onButton(Button::Middle, 1500);       // playing story 1
  EXPECT_ACTIONS("PlayStory(1,start)", m.onButton(Button::Left, 2000));
}
void test_story_end_chains_and_resets() {
  BoxMachine m; m.begin(3, 0, 0); m.onButton(Button::Middle, 10);
  EXPECT_ACTIONS("ResetPosition(0),PlayStory(1,start),ShowPlaying(1)", m.onStoryEnded(1000));
  TEST_ASSERT_TRUE(m.mode() == Mode::Playing);
  TEST_ASSERT_EQUAL_INT(1, m.current());
}
void test_last_story_end_back_to_first() {
  BoxMachine m; m.begin(3, 2, 0); m.onButton(Button::Middle, 10);
  EXPECT_ACTIONS("ResetPosition(2),StopAudio,ShowBrowse(0)", m.onStoryEnded(1000));
  TEST_ASSERT_TRUE(m.mode() == Mode::Browse);
  TEST_ASSERT_EQUAL_INT(0, m.current());
}
void test_story_end_ignored_when_not_playing() {
  BoxMachine m; m.begin(3, 0, 0);
  EXPECT_ACTIONS("", m.onStoryEnded(1000));
}
void test_transfer_pauses_playback_and_ignores_buttons() {
  BoxMachine m; m.begin(3, 1, 0); m.onButton(Button::Middle, 10);
  EXPECT_ACTIONS("PauseStory(1),SavePositions,ShowTransfer", m.onTransferStart(20));
  TEST_ASSERT_TRUE(m.mode() == Mode::Transfer);
  EXPECT_ACTIONS("", m.onButton(Button::Right, 30));
  EXPECT_ACTIONS("", m.onButton(Button::Middle, 40));
  EXPECT_ACTIONS("", m.onStoryEnded(50));
  EXPECT_ACTIONS("ShowBrowse(1)", m.onTransferEnd(4, 60));
  TEST_ASSERT_TRUE(m.mode() == Mode::Browse);
}
void test_transfer_from_browse_just_shows_transfer() {
  BoxMachine m; m.begin(3, 0, 0);
  EXPECT_ACTIONS("ShowTransfer", m.onTransferStart(10));
}
void test_transfer_end_clamps_index() {
  BoxMachine m; m.begin(3, 2, 0); m.onTransferStart(10);
  EXPECT_ACTIONS("ShowBrowse(0)", m.onTransferEnd(1, 20));
  TEST_ASSERT_EQUAL_INT(0, m.current());
}
void test_transfer_into_empty_box() {
  BoxMachine m; m.begin(0, -1, 0);
  EXPECT_ACTIONS("ShowTransfer", m.onTransferStart(10));
  EXPECT_ACTIONS("ShowBrowse(0)", m.onTransferEnd(1, 20));
  TEST_ASSERT_TRUE(m.mode() == Mode::Browse);
  m.onTransferStart(30);
  EXPECT_ACTIONS("ShowEmpty", m.onTransferEnd(0, 40));
  TEST_ASSERT_TRUE(m.mode() == Mode::Empty);
}
void test_transfer_turns_screen_on() {
  BoxMachine m; m.begin(3, 0, 0); m.onTick(SCREEN_OFF_MS);
  EXPECT_ACTIONS("ScreenOn,ShowTransfer", m.onTransferStart(SCREEN_OFF_MS + 1));
  TEST_ASSERT_TRUE(m.screenOn());
}
void test_empty_buttons_do_nothing() {
  BoxMachine m; m.begin(0, -1, 0);
  EXPECT_ACTIONS("", m.onButton(Button::Left, 10));
  EXPECT_ACTIONS("", m.onButton(Button::Middle, 20));
  EXPECT_ACTIONS("", m.onButton(Button::Right, 30));
}
void test_idle_screen_off_at_15min_then_sleep_at_30min() {
  BoxMachine m; m.begin(3, 0, 0);
  EXPECT_ACTIONS("", m.onTick(SCREEN_OFF_MS - 1));
  EXPECT_ACTIONS("ScreenOff", m.onTick(SCREEN_OFF_MS));
  TEST_ASSERT_FALSE(m.screenOn());
  EXPECT_ACTIONS("", m.onTick(SCREEN_OFF_MS + 1000));  // only once
  EXPECT_ACTIONS("SavePositions,DeepSleep", m.onTick(SLEEP_MS));
  EXPECT_ACTIONS("", m.onTick(SLEEP_MS + 1000));
}
void test_idle_counts_from_last_press() {
  BoxMachine m; m.begin(3, 0, 0);
  m.onButton(Button::Right, 60000);
  EXPECT_ACTIONS("", m.onTick(SCREEN_OFF_MS));
  EXPECT_ACTIONS("ScreenOff", m.onTick(60000 + SCREEN_OFF_MS));
}
void test_idle_in_empty_box_sleeps_too() {
  BoxMachine m; m.begin(0, -1, 0);
  EXPECT_ACTIONS("ScreenOff", m.onTick(SCREEN_OFF_MS));
  EXPECT_ACTIONS("SavePositions,DeepSleep", m.onTick(SLEEP_MS));
}
void test_never_sleeps_while_playing() {
  BoxMachine m; m.begin(3, 0, 0); m.onButton(Button::Middle, 0);
  EXPECT_ACTIONS("", m.onTick(SLEEP_MS * 2));
  TEST_ASSERT_TRUE(m.screenOn());
}
void test_never_sleeps_during_transfer() {
  BoxMachine m; m.begin(3, 0, 0); m.onTransferStart(0);
  EXPECT_ACTIONS("", m.onTick(SLEEP_MS * 2));
}
void test_idle_timer_restarts_when_last_story_ends() {
  BoxMachine m; m.begin(1, 0, 0); m.onButton(Button::Middle, 0);
  uint32_t end = SLEEP_MS * 2;  // a very long story
  m.onStoryEnded(end);
  EXPECT_ACTIONS("", m.onTick(end + 1000));
  EXPECT_ACTIONS("ScreenOff", m.onTick(end + SCREEN_OFF_MS));
}
void test_idle_timer_restarts_after_transfer() {
  BoxMachine m; m.begin(3, 0, 0); m.onTransferStart(0);
  m.onTransferEnd(3, SLEEP_MS);
  EXPECT_ACTIONS("", m.onTick(SLEEP_MS + 1000));
}
void test_button_wakes_screen_and_acts() {
  BoxMachine m; m.begin(3, 0, 0); m.onTick(SCREEN_OFF_MS);
  EXPECT_ACTIONS("ScreenOn,ShowBrowse(1),PlayAnnouncement(1)", m.onButton(Button::Right, SCREEN_OFF_MS + 5));
  TEST_ASSERT_TRUE(m.screenOn());
}
void test_button_wakes_screen_even_without_action() {
  BoxMachine m; m.begin(1, 0, 0); m.onTick(SCREEN_OFF_MS);  // a single story: ◀ has nothing to do
  EXPECT_ACTIONS("ScreenOn", m.onButton(Button::Left, SCREEN_OFF_MS + 5));
  BoxMachine e; e.begin(0, -1, 0); e.onTick(SCREEN_OFF_MS);
  EXPECT_ACTIONS("ScreenOn", e.onButton(Button::Middle, SCREEN_OFF_MS + 5));
}

// A story that cannot be read must not leave a silent fake "playing" state
// that keeps the box from falling asleep.
void test_failed_story_goes_back_to_list_and_can_sleep() {
  BoxMachine m; m.begin(3, 1, 0); m.onButton(Button::Middle, 10);
  EXPECT_ACTIONS("StopAudio,ShowBrowse(1)", m.onStoryFailed(100));
  TEST_ASSERT_TRUE(m.mode() == Mode::Browse);
  EXPECT_ACTIONS("ScreenOff", m.onTick(100 + SCREEN_OFF_MS));
  EXPECT_ACTIONS("SavePositions,DeepSleep", m.onTick(100 + SLEEP_MS));
}
void test_story_failed_ignored_when_not_playing() {
  BoxMachine m; m.begin(3, 1, 0);
  EXPECT_ACTIONS("", m.onStoryFailed(100));
}
// After a deletion or a new order, the box stays on the same story
// (the caller gives its new place).
void test_transfer_end_follows_the_story() {
  BoxMachine m; m.begin(4, 2, 0); m.onTransferStart(10);
  EXPECT_ACTIONS("ShowBrowse(1)", m.onTransferEnd(3, 1, 20));
  TEST_ASSERT_EQUAL_INT(1, m.current());
}
void test_transfer_end_unknown_story_keeps_clamped_index() {
  BoxMachine m; m.begin(4, 3, 0); m.onTransferStart(10);
  EXPECT_ACTIONS("ShowBrowse(2)", m.onTransferEnd(3, -1, 20));
}
// A grown-up using the page keeps the box awake.
void test_activity_restarts_idle_timer() {
  BoxMachine m; m.begin(3, 0, 0);
  m.onActivity(SCREEN_OFF_MS - 10);
  EXPECT_ACTIONS("", m.onTick(SCREEN_OFF_MS));
  EXPECT_ACTIONS("ScreenOff", m.onTick(SCREEN_OFF_MS - 10 + SCREEN_OFF_MS));
}
// ---------- WiFi closed by default ----------
void test_wifi_closed_at_start() {
  BoxMachine m; m.begin(3, 0, 0);
  TEST_ASSERT_FALSE(m.wifiOpen());
}
void test_wifi_gesture_opens_and_shows_steps() {
  BoxMachine m; m.begin(3, 1, 0);
  EXPECT_ACTIONS("OpenWifi,ShowWifi", m.onWifiGesture(10));
  TEST_ASSERT_TRUE(m.mode() == Mode::Wifi);
  TEST_ASSERT_TRUE(m.wifiOpen());
}
void test_wifi_gesture_pauses_the_story() {
  BoxMachine m; m.begin(3, 1, 0); m.onButton(Button::Middle, 10);
  EXPECT_ACTIONS("PauseStory(1),SavePositions,OpenWifi,ShowWifi", m.onWifiGesture(20));
  EXPECT_ACTIONS("CloseWifi,ShowBrowse(1)", m.onButton(Button::Middle, 30));  // back on the same story
}
void test_wifi_middle_closes() {
  BoxMachine m; m.begin(3, 1, 0); m.onWifiGesture(10);
  EXPECT_ACTIONS("CloseWifi,ShowBrowse(1)", m.onButton(Button::Middle, 20));
  TEST_ASSERT_FALSE(m.wifiOpen());
  TEST_ASSERT_TRUE(m.mode() == Mode::Browse);
}
void test_wifi_arrows_do_nothing_on_steps() {
  BoxMachine m; m.begin(3, 1, 0); m.onWifiGesture(10);
  EXPECT_ACTIONS("", m.onButton(Button::Left, 20));
  EXPECT_ACTIONS("", m.onButton(Button::Right, 30));
  TEST_ASSERT_TRUE(m.mode() == Mode::Wifi);
}
void test_wifi_gesture_on_empty_box() {
  BoxMachine m; m.begin(0, -1, 0);
  EXPECT_ACTIONS("OpenWifi,ShowWifi", m.onWifiGesture(10));
  EXPECT_ACTIONS("CloseWifi,ShowEmpty", m.onButton(Button::Middle, 20));
}
void test_wifi_closes_after_the_delay_on_steps() {
  BoxMachine m; m.begin(3, 1, 0); m.onWifiGesture(10);
  EXPECT_ACTIONS("", m.onTick(10 + WIFI_OPEN_MS - 1));
  // Nobody for more than 15 min: the screen turns off at the same time; the box does not sleep yet.
  EXPECT_ACTIONS("CloseWifi,ShowBrowse(1),ScreenOff", m.onTick(10 + WIFI_OPEN_MS));
  EXPECT_ACTIONS("", m.onTick(11 + WIFI_OPEN_MS));
}
void test_wifi_requests_keep_it_open() {
  BoxMachine m; m.begin(3, 1, 0); m.onWifiGesture(0);
  m.onActivity(WIFI_OPEN_MS - 5);
  EXPECT_ACTIONS("", m.onTick(WIFI_OPEN_MS + 5));
  EXPECT_ACTIONS("CloseWifi,ShowBrowse(1),ScreenOff", m.onTick(2 * WIFI_OPEN_MS - 5));
}
void test_wifi_stays_open_in_list_after_a_transfer() {
  BoxMachine m; m.begin(3, 1, 0); m.onWifiGesture(0);
  EXPECT_ACTIONS("ShowTransfer", m.onTransferStart(100));
  EXPECT_ACTIONS("ShowBrowse(1)", m.onTransferEnd(4, 1, 200));
  TEST_ASSERT_TRUE(m.wifiOpen());
  EXPECT_ACTIONS("ShowWifi", m.onWifiGesture(300));  // doing the gesture again shows the steps again
}
void test_wifi_never_closes_during_a_transfer() {
  BoxMachine m; m.begin(3, 1, 0); m.onWifiGesture(0); m.onTransferStart(100);
  EXPECT_ACTIONS("", m.onTick(5 * WIFI_OPEN_MS));
  EXPECT_ACTIONS("ShowBrowse(1)", m.onTransferEnd(4, 1, 5 * WIFI_OPEN_MS));
  EXPECT_ACTIONS("ScreenOff", m.onTick(6 * WIFI_OPEN_MS - 1));
  TEST_ASSERT_TRUE(m.wifiOpen());  // the delay starts again from the end of the upload
  EXPECT_ACTIONS("CloseWifi", m.onTick(6 * WIFI_OPEN_MS));
}
void test_wifi_closes_during_a_story_without_stopping_it() {
  BoxMachine m; m.begin(3, 1, 0); m.onWifiGesture(0); m.onTransferStart(1); m.onTransferEnd(3, 1, 2);
  m.onButton(Button::Middle, 10);
  EXPECT_ACTIONS("CloseWifi", m.onTick(WIFI_OPEN_MS + 2));
  TEST_ASSERT_TRUE(m.mode() == Mode::Playing);
  TEST_ASSERT_FALSE(m.wifiOpen());
}
void test_wifi_gesture_ignored_during_transfer() {
  BoxMachine m; m.begin(3, 1, 0); m.onTransferStart(100);
  EXPECT_ACTIONS("", m.onWifiGesture(200));
  TEST_ASSERT_FALSE(m.wifiOpen());
}
void test_wifi_gesture_wakes_the_screen() {
  BoxMachine m; m.begin(3, 1, 0); m.onTick(SCREEN_OFF_MS);
  EXPECT_ACTIONS("ScreenOn,OpenWifi,ShowWifi", m.onWifiGesture(SCREEN_OFF_MS + 5));
}
// After an update: WiFi reopens without leaving the list, and closes as usual.
void test_wifi_reopened_after_update() {
  BoxMachine m; m.begin(3, 1, 0);
  EXPECT_ACTIONS("OpenWifi", m.openWifiQuietly(50));
  TEST_ASSERT_TRUE(m.mode() == Mode::Browse);
  TEST_ASSERT_TRUE(m.wifiOpen());
  EXPECT_ACTIONS("", m.openWifiQuietly(60));
  EXPECT_ACTIONS("CloseWifi,ScreenOff", m.onTick(50 + WIFI_OPEN_MS));
}
void test_wifi_does_not_prevent_sleep() {
  BoxMachine m; m.begin(3, 1, 0); m.onWifiGesture(0);
  m.onTick(WIFI_OPEN_MS);
  m.onTick(SCREEN_OFF_MS);
  EXPECT_ACTIONS("SavePositions,DeepSleep", m.onTick(SLEEP_MS));
}
void test_card_inserted_while_wifi_is_open() {  // the box starts without a card, then one is inserted
  BoxMachine m; m.onWifiGesture(10);
  EXPECT_ACTIONS("ShowBrowse(0)", m.begin(3, 0, 20));
  TEST_ASSERT_TRUE(m.wifiOpen());
}

// The page asks for something during a turn of the loop: the time recorded is slightly after the one
// of the start of the turn, with which onTick is then called.
void test_request_during_the_loop_never_closes_nor_sleeps() {
  BoxMachine m; m.begin(3, 1, 0); m.openWifiQuietly(0);
  m.onActivity(1012);
  EXPECT_ACTIONS("", m.onTick(1000));
  TEST_ASSERT_TRUE(m.wifiOpen());
  EXPECT_ACTIONS("CloseWifi,ScreenOff", m.onTick(1012 + WIFI_OPEN_MS));
}
void test_long_transfer_ending_in_the_loop() {  // the upload lasted two minutes within a single turn
  BoxMachine m; m.begin(3, 1, 0); m.openWifiQuietly(0);
  m.onTransferStart(1000); m.onTransferEnd(4, 1, 121000);
  EXPECT_ACTIONS("", m.onTick(1000));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_request_during_the_loop_never_closes_nor_sleeps);
  RUN_TEST(test_long_transfer_ending_in_the_loop);
  RUN_TEST(test_failed_story_goes_back_to_list_and_can_sleep);
  RUN_TEST(test_story_failed_ignored_when_not_playing);
  RUN_TEST(test_transfer_end_follows_the_story);
  RUN_TEST(test_transfer_end_unknown_story_keeps_clamped_index);
  RUN_TEST(test_activity_restarts_idle_timer);
  RUN_TEST(test_wifi_closed_at_start);
  RUN_TEST(test_wifi_gesture_opens_and_shows_steps);
  RUN_TEST(test_wifi_gesture_pauses_the_story);
  RUN_TEST(test_wifi_middle_closes);
  RUN_TEST(test_wifi_arrows_do_nothing_on_steps);
  RUN_TEST(test_wifi_gesture_on_empty_box);
  RUN_TEST(test_wifi_closes_after_the_delay_on_steps);
  RUN_TEST(test_wifi_requests_keep_it_open);
  RUN_TEST(test_wifi_stays_open_in_list_after_a_transfer);
  RUN_TEST(test_wifi_never_closes_during_a_transfer);
  RUN_TEST(test_wifi_closes_during_a_story_without_stopping_it);
  RUN_TEST(test_wifi_gesture_ignored_during_transfer);
  RUN_TEST(test_wifi_gesture_wakes_the_screen);
  RUN_TEST(test_wifi_reopened_after_update);
  RUN_TEST(test_wifi_does_not_prevent_sleep);
  RUN_TEST(test_card_inserted_while_wifi_is_open);
  RUN_TEST(test_begin_empty);
  RUN_TEST(test_begin_clamps_last_index);
  RUN_TEST(test_begin_unknown_index_is_first);
  RUN_TEST(test_browse_next_announces);
  RUN_TEST(test_browse_wraps_at_ends);
  RUN_TEST(test_single_story_arrows_do_nothing);
  RUN_TEST(test_middle_starts_story_with_resume);
  RUN_TEST(test_left_while_playing_restarts);
  RUN_TEST(test_middle_while_playing_pauses_and_saves);
  RUN_TEST(test_right_while_playing_next_from_start_and_wraps);
  RUN_TEST(test_second_left_within_3s_goes_previous);
  RUN_TEST(test_double_left_on_first_wraps_to_last);
  RUN_TEST(test_left_in_browse_is_not_a_double_left);
  RUN_TEST(test_story_end_chains_and_resets);
  RUN_TEST(test_last_story_end_back_to_first);
  RUN_TEST(test_story_end_ignored_when_not_playing);
  RUN_TEST(test_transfer_pauses_playback_and_ignores_buttons);
  RUN_TEST(test_transfer_from_browse_just_shows_transfer);
  RUN_TEST(test_transfer_end_clamps_index);
  RUN_TEST(test_transfer_into_empty_box);
  RUN_TEST(test_transfer_turns_screen_on);
  RUN_TEST(test_empty_buttons_do_nothing);
  RUN_TEST(test_idle_screen_off_at_15min_then_sleep_at_30min);
  RUN_TEST(test_idle_counts_from_last_press);
  RUN_TEST(test_idle_in_empty_box_sleeps_too);
  RUN_TEST(test_never_sleeps_while_playing);
  RUN_TEST(test_never_sleeps_during_transfer);
  RUN_TEST(test_idle_timer_restarts_when_last_story_ends);
  RUN_TEST(test_idle_timer_restarts_after_transfer);
  RUN_TEST(test_button_wakes_screen_and_acts);
  RUN_TEST(test_button_wakes_screen_even_without_action);
  return UNITY_END();
}
