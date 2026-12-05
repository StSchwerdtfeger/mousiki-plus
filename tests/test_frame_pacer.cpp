// The player's frame rate of the moment (frame_pacer.h). The first test compares the function with the rules as they were written
// inline in App::run() before (copied here word for word), over every combination of the inputs: the move changed nothing.
#include <algorithm>
#include <cmath>

#include "frame_pacer.h"
#include "test_framework.h"

using namespace mousiki;

namespace {

// App::run() before the move (the block "wait for the next frame"), with its inputs as arguments
PaceResult old_rules(const PaceInput& in) {
    PaceResult r;
    int fps = std::max(1, in.frame_rate);
    const bool focused = in.focused;
    const bool idle_for = in.idle_for_delay;
    const bool video_runs = in.video_runs;
    const bool idle_calm = idle_for && ((in.reduce_motion && in.main_screen && !in.playing) || (in.reduce_unfocused && !focused && !video_runs));
    const bool calm = idle_calm && !in.sphere_turning && !in.milkdrop_drawn;
    if (calm) fps = std::min(fps, 10);
    if (in.low_resource) fps = std::min(fps, in.low_resource_max_fps);
    const bool resting = calm && in.still_frames >= 20;
    if (resting) fps = std::min(fps, 4);
    if (in.chladni_drawn && !idle_calm) fps = std::max(fps, std::clamp(in.chladni_rate, 10, 165));
    if (in.milkdrop_drawn) fps = idle_calm ? 10 : std::max(fps, std::clamp(in.milkdrop_fps, 10, 60));
    r.fps = fps;
    r.idle_calm = idle_calm;
    r.calm = calm;
    r.resting = resting;
    return r;
}

}  // namespace

TEST(frame_pacer_is_the_rule_of_the_run_loop) {
    int cases = 0;
    for (int fr : {0, 1, 5, 25, 30, 60, 120, 165})
        for (int bits = 0; bits < (1 << 12); ++bits)
            for (int still : {0, 19, 20, 500})
                for (int ch : {1, 30, 200})
                    for (int md : {5, 45, 90}) {
                        PaceInput in;
                        in.frame_rate = fr;
                        in.idle_for_delay = bits & 1;
                        in.reduce_motion = bits & 2;
                        in.reduce_unfocused = bits & 4;
                        in.main_screen = bits & 8;
                        in.playing = bits & 16;
                        in.focused = bits & 32;
                        in.video_runs = bits & 64;
                        in.sphere_turning = bits & 128;
                        in.milkdrop_drawn = bits & 256;
                        in.chladni_drawn = bits & 512;
                        in.low_resource = bits & 1024;
                        in.low_resource_max_fps = (bits & 2048) ? 15 : 8;
                        in.still_frames = still;
                        in.chladni_rate = ch;
                        in.milkdrop_fps = md;
                        const PaceResult a = frame_pace(in), b = old_rules(in);
                        if (a.fps != b.fps || a.idle_calm != b.idle_calm || a.calm != b.calm || a.resting != b.resting) {
                            CHECK(false);
                            return;
                        }
                        ++cases;
                    }
    CHECK(cases > 1000000);
}

TEST(frame_pacer_examples) {
    PaceInput in;
    in.frame_rate = 60;
    CHECK_EQ(frame_pace(in).fps, 60);
    in.idle_for_delay = in.reduce_motion = in.main_screen = true;   // paused, idle, main screen
    PaceResult r = frame_pace(in);
    CHECK(r.calm && r.fps == 10);
    in.still_frames = 25;
    CHECK_EQ(frame_pace(in).fps, 4);   // standing still
    in.sphere_turning = true;           // a turning sphere keeps its rate
    CHECK_EQ(frame_pace(in).fps, 60);
    in.sphere_turning = false;
    in.milkdrop_drawn = true;   // MilkDrop while calm: 10
    CHECK_EQ(frame_pace(in).fps, 10);
    in = PaceInput{};
    in.frame_rate = 30;
    in.low_resource = true;
    in.low_resource_max_fps = 15;
    CHECK_EQ(frame_pace(in).fps, 15);
    in.chladni_drawn = true;
    in.chladni_rate = 120;
    CHECK_EQ(frame_pace(in).fps, 120);   // Chladni keeps its own rate
    CHECK_EQ(frame_pace(PaceInput{0}).fps, 1);   // (never 0)
}

TEST(frame_pacer_video_wait) {
    CHECK_NEAR(video_wait_seconds(10.04, 10.0, 0.0, 1.0), 0.04, 1e-9);
    CHECK_NEAR(video_wait_seconds(9.0, 10.0, 0.0, 1.0), 0.0, 1e-9);     // late: at once
    CHECK_NEAR(video_wait_seconds(20.0, 10.0, 0.0, 1.0), 0.1, 1e-9);    // at most 0.1 s (the loop looks again)
    CHECK_NEAR(video_wait_seconds(10.08, 10.0, 0.0, 2.0), 0.04, 1e-9);  // twice the speed: half the wait
    CHECK_NEAR(video_wait_seconds(0.04, 30.0, 30.0, 1.0), 0.04, 1e-9);  // a 30 s video under a longer track: from its start again
    CHECK_NEAR(video_wait_seconds(10.04, 10.0, 0.0, 0.0), 0.1, 1e-9);   // (a speed of 0 is taken as 0.25)
}
