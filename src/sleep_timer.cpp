// The sleep timer's rules (sleep_timer.h).
#include "sleep_timer.h"

#include <algorithm>
#include <cstdio>

namespace mousiki {

namespace {
constexpr int kMinutes[SleepTimer::kMinuteRows] = {15, 30, 60, 90, 120};
}  // namespace

int SleepTimer::minutes_of_row(int row) { return kMinutes[std::clamp(row, 0, kMinuteRows - 1)]; }

std::string SleepTimer::countdown(long long secs) {
    if (secs < 0) secs = 0;
    char buf[24];
    if (secs >= 3600) std::snprintf(buf, sizeof buf, "%lld:%02lld:%02lld", secs / 3600, (secs / 60) % 60, secs % 60);
    else std::snprintf(buf, sizeof buf, "%lld:%02lld", secs / 60, secs % 60);
    return buf;
}

double SleepTimer::fade_seconds(int minutes) { return std::clamp(minutes * 6.0, 30.0, 600.0); }

void SleepTimer::cancel() {
    timer_active_ = false;
    timer_minutes_ = 0;
    stop_after_track_ = false;
}

std::string SleepTimer::arm(int row, bool has_track, bool stop_mode, Clock::time_point now) {
    // The two kinds of timer are mutually exclusive: whatever was armed is replaced (picking the running minute entry again
    // simply restarts it).
    cancel();
    if (row >= 0 && row < kMinuteRows) {
        timer_minutes_ = kMinutes[row];
        deadline_ = now + std::chrono::minutes(timer_minutes_);
        timer_active_ = true;
        return "sleep timer: playback pauses in " + std::to_string(timer_minutes_) + " min";
    }
    if (row == kMinuteRows) {
        if (!has_track) return "sleep timer: nothing is playing, so there is no current song to stop after";
        stop_after_track_ = true;
        return stop_mode ? "sleep timer: stops after this song (Stop mode is on as well)" : "sleep timer: stops after this song";
    }
    return "sleep timer: off";
}

SleepTimer::Action SleepTimer::tick(const Playback& p, bool fade_on, Clock::time_point now) {
    Action a;
    // A pending "stop after song" with nothing playing (and nothing about to start) has no song left to wait for -- drop it
    // rather than letting it hit whatever track is started next.
    if (stop_after_track_ && !p.has_track && !p.busy && !p.loading) stop_after_track_ = false;
    if (!timer_active_) return a;
    if (now < deadline_) {
        const double left = std::chrono::duration<double>(deadline_ - now).count();
        const double len = fade_seconds(timer_minutes_);
        a.set_fade = true;
        if (fade_on && left < len) {
            const double t = left / len;
            a.fade = static_cast<float>(t * t);
        }
        return a;
    }
    if (p.has_track && !p.busy && !p.play_pending) {
        // Pause, not stop: the position survives and one press of play resumes.
        a.pause = !p.paused;
        a.set_fade = true;   // the next press of play comes back at the normal volume
        timer_active_ = false;
        timer_minutes_ = 0;
        a.status = "sleep timer: playback paused";
    } else if (!p.has_track && !p.busy && !p.loading) {
        // Nothing is playing any more (Stop mode, end of the list, ...).
        timer_active_ = false;
        timer_minutes_ = 0;
        a.status = "sleep timer: finished";
    }
    // else: a track is loading / being handed over -- try again next frame, so the pause lands on the new track instead of racing
    // its start.
    return a;
}

bool SleepTimer::consume_stop_after_track() {
    if (!stop_after_track_) return false;
    stop_after_track_ = false;
    return true;
}

long long SleepTimer::seconds_left(Clock::time_point now) const {
    return timer_active_ ? std::chrono::duration_cast<std::chrono::seconds>(deadline_ - now).count() : 0;
}

int SleepTimer::row_for_open() const {
    if (stop_after_track_) return kMinuteRows;
    if (!timer_active_) return 0;
    for (int i = 0; i < kMinuteRows - 1; ++i)
        if (timer_minutes_ == kMinutes[i]) return i;
    return kMinuteRows - 1;
}

std::string SleepTimer::label(Clock::time_point now) const {
    if (timer_active_) return "SLEEP " + countdown(std::chrono::duration_cast<std::chrono::seconds>(deadline_ - now).count());
    if (stop_after_track_) return "SLEEP after song";
    return "";
}

}  // namespace mousiki
