// info_row.h -- the row at the bottom of the main screen: what the highlighted track is, the hints of the search box and of the
// queue's lock, and the short tips about the big entry points. Pure text and timing; App gathers the inputs (app_render.cpp).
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
    std::string tip;                    // a fleeting tip for this moment ("" = none)
    std::string title, artist;          // the highlighted track ("" if none)
    double duration_sec = -1.0;         // <= 0: unknown
    bool is_track = false;              // false: a folder or playlist row, or an empty list
    std::string lock_key;               // the bound key of the queue lock, e.g. "!"
};

// The plain text of the row, at most `width` columns (never wraps). "" = a blank row.
// Priority, highest first: the search-box hints; the queue lock hint (queue focused, or within 4 s of a lock toggle); the tip;
// the track's title, artist and length.
std::string info_row_text(const InfoRowInput& in, int width);

// "Space toggles play/pause": only when the key is a plain space and no hotkey is bound to it.
bool space_toggles_play(int key, bool arrow, const std::string& bound_action);

// The tips about the big entry points, each with its key resolved through key_of(action, fallback).
std::vector<std::string> default_tips(const std::function<std::string(const std::string&, const std::string&)>& key_of);

// Cycles the tips: the first tip for the first 5 s, then one tip for 5 s every 2 minutes, in turn.
class FleetingTips {
public:
    explicit FleetingTips(std::vector<std::string> tips);
    // now_ms: milliseconds since the app started. "" while typing in the search box.
    std::string tip_at(int64_t now_ms, bool typing) const;
private:
    std::vector<std::string> tips_;
};

}  // namespace muisc
