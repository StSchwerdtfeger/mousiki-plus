// The rules of the meta editor's STYLE overlay (the cover of one track: its look and values, set as the default, all to 0 %, reset,
// undo), without the rest of the player. The overlay's keys and drawing stay in App (app_metacover.cpp); the values are kept by the
// cover store (cover_store.h). (tests: tests/test_cover_style_edit.cpp)
#pragma once
#include <string>

#include "cover_store.h"
#include "overlay_rows.h"

namespace muisc {

struct Settings;

// One value of the overlay: -1 = as in Settings, else 0..max_value in steps of `step` (a look 0..7). dir +1 / -1 steps through the
// ring "as in Settings, 0, step, ... max_value".
int cover_style_step(int cur, int dir, int max_value, int step);
// RIGHT / LEFT (dir +1 / -1) or reset (DEL / d / r: back to "as in Settings") on one of the cover rows kStLook .. kStCoverChroma.
void cover_style_row_step(CoverStyle& st, StyleRow row, int dir, bool reset);
// The same for the rows of a track's video (kStVideoOn .. kStVideoRounded).
void video_opts_row_step(VideoTrackOpts& o, StyleRow row, int dir, bool reset);
bool cover_style_any(const CoverStyle& st);        // the track has a value of its own
// A value of its own that is not what Settings say (the Cover Vividness of Settings as it counts: cover_vivid_eff()).
bool cover_style_differs(const CoverStyle& st, const Settings& s);
bool cover_style_all_zero(const CoverStyle& st);   // contrast, brightness, colors, chroma, gradient saturation and vividness are 0
void cover_style_zero(CoverStyle& st);             // ... set them to 0 (the look stays)
void cover_style_make_default(const CoverStyle& st, Settings& s);   // the track's own values become the default ones

// Undo change of the overlay: the track's style, its album's look and the cover values of Settings before a change.
struct CoverUndo {
    std::string track, album, folder;
    CoverStyle st;
    int album_look = -1, mode = 0, contrast = 0, brightness = 0, colors = 0, chroma = 0, gsat = 0, vivid = 0;
};
void cover_undo_take_settings(CoverUndo& u, const Settings& s);        // the Settings part of a snapshot
void cover_undo_restore_settings(const CoverUndo& u, Settings& s);
bool cover_undo_same(const CoverUndo& a, const CoverUndo& b);          // nothing changed (the track's names are not compared)

}  // namespace muisc
