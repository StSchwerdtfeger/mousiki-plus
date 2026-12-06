// The rules of the VIDEO SETTINGS / VIDEO OPTIONS menus (video_menu_rules.h).
#include <algorithm>

#include "settings.h"
#include "test_framework.h"
#include "video_menu_rules.h"

using namespace mousiki;

namespace {
bool has(const std::vector<int>& v, int id) { return std::find(v.begin(), v.end(), id) != v.end(); }
}  // namespace

TEST(video_menu_rings) {
    CHECK_EQ(percent_ring(95, +1), 100);
    CHECK_EQ(percent_ring(100, +1), 0);
    CHECK_EQ(percent_ring(0, -1), 100);
    CHECK_EQ(percent_ring(-30, +1), 5);     // (an odd value is brought in first)
    CHECK_EQ(choice_ring(2, 3, +1), 0);
    CHECK_EQ(choice_ring(0, 3, -1), 2);
    CHECK_EQ(choice_ring(9, 4, +1), 0);
}

TEST(video_menu_rows_follow_the_track) {
    const std::vector<int> all = video_rows(true, false, false, true);
    CHECK(has(all, kVmContrast) && has(all, kVmFullScreen) && has(all, kVmDeleteVideo) && has(all, kVmMp4AudioRow));
    // the mp4 audio row comes right after "Use individual settings"
    const auto on = std::find(all.begin(), all.end(), static_cast<int>(kVmIndOn));
    CHECK(on != all.end() && on + 1 != all.end() && *(on + 1) == kVmMp4AudioRow);
    const std::vector<int> big = video_rows(true, false, true, false);
    CHECK(!has(big, kVmFullScreen) && !has(big, kVmMp4AudioRow));
    // the Video mode is on and the track has no video: only the ways to get one
    const std::vector<int> r = video_rows(false, true, false, false);
    CHECK_EQ(r.size(), size_t(3));
    CHECK(has(r, kVmCouple) && has(r, kVmQuickSearch) && has(r, kVmFetchMenu));
    // moving the cursor
    CHECK_EQ(video_row_step(r, kVmFetchMenu, 1, true), static_cast<int>(kVmCouple));
    CHECK_EQ(video_row_step(r, kVmFetchMenu, 1, false), static_cast<int>(kVmFetchMenu));
    CHECK_EQ(video_row_step(r, kVmContrast, -1, false), static_cast<int>(kVmFetchMenu));   // a row not listed: from the end going up
    CHECK_EQ(std::string(video_row_label(kVmUndo)), std::string("Undo change"));
}

TEST(video_menu_track_values_and_text) {
    Settings s;
    s.video_contrast = 40;
    s.video_size = 0;
    VideoTrackOpts o;
    CHECK(!video_track_any(o));
    CHECK(video_values_default(o, s));
    CHECK(video_temp_row_step(o, kVmContrast, +1, false, s));
    CHECK_EQ(o.contrast, 45);                                   // starts from the general value
    CHECK(video_track_any(o));
    CHECK(!video_values_default(o, s));
    CHECK_EQ(video_row_text(kVmContrast, o, true, s, false), std::string("45 %"));
    CHECK_EQ(video_row_text(kVmBrightness, o, true, s, false), std::to_string(s.video_brightness) + " %  (default)");
    CHECK_EQ(video_row_text(kVmBrightness, o, false, s, false), std::to_string(s.video_brightness) + " %");
    CHECK(!video_temp_row_step(o, kVmFrameRate, +1, false, s));   // no per-track value
    CHECK(video_temp_row_step(o, kVmContrast, 0, true, s));
    CHECK_EQ(o.contrast, -1);
    CHECK(video_row_per_track(kVmLyrics) && !video_row_per_track(kVmBuffer));
}

TEST(video_menu_defaults_and_undo) {
    Settings s;
    VideoTrackOpts o;
    video_copy_defaults(o, s);
    CHECK(video_values_default(o, s));
    o.contrast = 70;
    o.round = 1;
    VmSnap before;
    vm_take_settings(before, s);
    video_make_default(o, s);
    CHECK_EQ(s.video_contrast, 70);
    CHECK(s.video_round);
    VmSnap after;
    vm_take_settings(after, s);
    CHECK(!vm_same(before, after));
    vm_restore_settings(before, s);
    VmSnap back;
    vm_take_settings(back, s);
    CHECK(vm_same(before, back));
}

TEST(video_menu_a_value_set_back_by_hand_is_no_change) {
    Settings s;
    VideoTrackOpts stored; // the track's own values: none (every row as in Settings)
    VideoTrackOpts tmp = stored;
    CHECK(video_temp_row_step(tmp, kVmBrightness, 1, false, s)); // a change ...
    CHECK(!video_same_in_force(tmp, stored, s));
    video_temp_row_step(tmp, kVmBrightness, -1, false, s); // ... and back to the general value by hand: now a value of its own
    CHECK(tmp.brightness == s.video_brightness && stored.brightness == -1);
    CHECK(video_same_in_force(tmp, stored, s)); // the same in force
    CHECK(video_values_default(tmp, s));
    VmSnap a, b;
    vm_take_settings(a, s);
    vm_take_settings(b, s);
    a.tmp = a.base = stored;
    b.tmp = tmp;
    b.base = stored;
    a.tmp_on = b.tmp_on = true;
    CHECK(!vm_same(a, b));
    CHECK(vm_same_in_force(a, b, s));
    b.brightness = s.video_brightness + 5; // a general value that differs is a change
    CHECK(!vm_same_in_force(a, b, s));
}
