// The rules of the visuals overlay (":" -- the MilkDrop options) without the rest of the player: its rows, the steps of its values, the
// values in force (Settings with a track's own values over them), what a track's own record holds and how a row steps it, what the
// individual settings copy from and give to Settings, and what Undo change keeps of Settings. The keys, the drawing, the visuals
// themselves (milkdrop.h) and config.txt stay in App (app_milkdrop.cpp). (tests: tests/test_milkdrop_menu_rules.cpp)
// The rows live in their own namespace: the radio has a visuals overlay of its own with rows of the same names (radio_ui.h).
#pragma once
#include <algorithm>
#include <cstdlib>
#include <string>

#include "cover_store.h"   // MilkdropTrackOpts

namespace mousiki {

struct Settings;

namespace mdmenu {

// (in the order of the overlay: general / individual track settings / picture / shuffle and transition / graphics and performance)
enum Row {
    kMdPreset,
    kMdBrowse,
    kMdRandom,
    kMdLock,
    kMdName,
    kMdUseFx,
    kMdFx,
    kMdView,
    kMdIndSet,
    kMdIndRevert,
    kMdIndReset,
    kMdIndCopy,
    kMdUndo,
    kMdIndOn,
    kMdBright,
    kMdSat,
    kMdContrast,
    kMdDither,
    kMdDuration,
    kMdShuffle,
    kMdFolder,
    kMdFavShuffle,
    kMdHardCuts,
    kMdCutSens,
    kMdTransition,
    kMdHcd,
    kMdVar,
    kMdFps,
    kMdRes,
    kMdGpu,
    kMdColors,
    kMdMesh,
    kMdAspect,
    kMdRatio,
    kMdClean,
    kMdRows
};

const char* md_label(int row, bool ts);   // ts: the overlay of one track
const char* md_category(int row);         // the heading of the group this row belongs to
bool md_action_row(int row);              // a row that does something: ENTER runs it
bool md_rec_row(int row);                 // a row a track can have its own value for (the others are the same for every track)
bool md_global_row(int row);              // how the pictures are drawn: not a matter of one track

inline constexpr int kMdFpsSteps[] = {15, 20, 25, 30, 45, 60};
inline constexpr int kMdResSteps[] = {320, 480, 640, 960, 1280};
inline constexpr int kMdHcdSteps[] = {3, 5, 10, 15, 20, 30, 45, 60, 90, 120};
inline constexpr int kMdVarSteps[] = {0, 2, 5, 10, 15, 20, 30};
inline constexpr int kMdDurSteps[] = {0, 10, 15, 20, 25, 30, 45, 60, 90, 120, 180, 300};
inline constexpr int kMdCutSensSteps[] = {5, 10, 15, 20, 25, 30, 40, 50, 60};
// The nearest step, then one on (a value from config.txt between two steps snaps onto them).
template <size_t N> int md_step(const int (&a)[N], int cur, int dir) {
    size_t k = 0;
    for (size_t i = 0; i < N; ++i)
        if (std::abs(a[i] - cur) < std::abs(a[k] - cur)) k = i;
    const long n = std::clamp<long>(static_cast<long>(k) + dir, 0, static_cast<long>(N) - 1);
    return a[static_cast<size_t>(n)];
}

}  // namespace mdmenu

// The values in force: Settings, with a track's own over them (-1 in the record = as in Settings).
struct MdEff {
    int dur;
    bool shuffle, favs, cuts, fx_on, name;
    int cut_sens, trans;
};
MdEff md_eff(const MilkdropTrackOpts& t, const Settings& s);
bool md_track_wants_lock(const MilkdropTrackOpts& mo);   // the track's preset stays while it plays (it has one and says not no, or it says yes)
bool md_track_has(int row, const MilkdropTrackOpts& t);  // the track has a value of its own for this row
bool md_track_any(const MilkdropTrackOpts& t);           // the track has individual settings of any kind
bool md_values_default(const MilkdropTrackOpts& r, const Settings& s);   // every value of the record is the default one
// One row of a track's record (the stored one, or the temporary layer) steps; reset puts it back to "as in Settings". False: not a row
// of the record.
bool md_edit_record(MilkdropTrackOpts& mo, int row, int dir, bool reset, const Settings& s);
void md_copy_defaults(MilkdropTrackOpts& mo, const Settings& s);   // a track without individual settings gets a copy of the defaults
void md_make_default(const MilkdropTrackOpts& src, Settings& s);   // the record's own values become Settings (the preset aside)

// Undo change of the overlay: the track's temporary layer, the preset shown and every value of Settings the overlay changes.
struct MdSnap {
    MilkdropTrackOpts trk;
    bool preset_changed = false;
    std::string preset;
    bool locked = false;
    int secs = 0, cut_sens = 0, trans = 0, fps = 0, res = 0, bright = 0, sat = 0, contrast = 0, dither = 0, hcd = 0, var = 0, mesh = 0, ratio = 0, fx = 0;
    bool shuffle = false, fav = false, cuts = false, aspect = false, clean = false, fx_on = false, fixed = false, name = false, autom = false,
         lock_setting = false;
    std::string folder, gpu, defpreset;
};
void md_take_settings(MdSnap& v, const Settings& s);
void md_restore_settings(const MdSnap& v, Settings& s);   // (not Auto MilkDrop: switching that has consequences, App does it)
bool md_same(const MdSnap& a, const MdSnap& b);

}  // namespace mousiki
