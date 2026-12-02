// info_row.cpp -- see info_row.h. Pure text and timing: no App, no terminal.
#include "info_row.h"
#include "terminal_ui.h"

#include <algorithm>
#include <cstdio>

namespace muisc {

namespace {

const char* kSep = " \xc2\xb7 ";   // " · "
const int64_t kLockHintMs = 4000;
const int64_t kHoverMs = 2500;    // the track's information
const int64_t kLegendMs = 5000;   // the legend after it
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

std::string search_text() {
    return "/ Local   /y: YouTube   /sc: SoundCloud   /b: Bandcamp   /p: Playlists   /f: Folders   /c: Command   [ESC] Cancel/Clear";
}

std::string lock_text(const InfoRowInput& in) {
    const std::string key = "[" + in.lock_key + "] ";
    if (in.queue_locked) return "queue locked: a played track goes to the end of the queue   " + key + "unlock";
    return "queue unlocked: a played track leaves the queue   " + key + "lock";
}

int64_t one_round_ms(const std::string& text) {   // the time one round of the marquee takes
    return static_cast<int64_t>(display_width(text) + kGap) * 1000 / kColsPerSec;
}

// A text that is cut or scrolls to `width` columns, `elapsed_ms` after it appeared.
std::string windowed(const InfoRowInput& in, const std::string& text, int width, int64_t elapsed_ms) {
    if (display_width(text) <= width || !in.scroll) return truncate_str(text, width);
    return info_marquee(text, width, elapsed_ms);
}

bool lock_recent(const InfoRowInput& in) { return in.ms_since_lock_toggle >= 0 && in.ms_since_lock_toggle <= kLockHintMs; }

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

std::string info_marquee(const std::string& text, int width, int64_t elapsed_ms) {
    if (width <= 0) return std::string();
    if (display_width(text) <= width) return text;
    const std::string round = text + std::string(kGap, ' ');
    const int period = display_width(round);
    int start = 0;
    if (elapsed_ms > kHoldMs && period > 0) start = static_cast<int>(((elapsed_ms - kHoldMs) * kColsPerSec / 1000) % period);
    return pad_right(utf8_skip_take(round + round + round, start, width), width);   // (three rounds: a full window is always there)
}

int64_t info_hover_ms(const InfoRowInput& in, int width) {
    const std::string t = info_track_text(in);
    if (!in.is_track) return 0;
    if (display_width(t) <= width || !in.scroll) return kHoverMs;
    return std::max(kHoverMs, kHoldMs + 2 * one_round_ms(t));   // shown as a whole at least twice
}

int64_t info_legend_ms(const InfoRowInput& in, int width) {
    if (in.legend.empty()) return 0;
    if (display_width(in.legend) <= width || !in.scroll) return kLegendMs;
    return std::max(kLegendMs, kHoldMs + one_round_ms(in.legend));
}

std::string info_row_text(const InfoRowInput& in, int width) {
    if (!in.enabled || width <= 0) return std::string();
    const int64_t t = std::max<int64_t>(0, in.ms_since_change);
    if (in.search_mode) return windowed(in, search_text(), width, t);
    if (in.queue_focused || lock_recent(in)) return windowed(in, lock_text(in), width, t);
    const int64_t hover = info_hover_ms(in, width);
    if (t < hover) return windowed(in, info_track_text(in), width, t);
    if (t - hover < info_legend_ms(in, width)) return windowed(in, in.legend, width, t - hover);
    return std::string();
}

bool space_toggles_play(int key, bool arrow, const std::string& bound_action) {
    return key == ' ' && !arrow && bound_action.empty();
}

std::string default_legend(const std::function<std::string(const std::string&, const std::string&)>& key_of) {
    // the three big overlays share one "SHIFT+l/k/f" when they all sit on SHIFT+letter, as they do by default
    const std::string a = key_of("HKeyListOverlay", "L"), b = key_of("HKeyQueueOverlay", "K"), c = key_of("HKeyFolderOverlay", "F");
    const std::string pre = "SHIFT+";
    const bool shifted = a.rfind(pre, 0) == 0 && b.rfind(pre, 0) == 0 && c.rfind(pre, 0) == 0;
    const std::string big = shifted ? a + "/" + b.substr(pre.size()) + "/" + c.substr(pre.size()) : a + "/" + b + "/" + c;
    return "[" + key_of("HKeyMenus", "<") + "] Menu Index" + kSep + "[" + key_of("HKeyWizard", "W") + "] Help Wizard" + kSep +
           "[" + key_of("HKeyCheatsheet", "?") + "] Cheat Sheet" + kSep + "[" + key_of("HKeySetting", "s") + "] Settings" + kSep +
           "[" + big + "] Big Lib./Queue/Folder Overlay";
}

}  // namespace muisc
