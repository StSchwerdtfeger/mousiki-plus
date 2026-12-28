// info_row.cpp -- see info_row.h. Pure text and timing: no App, no terminal.
#include "info_row.h"
#include "terminal_ui.h"

#include <algorithm>
#include <cstdio>

namespace mousiki {

namespace {

const char* kSep = " \xc2\xb7 ";   // " · "
const int64_t kHoverMs = 2500;    // the track's information
const int64_t kLockMs = 8000;     // the queue lock's explanation
const int64_t kPlayMs = 5000;     // what a track that has just started has
const int64_t kLegendMs = 5000;   // the legend after it (legend_mode 1)
const int64_t kHoldMs = 1000;     // a marquee waits on its start
const int kColsPerSec = 14;       // ... and scrolls this fast
const int kGap = 4;               // the seam between one round and the next

std::string length_text(double sec) {
    if (sec <= 0) return "--:--";
    const long total = static_cast<long>(sec + 0.5);
    char buf[32];
    std::snprintf(buf, sizeof buf, "%02ld:%02ld", total / 60, total % 60);
    return buf;
}

std::string search_text() { return "/ Local   /y: YouTube   /sc: SoundCloud   /b: Bandcamp   /p: Playlists   /f: Folders   /c: Command   [ESC] Cancel/Clear"; }

int64_t one_round_ms(const std::string& text) {   // the time one round of the marquee takes
    return static_cast<int64_t>(display_width(text) + kGap) * 1000 / kColsPerSec;
}

// How long `text` stays: `base`, or longer when it scrolls (shown whole `rounds` times).
int64_t shown_ms(const InfoRowInput& in, const std::string& text, int width, int64_t base, int rounds) {
    if (text.empty()) return 0;
    if (display_width(text) <= width || !in.scroll) return base;
    return std::max(base, kHoldMs + rounds * one_round_ms(text));
}

// A text that is cut or scrolls to `width` columns, `elapsed_ms` after it appeared.
std::string windowed(const InfoRowInput& in, const std::string& text, int width, int64_t elapsed_ms) {
    if (display_width(text) <= width || !in.scroll) return truncate_str(text, width);
    return info_marquee(text, width, elapsed_ms);
}

// The legend sits in the middle of the row when it fits (a text that scrolls or is cut uses the whole width).
std::string centred_legend(const InfoRowInput& in, const std::string& legend, int width, int64_t elapsed_ms) {
    const int w = display_width(legend);
    if (w < width) return std::string(static_cast<size_t>((width - w) / 2), ' ') + legend;
    return windowed(in, legend, width, elapsed_ms);
}

// The text that belongs to the last change.
std::string message_text(const InfoRowInput& in) {
    switch (in.kind) {
        case InfoKind::Lock: return info_lock_text(in);
        case InfoKind::Play: return in.play_text;
        case InfoKind::Search: return search_text();
        case InfoKind::Hover: return in.is_track ? info_track_text(in) : std::string();
        case InfoKind::Status: return in.status_text;
    }
    return std::string();
}

}  // namespace

std::string info_track_text(const InfoRowInput& in) {
    std::string out;
    for (const std::string* f : {&in.title, &in.artist, &in.year, &in.genre, &in.format}) {
        if (f->empty() || *f == "-") continue;
        out += (out.empty() ? "" : kSep) + *f;
    }
    out += (out.empty() ? "" : kSep) + length_text(in.duration_sec);
    return out;
}

std::string play_info_text(bool lyrics, bool translation, int plays) {
    std::string out = std::string("Lyrics [") + (lyrics ? "+" : "-") + "]" + kSep + "Transl. [" + (translation ? "+" : "-") + "]";
    if (plays >= 0) out += std::string(kSep) + "Plays: " + std::to_string(plays);
    return out;
}

std::string info_lock_text(const InfoRowInput& in) {
    const std::string key = "[" + in.lock_key + "]";
    if (in.queue_locked) return "Queue Locked. Use " + key + " to unlock  = a played track moves to the end of the queue";
    return "Queue Unlocked. Use " + key + " to lock  = a played track is removed from the queue";
}

std::string info_marquee(const std::string& text, int width, int64_t elapsed_ms) {
    if (width <= 0) return std::string();
    if (display_width(text) <= width) return text;
    const std::string round = text + std::string(kGap, ' ');
    const int period = display_width(round);
    int start = 0;
    if (elapsed_ms > kHoldMs && period > 0) start = static_cast<int>(((elapsed_ms - kHoldMs) * kColsPerSec / 1000) % period);
    return pad_right(utf8_skip_take(round + round + round, start, width), width);   // (three rounds: a full window is always there)
}

int64_t info_message_ms(const InfoRowInput& in, int width) {
    switch (in.kind) {
        case InfoKind::Search: return 0;
        case InfoKind::Lock: return shown_ms(in, info_lock_text(in), width, kLockMs, 2);
        case InfoKind::Play: return shown_ms(in, in.play_text, width, kPlayMs, 2);
        case InfoKind::Hover: return in.is_track ? shown_ms(in, info_track_text(in), width, kHoverMs, 2) : 0;
        case InfoKind::Status: return shown_ms(in, in.status_text, width, kPlayMs, 1); // (5 s; a long one until it has scrolled through once)
    }
    return 0;
}

int64_t info_legend_ms(const InfoRowInput& in, int width) {
    if (in.legend.empty() || in.legend_mode == 0) return 0;
    return shown_ms(in, in.legend, width, kLegendMs, 1);
}

std::string info_row_text(const InfoRowInput& in, int width) {
    if (!in.enabled || width <= 0) return std::string();
    const int64_t t = std::max<int64_t>(0, in.ms_since_change);
    if (in.kind == InfoKind::Search) return windowed(in, search_text(), width, t);   // (as long as the search box is open)
    const int64_t msg = info_message_ms(in, width);
    if (t < msg) return windowed(in, message_text(in), width, t);
    if (in.legend_mode == 0 || in.legend.empty()) return std::string();
    const int64_t t2 = t - msg;
    if (in.legend_mode == 2) return centred_legend(in, in.legend, width, t2);   // (for good: a legend that scrolls goes on scrolling)
    if (t2 < info_legend_ms(in, width)) return centred_legend(in, in.legend, width, t2);
    return std::string();
}

bool space_toggles_play(int key, bool arrow, const std::string& bound_action) { return key == ' ' && !arrow && bound_action.empty(); }

std::string default_legend(const std::function<std::string(const std::string&, const std::string&)>& key_of) {
    // the three big overlays share one "SHIFT+l/k/f" when they all sit on SHIFT+letter, as they do by default
    const std::string a = key_of("HKeyListOverlay", "L"), b = key_of("HKeyQueueOverlay", "K"), c = key_of("HKeyFolderOverlay", "F");
    const std::string pre = "SHIFT+";
    const bool shifted = a.rfind(pre, 0) == 0 && b.rfind(pre, 0) == 0 && c.rfind(pre, 0) == 0;
    const std::string big = shifted ? a + "/" + b.substr(pre.size()) + "/" + c.substr(pre.size()) : a + "/" + b + "/" + c;
    const std::string viz = key_of("HKeyToggleLyricsBack", ",") + "/" + key_of("HKeyToggleLyrics", ".");
    return "[" + key_of("HKeyMenus", "<") + "] Menu Index" + kSep + "[" + key_of("HKeyWizard", "W") + "] Wizard" + kSep + "[" + key_of("HKeyCheatsheet", "?") +
        "] Cheat Sheet" + kSep + "[" + key_of("HKeySetting", "s") + "] Settings" + kSep + "[" + big + "] Lib./Queue/Folder" + kSep + "[" + viz + "] Viz.";
}

}  // namespace mousiki
