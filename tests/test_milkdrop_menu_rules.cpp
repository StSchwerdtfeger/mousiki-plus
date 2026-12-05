// The rules of the visuals overlay (milkdrop_menu_rules.h).
#include "milkdrop_menu_rules.h"
#include "settings.h"
#include "test_framework.h"

using namespace mousiki;
using namespace mousiki::mdmenu;

TEST(milkdrop_menu_steps_snap_and_stop) {
    CHECK_EQ(md_step(kMdDurSteps, 25, +1), 30);
    CHECK_EQ(md_step(kMdDurSteps, 27, +1), 30);     // a value between two steps snaps onto the nearest first
    CHECK_EQ(md_step(kMdDurSteps, 300, +1), 300);   // stops at the end
    CHECK_EQ(md_step(kMdFpsSteps, 15, -1), 15);
    CHECK_EQ(md_step(kMdResSteps, 640, -1), 480);
    CHECK(md_rec_row(kMdDuration) && !md_rec_row(kMdBright));
    CHECK(md_global_row(kMdBright) && !md_global_row(kMdDuration));
    CHECK(md_action_row(kMdUndo) && !md_action_row(kMdIndOn));
    CHECK_EQ(std::string(md_label(kMdView, true)), std::string("MilkDrop (this track)"));
    CHECK_EQ(std::string(md_category(kMdFps)), std::string("GRAPHICS / PERFORMANCE"));
}

TEST(milkdrop_menu_track_record) {
    Settings s;
    s.milkdrop_preset_secs = 25;
    s.milkdrop_shuffle = true;
    MilkdropTrackOpts mo;
    CHECK(!md_track_any(mo));
    CHECK(md_values_default(mo, s));
    CHECK(md_edit_record(mo, kMdDuration, +1, false, s));
    CHECK_EQ(mo.dur, 30);                           // from the value in force
    CHECK(md_edit_record(mo, kMdShuffle, +1, false, s));
    CHECK_EQ(mo.shuf, 0);                           // a switch flips what is in force
    CHECK(md_track_has(kMdDuration, mo) && md_track_any(mo));
    CHECK(!md_values_default(mo, s));
    CHECK_EQ(md_eff(mo, s).dur, 30);
    CHECK(!md_eff(mo, s).shuffle);
    CHECK(md_edit_record(mo, kMdDuration, 0, true, s));
    CHECK_EQ(mo.dur, -1);
    CHECK(!md_edit_record(mo, kMdBright, +1, false, s));   // not a row of a track
    // the lock: a track with a preset keeps it unless it says no
    MilkdropTrackOpts p;
    p.preset = "x.milk";
    CHECK(md_track_wants_lock(p));
    p.keep = 0;
    CHECK(!md_track_wants_lock(p));
}

TEST(milkdrop_menu_defaults_and_undo) {
    Settings s;
    MilkdropTrackOpts mo;
    md_copy_defaults(mo, s);
    CHECK(md_track_any(mo));
    CHECK(md_values_default(mo, s));
    mo.dur = 90;
    mo.cuts = s.milkdrop_hard_cuts ? 0 : 1;
    MdSnap before;
    md_take_settings(before, s);
    md_make_default(mo, s);
    CHECK_EQ(s.milkdrop_preset_secs, 90);
    MdSnap after;
    md_take_settings(after, s);
    CHECK(!md_same(before, after));
    md_restore_settings(before, s);
    MdSnap back;
    md_take_settings(back, s);
    CHECK(md_same(before, back));
}
