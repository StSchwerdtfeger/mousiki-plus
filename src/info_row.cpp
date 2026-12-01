// info_row.cpp -- see info_row.h. Pure text and timing: no App, no terminal.
#include "info_row.h"
#include "terminal_ui.h"

#include <cstdio>

namespace muisc {

namespace {

const char* kSep = " \xc2\xb7 ";   // " · "
const int64_t kLockHintMs = 4000;
const int64_t kTipStartMs = 5000;
const int64_t kTipPeriodMs = 120000;

std::string length_text(double sec) {
    if (sec <= 0) return "--:--";
    const long total = static_cast<long>(sec + 0.5);
    char buf[16];
    std::snprintf(buf, sizeof buf, "%02ld:%02ld", total / 60, total % 60);
    return buf;
}

std::string search_text() {
    return "/ local   /y: YouTube   /sc: SoundCloud   /b: Bandcamp   /p: playlists   /f: folders   /c: command   ESC cancel";
}

std::string lock_text(const InfoRowInput& in) {
    const std::string key = "[" + in.lock_key + "] ";
    if (in.queue_locked) return "queue locked: a played track goes to the end of the queue   " + key + "unlock";
    return "queue unlocked: a played track leaves the queue   " + key + "lock";
}

std::string track_text(const InfoRowInput& in) {
    std::string out;
    if (!in.title.empty()) out += in.title;
    if (!in.artist.empty()) out += (out.empty() ? "" : kSep) + in.artist;
    out += (out.empty() ? "" : kSep) + length_text(in.duration_sec);
    return out;
}

}  // namespace

std::string info_row_text(const InfoRowInput& in, int width) {
    if (!in.enabled || width <= 0) return std::string();
    if (in.search_mode) return truncate_str(search_text(), width);
    const bool lock_recent = in.ms_since_lock_toggle >= 0 && in.ms_since_lock_toggle <= kLockHintMs;
    if (in.queue_focused || lock_recent) return truncate_str(lock_text(in), width);
    if (!in.tip.empty()) return truncate_str(in.tip, width);
    if (!in.is_track) return std::string();
    return truncate_str(track_text(in), width);
}

bool space_toggles_play(int key, bool arrow, const std::string& bound_action) {
    return key == ' ' && !arrow && bound_action.empty();
}

std::vector<std::string> default_tips(const std::function<std::string(const std::string&, const std::string&)>& key_of) {
    return {
        "Tip: [" + key_of("HKeyWizard", "W") + "] opens the help wizard",
        "Tip: [" + key_of("HKeyMenus", "<") + "] opens the menus index: every menu and overlay",
        "Tip: [" + key_of("HKeyCheatsheet", "?") + "] lists all keys; search them with [" + key_of("HKeySearch", "/") + "]",
        "Tip: [" + key_of("HKeySetting", "s") + "] opens the settings",
        "Tip: [" + key_of("HKeyQueueOverlay", "K") + "] opens the big queue",
    };
}

FleetingTips::FleetingTips(std::vector<std::string> tips) : tips_(std::move(tips)) {}

std::string FleetingTips::tip_at(int64_t now_ms, bool typing) const {
    if (typing || tips_.empty()) return std::string();
    if (now_ms < 0) now_ms = 0;
    if (now_ms % kTipPeriodMs >= kTipStartMs) return std::string();
    return tips_[static_cast<size_t>((now_ms / kTipPeriodMs) % static_cast<int64_t>(tips_.size()))];
}

}  // namespace muisc
