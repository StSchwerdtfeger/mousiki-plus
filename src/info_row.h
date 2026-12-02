// info_row.h -- the row at the bottom of the main screen (the last terminal row, which no pane uses): what the highlighted track is
// (title · artist · year · genre · format · time, for 2.5 seconds), then a legend of the big entry points (for 5 seconds), the hints of
// the search box and of the queue's lock. A text that is wider than the terminal scrolls as a marquee. Pure text and timing; App
// gathers the inputs (app_panels.cpp) and draws the row (app_render.cpp).
#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace muisc {

struct InfoRowInput {
    bool enabled = true;                // the InfoBar setting
    bool search_mode = false;           // the search box holds the keys (Mode::Search)
    bool queue_focused = false;         // the queue pane has the focus
    bool queue_locked = true;           // the queue is locked (the default)
    int64_t ms_since_lock_toggle = -1;  // -1 = never toggled in this session
    std::string lock_key;               // the bound key of the queue lock, e.g. "!"
    bool is_track = false;              // false: a folder or playlist row, or an empty list
    std::string title, artist, year, genre, format;   // the highlighted track ("" = not known: left out)
    double duration_sec = -1.0;         // <= 0: unknown
    std::string legend;                 // the legend that follows the track's information (default_legend())
    int64_t ms_since_change = 0;        // since what the row is about last changed (another track, the search box, the lock ...)
    bool scroll = true;                 // the Marquee setting: a text that is too wide scrolls (off: it is cut with "...")
};

// The plain text of the row, at most `width` columns (never wraps). "" = a blank row.
// Priority, highest first: the search-box hints; the queue lock hint (queue focused, or within 4 s of a lock toggle); then, counted from
// the last change: the track's information (2.5 s -- a scrolling text stays until it has been shown twice), the legend (5 s), nothing.
std::string info_row_text(const InfoRowInput& in, int width);

// "Title · Artist · Year · Genre · Format · 03:45": what is known, separated by " · ".
std::string info_track_text(const InfoRowInput& in);

// How long the track's information / the legend stay for a terminal `width` columns wide.
int64_t info_hover_ms(const InfoRowInput& in, int width);
int64_t info_legend_ms(const InfoRowInput& in, int width);

// `text` as a marquee in `width` columns after `elapsed_ms` (it waits a moment, then scrolls round and round); a text that fits is
// returned as it is.
std::string info_marquee(const std::string& text, int width, int64_t elapsed_ms);

// "Space toggles play/pause": only when the key is a plain space and no hotkey is bound to it.
bool space_toggles_play(int key, bool arrow, const std::string& bound_action);

// The legend of the big entry points, each key resolved through key_of(action, fallback).
std::string default_legend(const std::function<std::string(const std::string&, const std::string&)>& key_of);

}  // namespace muisc
