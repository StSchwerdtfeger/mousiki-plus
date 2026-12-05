// The tab strip of the cheat sheet ('?'), shared by the music player (src/app_help.cpp) and the radio (src_radio/radio_ui_b.cpp):
// "Full" (every command), "Most important" (what you need to get going and to open the screens) and the command categories.
// Each frontend names its tabs and says which tab a category belongs to; this only lays the strip out and moves the selection.
#pragma once
#include <string>
#include <vector>
#include <algorithm>
#include "terminal_ui.h"

namespace mousiki {
namespace cheat_tabs {

struct Seg {
    std::string text;       // plain text (no escape codes), already padded
    bool selected = false;
};

// The tab strip for `width` columns: " Full  Most important  Playback ... ". When the tabs do not all fit, the first ones
// are left out (shown as a leading "<") so that the selected one is always visible; a ">" marks tabs cut off at the end.
inline std::vector<Seg> strip(const std::vector<std::string>& names, int sel, int width) {
    const int n = static_cast<int>(names.size());
    sel = std::max(0, std::min(sel, n - 1));
    auto w_of = [&](int i) { return display_width(names[static_cast<size_t>(i)]) + 2; };
    int first = 0;
    for (;;) {
        int w = first > 0 ? 2 : 0;
        for (int i = first; i <= sel; ++i) w += w_of(i) + 1;
        if (w <= width || first >= sel) break;
        ++first;
    }
    std::vector<Seg> out;
    int used = 0;
    if (first > 0) {
        out.push_back({"< ", false});
        used += 2;
    }
    for (int i = first; i < n; ++i) {
        const int w = w_of(i) + 1;
        if (used + w > width && i > sel) {
            out.push_back({" >", false});
            break;
        }   // (more tabs on the right, as "<" shows more on the left)
        out.push_back({" " + names[static_cast<size_t>(i)] + " ", i == sel});
        out.push_back({" ", false});
        used += w;
    }
    return out;
}

// The words for the arrow keys written as arrow symbols ("UP/DOWN" -> "↑/↓", "LEFT / RIGHT" -> "← / →", "ARROW KEYS" -> "↑ ↓ ← →", a word UP, DOWN, LEFT or
// RIGHT in capitals -> its arrow), for the key column and the texts of the cheat sheet.
inline std::string arrows(std::string s) {
    auto word_at = [&](size_t i, const char* w) {
        const size_t n = std::char_traits<char>::length(w);
        if (s.compare(i, n, w) != 0) return false;
        auto isw = [](char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_'; };
        if (i > 0 && isw(s[i - 1])) return false;
        if (i + n < s.size() && isw(s[i + n])) return false;
        return true;
    };
    static const struct {
        const char* w;
        const char* a;
    } map[] = {{"ARROW_KEY_UP", "\xE2\x86\x91"},
               {"ARROW_KEY_DOWN", "\xE2\x86\x93"},
               {"ARROW_KEY_LEFT", "\xE2\x86\x90"},
               {"ARROW_KEY_RIGHT", "\xE2\x86\x92"},
               {"ARROW KEYS", "\xE2\x86\x91 \xE2\x86\x93 \xE2\x86\x90 \xE2\x86\x92"},
               {"UP", "\xE2\x86\x91"},
               {"DOWN", "\xE2\x86\x93"},
               {"LEFT", "\xE2\x86\x90"},
               {"RIGHT", "\xE2\x86\x92"}};
    std::string o;
    for (size_t i = 0; i < s.size();) {
        bool done = false;
        for (const auto& m : map) {
            if (word_at(i, m.w)) {
                o += m.a;
                i += std::char_traits<char>::length(m.w);
                done = true;
                break;
            }
        }
        if (!done) o += s[i++];
    }
    return o;
}

// LEFT / RIGHT move one tab (stopping at the ends); TAB goes on and wraps round. `n` = number of tabs.
inline int step(int tab, int n, int dir, bool wrap) {
    int t = tab + dir;
    if (wrap) return ((t % n) + n) % n;
    return std::max(0, std::min(t, n - 1));
}

} // namespace cheat_tabs
} // namespace mousiki
