// How often the player's screen is drawn (frame_pacer.h).
#include "frame_pacer.h"

#include <algorithm>
#include <cmath>

namespace mousiki {

PaceResult frame_pace(const PaceInput& in) {
    PaceResult r;
    int fps = std::max(1, in.frame_rate);
    r.idle_calm = in.idle_for_delay && ((in.reduce_motion && in.main_screen && !in.playing) || (in.reduce_unfocused && !in.focused && !in.video_runs));
    r.calm = r.idle_calm && !in.sphere_turning && !in.milkdrop_drawn;
    if (r.calm) fps = std::min(fps, 10);
    if (in.low_resource) fps = std::min(fps, in.low_resource_max_fps);
    r.resting = r.calm && in.still_frames >= 20;
    if (r.resting) fps = std::min(fps, 4);
    if (in.chladni_drawn && !r.idle_calm) fps = std::max(fps, std::clamp(in.chladni_rate, 10, 165));
    if (in.milkdrop_drawn) fps = r.idle_calm ? 10 : std::max(fps, std::clamp(in.milkdrop_fps, 10, 60));
    r.fps = fps;
    return r;
}

double video_wait_seconds(double next_pts, double now, double duration, double speed) {
    if (duration > 1.0 && now >= duration) now = std::fmod(now, duration);
    return std::clamp((next_pts - now) / std::max(0.25, speed), 0.0, 0.1);
}

}  // namespace mousiki
