// The sleep timer's rules (sleep_timer.h), with a clock of our own.
#include <chrono>

#include "sleep_timer.h"
#include "test_framework.h"

using namespace mousiki;
using Clock = SleepTimer::Clock;
using std::chrono::minutes;
using std::chrono::seconds;

namespace {
SleepTimer::Playback playing() {
    SleepTimer::Playback p;
    p.has_track = true;
    return p;
}
}  // namespace

TEST(sleep_timer_pauses_when_the_time_is_up_and_fades_before) {
    SleepTimer t;
    const Clock::time_point t0{};
    CHECK_EQ(t.arm(0, true, false, t0), std::string("sleep timer: playback pauses in 15 min"));
    CHECK(t.active());
    CHECK_EQ(t.label(t0 + minutes(1)), std::string("SLEEP 14:00"));
    // without the fade: full volume until the end
    SleepTimer::Action a = t.tick(playing(), false, t0 + minutes(14) + seconds(50));
    CHECK(a.set_fade);
    CHECK_NEAR(a.fade, 1.0, 1e-6);
    CHECK(!a.pause);
    // with the fade: 10 % of 15 min = 90 s; half of it left -> (1/2)^2
    a = t.tick(playing(), true, t0 + minutes(15) - seconds(45));
    CHECK_NEAR(a.fade, 0.25, 1e-3);
    // the time is up: pause (it plays), full volume back for the next press of play, the timer is gone
    a = t.tick(playing(), true, t0 + minutes(15));
    CHECK(a.pause);
    CHECK(a.set_fade);
    CHECK_NEAR(a.fade, 1.0, 1e-6);
    CHECK_EQ(a.status, std::string("sleep timer: playback paused"));
    CHECK(!t.active());
    CHECK_EQ(t.label(t0 + minutes(16)), std::string(""));
    // nothing armed: a tick does nothing (the player's volume is left alone)
    a = t.tick(playing(), true, t0 + minutes(17));
    CHECK(!a.set_fade);
    CHECK(!a.pause);
}

TEST(sleep_timer_waits_for_a_track_that_is_being_started) {
    SleepTimer t;
    const Clock::time_point t0{};
    t.arm(4, true, false, t0);   // 120 minutes
    CHECK_EQ(t.minutes(), 120);
    SleepTimer::Playback p = playing();
    p.busy = true;   // the next track is handed over right now: try again next frame
    SleepTimer::Action a = t.tick(p, false, t0 + minutes(121));
    CHECK(!a.pause);
    CHECK(t.active());
    p.busy = false;
    p.paused = true;   // already paused: no second pause, but the timer ends
    a = t.tick(p, false, t0 + minutes(121));
    CHECK(!a.pause);
    CHECK(!t.active());
    // nothing playing any more when the time is up: it simply ends
    t.arm(1, true, false, t0);
    a = t.tick(SleepTimer::Playback{}, false, t0 + minutes(31));
    CHECK_EQ(a.status, std::string("sleep timer: finished"));
}

TEST(sleep_timer_stop_after_song_is_a_one_shot) {
    SleepTimer t;
    const Clock::time_point t0{};
    CHECK_EQ(t.arm(5, false, false, t0), std::string("sleep timer: nothing is playing, so there is no current song to stop after"));
    CHECK(!t.stop_after_track());
    CHECK_EQ(t.arm(5, true, true, t0), std::string("sleep timer: stops after this song (Stop mode is on as well)"));
    CHECK_EQ(t.label(t0), std::string("SLEEP after song"));
    CHECK_EQ(t.row_for_open(), 5);
    CHECK(t.consume_stop_after_track());
    CHECK(!t.consume_stop_after_track());
    // arming a minute timer clears it (and the other way round)
    t.arm(5, true, false, t0);
    t.arm(2, true, false, t0);
    CHECK(!t.stop_after_track());
    CHECK_EQ(t.row_for_open(), 2);
    t.arm(5, true, false, t0);
    CHECK(!t.active());
    // a pending stop with nothing playing and nothing starting is dropped
    t.tick(SleepTimer::Playback{}, false, t0);
    CHECK(!t.stop_after_track());
    CHECK_EQ(t.arm(7, true, false, t0), std::string("sleep timer: off"));
    CHECK_EQ(t.row_for_open(), 0);
}

TEST(sleep_timer_countdown_and_fade_length) {
    CHECK_EQ(SleepTimer::countdown(0), std::string("0:00"));
    CHECK_EQ(SleepTimer::countdown(-5), std::string("0:00"));
    CHECK_EQ(SleepTimer::countdown(3723), std::string("1:02:03"));
    CHECK_NEAR(SleepTimer::fade_seconds(1), 30.0, 1e-9);
    CHECK_NEAR(SleepTimer::fade_seconds(60), 360.0, 1e-9);
    CHECK_NEAR(SleepTimer::fade_seconds(120), 600.0, 1e-9);
    CHECK_EQ(SleepTimer::minutes_of_row(3), 90);
}
