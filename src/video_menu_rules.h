// The rules of the VIDEO SETTINGS overlay (the Video key) and of VIDEO OPTIONS in the big video, without the rest of the player: which
// rows are listed, their labels and value texts, stepping a value (a general setting, or the playing track's own value in the
// temporary layer), what the individual settings copy from and give to the general ones, and what Undo change keeps. The keys, the
// drawing, config.txt and the video itself stay in App (app_videomenu.cpp). (tests: tests/test_video_menu_rules.cpp)
#pragma once
#include <string>
#include <vector>

#include "cover_store.h"     // VideoTrackOpts
#include "overlay_rows.h"    // the row ids kVm...

namespace mousiki {

struct Settings;

int percent_ring(int v, int dir);            // 0 .. 100 % in steps of 5, round and round (dir < 0 goes down)
int choice_ring(int v, int n, int dir);      // one of n choices, round and round
// The row `by` places on from `sel` among `rows` (a row that is not listed counts as the first; wrap: round, else it stops at the ends).
int video_row_step(const std::vector<int>& rows, int sel, int by, bool wrap);
const char* video_row_label(int id);
// The rows on screen, in order. has_video: the playing track has a video; restricted: the Video mode is on and the playing track has
// none (only the rows that get a video); big: VIDEO OPTIONS of the big video; pair: the song is paired with a video (its mp4 audio row).
std::vector<int> video_rows(bool has_video, bool restricted, bool big, bool pair);
bool video_row_per_track(int row);           // a row the playing track can have a value of its own for
bool video_track_any(const VideoTrackOpts& o);   // the track has a look of its own (the audio choice and the switch itself do not count)
// Every value of the track (L: its own values) is the default one: its individual settings change nothing.
bool video_values_default(const VideoTrackOpts& L, const Settings& s);
// The values of a track's settings as they are in force: a value of its own, else the general one (-1 = as in Settings). Two sets with the same
// values in force are the same, whether a value is the track's own or the general one (a value changed and set back to the default by hand).
VideoTrackOpts video_in_force(const VideoTrackOpts& L, const Settings& s);
bool video_same_in_force(const VideoTrackOpts& a, const VideoTrackOpts& b, const Settings& s);
// A row stepped in the temporary layer of the playing track (`o`; a value it has none of starts from the general setting). False for a
// row that has no per-track value (nothing changed).
bool video_temp_row_step(VideoTrackOpts& o, int row, int dir, bool reset, const Settings& s);
// The value text of a row: the one in force; `act`: the track's individual settings are in force (L), then "(default)" marks a value
// that is the default one.
std::string video_row_text(int row, const VideoTrackOpts& L, bool act, const Settings& s, bool sixel);
void video_copy_defaults(VideoTrackOpts& o, const Settings& s);   // a track without individual settings gets a copy of the defaults
void video_make_default(const VideoTrackOpts& L, Settings& s);    // the track's own values become the general settings

// Undo change of the two menus: the temporary layer and every general value the menus change.
struct VmSnap {
    VideoTrackOpts tmp, base;
    bool tmp_on = false;
    int lyrics = 0, size = 0, fx = 0, base_l = 0, fxc = 0, contrast = 0, brightness = 0, colors = 0, chroma = 0, dither = 0, gsat = 0, gvivid = 0, res = 0,
        fps = 0, buffer = 0, clap = 0, cover_sat = 0;
    bool round = false;
};
void vm_take_settings(VmSnap& v, const Settings& s);
void vm_restore_settings(const VmSnap& v, Settings& s);
bool vm_same(const VmSnap& a, const VmSnap& b);
// The same, the values compared as they are in force (video_in_force, each step with its own general settings).
bool vm_same_in_force(const VmSnap& a, const VmSnap& b, const Settings& now);

}  // namespace mousiki
