// The rules that decide how a video (and the pictures drawn like one: MilkDrop, Chladni) is shown, without the rest of the player:
// what a track's own video options (VIDEO SETTINGS / VIDEO OPTIONS, the temporary layer) give together with Settings, how wide the video
// is decoded, and which pictures the big video overlay shows (its layout). App keeps the glue: which track plays, its own options
// (video_own()), the decoders and the drawing. (tests: tests/test_video_track_rules.cpp)
#pragma once
#include "cover_store.h"
#include "video_fx.h"

namespace mousiki {

struct Settings;

// The visualizer gradient (left / centre / right) for the looks that use one (app_panels.cpp; also declared in app_internal.h).
VideoFxGradient video_fx_gradient(const Settings& st);

// A track's own value (>= 0), else the one of Settings. (A track without a path: VideoTrackOpts(), all -1.)
int video_size_of(const VideoTrackOpts& own, const Settings& s);     // 0 regular, 1 cropped, 2 full, 3 framed
bool video_lyrics_of(const VideoTrackOpts& own, const Settings& s);  // lyrics on the video
bool video_round_of(const VideoTrackOpts& own, const Settings& s);   // rounded corners
int video_res_of(const VideoTrackOpts& own, const Settings& s);      // 0 standard, 1 high, 2 full
// The effect: the track's own is always in force; without one, Settings' (none while Effect Toggle is off).
int video_fx_of(const VideoTrackOpts& own, const Settings& s);
// The whole look (effect, contrast, brightness, colours, chromatic aberration, dither, base layer, effect contrast, gradient).
VideoLook video_look_of(const VideoTrackOpts& own, const Settings& s);
// The look of the MilkDrop pictures: their own effect (`track_fx` >= 0: the playing track's; none when `fx_on` is false) and dither
// with the video's base layer, effect contrast and gradient; the grade of the visuals overlay; a black point (their black is dark grey).
VideoLook milkdrop_look_of(const Settings& s, bool fx_on, int track_fx);
VideoLook chladni_look_of(const Settings& s);
// How many pixels across a video is decoded: the resolution's width, above standard not wider than the video itself (`source_w`, the
// video's width; -1 = no video open), and on a slow Sixel terminal only `sixel_pct` % of it (at least 320, a multiple of 8).
int video_pic_width_of(int res, bool sixel, int source_w, int sixel_pct);

// The pictures of the big video overlay. kind 0: the video (or MilkDrop, main_md) with the oscilloscope / spectrogram beside it as
// has_o / has_s say; 1: the quartet (video, MilkDrop, oscilloscope, spectrogram); 2: MilkDrop and the video side by side.
struct VideoFullLayout {
    int kind = 0;
    bool main_md = false, source_md = false, has_o = false, has_s = false, md_ok = false;
    int video_l = 0;
};
inline bool video_layout_has_osci(int layout) { return layout == 1 || layout == 3; }
inline bool video_layout_has_spectro(int layout) { return layout == 2 || layout == 3; }
// `video_layout`: Video Layout (0..4, 4 the quartet); `milkdrop_layout`: MilkDrop Layout (0..4); `md_ok`: MilkDrop can be shown;
// `wants_md`: the overlay shows MilkDrop (the m key, or "MilkDrop When No Video").
VideoFullLayout video_full_layout(int video_layout, int milkdrop_layout, bool md_ok, bool wants_md);

}  // namespace mousiki
