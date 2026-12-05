// How often the player's screen is drawn (App::run()'s wait between two frames), as a pure function: the frame rate of the moment from
// the settings and what the screen shows, and how long to wait for the next picture of a video. No App, no clock: the tests feed it
// every case (tests/test_frame_pacer.cpp).
//
// The rules (they were inline in App::run()):
//   * the oscilloscope's Frame Rate is the base (at least 1);
//   * Reduce Motion When Paused: nothing plays (or paused), the main screen shows and no key for Reduce Motion Delay -- at most 10 frames a
//     second; Reduce Motion When Unfocused: the same while the window has lost the focus, unless a video plays;
//     a turning sphere or MilkDrop on the screen keeps its rate (they stutter at 10);
//   * Low Resource Mode: at most kLowResourceMaxFps;
//   * calm and 20 identical frames in a row (2 s): 4 a second;
//   * Chladni on screen (not calm): at least its own frame rate (10 .. 165); MilkDrop on screen: its frame rate (10 .. 60), 10 while calm.
#pragma once

namespace mousiki {

struct PaceInput {
    int frame_rate = 30;            // Settings: the oscilloscope's Frame Rate
    bool idle_for_delay = false;    // no key for Reduce Motion Delay
    bool reduce_motion = false;     // Reduce Motion When Paused (or Low Resource Mode)
    bool reduce_unfocused = false;  // Reduce Motion When Unfocused (or Low Resource Mode)
    bool main_screen = false;       // the main screen shows (Mode::Browse)
    bool playing = false;           // a track is loaded and not paused
    bool focused = true;            // the terminal window has the focus
    bool video_runs = false;        // a video is shown and plays
    bool sphere_turning = false, milkdrop_drawn = false, chladni_drawn = false;
    bool low_resource = false;
    int low_resource_max_fps = 15;
    int still_frames = 0;           // frames in a row that were the same as the one before
    int chladni_rate = 30, milkdrop_fps = 30;
};

struct PaceResult {
    int fps = 30;
    bool idle_calm = false;   // calm by the idle rules (MilkDrop is told: it draws 10 pictures a second then)
    bool calm = false;        // idle_calm, and nothing on the screen that must keep its rate
    bool resting = false;     // calm and standing still: 4 frames a second, the input is looked at in slices of 100 ms
};

PaceResult frame_pace(const PaceInput& in);

// A playing video: how long until its next picture is due (seconds, 0 .. 0.1). `next_pts`: the time of the next decoded picture in the
// video; `now`: the time the picture is chosen for (audio clock + lead); `duration`: the video's length (a video shorter than the track
// plays again from its start); `speed`: the playback speed.
double video_wait_seconds(double next_pts, double now, double duration, double speed);

}  // namespace mousiki
