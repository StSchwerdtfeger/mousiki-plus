// The rules of the meta editor's STYLE overlay (cover_style_edit.h).
#include "cover_style_edit.h"
#include "settings.h"
#include "test_framework.h"

using namespace muisc;

TEST(cover_style_step_rings_through_as_in_settings) {
    CHECK_EQ(cover_style_step(-1, +1, 100, 5), 0);
    CHECK_EQ(cover_style_step(0, +1, 100, 5), 5);
    CHECK_EQ(cover_style_step(100, +1, 100, 5), -1);   // past the end: as in Settings again
    CHECK_EQ(cover_style_step(-1, -1, 100, 5), 100);
    CHECK_EQ(cover_style_step(7, +1, 7, 1), -1);       // the looks 0..7
    CHECK_EQ(cover_style_step(3, -1, 7, 1), 2);
}

TEST(cover_style_rows_step_and_reset) {
    CoverStyle st;
    cover_style_row_step(st, kStLook, +1, false);
    CHECK_EQ(st.look, 0);
    cover_style_row_step(st, kStCoverContrast, -1, false);
    CHECK_EQ(st.contrast, 200);                        // contrast goes up to 200 %
    cover_style_row_step(st, kStCoverVivid, -1, false);
    CHECK_EQ(st.vivid, 150);
    cover_style_row_step(st, kStCoverChroma, +1, false);
    CHECK_EQ(st.chroma, 0);
    CHECK(cover_style_any(st));
    cover_style_row_step(st, kStLook, +1, true);
    CHECK_EQ(st.look, -1);
}

TEST(cover_style_zero_default_and_differs) {
    Settings s;
    s.cover_mode = 2; s.cover_contrast = 30;
    CoverStyle st;
    CHECK(!cover_style_differs(st, s));                // nothing of its own
    st.look = 2;
    CHECK(!cover_style_differs(st, s));                // its own, but the same as Settings
    st.contrast = 40;
    CHECK(cover_style_differs(st, s));
    CHECK(!cover_style_all_zero(st));
    cover_style_zero(st);
    CHECK(cover_style_all_zero(st));
    CHECK_EQ(st.look, 2);                              // the look stays
    cover_style_make_default(st, s);
    CHECK_EQ(s.cover_contrast, 0);
    CHECK_EQ(s.cover_mode, 2);
}

TEST(cover_undo_restores_the_settings_part) {
    Settings s;
    s.cover_contrast = 55; s.cover_vivid = 20;
    CoverUndo u;
    cover_undo_take_settings(u, s);
    CoverUndo v = u;
    CHECK(cover_undo_same(u, v));
    v.st.look = 3;
    CHECK(!cover_undo_same(u, v));
    s.cover_contrast = 0; s.cover_vivid = -1;
    cover_undo_restore_settings(u, s);
    CHECK_EQ(s.cover_contrast, 55);
    CHECK_EQ(s.cover_vivid, 20);
}

TEST(video_opts_rows_step) {
    VideoTrackOpts o;
    video_opts_row_step(o, kStVideoOn, +1, false);
    CHECK_EQ(o.on, 0);                                 // off for this track
    video_opts_row_step(o, kStVideoOn, +1, false);
    CHECK_EQ(o.on, -1);                                // as in the settings again
    video_opts_row_step(o, kStVideoSize, +1, false);
    CHECK_EQ(o.size, 0);
    video_opts_row_step(o, kStVideoSize, -1, false);
    CHECK_EQ(o.size, -1);
    video_opts_row_step(o, kStVideoResolution, -1, false);
    CHECK_EQ(o.res, 2);
    video_opts_row_step(o, kStVideoResolution, +1, true);
    CHECK_EQ(o.res, -1);
}
