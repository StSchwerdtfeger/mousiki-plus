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

// What the row is about since it last changed (InfoRowInput::ms_since_change counts from that moment).
enum class InfoKind { Hover, Lock, Play, Search };

struct InfoRowInput {
    bool enabled = true;                // the InfoBar setting
    int legend_mode = 1;                // the InfoLegend setting: 0 off, 1 on (temp.): 5 s after the other texts, 2 on (perm.): whenever no other text is shown
    InfoKind kind = InfoKind::Hover;    // what changed last: another track highlighted (Hover), the queue lock (Lock), a track started (Play), the search box (Search)
    bool queue_locked = true;           // the queue is locked (the default)
    std::string lock_key;               // the bound key of the queue lock, e.g. "!"
    bool is_track = false;              // false: a folder or playlist row, or an empty list
    std::string title, artist, year, genre, format;   // the highlighted track ("" = not known: left out)
    double duration_sec = -1.0;         // <= 0: unknown
    std::string play_text;              // what a track that has just started shows (play_info_text()); "" = nothing
    std::string legend;                 // the legend of the basic commands (default_legend())
    int64_t ms_since_change = 0;        // since what the row is about last changed
    bool scroll = true;                 // the Marquee setting: a text that is too wide scrolls (off: it is cut with "...")
};

// The plain text of the row, at most `width` columns (never wraps). "" = a blank row.
// The search box's hints stay while you search. Otherwise, counted from the last change: the text of that change -- the track's
// information (2.5 s), the queue lock's explanation (2.5 s) or what the track that started has (5 s); a text that scrolls stays until it has
// been shown twice -- and then the legend: for 5 s (legend_mode 1) or for good (2); nothing when the legend is off.
std::string info_row_text(const InfoRowInput& in, int width);

// "Title · Artist · Year · Genre · Format · 03:45": what is known, separated by " · ".
std::string info_track_text(const InfoRowInput& in);

// "Lyrics [+] · Transl. [-] · Plays: 210" (plays < 0: left out).
std::string play_info_text(bool lyrics, bool translation, int plays);

// The explanation of the queue lock.
std::string info_lock_text(const InfoRowInput& in);

// How long the text of the change (kind) and the legend stay for a terminal `width` columns wide.
int64_t info_message_ms(const InfoRowInput& in, int width);
int64_t info_legend_ms(const InfoRowInput& in, int width);

// `text` as a marquee in `width` columns after `elapsed_ms` (it waits a moment, then scrolls round and round); a text that fits is
// returned as it is.
std::string info_marquee(const std::string& text, int width, int64_t elapsed_ms);

// "Space toggles play/pause": only when the key is a plain space and no hotkey is bound to it.
bool space_toggles_play(int key, bool arrow, const std::string& bound_action);

// The legend of the basic commands, each key resolved through key_of(action, fallback).
std::string default_legend(const std::function<std::string(const std::string&, const std::string&)>& key_of);

}  // namespace muisc
