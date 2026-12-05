// The sleep timer (SHIFT+Z, Mode::SleepTimer): pause the music after 15 / 30 / 60 / 90 / 120 minutes (with an optional fade of the
// volume over the last 10 % of the time), or stop after the current song. Its state and rules, without the rest of the player:
// App owns one, tells it each frame what the playback is doing (tick()) and carries out what it answers (the fade, the pause, the
// status line). The overlay that sets it is drawn by App (build_sleep_timer_panel()).
//
// Interplay with the Stop play mode: "stop after current song" does NOT touch the play mode. It is a one-shot flag consumed when the
// track ends (consume_stop_after_track(), called by advance_track() before the repeat / stop / queue rules), so it wins over Repeat and
// over the queue, and the play mode is exactly what it was afterwards. The minute timers and the one-shot flag exclude each other
// (arming one clears the other); a minute timer never changes the play mode either, it only pauses (the position survives).
// Not saved: a sleep timer must not survive a restart. (tests: tests/test_sleep_timer.cpp)
#pragma once
#include <chrono>
#include <string>

namespace mousiki {

class SleepTimer {
public:
    using Clock = std::chrono::steady_clock;
    static constexpr int kRows = 8;   // 15 / 30 / 60 / 90 / 120 minutes, stop after song, fade out, off
    static constexpr int kMinuteRows = 5;
    static int minutes_of_row(int row);   // 15, 30, 60, 90, 120 (rows 0..4)

    // What the playback is doing, as App sees it this frame.
    struct Playback {
        bool has_track = false;      // a track is loaded
        bool busy = false;           // the next track is being started or handed over (advance in progress)
        bool loading = false;        // a load runs in the background
        bool play_pending = false;   // a start of the audio device is pending
        bool paused = false;
    };
    // What App is asked to do after tick().
    struct Action {
        bool set_fade = false;   // give the player this volume factor (0..1)
        float fade = 1.0f;
        bool pause = false;      // pause the playback (not stop: one press of play resumes)
        std::string status;      // a new status line ("" = none)
    };

    // The overlay's highlighted row (0 .. kRows-1).
    int menu_row = 0;

    // Clears whatever is armed. (App gives the player its full volume back.)
    void cancel();
    // ENTER on a row of the overlay (0..4 minutes, 5 stop after song, anything else off); returns the status line.
    // `has_track`: something is loaded (stop after song needs a song); `stop_mode`: the play mode is Stop already.
    std::string arm(int row, bool has_track, bool stop_mode, Clock::time_point now);
    // Once per frame. `fade_on`: Settings.sleep_fade.
    Action tick(const Playback& p, bool fade_on, Clock::time_point now);
    // The track ended: true (once) when the playback has to stop now.
    bool consume_stop_after_track();

    bool active() const { return timer_active_; }
    bool stop_after_track() const { return stop_after_track_; }
    int minutes() const { return timer_minutes_; }
    long long seconds_left(Clock::time_point now) const;
    // The row the overlay opens on: the armed choice, else the last one shown.
    int row_for_open() const;
    // "" when nothing is armed, else e.g. "SLEEP 24:10" / "SLEEP after song" (the bar under the meta data)
    std::string label(Clock::time_point now) const;
    // "24:10" / "1:02:03"
    static std::string countdown(long long secs);
    // The fade length of a minute timer: 10 % of the time, 30 s .. 10 min (the radio's rule).
    static double fade_seconds(int minutes);

private:
    int timer_minutes_ = 0;   // the minute choice that is running (0 = none)
    bool timer_active_ = false;
    Clock::time_point deadline_{};
    bool stop_after_track_ = false;   // one-shot: end playback when the current song ends
};

}  // namespace mousiki
