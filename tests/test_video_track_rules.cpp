// How a video is shown (video_track_rules.h): a track's own options and Settings, the decoded width, the big video overlay's layout.
#include "settings.h"
#include "test_framework.h"
#include "video_track_rules.h"

using namespace mousiki;

TEST(video_track_values_own_else_settings) {
    Settings s;
    s.video_size = 2;
    s.video_lyrics = true;
    s.video_round = false;
    s.video_res = 1;
    VideoTrackOpts o;
    CHECK_EQ(video_size_of(o, s), 2);
    CHECK(video_lyrics_of(o, s));
    CHECK(!video_round_of(o, s));
    CHECK_EQ(video_res_of(o, s), 1);
    o.size = 0;
    o.lyrics = 0;
    o.round = 1;
    o.res = 2;
    CHECK_EQ(video_size_of(o, s), 0);
    CHECK(!video_lyrics_of(o, s));
    CHECK(video_round_of(o, s));
    CHECK_EQ(video_res_of(o, s), 2);
    s.video_size = 9;   // (out of range: clamped)
    CHECK_EQ(video_size_of(VideoTrackOpts(), s), 3);
}

TEST(video_track_effect_and_look) {
    Settings s;
    s.video_fx = 3;
    s.video_fx_on = false;
    s.video_contrast = 10;
    s.video_brightness = 60;
    s.video_colors = 80;
    s.video_chroma = 1;
    VideoTrackOpts o;
    CHECK_EQ(video_fx_of(o, s), 0);   // Effect Toggle off: none
    o.fx = 3;
    CHECK_EQ(video_fx_of(o, s), video_fx_canon(3));   // the track's own effect is always in force
    s.video_fx_on = true;
    CHECK_EQ(video_fx_of(VideoTrackOpts(), s), video_fx_canon(3));
    o.contrast = 0;
    o.colors = 100;
    const VideoLook l = video_look_of(o, s);
    CHECK(l.fx == video_fx_canon(3) && l.contrast == 0 && l.brightness == 60 && l.colors == 100 && l.chroma == 1);
}

TEST(milkdrop_and_chladni_looks) {
    Settings s;
    s.milkdrop_fx = 2;
    s.milkdrop_bright = 150;
    s.milkdrop_sat = 40;
    s.milkdrop_contrast = 30;
    VideoLook l = milkdrop_look_of(s, true, -1);
    CHECK(l.fx == video_fx_canon(2) && l.brightness == 100 && l.colors == 40 && l.contrast == 30 && l.black == 14);
    CHECK_EQ(milkdrop_look_of(s, true, 5).fx, video_fx_canon(5));   // the track's own effect
    CHECK_EQ(milkdrop_look_of(s, false, 5).fx, 0);                  // Use Effect off
    s.chladni.fx_on = false;
    CHECK_EQ(chladni_look_of(s).fx, 0);
    CHECK_EQ(chladni_look_of(s).black, 0);
}

TEST(video_decoded_width) {
    CHECK_EQ(video_pic_width_of(0, false, 3840, 100), 640);
    CHECK_EQ(video_pic_width_of(2, false, 1000, 100), 1000);   // not wider than the video
    CHECK_EQ(video_pic_width_of(2, false, 300, 100), 640);     // (but at least 640)
    CHECK_EQ(video_pic_width_of(2, false, 0, 100), 640);       // a video whose width is not known yet
    CHECK_EQ(video_pic_width_of(2, false, -1, 100), 1920);     // no video open
    CHECK_EQ(video_pic_width_of(1, true, -1, 50), 360);        // a slow Sixel terminal: half, a multiple of 8
    CHECK_EQ(video_pic_width_of(0, true, -1, 10), 320);        // (at least 320)
}

TEST(video_full_overlay_layouts) {
    VideoFullLayout l = video_full_layout(3, 0, false, false);
    CHECK(l.kind == 0 && l.has_o && l.has_s && !l.source_md && l.video_l == 3);
    l = video_full_layout(4, 0, false, false);   // the quartet needs MilkDrop
    CHECK(l.kind == 0 && l.video_l == 3 && l.has_o && l.has_s);
    l = video_full_layout(4, 0, true, false);
    CHECK(l.kind == 1 && l.has_o && l.has_s && !l.source_md);
    l = video_full_layout(1, 1, true, true);
    CHECK(l.source_md && l.main_md && l.has_o && !l.has_s);
    l = video_full_layout(1, 4, true, true);
    CHECK(l.kind == 2 && l.source_md && !l.main_md);
    l = video_full_layout(2, 4, false, true);   // MilkDrop wanted but not there: the video layout
    CHECK(!l.source_md && l.kind == 0 && !l.has_o && l.has_s);
}
