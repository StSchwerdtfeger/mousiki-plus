// Settings: reads and writes config.txt, converts colour names to terminal codes, and holds the
// defaults and the key bindings of the program.
#include "app_dirs.h"
#include "durable_file.h"
#include "milkdrop.h"
#include "settings.h"
#include <cstdlib>
#include "vivid.h"
#include "process_util.h"   // physical_memory_mb(): the cap of TrackBufferMB
#include "utf8_util.h"
#include "string_util.h"
#include "keyboard_layout.h"
#include "translit.h"
#include "lyrics_fetcher.h"
#include "path_utf8.h"
#include "themes.h"
#include "version.h"
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <random>
#include <cstring>
#include <set>
#include <sstream>
#include <stdexcept>
#include <unordered_map>

namespace mousiki {

// =====================================================================
// Preset ANSI codes
// =====================================================================

// Migrates a color value from the old named-preset scheme ("cyan",
// "white", ...) to the new bare-number scheme, so a config.txt saved by
// an older build keeps working (and importantly, keeps *displaying* as a
// number in the settings panel) instead of silently going colorless the
// first time ansi_for() can't std::stoi() it. Anything already numeric,
// empty, or unrecognized passes through unchanged.
std::string normalize_color_value(const std::string& value) {
    static const std::unordered_map<std::string, std::string> legacy = {
        {"black", "0"},    {"red", "9"},   {"green", "10"}, {"yellow", "11"}, {"blue", "12"},
        {"magenta", "13"}, {"cyan", "14"}, {"white", "15"}, {"gray", "8"},    {"grey", "8"},
    };
    auto it = legacy.find(value);
    return (it != legacy.end()) ? it->second : value;
}

// Every colour number is a 256-colour palette number in every field (text, background, gradient ends alike): "104" is
// palette colour 104 wherever it is typed. 0 / empty = no colour at all (the terminal's own). So is anything that is not a
// whole number from 1 to 255 ("300", "-4", "12abc"). config.txt files from before "ColorCodes=palette" used 30-37 / 90-97 (text) and
// 40-47 / 100-107 (background) as plain 16-colour terminal codes; load_settings() converts those once (see
// migrate_legacy_colors()).
// The palette number 1..255 of a colour value, else 0.
static int palette_number(const std::string& value) {
    const size_t a = value.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return 0;
    const size_t b = value.find_last_not_of(" \t\r\n") + 1;
    int v = 0;
    for (size_t i = a; i < b; ++i) {
        if (value[i] < '0' || value[i] > '9') return 0;
        v = v * 10 + (value[i] - '0');
        if (v > 255) return 0;
    }
    return v;
}

std::string ansi_for(const std::string& color_name, bool /*bold*/) {
    const int v = palette_number(color_name);
    return v ? "\x1b[38;5;" + std::to_string(v) + "m" : "";
}

std::string bg_ansi_for(const std::string& color_name) {
    const int v = palette_number(color_name);
    return v ? "\x1b[48;5;" + std::to_string(v) + "m" : "";
}

std::string sgr_params_for(const std::string& color_name) {
    const int v = palette_number(color_name);
    return v ? "38;5;" + std::to_string(v) : "";
}

// =====================================================================
// RGB extraction & brightness
// =====================================================================

// Approximate RGB table for ANSI 256-color indices 0-255.
namespace {
struct RGB {
    int r, g, b;
};

RGB ansi256_to_rgb(int idx) {
    // Standard 16 colors (0-15)
    static const RGB basic16[16] = {{0, 0, 0},       {128, 0, 0}, {0, 128, 0}, {128, 128, 0}, {0, 0, 128}, {128, 0, 128}, {0, 128, 128}, {192, 192, 192},
                                    {128, 128, 128}, {255, 0, 0}, {0, 255, 0}, {255, 255, 0}, {0, 0, 255}, {255, 0, 255}, {0, 255, 255}, {255, 255, 255}};
    if (idx >= 0 && idx < 16) return basic16[idx];
    // 216-color cube (indices 16-231): 6×6×6
    if (idx >= 16 && idx <= 231) {
        int ci = idx - 16;
        int bi = ci % 6;
        int gi = (ci / 6) % 6;
        int ri = ci / 36;
        auto v = [](int c) -> int { return c == 0 ? 0 : 55 + 40 * c; };
        return {v(ri), v(gi), v(bi)};
    }
    // Grayscale (indices 232-255)
    if (idx >= 232 && idx <= 255) {
        int g = 8 + (idx - 232) * 10;
        return {g, g, g};
    }
    return {255, 255, 255};
}
} // namespace

// The config files are written to "<name>.tmp" first and then renamed over the real one: a crash or a power cut in the middle
// of a save leaves the old file, never a cut-off one. (When the rename fails -- a file system without it -- it is written in place.)
bool write_text_atomic(const fs::path& target, const std::string& text, bool binary) {
    std::error_code ec;
    fs::path p = target;
    if (fs::is_symlink(p, ec)) { // (a config.txt that is a link into a dotfile folder: the file it leads to is written, the link stays)
        const fs::path real = fs::canonical(p, ec);
        if (!ec) p = real;
    }
    fs::path tmp = p;
    tmp += ".tmp";
    const std::ios::openmode mode = binary ? (std::ios::trunc | std::ios::binary) : std::ios::trunc;
    // The config files hold the PIN of the remote app, the scrobbling files the session key / token and what was listened to: only their
    // owner may read them (the new file gets this before any text is in it)
    const std::string fname = path_utf8(p.filename());
    const bool owner_only = fname == "config.txt" || fname == "radio_config.txt" || fname == "scrobble.json" || fname == "scrobble_queue.json";
    auto lock_down = [&](const fs::path& f) {
#if !defined(_WIN32)
        if (owner_only) {
            std::error_code e2;
            fs::permissions(f, fs::perms::owner_read | fs::perms::owner_write, fs::perm_options::replace, e2);
        }
#else
        (void)f;
#endif
    };
    {
        std::ofstream out(tmp, mode);
        if (!out.is_open()) return false;
        lock_down(tmp);
        out << text;
        out.flush();
        if (!out.good()) {
            out.close();
            fs::remove(tmp, ec);
            return false;
        }
    }
    durable_rename(tmp, p, ec);
    if (!ec) return true;
    fs::remove(tmp, ec);
    std::ofstream direct(p, mode);
    if (!direct.is_open()) return false;
    lock_down(p);
    direct << text;
    return direct.good();
}

bool try_parse_rgb(const std::string& color_value, int& r, int& g, int& b) {
    const int idx = palette_number(color_value);
    if (idx == 0) return false; // 0/"none" has no RGB -- caller (gradient_ansi) already special-cases that
    RGB c = ansi256_to_rgb(idx);
    r = c.r;
    g = c.g;
    b = c.b;
    return true;
}

int brightness_percent(const std::string& color_value) {
    int r, g, b;
    if (!try_parse_rgb(color_value, r, g, b)) return -1;
    double lum = 0.299 * r + 0.587 * g + 0.114 * b;
    return static_cast<int>(std::clamp(lum / 255.0 * 100.0, 0.0, 100.0));
}

// =====================================================================
// Gradient interpolation
// =====================================================================

std::string gradient_ansi(const std::string& start, const std::string& end, float t, bool bold) {
    if (end.empty()) return ansi_for(start, bold);
    int r0, g0, b0, r1, g1, b1;
    if (!try_parse_rgb(start, r0, g0, b0) || !try_parse_rgb(end, r1, g1, b1)) { return ansi_for(start, bold); }
    t = std::clamp(t, 0.0f, 1.0f);
    int r = static_cast<int>(r0 + (r1 - r0) * t);
    int g = static_cast<int>(g0 + (g1 - g0) * t);
    int b = static_cast<int>(b0 + (b1 - b0) * t);
    return "\x1b[38;2;" + std::to_string(r) + ";" + std::to_string(g) + ";" + std::to_string(b) + "m";
}

std::string disk_gradient_ansi(const std::string& start, const std::string& end, float t, int vivid) {
    if (vivid <= 0) return gradient_ansi(start, end, t);
    int r0, g0, b0, r1 = 0, g1 = 0, b1 = 0;
    if (!try_parse_rgb(start, r0, g0, b0)) return gradient_ansi(start, end, t);
    if (end.empty() || !try_parse_rgb(end, r1, g1, b1)) {
        r1 = r0;
        g1 = g0;
        b1 = b0;
    }
    t = std::clamp(t, 0.0f, 1.0f);
    float c[3] = {r0 + (r1 - r0) * t, g0 + (g1 - g0) * t, b0 + (b1 - b0) * t};
    vivid_boost(c, static_cast<float>(std::clamp(vivid, 0, 150)) / 100.0f);
    return "\x1b[38;2;" + std::to_string(static_cast<int>(c[0] + 0.5f)) + ";" + std::to_string(static_cast<int>(c[1] + 0.5f)) + ";" +
        std::to_string(static_cast<int>(c[2] + 0.5f)) + "m";
}

std::string vivid_colour_ansi(const std::string& color, int vivid, bool bold, float glow_gain) {
    int r, g, b;
    if (vivid <= 0 || !try_parse_rgb(color, r, g, b)) return ansi_for(color, bold);
    float c[3] = {static_cast<float>(r), static_cast<float>(g), static_cast<float>(b)};
    vivid_boost(c, static_cast<float>(std::clamp(vivid, 0, 150)) / 100.0f, glow_gain);
    return "\x1b[38;2;" + std::to_string(static_cast<int>(c[0] + 0.5f)) + ";" + std::to_string(static_cast<int>(c[1] + 0.5f)) + ";" +
        std::to_string(static_cast<int>(c[2] + 0.5f)) + "m";
}

std::string vivid_gradient_ansi(const std::string& start, const std::string& end, float t, int vivid) { return vivid_sgr(gradient_ansi(start, end, t), vivid); }

std::string vivid_multi_stop_gradient_ansi(const std::string& left, const std::string& center, const std::string& right, float t, int vivid) {
    return vivid_sgr(multi_stop_gradient_ansi(left, center, right, t), vivid);
}

std::string multi_stop_gradient_ansi(const std::string& left, const std::string& center, const std::string& right, float t) {
    if (center.empty()) return gradient_ansi(left, right, t);
    t = std::clamp(t, 0.0f, 1.0f);
    if (t <= 0.5f) {
        return gradient_ansi(left, center, t * 2.0f);
    } else {
        return gradient_ansi(center, right, (t - 0.5f) * 2.0f);
    }
}

// A horizontal strip of `width` filled blocks, smoothly interpolated
// between `start` and `end` -- used for the small preview swatches in the
// settings panel (e.g. Border/Disk/Viz's Top-Bottom color pair).
std::string gradient_preview_bar(const std::string& start, const std::string& end, int width) {
    std::string out;
    for (int i = 0; i < width; ++i) {
        float t = (width > 1) ? static_cast<float>(i) / (width - 1) : 0.0f;
        out += gradient_ansi(start, end, t, false) + "\u2588";
    }
    return out + "\x1b[0m";
}

// =====================================================================
// ANSI 256-color + brightness parsing
// =====================================================================

std::string parse_ansi256_brightness(const std::string& value) {
    // Legacy-settings.txt-migration format: "index,brightness" (e.g.
    // "39,100"). The rest of the app now only understands bare 256-color
    // indices ("0".."255"), so brightness scaling can't be preserved here
    // the way a truecolor SGR string would (that form is not a valid stored value) -- this just recovers the
    // base index and drops the brightness scaling.
    auto comma = value.find(',');
    if (comma == std::string::npos) return value;
    if (const auto idx = mousiki::parse_int(value.substr(0, comma)); idx && *idx >= 0 && *idx <= 255) return std::to_string(*idx);
    return value;
}

// =====================================================================
// Font map
// =====================================================================

std::string apply_font_map(const std::string& text_in, const std::unordered_map<char, std::pair<std::string, std::string>>& font_map) {
    // the Latin letters switch (HKeyTranslit). (Done once: kanji that stay in the result must not be converted again -- that recursed forever.)
    const std::string converted = (translit_enabled() && translit_possible(text_in)) ? transliterate(text_in) : std::string();
    const std::string& text = converted.empty() ? text_in : converted;
    if (font_map.empty()) return text;
    std::string out;
    out.reserve(text.size());
    for (size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        if (c == '\x1b') { // an escape sequence is copied whole: its letters ("m" ...) are not text
            size_t j = i + 1;
            if (j < text.size() && text[j] == '[') { // CSI: up to the final byte
                for (++j; j < text.size() && !(text[j] >= 0x40 && text[j] <= 0x7E); ++j) {}
            } else if (j < text.size() && text[j] == ']') { // OSC: up to BEL or ESC backslash
                for (++j; j < text.size() && text[j] != '\x07' && !(text[j] == '\\' && text[j - 1] == '\x1b'); ++j) {}
            }
            j = std::min(j, text.size() - 1);
            out.append(text, i, j - i + 1);
            i = j;
            continue;
        }
        if (static_cast<unsigned char>(c) >= 0x80) {
            out += c;
            continue;
        } // pass multi-byte UTF-8 through untouched

        char key = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        auto it = font_map.find(key);
        if (it != font_map.end()) {
            bool upper = std::isupper(static_cast<unsigned char>(c));
            out += upper ? it->second.first : it->second.second;
        } else {
            out += c;
        }
    }
    return out;
}

// =====================================================================
// Play mode
// =====================================================================

const char* play_mode_name(int mode) {
    switch (mode) {
        case 1: return "loop";
        case 2: return "shuffle";
        case 3: return "stop";
        case 4: return "queue then stop";
        default: return "list";
    }
}

int play_mode_from_name(const std::string& v) {
    if (v == "loop" || v == "repeat") return 1;
    if (v == "shuffle") return 2;
    if (v == "shuffle queue") return 2;   // (a short-lived mode of an earlier build: shuffle with titles in the queue is "SQ" by itself now)
    if (v == "stop") return 3;
    if (v == "queue then stop" || v == "queue stop" || v == "repeat queue") return 4;   // "repeat queue" = what older versions called it
    return 0;   // "list" or anything unrecognized
}

// =====================================================================
// Themes
// =====================================================================

const std::vector<std::string>& theme_names() {
    static const std::vector<std::string> names = {"default", "neon", "mono", "sunset", "forest"};
    return names;
}

void apply_theme(Settings& s, const std::string& theme_name) {
    if (theme_name == "neon") {
        s.disk_color = "13";
        s.disk_color_end = "14";
        s.border_color = "13";
        s.active_line_color = "15";
        s.active_word_color = "10";
        s.inactive_line_color = "8";
        s.progress_remaining_color = "8";
        s.progress_played_color = "10";
        s.list_color = "15";
        s.list_playing_color = "10";
        s.list_cursor_color = "13";
        s.queue_color = "15";
        s.queue_playing_color = "10";
        s.button_color = "13";
        s.visualizer_color = "13";
        s.visualizer_color_end = "10";
    } else if (theme_name == "mono") {
        s.disk_color = "15";
        s.disk_color_end.clear();
        s.border_color = "8";
        s.active_line_color = "15";
        s.active_word_color = "15";
        s.inactive_line_color = "8";
        s.progress_remaining_color = "8";
        s.progress_played_color = "15";
        s.list_color = "15";
        s.list_playing_color = "15";
        s.list_cursor_color = "8";
        s.queue_color = "15";
        s.queue_playing_color = "15";
        s.button_color = "15";
        s.visualizer_color = "15";
        s.visualizer_color_end.clear();
    } else if (theme_name == "sunset") {
        s.disk_color = "11";
        s.disk_color_end = "9";
        s.border_color = "9";
        s.active_line_color = "11";
        s.active_word_color = "9";
        s.inactive_line_color = "8";
        s.progress_remaining_color = "8";
        s.progress_played_color = "11";
        s.list_color = "15";
        s.list_playing_color = "11";
        s.list_cursor_color = "9";
        s.queue_color = "15";
        s.queue_playing_color = "11";
        s.button_color = "9";
        s.visualizer_color = "11";
        s.visualizer_color_end = "9";
    } else if (theme_name == "forest") {
        s.disk_color = "10";
        s.disk_color_end = "11";
        s.border_color = "10";
        s.active_line_color = "15";
        s.active_word_color = "10";
        s.inactive_line_color = "8";
        s.progress_remaining_color = "8";
        s.progress_played_color = "10";
        s.list_color = "15";
        s.list_playing_color = "10";
        s.list_cursor_color = "10";
        s.queue_color = "15";
        s.queue_playing_color = "10";
        s.button_color = "10";
        s.visualizer_color = "10";
        s.visualizer_color_end = "11";
    } else { // "default"
        s.disk_color = "14";
        s.disk_color_end = "12";
        s.border_color = "8";
        s.active_line_color = "15";
        s.active_word_color = "14";
        s.inactive_line_color = "8";
        s.progress_remaining_color = "8";
        s.progress_played_color = "14";
        s.list_color = "15";
        s.list_playing_color = "14";
        s.list_cursor_color = "14";
        s.queue_color = "15";
        s.queue_playing_color = "14";
        s.button_color = "15";
        s.visualizer_color = "14";
        s.visualizer_color_end = "13";
    }
    s.theme_name = theme_name;
}

// =====================================================================
// Default hotkeys
// =====================================================================

// SHIFT+b: the bookmark in the audio book mode, the tag fetch inside the meta editor, the spectrum bars overlay everywhere else.
bool shares_shift_b(const std::string& a, const std::string& b) {
    auto in = [](const std::string& x) { return x == "HKeyBookmark" || x == "HKeyFetchTags" || x == "HKeyBarsMenu"; };
    return a != b && in(a) && in(b);
}

void apply_default_hotkeys(Settings& s) {
    // Merged per-key (not "only if the whole map is empty") so that a
    // config.txt which only sets SOME hotkeys -- e.g. an older config
    // saved before new actions like HKeyConsole/HKeyToggleMute existed,
    // or one where the user deliberately left a line out/blank -- still
    // gets sane defaults for whatever it didn't specify, instead of
    // those actions silently having no key bound at all.
    {
        static const std::unordered_map<std::string, std::string> defaults = {
            {"HKeySetting", "s"},
            {"HKeyNavigateUp", "ARROW_KEY_UP"},
            {"HKeyNavigateDown", "ARROW_KEY_DOWN"},
            {"HKeyPlay", "ENTER"},
            {"HKeySearch", "/"},
            {"HKeyPlayNextSong", "n"},
            {"HKeyPlayPreviousSong", "b"},
            {"HKeySeekForward", "ARROW_KEY_RIGHT"},
            {"HKeySeekBackward", "ARROW_KEY_LEFT"},
            // "+" / "-" = volume, the same keys as in the radio mode. Older configs
            // (volume on "1" / "2", lyrics cycle on "+") are migrated below.
            {"HKeyIncreaseVolume", "+"},
            {"HKeyDecreaseVolume", "-"},
            {"HKeyAddHoveringSongToQueue", "a"},
            {"HKeyRemoveHoveringSongFromQueue", "d"},
            {"HKeySwitchBetweenCards", "TAB"},
            {"HKeyTogglePlayPause", "p"},
            {"HKeyCyclePlayMode", "m"},
            {"HKeyCyclePlayModeBack", "j"},   // the other way round (the audio book and the radio only have two or three modes)
            {"HKeyFilterForFolder", "f"},
            {"HKeyClearFilter", "c"},
            {"HKeyQuit", "q"},
            {"HKeyDownloadStream", "y"},
            // "k" opens the karaoke overlay; Refresh UI is on "r" (migrated below).
            {"HKeyRefreshUi", "CTRL+R"},   // (was "r": that key restarts the track now)
            {"HKeyRestartTrack", "r"},        // the track plays from its beginning again
            {"HKeyKaraoke", "k"},
            {"HKeyVideoFxBack", "h"},   // the previous video effect for this track (the other direction of "g")
            {"HKeyVideoFx", "g"},   // the next video effect for this track (the picture in the small field)
            {"HKeyVideoFull", "v"},   // the full screen video (the loudness normalization key moved to the SHIFT+v overlay)
            {"HKeyVideo", default_video_key()},   // "&" (SHIFT+6) on German / Austrian / Swiss keyboards, else "Y" (SHIFT+y)
            // The mode switch (SHIFT and + / SHIFT and - on a German keyboard: the characters '*' and '_') and the karaoke
            // overlay's lyrics size keys. The two pairs share their characters on purpose: they work in different places
            // (the size keys only inside the karaoke overlay).
            {"HKeyModeNext", default_size_mode_key(true)},    // "*" / "_", on a US / UK keyboard "'" / ";"
            {"HKeyModePrev", default_size_mode_key(false)},
            {"HKeyCoverPrev", "CTRL+T"},   // the cover look one step back / forward (Eliment Disk / Cover on)
            {"HKeyCoverNext", "CTRL+Z"},
            {"HKeyKaraokeBigger", default_size_mode_key(true)},
            {"HKeyKaraokeSmaller", default_size_mode_key(false)},
            {"HKeyConsole", "t"},
            {"HKeyAudioDevice", default_audio_device_key()},   // "°" (SHIFT+^) on German / Austrian / Swiss keyboards, else "&"
            {"HKeyListen", "CTRL+A"}, // LISTEN: another sound of the computer drives the visuals (src/app_listen.cpp)
            {"HKeyToggleMute", "x"},
            {"HKeyCheatsheet", "?"},
            {"HKeyMenus", "<"},   // the index of all menus and overlays
            // The help wizard. "W" (SHIFT+w) is free: the scope window uses ")" (see the migration below),
            // and plain "w" stays Toggle Waveform.
            {"HKeyWizard", "W"},
            {"HKeyRetryLyrics", "l"},
            {"HKeyShuffleNext", "#"},
            {"HKeyToggleLyrics", "."},
            {"HKeyToggleLyricsBack", ","},
            {"HKeyQueueMoveUp", "4"},
            {"HKeyQueueMoveDown", "5"},
            {"HKeyToggleWaveform", "w"},
            {"HKeyCycleSortMode", "T"},
            {"HKeyPlaylist", "P"},
            {"HKeyToggleNormalize", ""},    // unbound by default (SHIFT+v opens the normalization overlay, which switches it); "v" is the full screen video
            // Shift+N: deliberately the UPPERCASE letter, because plain
            // "n" is already HKeyPlayNextSong and resolve_hotkey_action()
            // only falls back to the other case when a key resolves to
            // nothing (app.cpp handle_key) -- so "N" gives a dedicated
            // Shift+N binding while "n" keeps meaning "next track".
            {"HKeyToggleMetaOnly", "N"},
            // Shift+M: the meta/tag editor overlay. Same uppercase trick as
            // HKeyToggleMetaOnly above -- plain "m" stays HKeyCyclePlayMode.
            // (SHIFT+b, "fetch metadata for the hovered title", is NOT a
            // hotkey: "B" is indistinguishable from the Down-arrow's
            // collapsed 'B' code by value alone, so it is matched directly
            // in handle_key() together with last_key_was_arrow() instead.)
            {"HKeyMetaEditor", "M"},
            // Shift+H: the listening-history overlay (HISTORY / TOP TRACKS
            // / HABITS). Same uppercase convention as M and P above --
            // nothing claimed plain "h", but SHIFT+h is what the overlay is
            // entered with.
            {"HKeyHistory", "H"},
            // Shift+X: clear the whole queue (after a Yes/No confirmation).
            // Uppercase on purpose -- plain "x" is HKeyToggleMute.
            {"HKeyClearQueue", "X"},
            // Shift+L: the big list overlay (a larger LOCAL AUDIO FILES pane
            // floated over the main UI). Uppercase on purpose -- plain "l" is
            // HKeyRetryLyrics.
            {"HKeyListOverlay", "L"},
            // Shift+F: the big folder overlay (a tree of the library's folders;
            // `f` inside it shows a folder in the list). Uppercase on purpose --
            // plain "f" is HKeyFilterForFolder.
            {"HKeyFolderOverlay", "F"},
            // Shift+C: the file conversion overlay (high resolution files -> MP3 and other lighter formats).
            // Uppercase on purpose: a lowercase "c" would collide with the arrow-key codes (Shift+c was read as Right =
            // seek forward). See App::resolve_hotkey_action().
            {"HKeyConvertOverlay", "C"},
            // Shift+K: the big queue overlay (a larger QUEUE pane floated
            // over the main UI). Uppercase on purpose -- plain "k" is
            // HKeyRefreshUi, and "q" stays Quit so the overlay can't quit
            // the app by accident.
            {"HKeyQueueOverlay", "K"},
            // Shift+O: the oscilloscope tuning overlay (decay / dot
            // threshold / tail brightness, live). Uppercase on purpose, same
            // convention as the other SHIFT+letter overlays above.
            {"HKeyOscMenu", "O"},
            // The oscilloscope / the spectrogram in their own windows (drawn by the graphics card, src/scope_window.h):
            // the characters of SHIFT+9 / SHIFT+8 on a German keyboard (on a US keyboard SHIFT+0 / SHIFT+9).
            {"HKeyScopeWindow", ")"},
            {"HKeySpectroWindow", "("},
            // The MilkDrop pictures in their own window: ";" (SHIFT+, on a German keyboard, beside ":") -- "_" is the previous-mode key there; on a US / UK keyboard "|" (SHIFT+\), as ";" is a size-mode key
            {"HKeyMilkdropWindow", default_milkdrop_window_key()},
            // Shift+I / Shift+U: spectrogram options overlay / spectrogram full screen.
            {"HKeySpectroMenu", "I"},
            {"HKeySpectroFull", "U"},
            // The Chladni figures: options overlay (">" = SHIFT+< on a German keyboard, SHIFT+. on a US one), full screen, extra window.
            {"HKeyChladniMenu", ">"},
            {"HKeyChladniFull", "CTRL+G"}, // (no Option / Alt setting needed on a Mac; ALT+G works too where the terminal sends Alt as Meta)
            {"HKeyChladniWindow", "CTRL+W"},
            {"HKeyVideoExtraWindow", "CTRL+E"}, // the video in its own window (graphics card; needs SDL2)
            // The big oscilloscope overlay (YT left, XY right, optional grid): the character of SHIFT+0 on a German keyboard
            // ("=" -- on a US keyboard the unshifted key next to backspace; ")" is the scope window).
            {"HKeyScopeBig", "="},
            // Shift+V: the loudness normalisation overlay (on/off, target
            // level, max boost, live). Uppercase on purpose -- plain "v" is
            // HKeyToggleNormalize, same convention as the other overlays.
            {"HKeyNormMenu", "V"},
            {"HKeyVisualsMenu", ":"},
            {"HKeyBarsMenu", "B"}, // SHIFT+b: the spectrum bars' options (in the audio book mode the bookmark has this key)
            // Shift+E: the equaliser overlay (10 bands + presets). Uppercase
            // on purpose -- plain "e" is HKeyQueueAddEnd.
            {"HKeyEqualizer", "E"},
            // Shift+Z: the sleep timer overlay (15/30/60/90/120 min, stop after
            // the current song). Uppercase on purpose, same convention as the
            // other SHIFT+letter overlays. (Ctrl+Shift+Z is the separate "undo
            // clear queue" key and never reaches the hotkey table.)
            {"HKeySleepTimer", "Z"},
            // ^: the creator overlay (text / picture -> oscilloscope music or spectrogram sound). On a German keyboard
            // ^ is a dead key: press it, then SPACE.
            {"HKeyCreator", "^"},
            // Queue additions. "e" = add the hovering track to the END of the
            // queue ("a" adds it as NEXT, see App::queue_add_selected()); "e"
            // Formerly the never-wired HKeyResetPreference; that setting is migrated
            // away below. "!" locks the queue (played tracks stay in it).
            // "$" / "%" are SHIFT+4 / SHIFT+5 on both US and German layouts:
            // move the hovering queue item to the top / bottom.
            {"HKeyQueueAddEnd", "e"},
            {"HKeyQueueLock", "!"},
            {"HKeyQueueMoveTop", "$"},
            {"HKeyQueueMoveBottom", "%"},
            // Keys that were fixed in the code and are now rebindable (Settings -> REFERENCE). The
            // modifier combinations are written as names (ALT+L, CTRL+L, CTRL+SHIFT+Z, CTRL+SHIFT+U); on a Mac
            // "ALT" is the OPTION key.
            {"HKeyRescan", "R"}, // SHIFT+r: look for new files
            {"HKeyFetchTags", "B"}, // SHIFT+b inside the meta data editor: AcoustID lookup of the hovered title
            {"HKeyBookmark", "B"}, // SHIFT+b in the audio book mode: a bookmark (the spectrum bars overlay has the key in the other modes)
#if defined(__APPLE__)
            {"HKeyLyricsTiming", "J"}, // lyrics timing overlay (SHIFT+j on a Mac: no OPTION key, which types special characters there)
#else
            {"HKeyLyricsTiming", "ALT+L"},         // lyrics timing overlay
#endif
            {"HKeyTranslit",
             "\""}, // SHIFT+' (US keyboard): Japanese / Korean / Chinese text in Latin letters on / off (main screen, synced lyrics with a translation: lyrics -> Latin -> lyrics + translation -> Latin + translation)
#if defined(__APPLE__)
            {"HKeyCoverFetch", "Q"}, // cover fetch overlay (SHIFT+q on a Mac: no OPTION key, which types special characters there)
#else
            {"HKeyCoverFetch", "ALT+C"},         // cover fetch overlay (MusicBrainz / Cover Art Archive)
#endif
#if defined(__APPLE__)
            {"HKeyVideoFetch", "D"}, // fetch videos overlay (SHIFT+d on a Mac: no OPTION key, which types special characters there)
#else
            {"HKeyVideoFetch", "ALT+V"},         // fetch videos overlay (yt-dlp)
#endif
            {"HKeyStyleOptions", "S"}, // SHIFT+s: the Cover Style overlay (cover look, contrast, brightness, colors) of the playing track
            {"HKeyReadLyrics", "CTRL+L"}, // READ LYRICS overlay
            {"HKeyQueueUndoClear", "CTRL+SHIFT+Z"}, // bring back the queue that was just cleared
            {"HKeyQueueToPlaylist", "CTRL+SHIFT+U"}, // save the queue as a playlist
            {"HKeyAddToPlaylist", "A"}, // SHIFT+a: the highlighted library track -> a playlist
            {"HKeyBulkAdd", "G"}, // SHIFT+g: bulk add (a playlist link into the queue), from any pane
        };
        // HKeyResetPreference was defined but nothing ever read it; configs
        // written by older builds still carry it (as "e", which would now
        // collide with HKeyQueueAddEnd -- resolve_hotkey_action() would pick
        // one of the two nondeterministically). Dropped whatever its key is,
        // and no longer written back (see save_settings()'s hkey_order), so
        // the next save removes the line from config.txt for good.
        s.hotkeys.erase("HKeyResetPreference");
        // The three search prefixes (/y: /p: /f:) were listed as hotkeys but typing them was never configurable (the
        // search box parses y: p: f: r: a: sc: b: itself); the lines are dropped so config.txt does not promise anything.
        s.hotkeys.erase("HKeySearchOnline");
        s.hotkeys.erase("HKeySearchPlaylist");
        s.hotkeys.erase("HKeySearchFolder");
        // Migration: volume moved from "1" / "2" to "+" / "-", and the lyrics
        // area cycle from "+" to ".". A config that still carries the old
        // trio exactly as it was shipped is moved over as a whole; a user
        // who rebound any of the three keeps their own keys. The move is
        // skipped if "-" or "." is already taken by another action.
        {
            auto up = s.hotkeys.find("HKeyIncreaseVolume");
            auto down = s.hotkeys.find("HKeyDecreaseVolume");
            auto lyr = s.hotkeys.find("HKeyToggleLyrics");
            if (up != s.hotkeys.end() && down != s.hotkeys.end() && lyr != s.hotkeys.end() && up->second == "1" && down->second == "2" && lyr->second == "+") {
                bool taken = false;
                for (const auto& [action, key] : s.hotkeys) {
                    if (action == "HKeyIncreaseVolume" || action == "HKeyDecreaseVolume" || action == "HKeyToggleLyrics") continue;
                    if (key == "-" || key == ".") {
                        taken = true;
                        break;
                    }
                }
                if (!taken) {
                    up->second = "+";
                    down->second = "-";
                    lyr->second = ".";
                }
            }
        }
        // Migration: "k" is the karaoke overlay and Refresh UI is on "r".
        // A config from before (Refresh UI still on "k", no karaoke key yet)
        // is moved over -- unless the user has put something else on "r".
        if (s.hotkeys.find("HKeyKaraoke") == s.hotkeys.end()) {
            auto ref = s.hotkeys.find("HKeyRefreshUi");
            if (ref != s.hotkeys.end() && ref->second == "k") {
                bool r_taken = false;
                for (const auto& [action, key] : s.hotkeys)
                    if (action != "HKeyRefreshUi" && key == "r") {
                        r_taken = true;
                        break;
                    }
                if (!r_taken) ref->second = "r";
                else s.hotkeys["HKeyKaraoke"] = ""; // no free default: left unbound (rebind it under Settings -> REFERENCE)
            }
        }
        // Migration: "r" restarts the track and Refresh UI moved to CTRL+R. A config from before (Refresh UI on "r", no Restart Track key
        // yet) is moved over -- unless CTRL+R is taken; Restart Track then stays unbound (rebind it under Settings -> REFERENCE).
        if (s.hotkeys.find("HKeyRestartTrack") == s.hotkeys.end()) {
            auto ref = s.hotkeys.find("HKeyRefreshUi");
            if (ref != s.hotkeys.end() && ref->second == "r") {
                bool taken = false;
                for (const auto& [action, key] : s.hotkeys)
                    if (action != "HKeyRefreshUi" && key == "CTRL+R") taken = true;
                if (!taken) ref->second = "CTRL+R";
            }
        }
        // Migration: the scope window moved from SHIFT+w ("W") to SHIFT+9 (")"), next to the spectrogram window on SHIFT+8.
        {
            auto sw = s.hotkeys.find("HKeyScopeWindow");
            if (sw != s.hotkeys.end() && sw->second == "W") {
                bool taken = false;
                for (const auto& [action, key] : s.hotkeys)
                    if (action != "HKeyScopeWindow" && key == ")") taken = true;
                if (!taken) sw->second = ")";
            }
        }
        // Migration: the Chladni full screen / window moved from ALT+G / ALT+W to CTRL+G / CTRL+W (an Option key that types a character on a Mac
        // needed a terminal setting). ALT+G / ALT+W keep working beside them; a key of the user's own is left alone.
        for (const auto& [name, from, to] :
             {std::tuple<const char*, const char*, const char*>{"HKeyChladniFull", "ALT+G", "CTRL+G"}, {"HKeyChladniWindow", "ALT+W", "CTRL+W"}}) {
            auto it = s.hotkeys.find(name);
            if (it == s.hotkeys.end() || it->second != from) continue;
            bool taken = false;
            for (const auto& [action, key] : s.hotkeys)
                if (action != name && key == to) taken = true;
            if (!taken) it->second = to;
        }
        // Migration: SHIFT+b opens the spectrum bars overlay (the meta editor keeps it for the tag fetch, the audio book for the bookmark);
        // the audio book bookmark got a command of its own (it was HKeyFetchTags); the user's own binding is kept.
        {
            auto ft = s.hotkeys.find("HKeyFetchTags"); // (it was the audio book's bookmark key too: that command has a key of its own now)
            if (ft != s.hotkeys.end() && s.hotkeys.find("HKeyBookmark") == s.hotkeys.end()) s.hotkeys["HKeyBookmark"] = ft->second;
            auto bm = s.hotkeys.find("HKeyBarsMenu");
            if (bm != s.hotkeys.end() && bm->second == "Y") bm->second = "B";
        }
        // Migration: "v" opens the full screen video; the loudness normalization is switched in the SHIFT+v overlay (or Settings). A config that
        // still has the old default keeps no second command on that key: normalization is left unbound, the video gets the key.
        {
            auto vf = s.hotkeys.find("HKeyVideoFull");
            auto nm = s.hotkeys.find("HKeyToggleNormalize");
            if (nm != s.hotkeys.end() && nm->second == "v" && (vf == s.hotkeys.end() || vf->second == ">" || vf->second == "v")) {
                nm->second = "";
                s.hotkeys["HKeyVideoFull"] = "v";
            }
        }
        // HKeyVideoWindow belonged to the video window, which is gone: the line is dropped whatever its key (and not written back).
        // It kept its key from the defaults of new commands: the visuals overlay (":") was left unbound by it. That one comes back.
        {
            auto vw = s.hotkeys.find("HKeyVideoWindow");
            if (vw != s.hotkeys.end()) {
                const std::string freed = vw->second;
                s.hotkeys.erase(vw);
                auto vm = s.hotkeys.find("HKeyVisualsMenu");
                if (vm != s.hotkeys.end() && vm->second.empty() && freed == ":") {
                    bool taken = false;
                    for (const auto& [action, key] : s.hotkeys)
                        if (key == ":") taken = true;
                    if (!taken) vm->second = ":";
                }
            }
        }
        std::vector<std::string> added_now; // commands that came with a newer version
        for (const auto& [action, key] : defaults) {
            // Only fill actions that are entirely absent from the config.
            // A key explicitly set to "" (user unbound it on purpose) is
            // left alone rather than silently re-bound.
            if (s.hotkeys.try_emplace(action, key).second) added_now.push_back(action);
        }
        // The wizard's "W" is the one default that can land on an occupied
        // key: the migration above leaves an old HKeyScopeWindow on "W" when
        // ")" is already taken. Two actions on one key would make
        // resolve_hotkey_action() pick between them at random, so the wizard
        // gives way and is left unbound (rebind it under Settings ->
        // REFERENCE). Only a config written before the wizard existed can
        // reach this.
        // The same goes for the keys that became rebindable later (their old fixed key may have been given to another
        // action in the meantime, which could never fire: the fixed key was caught first).
        // Any command that is new to this config gets the same treatment: the user's own binding on that key wins.
        std::vector<std::string> check = {"HKeyWizard",     "HKeyRescan",         "HKeyFetchTags",       "HKeyBookmark", "HKeyLyricsTiming",
                                          "HKeyReadLyrics", "HKeyQueueUndoClear", "HKeyQueueToPlaylist", "HKeyBulkAdd",  "HKeyAddToPlaylist"};
        check.insert(check.end(), added_now.begin(), added_now.end());
        for (const std::string& name : check) {
            auto wiz = s.hotkeys.find(name);
            if (wiz != s.hotkeys.end() && !wiz->second.empty()) {
                for (const auto& [action, key] : s.hotkeys) {
                    if (action == name || key != wiz->second) continue;
                    if (shares_shift_b(action, name)) continue; // one key, three places (the audio book, the meta editor, everywhere else)
                    // two commands that are both new keep their defaults (a fresh config); only the user's own key wins
                    if (std::find(added_now.begin(), added_now.end(), action) != added_now.end() &&
                        std::find(added_now.begin(), added_now.end(), name) != added_now.end())
                        continue;
                    if (std::find(added_now.begin(), added_now.end(), name) != added_now.end())
                        s.hotkeys_left_unbound.push_back(name + " (its key \"" + wiz->second + "\" is " + action + "'s)");
                    wiz->second = "";
                    break;
                }
            }
        }
    }
}

// =====================================================================
// Config file path
// =====================================================================

fs::path config_path() {
    const char* home = std::getenv("HOME");
    // HOME is stored as UTF-8 by win_bootstrap_env() (it comes out of
    // GetEnvironmentVariableW, which is UTF-16). fs::path(std::string)
    // would re-read those bytes as ANSI, so a user profile with a
    // non-ASCII name produced a garbled base directory.
    fs::path base = home ? path_from_utf8(home) : fs::path(".");
    return mousiki::app_dirs::config() / "config.txt";
}

// Legacy path for migration
static fs::path legacy_settings_path() {
    const char* home = std::getenv("HOME");
    // HOME is stored as UTF-8 by win_bootstrap_env() (it comes out of
    // GetEnvironmentVariableW, which is UTF-16). fs::path(std::string)
    // would re-read those bytes as ANSI, so a user profile with a
    // non-ASCII name produced a garbled base directory.
    fs::path base = home ? path_from_utf8(home) : fs::path(".");
    return mousiki::app_dirs::config() / "settings.txt";
}

// =====================================================================
// Parsing helpers
// =====================================================================


// Strip surrounding quotes: "value" -> value
static std::string unquote(const std::string& s) {
    std::string t = trim_ws(s);
    if (!t.empty() && t.back() == ';') {
        t.pop_back();
        t = trim_ws(t);
    }
    if (t.size() >= 2 && t.front() == '"' && t.back() == '"') { return t.substr(1, t.size() - 2); }
    return t;
}

static const char* viz_default_name(int v) {
    return v == 0 ? "sphere" : v == 1 ? "osci" : v == 2 ? "spectro" : v == 3 ? "lyrics" : v == 5 ? "video" : v == 6 ? "milkdrop" : v == 7 ? "chladni" : "last";
}

static bool parse_bool(const std::string& v) {
    std::string s = trim_ws(v);
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s == "yes" || s == "true" || s == "1";
}

int mode_index(const std::string& name) {
    std::string n = trim_ws(name);
    for (auto& c : n) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (n == "audio book" || n == "audio-book" || n == "book") n = "audiobook";
    if (n == "music" || n == "music player") n = "player";
    for (int i = 0; i < 3; ++i)
        if (n == kModeNames[i]) return i;
    return -1;
}

std::string mode_order_text(const int order[3]) {
    std::string t;
    for (int i = 0; i < 3; ++i) t += std::string(i ? "," : "") + kModeNames[std::clamp(order[i], 0, 2)];
    return t;
}

// "player,radio,audiobook" in any order. Names that are missing are appended in their standard place; repeats and
// unknown names are ignored, so the result is always a permutation of 0..2.
static void parse_mode_order(const std::string& value, int order[3]) {
    int out[3], n = 0;
    bool seen[3] = {false, false, false};
    std::string cur;
    const std::string v = unquote(value) + ",";
    for (char c : v) {
        if (c != ',') {
            cur += c;
            continue;
        }
        const int m = mode_index(cur);
        cur.clear();
        if (m >= 0 && !seen[m] && n < 3) {
            seen[m] = true;
            out[n++] = m;
        }
    }
    for (int m = 0; m < 3; ++m)
        if (!seen[m]) out[n++] = m;
    for (int i = 0; i < 3; ++i) order[i] = out[i];
}

void Settings::mode_normalize() {
    bool seen[3] = {false, false, false};
    bool ok = true;
    for (int i = 0; i < 3; ++i) {
        if (mode_order[i] < 0 || mode_order[i] > 2 || seen[mode_order[i]]) ok = false;
        else seen[mode_order[i]] = true;
    }
    if (!ok) {
        mode_order[0] = 0;
        mode_order[1] = 1;
        mode_order[2] = 2;
    }
    if (!use_mode[0] && !use_mode[1] && !use_mode[2]) use_mode[0] = true; // one mode is always on
    int sm = mode_index(start_mode);
    if (sm < 0) sm = 0;
    if (!use_mode[sm])
        for (int i = 0; i < 3; ++i)
            if (use_mode[mode_order[i]]) {
                sm = mode_order[i];
                break;
            }
    start_mode = kModeNames[sm];
}

bool same_folder_path(const std::string& a, const std::string& b) {
    if (a.empty() || b.empty()) return false;
    auto norm = [](const std::string& s) {
        std::string n = path_utf8(path_from_utf8(s).lexically_normal());
        for (char& c : n) {
            if (c == '\\') c = '/';
#ifdef _WIN32
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
#endif
        }
        while (n.size() > 1 && n.back() == '/') n.pop_back();
        return n;
    };
    return norm(a) == norm(b);
}

bool book_path_conflicts(const std::vector<std::string>& music_paths, const std::string& book) {
    for (const std::string& m : music_paths)
        if (same_folder_path(m, book)) return true;
    return false;
}

std::string read_audiobook_path() {
    std::ifstream in(config_path());
    std::string line;
    std::string path;
    while (std::getline(in, line)) {
        const size_t eq = line.find('=');
        if (eq == std::string::npos || line.empty() || line[0] == '#') continue;
        if (trim_ws(line.substr(0, eq)) != "AudioBookPath") continue;
        path = trim_ws(unquote(line.substr(eq + 1)));
        if (!path.empty() && path[0] == '~') {
            const char* home = std::getenv("HOME");
            if (home) path = std::string(home) + path.substr(1);
        }
    }
    return path;
}

ModeConfig read_mode_config() {
    ModeConfig mc;
    mc.key_next = static_cast<unsigned char>(default_size_mode_key(true)[0]);
    mc.key_prev = static_cast<unsigned char>(default_size_mode_key(false)[0]);
    std::ifstream in(config_path());
    std::string line;
    while (std::getline(in, line)) {
        const size_t eq = line.find('=');
        if (eq == std::string::npos || line[0] == '#') continue;
        const std::string key = trim_ws(line.substr(0, eq)), val = line.substr(eq + 1);
        if (key == "UseModePlayer") mc.use[0] = parse_bool(val);
        else if (key == "UseModeRadio") mc.use[1] = parse_bool(val);
        else if (key == "UseModeAudiobook") mc.use[2] = parse_bool(val);
        else if (key == "ModeOrder") parse_mode_order(val, mc.order);
        else if (key == "HKeyModeNext" || key == "HKeyModePrev") { // one typed character (empty: no key)
            const std::string v = trim_ws(unquote(val));
            if (v.size() <= 1) (key == "HKeyModeNext" ? mc.key_next : mc.key_prev) = v.empty() ? 0 : static_cast<unsigned char>(v[0]);
        }
    }
    if (!mc.use[0] && !mc.use[1] && !mc.use[2]) mc.use[0] = true;
    return mc;
}

int next_mode_in(const ModeConfig& mc, int cur, int dir) {
    int pos = 0;
    for (int i = 0; i < 3; ++i)
        if (mc.order[i] == cur) pos = i;
    for (int k = 1; k <= 3; ++k) {
        const int c = mc.order[((pos + (dir >= 0 ? k : -k)) % 3 + 3) % 3];
        if (c != cur && mc.use[c]) return c;
    }
    return cur;
}

// Parse font_en block: font_en={ A={A,a}, B={B,b}, ... };
static void parse_font_block(std::ifstream& in, Settings& s) {
    std::string line;
    while (std::getline(in, line)) {
        std::string t = trim_ws(line);
        if (t.empty() || t[0] == '#') continue;
        if (t.find("};") != std::string::npos || t == "}") break;
        // Expected: A={A,a},  or  A={𝓐,𝓪},
        size_t eq = t.find('=');
        if (eq == std::string::npos) continue;
        std::string letter_str = trim_ws(t.substr(0, eq));
        if (letter_str.empty()) continue;
        char letter = static_cast<char>(std::toupper(static_cast<unsigned char>(letter_str[0])));
        // Parse {upper,lower}
        size_t ob = t.find('{', eq);
        size_t cb = t.find('}', ob != std::string::npos ? ob : 0);
        if (ob == std::string::npos || cb == std::string::npos) continue;
        std::string inner = t.substr(ob + 1, cb - ob - 1);
        size_t comma = inner.find(',');
        if (comma == std::string::npos) continue;
        std::string upper_glyph = trim_ws(inner.substr(0, comma));
        std::string lower_glyph = trim_ws(inner.substr(comma + 1));
        if (!upper_glyph.empty() && !lower_glyph.empty()) { s.font_map[letter] = {upper_glyph, lower_glyph}; }
    }
}

// The ABOUT APP text is hard coded (about_text.h). Older config files still carry it as a
// ClassTextAboutApp={...}; block, which is skipped here and no longer written back.
static void skip_about_app_block(std::ifstream& in) {
    std::string line;
    while (std::getline(in, line)) {
        std::string t = trim_ws(line);
        if (t == "};" || t == "}") break;
    }
}

// =====================================================================
// Load settings from config.txt
// =====================================================================

// ---- the table of the simple settings (a flag, or a number with a range) ----------------------------------------------------------------
// One entry per setting: the key of config.txt, the member it is kept in, the range of a number, and the comment line(s) that follow the
// value in the file. It drives reading (apply_simple_setting, called with every key before the long chain below) and writing
// (write_simple_setting, called where the line stands in write_settings, so the order of the file stays as it is). A new flag or number
// needs one entry here and one write_simple_setting() call. Settings with their own spelling, aliases of older versions or a rule
// (the colours, the looks, the lists) are read and written by hand as before. (tests: settings_every_simple_key_round_trips_with_a_changed_value)
namespace {
static std::string lower_copy(std::string v) {
    for (char& c : v) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return v;
}
const char* const kBottomRowNames[] = {"off", "info", "status"};

struct SimpleSetting {
    const char* key;
    const char* legacy; // the key of older versions (also read), or nullptr
    bool& (*flag)(Settings&); // a flag, or nullptr
    int& (*num)(Settings&); // a number, or nullptr
    std::string& (*str)(Settings&); // a text or a colour, or nullptr
    int lo, hi; // the range of a number
    bool colour; // a text that is a colour: an empty value is ignored, the rest is normalised
    int step; // a number that is rounded to steps of this size (percent values), 0 = the number as it is
    bool digit_first; // (with step) a value that does not start with a digit is ignored
    bool quoted; // a text written between quotes (the box characters)
    const char* after; // written after the value: the rest of the line and the comment lines ("" = just the line end)
    const char* legacy2 = nullptr; // a second key of older versions (also read), or nullptr
    int words = 0; // a flag: 0 = true only for yes / true / 1; 1 = true for true / 1 / on / yes (any case, quotes allowed);
        // 2 = true for anything but false / 0 / off / no (a flag whose default is true stays true on a typo)
    bool no_cli = false; // not offered to the command line's "set" (the flags that were never offered there)
    const char* const* names = nullptr; // a number written as a word: the words of 0..hi (the flag spellings of older versions are still read)
};
#define SIMPLE_FLAG(key, legacy, member, after) \
    { \
        key, legacy, [](Settings& s) -> bool& { return s.member; }, nullptr, nullptr, 0, 0, false, 0, false, false, after \
    }
// a flag read with the words of `words` (see SimpleSetting::words); written as true / false like every flag
#define SIMPLE_FLAG_WORDS(key, member, words, after) \
    { \
        key, nullptr, [](Settings& s) -> bool& { return s.member; }, nullptr, nullptr, 0, 0, false, 0, false, false, after, nullptr, words, true \
    }
#define SIMPLE_FLAG2(key, legacy, legacy2, member, after) \
    { \
        key, legacy, [](Settings& s) -> bool& { return s.member; }, nullptr, nullptr, 0, 0, false, 0, false, false, after, legacy2 \
    }
#define SIMPLE_NUM(key, legacy, member, lo, hi, after) \
    { \
        key, legacy, nullptr, [](Settings& s) -> int& { return s.member; }, nullptr, lo, hi, false, 0, false, false, after \
    }
// a number written as one of the words of `words` (words[0] = 0, words[1] = 1 ...); lo is 0
#define SIMPLE_CHOICE(key, member, words, hi, after) \
    { \
        key, nullptr, nullptr, [](Settings& s) -> int& { return s.member; }, nullptr, 0, hi, false, 0, false, false, after, nullptr, 0, false, words \
    }
#define SIMPLE_COLOUR(key, legacy, member) \
    { \
        key, legacy, nullptr, nullptr, [](Settings& s) -> std::string& { return s.member; }, 0, 0, true, 0, false, false, "\n" \
    }
#define SIMPLE_TEXT(key, legacy, member, after) \
    { \
        key, legacy, nullptr, nullptr, [](Settings& s) -> std::string& { return s.member; }, 0, 0, false, 0, false, false, after \
    }
#define SIMPLE_QUOTED(key, legacy, member, after) \
    { \
        key, legacy, nullptr, nullptr, [](Settings& s) -> std::string& { return s.member; }, 0, 0, false, 0, false, true, after \
    }
#define SIMPLE_VIVID(key, member, after) \
    { \
        key, nullptr, nullptr, [](Settings& s) -> int& { return s.member; }, nullptr, -1, 150, false, 0, false, false, after \
    } // -1 = "as disk"
#define SIMPLE_PERCENT_MAX(key, legacy, member, digit_first, hi, after) \
    { \
        key, legacy, nullptr, [](Settings& s) -> int& { return s.member; }, nullptr, 0, hi, false, 5, digit_first, false, after \
    }
#define SIMPLE_PERCENT(key, legacy, member, digit_first, after) \
    { \
        key, legacy, nullptr, [](Settings& s) -> int& { return s.member; }, nullptr, 0, 100, false, 5, digit_first, false, after \
    }
const SimpleSetting kSimpleSettings[] = {
    SIMPLE_FLAG("BulkAddSave", nullptr, bulk_save,
                "\n## true = BULK ADD: the tracks you add are saved in the download folder when they play (as every streamed track is) , false = play only: a "
                "track that was not in the download folder before is deleted again after it has played (CTRL+s in the BULK ADD panel changes it)\n"),
    SIMPLE_FLAG("BulkAddVideo", nullptr, bulk_video,
                "\n## true = BULK ADD: the video of each added track is downloaded too, when the track plays (needs Video mode; with BulkAddSave=false it is "
                "deleted with the track; CTRL+o in the BULK ADD panel changes it)\n"),
    SIMPLE_FLAG(
        "VolumeGradient", nullptr, volume_gradient,
        "\n## true = the filled part of the VOLUME BAR is coloured with the VIZ gradient from left to right (like the oscilloscope), false = one colour\n"),
    SIMPLE_FLAG("UseModePlayer", nullptr, use_mode[0], "\n"), SIMPLE_FLAG("UseModeRadio", nullptr, use_mode[1], "\n"),
    SIMPLE_FLAG("UseModeAudiobook", nullptr, use_mode[2], "\n"), SIMPLE_FLAG("VideoLayoutScales", nullptr, vl_scales, "\n"),
    SIMPLE_FLAG("UseLyrics", nullptr, use_lyrics, "\n"),
    SIMPLE_FLAG("MultiViz", nullptr, multiviz,
                "\n## true , false (default false) -- Multi-Viz: on a wide screen the Viz/Lyrics field is split into up to three panes side by side (about 40 "
                "columns each; on a narrower screen the panes that do not fit are left out)\n"),
    SIMPLE_NUM("MultiVizMain", nullptr, mv_main, 0, 6,
               "\n## 0 the field as Lyrics/Viz Default shows it (default) , 1 sphere , 2 oscilloscope , 3 spectrogram , 4 video , 5 MilkDrop , 6 Chladni "
               "figures -- what the first pane of Multi-Viz shows\n"),
    SIMPLE_NUM("MultiViz2", nullptr, mv_2, 0, 6,
               "\n## 0 off , 1 sphere , 2 oscilloscope , 3 spectrogram (default) , 4 video , 5 MilkDrop , 6 Chladni figures -- what the second pane of "
               "Multi-Viz shows (a visual another pane shows already is not shown twice)\n"),
    SIMPLE_NUM("TopPaneRatio", nullptr, top_pane_ratio, 0, 4,
               "\n## 0 keep the top pane row size (as tall as the disk) , 1 = 1:2 , 2 = 1:1 (default) , 3 = 3:2 , 4 = 2:1 -- Wide Screen Options: the rows of "
               "the main screen shared between the top pane (disk | meta data | field) and the list / queue below it (top : bottom). Never smaller than the "
               "disk; a small window (like the default 120x34) stays as it is, the ratio only takes effect on a taller terminal\n"),
    SIMPLE_NUM("MultiVizRatio", nullptr, mv_ratio, 0, 4,
               "\n## 0 off (default: Top Pane Ratio is used) , 1 = 1:2 , 2 = 1:1 , 3 = 3:2 , 4 = 2:1 -- Wide Screen Options: Multi-Viz Ratio Override, the top "
               "pane : list ratio used instead of Top Pane Ratio while two or more Multi-Viz panes fit the screen\n"),
    SIMPLE_FLAG("TopPaneWideSpectrum", nullptr, wide_spectrum,
                "\n## true , false (default false) -- Wide Screen Options: the meta data column with its spectrum bar grows to the same width as the viz field "
                "(1:1) on a wide screen; off: at most 42 columns\n"),
    SIMPLE_NUM("MultiViz3", nullptr, mv_3, 0, 6,
               "\n## 0 off (default) , 1 sphere , 2 oscilloscope , 3 spectrogram , 4 video , 5 MilkDrop , 6 Chladni figures -- what the third pane of "
               "Multi-Viz shows\n"),
    SIMPLE_FLAG("BookForceNote", nullptr, book_force_note,
                "\n## audio book: true = while a note is shown in the Viz/Notes field, only the note is drawn there (no MilkDrop or other picture), false = "
                "the picture stays behind it\n"),
    SIMPLE_FLAG("UseOscilloscope", nullptr, use_osci, "\n"), SIMPLE_FLAG("UseSpectrogram", nullptr, use_spectro, "\n"),
    SIMPLE_FLAG("UseChladni", nullptr, use_chladni, "\n"), SIMPLE_FLAG("UseSphere", nullptr, use_sphere, "\n"),
    SIMPLE_FLAG("UseMilkDrop", nullptr, use_milkdrop,
                "\n## true , false (default true) -- the MilkDrop visuals in the \".\" cycle (when projectM and presets are installed: see the manual)\n"),
    SIMPLE_FLAG("MilkDropView", nullptr, milkdrop_view, "\n"),
    SIMPLE_TEXT(
        "MilkDropPresets", nullptr, milkdrop_presets,
        "\n## the folder of the MilkDrop presets (.milk); empty = the usual places (~/.local/share/projectM/presets, /usr/local/share/projectM/presets, "
        "/usr/share/projectM/presets; Windows: milkdrop\\presets next to mousiki.exe, %LOCALAPPDATA%\\projectM\\presets)\n"),
    SIMPLE_NUM("MilkDropFrameRate", nullptr, milkdrop_fps, 10, 60,
               "\n## 15 , 20 , 25 , 30 , 45 , 60 (default 30) -- MilkDrop pictures a second (each one is drawn by the graphics card, or the processor when "
               "there is none)\n"),
    SIMPLE_NUM("MilkDropResolution", nullptr, milkdrop_res, 160, 1920,
               "\n## 320 , 480 , 640 , 960 , 1280 (default 480) -- the MilkDrop pictures are drawn at most this many pixels across (then scaled to the place); "
               "more is sharper and costs more\n"),
    SIMPLE_NUM("MilkDropWindowResolution", nullptr, milkdrop_win_res, 320, 1920,
               "\n## 640 , 960 , 1280 , 1920 (default 1280) -- the pixels across of the pictures the extra MilkDrop window shows (16:9; the engine draws them "
               "at this size, the window scales them to its own)\n"),
    SIMPLE_NUM("MilkDropPresetDuration", nullptr, milkdrop_preset_secs, 0, 600,
               "\n## 0 - 600 (default 25) -- seconds until the next MilkDrop preset (0 = it stays until you change it)\n"),
    SIMPLE_FLAG("MilkDropShuffle", nullptr, milkdrop_shuffle,
                "\n## true , false (default true) -- the next preset at random (false: in the order of the files)\n"),
    SIMPLE_FLAG("MilkDropAuto", nullptr, milkdrop_auto,
                "\n## true , false (default false) -- Auto MilkDrop: the field shows the MilkDrop visuals for every track (a track's MilkDrop settings can say "
                "no); it switches Auto Video off meanwhile and back on after\n"),
    SIMPLE_FLAG("MilkDropAutoVideoWas", nullptr, milkdrop_auto_video_was,
                "\n## (set by Mousiki) Auto Video was on when Auto MilkDrop switched it off: it comes back on with Auto MilkDrop off\n"),
    SIMPLE_FLAG("MilkDropShuffleFavourites", nullptr, milkdrop_fav_shuffle,
                "\n## true , false (default false) -- only the favourite presets are played (milkdrop_favourites.txt; the preset overlay's [a]); without "
                "favourites all of them\n"),
    SIMPLE_NUM("MilkDropHardCutSensitivity", nullptr, milkdrop_cut_sens, 5, 60,
               "\n## 5 - 60 (default 20 = 2.0) -- how big a jump in volume must be to change the preset at once (Hard Cuts); less = more cuts\n"),
    SIMPLE_NUM("MilkDropHardCutInterval", nullptr, milkdrop_hcd, 3, 120,
               "\n## 3 - 120 seconds (default 20) -- the shortest time between two hard cuts (Hard Cuts)\n"),
    SIMPLE_FLAG("MilkDropAspectCorrection", nullptr, milkdrop_aspect,
                "\n## true , false (default true) -- the picture is no wider than 16:9, a wider place gets bars at the sides so a preset is not cut off at the "
                "top and bottom (false: it fills the whole place)\n"),
    SIMPLE_NUM("MilkDropMeshDetail", nullptr, milkdrop_mesh, 0, 3,
               "\n## 0 low (16 x 12) , 1 normal (32 x 24, default) , 2 high (64 x 48) , 3 very high (96 x 72) -- the warp mesh of the presets: finer = more "
               "detail, more work for the graphics card\n"),
    SIMPLE_TEXT("MilkDropShuffleFolder", nullptr, milkdrop_shuffle_folder,
                "\n## empty (default: the Favourites) , Recommended , or the name of a folder made in the preset overlay -- the preset folder that the shuffle "
                "(Shuffle Favourites, then named after it) plays from\n"),
    SIMPLE_NUM("MilkDropBrightness", nullptr, milkdrop_bright, 0, 100,
               "\n## 0 - 100 % (default 50) -- the brightness of the MilkDrop pictures; 50 = as they are, lower darker, higher brighter\n"),
    SIMPLE_NUM("MilkDropSaturation", nullptr, milkdrop_sat, 0, 100,
               "\n## 0 - 100 % (default 100) -- the colours of the MilkDrop pictures; 100 = as they are, 0 = greyscale\n"),
    SIMPLE_NUM("MilkDropContrast", nullptr, milkdrop_contrast, 0, 100,
               "\n## 0 - 100 % (default 0) -- more contrast for the MilkDrop pictures; 0 = as they are\n"),
    SIMPLE_NUM("MilkDropDurationVariance", nullptr, milkdrop_var, 0, 30,
               "\n## 0 - 30 seconds (default 0) -- how far the time of a preset (Preset Duration) may stray at random; 0 = every preset stays the same time\n"),
    SIMPLE_FLAG("MilkDropCleanStart", nullptr, milkdrop_clean,
                "\n## true , false (default false) -- a preset starts from a blank picture, not from what the one before left\n"),
    SIMPLE_FLAG("MilkDropLockPreset", nullptr, milkdrop_lock,
                "\n## true , false (default false) -- the preset stays: the presets do not change by themselves (Lock Preset); kept for the next start\n"),
    SIMPLE_FLAG("VideoEffectOn", nullptr, video_fx_on,
                "\n## true , false (default true) -- the effect (VideoFx) is put on the video; false: none, the choice stays (the Effect Toggle of the video "
                "menus; a track can have its own effect: individual video settings)\n"),
    SIMPLE_FLAG("MilkDropEffectOn", nullptr, milkdrop_fx_on,
                "\n## true , false (default true) -- the effect (MilkDropEffect) is put on the visuals; false: none, the choice stays\n"),
    SIMPLE_TEXT("MilkDropGpu", nullptr, milkdrop_gpu,
                "\n## the graphics card that draws the MilkDrop visuals (Linux): a render node such as renderD129, as listed under Settings -> ANIMA/VIZ -> "
                "MILKDROP -> MilkDrop GPU; empty = automatic (what the system gives)\n"),
    SIMPLE_TEXT("MilkDropDefaultPreset", nullptr, milkdrop_default_preset,
                "\n## the preset the visuals start with (a .milk file; Settings -> ANIMA/VIZ -> MILKDROP -> Default Preset); empty = one from the list\n"),
    SIMPLE_FLAG("MilkDropHardCuts", nullptr, milkdrop_hard_cuts, "\n## true , false (default true) -- a strong beat may change the preset at once\n"),
    SIMPLE_NUM("MilkDropTransition", nullptr, milkdrop_transition, 0, 10,
               "\n## 0 - 10 (default 3) -- seconds of the blend from one preset into the next (0 = a cut)\n"),
    SIMPLE_FLAG("MilkDropShowName", nullptr, milkdrop_show_name,
                "\n## true , false (default true) -- the preset's name in a small box for 3 seconds after it changed\n"),
    SIMPLE_FLAG("MenuIndexClassic", nullptr, menu_index_classic,
                "\n## the \"<\" menus overlay: false = the tree (organigram), true = the classic view with every category as a box (SHIFT+t switches, the last "
                "view is kept)\n"),
    SIMPLE_FLAG("SleepFade", nullptr, sleep_fade, "\n## sleep timer: fade the volume out over the last 10 % of the time (30 s .. 10 min), then pause\n"),
    SIMPLE_FLAG("WizardSeen", nullptr, wizard_seen,
                "\n## the help wizard (SHIFT+w) opened itself once already; false makes it greet you again on the next start\n"),
    SIMPLE_FLAG("AutoSave", nullptr, autosave_enabled, "\n## resume exact song/position/queue/repeat/shuffle next launch\n"),
    SIMPLE_FLAG("AutoSaveIndicator", nullptr, autosave_indicator, "\n"),
    SIMPLE_FLAG("ElimentDummyButtons", "Element_dummy_buttons", element_dummy_buttons, "\n"),
    SIMPLE_FLAG("VizLyricsField", "Eliment_vizfield", element_vizfield, "\n"), SIMPLE_FLAG("VideoMode", "video_mode", video_mode, "\n"),
    SIMPLE_FLAG("VideoView", "video_view", video_view, "\n"), SIMPLE_FLAG("VideoAuto", "video_auto", video_auto, "\n"),
    SIMPLE_FLAG("BigVideoMilkdropNoVideo", nullptr, vfull_md_novideo,
                "\n## true , false (default false) -- the big video overlay shows the MilkDrop visuals for a track that has no video, whatever the Viz/Lyrics "
                "field shows (a track with its own MilkDrop setting \"never\" keeps the video view; the overlay's m key still switches)\n"),
    SIMPLE_FLAG("MetaDataOnly", "meta_only", meta_only, "\n"), SIMPLE_NUM("VideoLayout", nullptr, video_layout, 0, 4, "\n"),
    SIMPLE_NUM("VideoFullMilkDropLayout", nullptr, milkdrop_layout, 0, 4, "\n"),
    SIMPLE_NUM("VideoDownHeight", "video_down_height", video_down_height, 144, 2160, "\n"),
    SIMPLE_NUM("VisualizerFluidity", "visualizer_fluidity", visualizer_fluidity, 1, 10, "\n## 1 to 10\n"),
    SIMPLE_NUM("VisualizerDegradationSpeed", "visualizer_degradation_speed", visualizer_degradation_speed, 1, 10, "\n## 1 to 10\n"),
    SIMPLE_NUM("HifiFluidity", "hifi_fluidity", hifi_fluidity, 1, 10,
               "\n## 1 to 10 -- the Hi-Fi style keeps its own bar values (VisualizerFluidity ... are the Classic ones)\n"),
    SIMPLE_NUM("HifiDegradationSpeed", "hifi_degradation", hifi_degradation, 1, 10, "\n## 1 to 10\n"),
    SIMPLE_NUM("HifiViscosity", "hifi_viscosity", hifi_viscosity, 0, 10, "\n## 0 to 10\n"),
    SIMPLE_NUM("VisualizerViscosity", "visualizer_viscosity", visualizer_viscosity, 0, 10, "\n## 1 to 10\n"),
    SIMPLE_COLOUR("ColorDiskTop", "disk_color", disk_color), SIMPLE_COLOUR("ColorDiskBottom", "disk_color_end", disk_color_end),
    SIMPLE_COLOUR("ColorBorderTop", "border_color", border_color), SIMPLE_COLOUR("ColorBorderBottom", "border_color_bottom", border_color_bottom),
    SIMPLE_COLOUR("ColorHeader", "header_color", header_color), SIMPLE_COLOUR("ColorTabCurrent", "tab_current_color", tab_current_color),
    SIMPLE_COLOUR("ColorTabOther", "tab_other_color", tab_other_color), SIMPLE_COLOUR("ColorLegend", "legend_color", legend_color),
    SIMPLE_COLOUR("ColorChangeFg", "change_text_color", change_text_color), SIMPLE_COLOUR("ColorChangeBg", "change_bg_color", change_bg_color),
    SIMPLE_COLOUR("ColorLyricsActiveLineFg", "active_line_color", active_line_color),
    SIMPLE_COLOUR("ColorLyricsActiveLineBg", "active_line_bg_color", active_line_bg_color),
    SIMPLE_COLOUR("ColorLyricsActiveWordFg", "active_word_color", active_word_color),
    SIMPLE_COLOUR("ColorLyricsActiveWordBg", "active_word_bg_color", active_word_bg_color),
    SIMPLE_COLOUR("ColorLyricsInactiveFg", "inactive_line_color", inactive_line_color),
    SIMPLE_COLOUR("ColorLyricsInactiveBg", "inactive_line_bg_color", inactive_line_bg_color),
    SIMPLE_COLOUR("ColorProgressBarPending", "progress_remaining_color", progress_remaining_color),
    SIMPLE_COLOUR("ColorProgressBarPlayed", "progress_played_color", progress_played_color),
    SIMPLE_COLOUR("ColorMetadataKey", "meta_key_color", meta_key_color), SIMPLE_COLOUR("ColorMetadataVal", "meta_val_color", meta_val_color),
    SIMPLE_COLOUR("ColorSearchFg", "search_text_color", search_text_color),
    SIMPLE_COLOUR("ColorSearchInactiveFg", "search_inactive_text_color", search_inactive_text_color),
    SIMPLE_COLOUR("ColorSearchInactiveBg", "search_inactive_bg_color", search_inactive_bg_color),
    SIMPLE_COLOUR("ColorListInactiveFg", "list_color", list_color), SIMPLE_COLOUR("ColorListInactiveBg", "list_inactive_bg_color", list_inactive_bg_color),
    SIMPLE_COLOUR("ColorListPlayingFg", "list_playing_color", list_playing_color), SIMPLE_COLOUR("ColorListCursorFg", "list_cursor_color", list_cursor_color),
    SIMPLE_COLOUR("ColorListCursorBg", "list_cursor_bg_color", list_cursor_bg_color), SIMPLE_COLOUR("ColorQueueInactiveFg", "queue_color", queue_color),
    SIMPLE_COLOUR("ColorQueueInactiveBg", "queue_inactive_bg_color", queue_inactive_bg_color),
    SIMPLE_COLOUR("ColorQueuePlayingFg", "queue_playing_color", queue_playing_color),
    SIMPLE_COLOUR("ColorQueueCursorFg", "queue_cursor_color", queue_cursor_color),
    SIMPLE_COLOUR("ColorQueueCursorBg", "queue_cursor_bg_color", queue_cursor_bg_color), SIMPLE_COLOUR("ColorVizLeft", "visualizer_color", visualizer_color),
    SIMPLE_COLOUR("ColorVizRight", "visualizer_color_end", visualizer_color_end),
    SIMPLE_TEXT("AudioDevice", nullptr, audio_device,
                "\n## the sound output of all modes, as the system names it (Settings -> GENERAL -> AUDIO -> Choose Audio Device); empty = the system's "
                "default device\n"),
    SIMPLE_TEXT("RemoteAppPin", nullptr, remote_pin,
                "\n## 4 - 8 digits -- the PIN the app needs; made when the remote app is switched on (mousiki --remote-info shows it)\n"),
    SIMPLE_NUM("HifiGain", "hifi_gain", hifi_gain, -20, 20, "\n## -20 to 20 dB -- Hi-Fi: moves the levels up or down\n"),
    SIMPLE_NUM("HifiRange", "hifi_range", hifi_range, 40, 100,
               "\n## 40 to 100 dB -- Hi-Fi: the range from the bottom to the top of the bars (smaller = steeper)\n"),
    SIMPLE_PERCENT_MAX("CoverContrast", nullptr, cover_contrast, false, 200,
                       "\n## 0 .. 200 (percent, steps of 5) -- more contrast for the album cover (0 = the cover as it is)\n"),
    SIMPLE_PERCENT("CoverBrightness", nullptr, cover_brightness, false,
                   "\n## 0 .. 100 (percent, steps of 5) -- the cover behind the disk: how bright its dots are lifted (0 = the picture's own range; more = "
                   "brighter, like the plain disk)\n"),
    SIMPLE_PERCENT("CoverColors", nullptr, cover_colors, false,
                   "\n## 0 .. 100 (percent, steps of 5) -- the cover behind the disk: its own colours mixed into the disk's gradient (0 = gradient only, 100 = "
                   "the cover's own colours)\n"),
    SIMPLE_PERCENT_MAX("DiskVividness", nullptr, disk_vivid, false, 150,
                       "\n## 0 .. 150 (percent, steps of 5, default 0) -- the plain disk (no cover): how vivid its gradient colours are. 0 = the colours "
                       "unchanged; more makes the colours fuller and brighter, the way the neon edge effects of the video and MilkDrop look\n"),
    SIMPLE_PERCENT_MAX("WaveformVividness", nullptr, wave_vivid, false, 150,
                       "\n## 0 .. 150 (percent, steps of 5, default 0) -- the progress waveform: how vivid its played and remaining colours are (its own "
                       "value: the other vividness settings do not change it). 0 = the colours unchanged\n"),
    SIMPLE_VIVID("ScopeVividness", scope_vivid,
                 "\n## as disk (default: the value of DiskVividness) , or 0 .. 150 (percent) -- the braille oscilloscope: how vivid its gradient colours are "
                 "(0 = the colours unchanged)\n"),
    SIMPLE_VIVID("SpectrogramVividness", spectro_vivid,
                 "\n## as disk (default: the value of DiskVividness) , or 0 .. 150 (percent) -- the braille spectrogram: how vivid its gradient colours are (0 "
                 "= the colours unchanged)\n"),
    SIMPLE_VIVID("BarsVividness", bars_vivid,
                 "\n## as disk (default: the value of DiskVividness) , or 0 .. 150 (percent) -- the spectrum bars: how vivid its gradient colours are (0 = the "
                 "colours unchanged)\n"),
    SIMPLE_VIVID("VolumeBarVividness", volume_vivid,
                 "\n## as disk (default: the value of DiskVividness) , or 0 .. 150 (percent) -- the volume bar: how vivid its gradient colours are (0 = the "
                 "colours unchanged)\n"),
    SIMPLE_VIVID("CoverVividness", cover_vivid,
                 "\n## as disk (default: the value of DiskVividness) , or 0 .. 150 (percent) -- the disk and the cover behind it: how vivid the dots are. 0 = "
                 "the colours unchanged; more lifts the dots towards the full colours of the disk gradient and pushes the colours away from grey, the way the "
                 "neon edge effects of the video and MilkDrop look (the effect itself is not applied to the cover)\n"),
    SIMPLE_PERCENT("CoverGradientSaturation", nullptr, cover_grad_sat, false,
                   "\n## 0 .. 100 (percent, steps of 5) -- the cover looks: how vivid the disk's gradient is between its two colours (0 = the plain blend, "
                   "which fades to grey in the middle; 30 = default; 100 = as saturated as a straight line between the two colours)\n"),
    SIMPLE_PERCENT("VideoContrast", "video_contrast", video_contrast, false,
                   "\n## 0 .. 100 (percent, steps of 5) -- more contrast for the video's picture (0 = as it is)\n"),
    SIMPLE_PERCENT("VideoBrightness", "video_brightness", video_brightness, true,
                   "\n## 0 .. 100 (percent, steps of 5) -- the brightness of the video's picture (50 = as it is, lower = darker, higher = brighter; a track "
                   "can have its own: individual video settings)\n"),
    SIMPLE_PERCENT("VideoColors", "video_colors", video_colors, false,
                   "\n## 0 .. 100 (percent, steps of 5) -- the video's colours (0 = greyscale, 100 = as they are)\n"),
    SIMPLE_PERCENT("VideoGradientVividness", nullptr, video_grad_vivid, false,
                   "\n## 0 .. 100 (percent, steps of 5, default 0) -- the video looks that use the gradient colours (Gradient, Dither Gradient, Neon Edge "
                   "Gradient, the Game Boy gradient looks): how vivid those colours are. 0 = the colours unchanged; more makes them fuller and brighter "
                   "(pushed away from grey most around 50 %, brighter up to 100 %); a track can have its own: individual video settings\n"),
    SIMPLE_PERCENT("VideoGradientSaturation", nullptr, video_grad_sat, false,
                   "\n## 0 .. 100 (percent, steps of 5) -- the video looks that use the gradient colours (Gradient, Dither Gradient, Neon Edge Gradient, the "
                   "Game Boy gradient looks): how saturated those colours are (100 = the colours as they are, lower = paler, 0 = grey of the same brightness; "
                   "85 = default); a track can have its own: individual video settings\n"),
    SIMPLE_QUOTED("UpperLeftCorner", "upper_left_corner", box_upper_left, ";\n"),
    SIMPLE_QUOTED("UpperRightCorner", "upper_right_corner", box_upper_right, ";\n"),
    SIMPLE_QUOTED("BottomLeftCorner", "bottom_left_corner", box_lower_left, ";\n"),
    SIMPLE_QUOTED("LowerRightCorner", "lower_right_corner", box_lower_right, ";\n"), SIMPLE_QUOTED("Vertical", "vertical", box_vertical, ";\n"),
    SIMPLE_QUOTED("Horizontal", "horizontal", box_horizontal, ";\n"), SIMPLE_QUOTED("ListSeparator", "list_separator", list_separator, "\n"),
    SIMPLE_COLOUR("ColorLegendCommand", "legend_cmd_color", legend_cmd_color), SIMPLE_COLOUR("ColorInfo", "info_color", info_color),
    SIMPLE_FLAG("AutoPlay", nullptr, auto_play,
                "\n## true , false (default false) -- false: when the music player starts, the track it opens with (the restored session or the first track of "
                "the library) is loaded and stands paused; the play / pause key (p) starts it. true: it starts playing at once\n"),
    SIMPLE_FLAG(
        "YtDlpAndroidClient", nullptr, ytdlp_android,
        "\n## true , false (default true) -- Settings -> GENERAL -> YT-DLP: true = YouTube downloads ask for the \"android\" client "
        "(--extractor-args youtube:player_client=android;player_skip=webpage,configs,js): fast, and it needs no JavaScript runtime. YouTube changes what "
        "that client gets from time to time; false = yt-dlp chooses its clients itself\n"),
    SIMPLE_FLAG(
        "YtDlpForceIpv4", nullptr, ytdlp_ipv4,
        "\n## true , false (default true) -- true = yt-dlp is started with -4 (IPv4 only: some IPv6 routes are slow or blocked). false = it may use IPv6\n"),
    SIMPLE_FLAG(
        "YtDlpForceFormat", nullptr, ytdlp_format,
        "\n## true , false (default true) -- true = audio downloads ask for -f bestaudio/best. false = yt-dlp picks the format itself (then -x takes the "
        "audio out of it)\n"),
    SIMPLE_FLAG(
        "YtDlpRetry", nullptr, ytdlp_retry,
        "\n## true , false (default true) -- true = a download that failed is tried again, first with yt-dlp's own clients (no -4, no android client), then "
        "also without the forced format. false = one try only\n"),
    SIMPLE_NUM("YtDlpCookies", nullptr, ytdlp_cookies, 0, 6,
               "\n## 0 - 6 (default 0 = off; 1 firefox, 2 chrome, 3 chromium, 4 edge, 5 brave, 6 safari) -- yt-dlp reads the YouTube cookies of that browser "
               "(--cookies-from-browser). Helps when YouTube asks to sign in to prove you are no bot. Mousiki never reads the cookies itself; yt-dlp does\n"),
    SIMPLE_FLAG(
        "YtDlpNightly", nullptr, ytdlp_nightly,
        "\n## true , false (default false) -- true = Settings -> GENERAL -> YT-DLP -> Update yt-dlp installs the nightly build (yt-dlp --update-to nightly), "
        "which gets YouTube fixes days before the stable release. false = the stable release\n"),
    SIMPLE_FLAG("ReduceMotionUnfocused", nullptr, reduce_motion_unfocused,
                "\n## true , false (default false) -- true: when the terminal window has lost the keyboard focus (you are in another window) and nothing was "
                "touched for the ReduceMotionDelay, the screen is redrawn only about 10 times a second (4 when nothing moves) even while a track plays; "
                "MilkDrop is drawn at 10 pictures a second. A playing video and a turning sphere keep their full rate. It needs a terminal that reports the "
                "focus (most do: Windows Terminal, iTerm2, kitty, WezTerm, GNOME Terminal, Konsole, xterm; tmux needs 'set -g focus-events on'); in one that "
                "does not, the window counts as focused. The focus coming back brings the full rate at once. Low Resource Mode switches it on.\n"),
    SIMPLE_NUM("ReduceMotionDelay", nullptr, reduce_motion_delay, 1, 600,
               "\n## 1 - 600 seconds (default 3) -- how long nothing is touched (no key) before Reduce Motion When Paused / Reduce Motion When Unfocused calm "
               "the screen down.\n"),
    SIMPLE_FLAG("LowResourceMode", nullptr, low_resource,
                "\n## true , false (default false) -- true: Mousiki uses as little as it can: the Track Buffer is at most 8 MB (a window of about 24 s), the "
                "spectrogram keeps no history (about 11 MB less), the screen is redrawn at most 15 times a second (a video and MilkDrop keep their own rates) "
                "and Reduce Motion When Paused is on whatever it says. The settings themselves are not changed: switched off, they all count again\n"),
    SIMPLE_FLAG("PauseSphere", nullptr, pause_sphere,
                "\n## true , false (default false) -- true: the sphere stops turning while the track is paused; false: it goes on turning (at the full frame "
                "rate, also with ReduceMotionWhenPaused)\n"),
    SIMPLE_NUM("ThickBorders", nullptr, thick_borders, 0, 1,
               "\n## 0 , 1 (default 0) -- 0 = thin frame lines, 1 = thick frame lines with thick round corners and bold pane titles (the whole frame is drawn "
               "with the small font \"Mousiki Corners\", which Mousiki installs; the terminal font list needs it after the main font, else the lines are heavy "
               "but the round corners stay thin). An older value 2 counts as 1\n"),
    SIMPLE_FLAG("FocusHighlight", nullptr, focus_highlight,
                "\n## true , false (default false) -- the whole frame of the pane that has the keys is drawn in the focus colour (ColorFocus), not only "
                "its title and the focus mark\n"),
    SIMPLE_FLAG(
        "SharpCorners", "sharp_corners", sharp_corners,
        "\n## true , false -- the frames have sharp corners instead of round ones everywhere; the Settings screen (sharp by itself) gets round corners then\n"),
    SIMPLE_FLAG("ElimentDiskBorder", "eliment_disk_border", disk_border,
                "\n## true , false -- the \":  :\" column between the disk (or cover) and the meta data; false: it is left out and the disk sits in the middle "
                "of the space between the left border and the meta data\n"),
    SIMPLE_NUM(
        "TopPaneStyle", nullptr, top_pane_style, 0, 6,
        "\n## 0 , 1 , 2 , 3 , 4 , 5 , 6 (default 0) -- the frame of the upper pane (disk | meta data | lyrics / viz field): 0 = one box round all three; 1, 2, "
        "3 = three panes I, II, III that share their walls; 4 = two panes (the disk, and meta data + lyrics / viz field in one); 5 = gap (one box with four "
        "gaps in its lines); 6 = three panes T (one box, the walls joined to its lines with T pieces); see the preview in Settings\n"),
    SIMPLE_FLAG("TerminalDefaultFont", nullptr, terminal_default_font,
                "\n## true , false -- true = Mousiki leaves the terminal's own font alone; false = Mousiki's window uses the font of TerminalFont= (Settings "
                "-> GENERAL -> TEXT AND TRANSLITERATION -> Terminal Default Font)\n"),
    SIMPLE_FLAG("MarqueeScrolling", nullptr, marquee, "\n"), SIMPLE_FLAG("StereoPlayback", nullptr, stereo, "\n"),
    SIMPLE_FLAG("NormalizeVolume", nullptr, normalize, "\n"),
    SIMPLE_FLAG("FadeIn", nullptr, fade_in,
                "\n## true , false (default false) -- the music player fades each track in at its start (Settings -> GENERAL -> AUDIO FADE OPTIONS)\n"),
    SIMPLE_FLAG("FadeOut", nullptr, fade_out, "\n## true , false (default false) -- the music player fades each track out at its end\n"),
    SIMPLE_FLAG("Crossfade", nullptr, fade_cross,
                "\n## true , false (default false) -- the end of a track and the start of the next one overlap (the next track must be loaded in advance, as "
                "for gapless playback: it is, when this is on)\n"),
    SIMPLE_NUM("FadeLength", nullptr, fade_len_ms, 500, 20000,
               "\n## 500 - 20000 (default 4000) -- milliseconds a fade or crossfade lasts (a track that is too short gets a shorter fade)\n"),
    SIMPLE_NUM("FadeCurve", nullptr, fade_curve, 0, 3,
               "\n## 0 linear , 1 exponential , 2 logarithmic , 3 logistic = S-curve (default 0) -- how the volume moves during a fade\n"),
    SIMPLE_FLAG("TrimSilence", nullptr, fade_trim,
                "\n## true , false (default false) -- the silence at the start and the end of a track is not played (at most 15 s at each end; a long track, "
                "one the Track Buffer cannot hold whole (about 3 minutes or longer at the default 64 MB), is cut too: its end once the whole file has been "
                "read, a few seconds after it started)\n"),
    SIMPLE_NUM("TrimThreshold", nullptr, fade_trim_db, -90, -20,
               "\n## -90 - -20 (default -60) -- dBFS below which the start / end of a track counts as silence\n"),
    SIMPLE_FLAG("EqualizerEnabled", nullptr, eq_enabled, "\n"), SIMPLE_FLAG2("ElimentDisk", "Eliment_disk", "Element_disk", element_disk, "\n"),
    SIMPLE_FLAG2("ElimentQueue", "Eliment_queue", "Element_queue", element_queue, "\n"),
    SIMPLE_CHOICE("InfoBar", info_bar, kBottomRowNames, 2,
                  "\n## info , status , off (default info) -- the last row of the terminal. info: the info row (title, artist, year, genre, format and time of "
                  "the highlighted track for 2.5 s, what a track that has just started has for 5 s, the search box prefixes and the queue lock hint; its "
                  "colour is ColorInfo). status: the same, and every status message shows there for 5 s before the row goes back to the track. off: no "
                  "row, the library and queue panes use the last line\n"),
    SIMPLE_NUM("InfoLegend", nullptr, info_legend, 0, 2,
               "\n## 0 , 1 , 2 (default 1) -- the legend of the basic commands in the info row: 0 off, 1 on (temp.): for 5 s after the other texts, 2 on "
               "(perm.): whenever no other text is shown\n"),
    SIMPLE_FLAG2("ElimentWaveForm", "Eliment_waveform_progress_bar", "Element_waveform", element_waveform, "\n"),
    SIMPLE_FLAG2("ElimentLyrics", "Eliment_lyrics", "Element_lyrics", element_lyrics, "\n"),
    SIMPLE_FLAG2("Visualizer", "Eliment_visualizer", "Element_visualizer", element_visualizer, "\n"),
    // flags that were read by hand before (their own words; not offered to "set")
    SIMPLE_FLAG_WORDS("BlackBackground", black_background, 2,
                      "\n## true , false -- the terminal's background is black while Mousiki runs (given back on exit; player and radio)\n"),
    SIMPLE_FLAG_WORDS("ShareProfiles", share_profiles, 1,
                      "\n## true , false -- the radio uses this file's oscilloscope and spectrogram settings instead of its own (its own come back when this "
                      "is false; player and radio)\n"),
    SIMPLE_FLAG_WORDS("SpectroHistory", spectro_history, 2,
                      "\n## true , false (default true) -- true: while a track plays the spectrogram keeps analysing the sound even when none is on screen, so "
                      "its picture is complete when you open it (about 11 MB of RAM at the 30 s default, more with a longer time span or a hi-res track); "
                      "false: it analyses only while one is shown and gives the memory back after ten seconds without one (less RAM; a spectrogram opened "
                      "later starts empty and fills as the music goes on)\n"), // (true is the default: anything else keeps it)
    SIMPLE_FLAG_WORDS("BookmarkAsk", book_ask_bookmark, 2,
                      "\n## true , false -- audio book mode: changing the chapter, the mode or quitting asks first whether to set a bookmark at the exact time "
                      "(the audio is paused meanwhile)\n"),
    SIMPLE_FLAG_WORDS("BookCoverWave", book_cover_wave, 2,
                      "\n## true , false -- with BookCover on: true = the colour wave runs over the cover (a grey cover), false = the cover is shown in its "
                      "own colours (the standard picture always has the wave)\n"),
    SIMPLE_FLAG_WORDS(
        "LeaveOutDeletedFiles", leave_out_deleted, 2,
        "\n## true , false -- Messy Library?: Mousiki remembers the size and length of files that have data of their own (plays, styles) to find them again "
        "after they were renamed or moved; true forgets that memory of a file that has been missing for 60 days (its folder is there, the file is not: "
        "deleted, or moved out of the library). A drive or share that is not connected is never counted as deleted. false keeps it for ever\n"),
    SIMPLE_FLAG_WORDS("ShowModeText", show_mode_text, 2,
                      "\n## true , false -- for 2.5 seconds after the play mode changed (m, or the queue filled / emptied / was locked), the small mode box "
                      "grows and spells the mode out (\"Shuffle Library List\", \"Queue (locked) List\" ...); false keeps the letter only\n"),
    SIMPLE_FLAG_WORDS(
        "LatinNameLookup", latin_lookup, 1,
        "\n## true , false -- the artists whose name is written in Chinese characters are looked up on MusicBrainz in the background to get their Latin name "
        "(sends the NAME of the artist, one at a time, to musicbrainz.org; the answers are kept in kanji_readings_learned.txt; needs Python 3)\n"),
    SIMPLE_FLAG_WORDS("AlbumCover", album_cover, 1,
                      "\n## true , false -- music player: the cover of the playing track takes the disk's place (needs ElimentDisk=true; where a track has no "
                      "cover the disk is shown)\n"),
    SIMPLE_FLAG_WORDS("BookCover", book_cover, 1,
                      "\n## true , false -- audio book mode: false = the standard picture (a woman reading), true = the cover image found in the book's folder "
                      "(cover / folder / front / albumart .jpg .png ..., or the only picture there); the colour wave runs over either one\n"),
    SIMPLE_FLAG_WORDS("UpdateCheck", update_check, 2,
                      "\n## true , false -- at start-up Mousiki looks (at most once a day, in the background) whether a newer release exists and tells you "
                      "once per version, and whether the installed yt-dlp is old (a line in the console log; a small window when it is 14 days or more "
                      "behind); nothing is installed and nothing about you is sent (needs Python 3)\n"),
    SIMPLE_FLAG_WORDS("ReduceMotionWhenPaused", reduce_motion_paused, 2,
                      "\n## true , false (default true) -- paused (or with nothing playing) and untouched for a few seconds, the screen is redrawn only about "
                      "10 times a second (the disk turns slower; a turning sphere keeps the full rate, see PauseSphere; MilkDrop is drawn at 10 pictures a "
                      "second) -- much less CPU and terminal traffic (a screen that has not changed for 2 seconds is looked at only 4 times a second); any key "
                      "brings the full frame rate back at once.\n"),
    SIMPLE_FLAG_WORDS("PauseFade", pause_fade, 2,
                      "\n## true , false (default true) -- pausing and resuming fade the sound over about 8 ms instead of cutting it off at once (no click; "
                      "music player and audio books)\n"),
    SIMPLE_FLAG_WORDS(
        "RateCap96", rate_cap_96, 2,
        "\n## true , false (default true) -- a track above 96 kHz (e.g. 176.4 / 192 kHz) is brought down to 96 kHz; false plays it at its own rate: more RAM "
        "(the decoded audio grows with the rate, see TrackBufferMB) and the audio device must accept the rate. The next track that is loaded uses it\n"),
    SIMPLE_FLAG_WORDS(
        "MediaKeys", media_keys, 2,
        "\n## true , false -- the system's media controls: Windows shows Mousiki in the media pop-up and its media keys work, Linux shows it in the desktop's "
        "media widgets (MPRIS; playerctl works), macOS shows Now Playing and handles the media keys (read at the next start; player and radio)\n"),
    SIMPLE_COLOUR("progress_timestamp_color", nullptr, progress_timestamp_color), // (read only: never written to the file)
    SIMPLE_COLOUR("button_color", nullptr, button_color), // (read only: never written to the file)
};
#undef SIMPLE_FLAG
#undef SIMPLE_FLAG_WORDS
#undef SIMPLE_NUM
#undef SIMPLE_COLOUR
#undef SIMPLE_TEXT
#undef SIMPLE_QUOTED
#undef SIMPLE_PERCENT
const SimpleSetting* find_simple_setting(const std::string& key) {
    for (const SimpleSetting& e : kSimpleSettings)
        if (key == e.key) return &e;
    return nullptr;
}
} // namespace

namespace {
bool cli_setting_allowed(const SimpleSetting& e) {
    if (e.no_cli) return false;
    if (!(e.flag || e.num) || e.str || e.colour || e.quoted) return false;
    const std::string k = e.key;
    for (const char* bad : {"Remote", "Pin", "Port", "Password", "Token", "Path", "Folder", "UseMode", "Hotkey", "Key", "Update", "Proxy"})
        if (k.find(bad) != std::string::npos) return false;
    return true;
}
// The number a word of a SIMPLE_CHOICE stands for, -1 if it is none. true / false are what the flag of older versions wrote (info / off).
static int choice_value(const SimpleSetting& e, const std::string& value) {
    const std::string v = lower_copy(trim_ws(unquote(value)));
    for (int i = 0; i <= e.hi; ++i)
        if (v == e.names[i]) return i;
    if (v == "true" || v == "on" || v == "yes" || v == "1") return 1;
    if (v == "false" || v == "no" || v == "0") return 0;
    return -1;
}

const SimpleSetting* cli_find_setting(const std::string& key) {
    auto lower = [](std::string x) {
        for (char& c : x) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return x;
    };
    const std::string lk = lower(key);
    for (const SimpleSetting& e : kSimpleSettings)
        if (cli_setting_allowed(e) && lower(e.key) == lk) return &e;
    return nullptr;
}
} // namespace

std::vector<std::string> cli_setting_names() {
    std::vector<std::string> out;
    for (const SimpleSetting& e : kSimpleSettings)
        if (cli_setting_allowed(e)) out.push_back(e.key);
    std::sort(out.begin(), out.end());
    return out;
}

std::string cli_setting_get(const Settings& cs, const std::string& key, bool* found) {
    const SimpleSetting* e = cli_find_setting(key);
    if (found) *found = e != nullptr;
    if (!e) return "";
    Settings& s = const_cast<Settings&>(cs); // (the accessors give a reference; the value is only read)
    if (e->names) return e->names[std::clamp(e->num(s), 0, e->hi)];
    return e->flag ? (e->flag(s) ? "true" : "false") : (e->lo == -1 && e->num(s) < 0) ? std::string("as disk") : std::to_string(e->num(s));
}

std::string cli_setting_set(Settings& s, const std::string& key, const std::string& value, std::string* canonical_key) {
    const SimpleSetting* e = cli_find_setting(key);
    if (!e) return "unknown setting \"" + key + "\" (settings lists the ones that can be set)";
    if (canonical_key) *canonical_key = e->key;
    std::string v = trim_ws(value);
    if (e->flag) {
        std::string l;
        for (char c : v) l += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        if (l == "toggle") {
            e->flag(s) = !e->flag(s);
            return "";
        }
        if (l == "true" || l == "on" || l == "yes" || l == "1") {
            e->flag(s) = true;
            return "";
        }
        if (l == "false" || l == "off" || l == "no" || l == "0") {
            e->flag(s) = false;
            return "";
        }
        return std::string(e->key) + " is on / off (or toggle)";
    }
    if (e->names) {
        const int w = choice_value(*e, v);
        if (w < 0) {
            std::string list;
            for (int i = 0; i <= e->hi; ++i) list += std::string(i ? " / " : "") + e->names[i];
            return std::string(e->key) + " is " + list;
        }
        e->num(s) = w;
        return "";
    }
    if (e->lo == -1 && lower_copy(v).rfind("as", 0) == 0) {
        e->num(s) = -1;
        return "";
    } // "as disk"
    char* end = nullptr;
    const long n = std::strtol(v.c_str(), &end, 10);
    if (v.empty() || end == v.c_str() || *end) return std::string(e->key) + " needs a number from " + std::to_string(e->lo) + " to " + std::to_string(e->hi);
    if (n < e->lo || n > e->hi) return std::string(e->key) + " is " + std::to_string(e->lo) + " .. " + std::to_string(e->hi);
    int val = static_cast<int>(n);
    if (e->step) val = std::clamp((val + e->step / 2) / e->step * e->step, e->lo, e->hi);
    e->num(s) = val;
    return "";
}

static bool apply_simple_setting(Settings& s, const std::string& key, const std::string& value) {
    const SimpleSetting* e = find_simple_setting(key);
    if (!e)
        for (const SimpleSetting& c : kSimpleSettings)
            if ((c.legacy && key == c.legacy) || (c.legacy2 && key == c.legacy2)) {
                e = &c;
                break;
            }
    if (!e) return false;
    if (e->flag && e->words != 0) {
        const std::string v = lower_copy(trim_ws(unquote(value)));
        e->flag(s) = e->words == 1 ? (v == "true" || v == "1" || v == "on" || v == "yes") : !(v == "false" || v == "0" || v == "off" || v == "no");
    } else if (e->flag) e->flag(s) = parse_bool(value);
    else if (e->names) {
        const int n = choice_value(*e, value);
        if (n >= 0) e->num(s) = n;
    } else if (e->num && e->step) { // a percent value: rounded to steps of 5
        const std::string v = trim_ws(unquote(value));
        if (!(e->digit_first && (v.empty() || !std::isdigit(static_cast<unsigned char>(v[0])))))
            e->num(s) = std::clamp((mousiki::atoi_safe(v.c_str()) + e->step / 2) / e->step * e->step, e->lo, e->hi);
    } else if (e->num && e->lo == -1 && lower_copy(trim_ws(unquote(value))).rfind("as", 0) == 0) e->num(s) = -1; // "as disk"
    else if (e->num) {
        if (const auto n_ = mousiki::parse_int(trim_ws(unquote(value)))) { e->num(s) = std::clamp(*n_, e->lo, e->hi); }
    } else if (e->colour) {
        if (!value.empty()) e->str(s) = normalize_color_value(value);
    } else if (e->quoted) e->str(s) = unquote(value);
    else e->str(s) = trim_ws(unquote(value));
    return true;
}

// Which table entries write_settings() has written so far (so the ones that no line names are added at the end, see there).
static thread_local std::set<const SimpleSetting*>* g_simple_written = nullptr;

static void write_simple_setting(std::ostream& out, const Settings& cs, const char* key) {
    Settings& s = const_cast<Settings&>(cs); // (the accessors give a reference; the value is only read here)
    const SimpleSetting* e = find_simple_setting(key);
    if (!e) return;
    if (g_simple_written) g_simple_written->insert(e);
    out << e->key << "=";
    if (e->quoted) out << "\"";
    if (e->flag) out << (e->flag(s) ? "true" : "false");
    else if (e->names) out << e->names[std::clamp(e->num(s), 0, e->hi)];
    else if (e->num && e->lo == -1 && e->num(s) < 0) out << "as disk";
    else if (e->num) out << e->num(s);
    else out << e->str(s);
    if (e->quoted) out << "\"";
    out << e->after;
}

// ---- the keys with a reader of their own ---------------------------------------------------------------------------------------
// A key of config.txt that the simple kinds of kSimpleSettings do not describe (a choice of words, a list, a value with side effects ...)
// is one entry here: the key it is found by, the key as written, its reader and its writer. load_from_config() finds the entry by the
// key (after the old names were mapped, see kKeyAliases); write_settings_body() decides where in the file its line goes
// (write_custom_setting()); a key whose writer is nullptr is only read (a retired key, or one written with others). One entry per key
// keeps its reading and its writing side by side. (tests: tests/test_settings_config_record.cpp, the settings round-trip tests)
namespace {
struct ConfigRead {
    Settings& s;
    const std::string& key;
    const std::string& value;
    bool& have_viz_default; // a VizDefault= line was there
    bool& focus_color_set; // a ColorFocus= line was there
};
const char* tf(bool v) { return v ? "true" : "false"; }

void read_ColorCodes(ConfigRead& r) { // the marker: colour numbers are palette numbers
    Settings& s = r.s;
    const std::string& value = r.value;
    s.colors_palette = trim_ws(unquote(value)) == "palette";
    return;
}

void read_VideoBaseDefault(ConfigRead& r) { // the marker: this file knows that clean is the default Base Layer
    Settings& s = r.s;
    const std::string& value = r.value;
    s.base_default_clean = ascii_lower_str(trim_ws(unquote(value))) == "clean";
    return;
}

void read_VolumeIndicator(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    // "#", "⠶", "⣿" or "⡾⣽"; anything else keeps the default
    const int st = volume_style_from_name(trim_ws(unquote(value)));
    if (st >= 0) s.volume_indicator = st;
    return;
}

void read_WaveformStyle(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    s.waveform_smooth = (value == "smooth");
    return;
}

void read_TerminalFont(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    const std::string v = trim_ws(unquote(value));
    // (Cascadia Mono was the default of the earlier versions, and every config.txt they wrote names it: it counts as the default, whose
    // braille dots leave no gaps between the lines; another font named by hand stays)
    if (!v.empty()) s.terminal_font = v == "Cascadia Mono" ? std::string("Mousiki Mono") : v;
    return;
}

void read_BookSpeed(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    // 0.5 .. 3.0, rounded to the 0.05 steps of the setting
    if (const auto v = mousiki::parse_double(trim_ws(unquote(value))))
        s.book_speed = std::clamp(std::round(*v / Settings::kBookSpeedStep) * Settings::kBookSpeedStep, 0.5, 3.0);
    return;
}

void read_LyricsNameVariants(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    std::string v = trim_ws(unquote(value));
    for (char& ch : v) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    s.lyrics_name_variants = !(v == "false" || v == "0" || v == "off" || v == "no");
    set_lyrics_name_variants(s.lyrics_name_variants);
    return;
}

void read_LatinMacrons(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& key = r.key;
    const std::string& value = r.value;
    std::string v = trim_ws(unquote(value));
    for (char& ch : v) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    const bool on = (v == "true" || v == "1" || v == "on" || v == "yes");
    (key == "LatinMacrons" ? s.latin_macrons : s.latin_wo) = on;
    translit_set_style(s.latin_macrons, s.latin_wo);
    return;
}

void read_LyricsBetterSource(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    std::string v = trim_ws(unquote(value));
    for (char& ch : v) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    s.lyrics_better_source = !(v == "false" || v == "0" || v == "off" || v == "no");
    // the lyrics helper script (and every other program started from here) reads it from the environment
#if defined(_WIN32)
    _putenv_s("MOUSIKI_LYRICS_BETTER", s.lyrics_better_source ? "1" : "0");
#else
    setenv("MOUSIKI_LYRICS_BETTER", s.lyrics_better_source ? "1" : "0", 1);
#endif
    return;
}

void read_LatinHanziDefault(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    std::string v = trim_ws(unquote(value));
    for (char& ch : v) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    s.latin_hanzi = (v == "chinese" || v == "pinyin") ? 1 : (v == "japanese" || v == "kanji") ? 2 : 0;
    translit_set_default_hanzi(s.latin_hanzi);
    return;
}

void read_LatinLetters(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    std::string v = trim_ws(unquote(value));
    for (char& ch : v) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    s.latin_letters = (v == "true" || v == "1" || v == "on" || v == "yes");
    set_translit_enabled(s.latin_letters);
    return;
}

void read_CoverMode(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    std::string v = trim_ws(unquote(value));
    for (char& ch : v) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    if (v == "1" || v == "cover" || v == "just cover") s.cover_mode = 0;
    else if (v == "2" || v == "gradient" || v == "cover with gradient") s.cover_mode = 1;
    else if (v == "3" || v == "disk" || v == "behind" || v == "cover behind disk") s.cover_mode = 2;
    else if (v == "4" || v == "disk2" || v == "v2" || v == "cover behind disk v2") s.cover_mode = 3;
    else if (v == "6" || v == "ascii" || v == "cover ascii") s.cover_mode = 5;
    else if (v == "7" || v == "ascii gradient" || v == "ascii2" || v == "cover ascii with gradient") s.cover_mode = 6;
    else if (v == "5" || v == "full" || v == "full anima" || v == "cover behind disk (full anima)") s.cover_mode = 4;
    return;
}

void read_CoverSearch(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    std::string v = trim_ws(unquote(value));
    for (char& ch : v) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    if (v == "default") s.cover_search = 0;
    else if (v == "folder first") s.cover_search = 1;
    else if (v == "file first" || v == "within file first") s.cover_search = 2;
    else if (v == "folder only" || v == "image in folder only") s.cover_search = 3;
    else if (v == "file only" || v == "within file only") s.cover_search = 4;
    return;
}

void read_TrackBufferMB(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    if (const auto n_ = mousiki::parse_int(trim_ws(unquote(value)))) {
        s.track_buffer_mb = std::clamp(*n_, Settings::kTrackBufferMinMB, Settings::track_buffer_cap_mb());
    }
    return;
}

void read_TerminalCols(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& key = r.key;
    const std::string& value = r.value;
    if (const auto n_ = mousiki::parse_int(trim_ws(unquote(value)))) {
        (key == "TerminalCols" ? s.terminal_cols : s.terminal_rows) = std::max(0, std::min(2000, *n_));
    }
    return;
}

void read_FullScreen(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& key = r.key;
    const std::string& value = r.value;
    std::string v = trim_ws(unquote(value));
    for (char& ch : v) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    (key == "FullScreen" ? s.full_screen : s.use_terminal_settings) = (v == "true" || v == "1" || v == "on" || v == "yes");
    return;
}

void read_VideoFullSource(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    s.vfull_milkdrop = trim_ws(unquote(value)) == "milkdrop";
    return;
}

void read_Gapless(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    std::string v = trim_ws(unquote(value));
    for (char& ch : v) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    s.gapless = (v == "full" || v == "2" || v == "always") ? 2 : (v == "album" || v == "albums" || v == "1" || v == "related") ? 1 : 0;
    return;
}

void read_RemoteApp(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    std::string v = trim_ws(unquote(value));
    for (char& ch : v) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    s.remote_app = (v == "true" || v == "1" || v == "on" || v == "yes");
    return;
}

void read_RemoteAppHosts(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    s.remote_hosts = trim_ws(unquote(value));
    return;
}

void read_RemoteAppCli(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    std::string v = trim_ws(unquote(value));
    for (char& ch : v) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    s.remote_cli = (v == "true" || v == "1" || v == "on" || v == "yes");
    return;
}

void read_RemoteAppSharedRange(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    std::string v = trim_ws(unquote(value));
    for (char& ch : v) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    s.remote_shared = (v == "true" || v == "1" || v == "on" || v == "yes");
    return;
}

void read_RemoteAppPort(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    const int pt = mousiki::atoi_safe(trim_ws(unquote(value)).c_str());
    if (pt >= 1024 && pt <= 65535) s.remote_port = pt;
    return;
}

void read_StartMode(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    std::string v = trim_ws(unquote(value));
    for (char& c : v) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    s.start_mode = (v == "radio") ? "radio" : (v == "audiobook") ? "audiobook" : "player";
    return;
}

void read_BookAnimation(ConfigRead& /*r*/) {

    return; // an older file: the animations are braille only now
}

void read_ModeOrder(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    parse_mode_order(value, s.mode_order);
    return;
}

void read_AudioBookPath(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    std::string path = trim_ws(unquote(value));
    if (!path.empty() && path[0] == '~') {
        const char* home = std::getenv("HOME");
        if (home) path = std::string(home) + path.substr(1);
    }
    s.audiobook_path = path;
    return;
}

void read_PlaybackMode(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    std::string v = value;
    for (char& c : v) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    s.play_mode = play_mode_from_name(v);
    return;
}

void read_video_lyrics(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    s.video_lyrics = lyr_mode_parse(trim_ws(unquote(value)));
    return;
}

void read_video_cover(ConfigRead& r) { // ("disk" of an older version: the cover)
    Settings& s = r.s;
    const std::string& value = r.value;
    std::string v = ascii_lower_str(trim_ws(unquote(value)));
    s.video_cover = (v == "snapshot" || v == "thumbnail" || v == "1" || v == "true") ? 1
        : (v == "disk" || v == "2")                                                  ? 2
        : (v == "fallback" || v == "thumbnail fallback" || v == "3")                 ? 3
                                                                                     : 0;
    return;
}

void read_video_size(ConfigRead& r) { // (a value that makes no sense leaves the default)
    Settings& s = r.s;
    const std::string& value = r.value;
    std::string v = ascii_lower_str(trim_ws(unquote(value)));
    if (v == "regular" || v == "0") s.video_size = 0;
    else if (v == "cropped" || v == "crop" || v == "1") s.video_size = 1;
    else if (v == "full" || v == "2") s.video_size = 2;
    else if (v == "framed" || v == "3") s.video_size = 3;
    return;
}

void read_video_hardware_decoding(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    s.video_hw = parse_bool(value) || ascii_lower_str(trim_ws(unquote(value))) == "on";
    return;
}

void read_extra_window_bar(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    const std::string v = ascii_lower_str(trim_ws(unquote(value)));
    s.window_bar = (v == "auto" || v == "never") ? v : "always";
    return;
}

void read_processing_threads(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    const std::string v = ascii_lower_str(trim_ws(unquote(value)));
    s.proc_threads = v == "auto" ? 0 : std::clamp(mousiki::atoi_safe(v.c_str()), 0, 16);
    return;
}

void read_video_mp3(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    s.video_mp3 = parse_bool(value) || ascii_lower_str(trim_ws(unquote(value))) == "on";
    return;
}

void read_video_clap(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    // text | clap | none (true / false of the first version: clap / text)
    const std::string v = ascii_lower_str(trim_ws(unquote(value)));
    if (v == "none" || v == "off" || v == "nothing") s.video_clap = 2;
    else if (v == "text" || v == "text note" || v == "false") s.video_clap = 0;
    else if (v == "clap" || v == "true" || v == "on" || v == "1") s.video_clap = 1; // (anything else leaves the default)
    return;
}

void read_video_round(ConfigRead& r) { // (anything else leaves the default)
    Settings& s = r.s;
    const std::string& value = r.value;
    const std::string v = ascii_lower_str(trim_ws(unquote(value)));
    if (v == "true" || v == "yes" || v == "1" || v == "on") s.video_round = true;
    else if (v == "false" || v == "no" || v == "0" || v == "off") s.video_round = false;
    return;
}

void read_video_base(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    s.video_base = base_from(ascii_lower_str(trim_ws(unquote(value))));
    return;
}

void read_video_fxc(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    s.video_fxc = fxc_from(ascii_lower_str(trim_ws(unquote(value))));
    return;
}

void read_video_dither(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    s.video_dither = dither_from(ascii_lower_str(trim_ws(unquote(value))));
    return;
}

void read_video_chroma(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    s.video_chroma = chroma_from(ascii_lower_str(trim_ws(unquote(value))));
    return;
}

void read_cover_chroma(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    s.cover_chroma = chroma_from(ascii_lower_str(trim_ws(unquote(value))));
    return;
}

void read_video_resolution(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    s.video_res = video_res_from(ascii_lower_str(trim_ws(unquote(value))));
    return;
}

void read_video_frame_rate(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    s.video_fps = mousiki::atoi_safe(trim_ws(unquote(value)).c_str()) >= 60 ? 60 : 25;
    return;
}

void read_video_buffer(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    int mb = mousiki::atoi_safe(trim_ws(unquote(value)).c_str());
    int best = 32;
    for (int c : kVideoBufferChoices)
        if (mb >= c) best = c;
    if (mb < kVideoBufferChoices[0]) best = kVideoBufferChoices[0];
    s.video_buffer = best;
    return;
}

void read_video_fx(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    std::string v = ascii_lower_str(trim_ws(unquote(value)));
    s.video_fx = video_fx_from(v);
    return;
}

void read_MilkDropDither(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    s.milkdrop_dither = dither_from(ascii_lower_str(trim_ws(unquote(value))));
    return;
}

void read_MilkDropEffect(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    s.milkdrop_fx = video_fx_from(ascii_lower_str(trim_ws(unquote(value))));
    return;
}

void read_MilkDropAspectRatio(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    s.milkdrop_ratio = milkdrop_ratio_from(ascii_lower_str(trim_ws(unquote(value))));
    return;
}

void read_MilkDropSixelColors(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    s.milkdrop_fixed_colors = ascii_lower_str(trim_ws(unquote(value))) == "fixed";
    return;
}

void read_video_full_lyrics(ConfigRead& /*r*/) {

    return; // (older versions: the lyrics of the big video overlay are the track's "Use Lyrics on Video" now)
}

void read_VideoFullTranslation(ConfigRead& /*r*/) {

    return; // (older versions: see above)
}

void read_VideoLayoutOsciStyle(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& key = r.key;
    const std::string& value = r.value;
    const std::string v = ascii_lower_str(trim_ws(unquote(value)));
    const int n = (v == "braille" || v == "xy" || v == "spectrogram" || v == "0") ? 0 : (v == "image" || v == "yt" || v == "waterfall" || v == "1") ? 1 : -1;
    (key == "VideoLayoutOsciStyle"          ? s.vl_osci_style
         : key == "VideoLayoutSpectroStyle" ? s.vl_spec_style
         : key == "VideoLayoutOsciMode"     ? s.vl_osci_mode
                                            : s.vl_spec_view) = n;
    return;
}

void read_VizOrder(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    // "sphere,osci,spectro,lyrics" in any order; names that are missing are appended in the default order, so
    // a short or damaged list never loses a view.
    std::vector<int> order;
    std::string item;
    std::string v = trim_ws(unquote(value)) + ",";
    for (char ch : v) {
        if (ch != ',' && ch != ' ' && ch != '>' && ch != ';') {
            item += static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
            continue;
        }
        if (item.empty()) continue;
        int id = (item == "sphere")                        ? 0
            : (item == "osci" || item == "oscilloscope")   ? 1
            : (item == "spectro" || item == "spectrogram") ? 2
            : (item == "lyrics")                           ? 3
            : (item == "video")                            ? 4
            : (item == "milkdrop")                         ? 5
            : (item == "chladni")                          ? 6
                                                           : -1;
        if (id >= 0 && std::find(order.begin(), order.end(), id) == order.end()) order.push_back(id);
        item.clear();
    }
    // an older list without "video": the video view comes right after the lyrics, where it always was
    if (std::find(order.begin(), order.end(), 4) == order.end()) {
        auto it = std::find(order.begin(), order.end(), 3);
        order.insert(it == order.end() ? order.end() : it + 1, 4);
    }
    for (int id = 0; id < 7; ++id)
        if (std::find(order.begin(), order.end(), id) == order.end()) order.push_back(id); // (an older list: MilkDrop, then Chladni last)
    for (int i = 0; i < 7; ++i) s.viz_order[i] = order[static_cast<size_t>(i)];
    return;
}

void read_Eliment_lyrics_placeholder_ball(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    // Legacy "Lyric Ball" on/off switch, now a two-way pick
    // (LyricViz=sphere|osci) with no "off" state: true keeps the
    // ball, false -- "not the ball" -- picks the oscilloscope, so
    // an old config never gets the ball it had turned off.
    s.lyric_viz = parse_bool(value) ? 0 : 1;
    return;
}

void read_lyric_viz(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    std::string v = value;
    for (char& c : v) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (v == "osci" || v == "oscilloscope") s.lyric_viz = 1;
    else if (v == "sphere") s.lyric_viz = 0;
    else if (v == "spectro" || v == "spectrogram") s.lyric_viz = 2;
    else if (v == "chladni") s.lyric_viz = 6;
    return; // anything unrecognized keeps the current value
}

void read_viz_default(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    bool& have_viz_default = r.have_viz_default;
    std::string v = value;
    for (char& c : v) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (v == "sphere") s.viz_default = 0;
    else if (v == "osci" || v == "oscilloscope") s.viz_default = 1;
    else if (v == "spectro" || v == "spectrogram") s.viz_default = 2;
    else if (v == "lyrics") s.viz_default = 3;
    else if (v == "video") s.viz_default = 5;
    else if (v == "milkdrop") s.viz_default = 6;
    else if (v == "chladni") s.viz_default = 7;
    else if (v == "last" || v == "last used" || v == "last_used" || v == "lastused") s.viz_default = 4;
    have_viz_default = true;
    return;
}

void read_nolyrics_viz(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    std::string v = value;
    for (char& c : v) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (v == "osci" || v == "oscilloscope") s.nolyrics_viz = 1;
    else if (v == "sphere") s.nolyrics_viz = 0;
    else if (v == "spectro" || v == "spectrogram") s.nolyrics_viz = 2;
    else if (v == "none" || v == "off" || v == "nothing") s.nolyrics_viz = 3;
    else if (v == "video") s.nolyrics_viz = 4;
    else if (v == "milkdrop") s.nolyrics_viz = 5;
    else if (v == "chladni") s.nolyrics_viz = 6;
    return;
}

void read_novideo_viz(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    std::string v = value;
    for (char& c : v) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (v == "osci" || v == "oscilloscope") s.novideo_viz = 1;
    else if (v == "sphere") s.novideo_viz = 0;
    else if (v == "spectro" || v == "spectrogram") s.novideo_viz = 2;
    else if (v == "none" || v == "off" || v == "nothing") s.novideo_viz = 3;
    else if (v == "lyrics") s.novideo_viz = 4;
    else if (v == "milkdrop") s.novideo_viz = 5;
    else if (v == "chladni") s.novideo_viz = 6;
    return;
}

void read_osci_stereo(ConfigRead& /*r*/) {

    return; // retired setting: old configs may still contain it, it is ignored
}

void read_lyrics_alignment(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    std::string v = value;
    for (char& c : v) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (v == "left") s.lyrics_alignment = 1;
    else if (v == "right") s.lyrics_alignment = 2;
    else s.lyrics_alignment = 0; // "center" or anything unrecognized
    return;
}

void read_lyrics_animation(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    std::string v = value;
    for (char& c : v) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (v == "word_by_word" || v == "word by word") s.lyrics_animation = 1;
    else if (v == "letter_by_letter" || v == "letter by letter") s.lyrics_animation = 2;
    else if (v == "only_active_line" || v == "active line only") s.lyrics_animation = 3;
    else if (v == "only_active_word" || v == "active word only") s.lyrics_animation = 4;
    else if (v == "line_by_line" || v == "line by line") s.lyrics_animation = 5;
    else s.lyrics_animation = 0; // "full" or anything unrecognized
    return;
}

void read_seprator(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    s.meta_separator = unquote(value);
    return;
}

void read_viz_style(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    if (const auto n_ = mousiki::parse_int(value)) { s.viz_style = *n_; }
    return;
}

void read_viz_bands(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    if (const auto n_ = mousiki::parse_int(value)) { s.viz_bands = std::clamp(*n_, 8, 64); }
    return;
}

void read_viz_density(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    if (const auto n_ = mousiki::parse_int(value)) { s.viz_density = std::clamp(*n_, 1, 5); }
    return;
}

void read_disk_color_gradient(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    s.disk_color_gradient = parse_bool(value);
    return;
}

void read_disk_rotation_speed(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    if (const auto n_ = mousiki::parse_double(value)) { s.disk_rotation_speed = std::clamp(*n_, 0.01, 1.00); }
    return;
}

void read_focus_color(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    bool& focus_color_set = r.focus_color_set;
    if (!value.empty()) {
        s.focus_color = normalize_color_value(value);
        focus_color_set = true;
    }
    return;
}

void read_BorderGradient(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    {
        std::string v = value;
        for (char& ch : v) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        s.border_smooth = (v != "rough");
    }
    return;
}

void read_search_bg_color(ConfigRead& r) { // empty = no colour (a theme may have none)
    Settings& s = r.s;
    const std::string& value = r.value;
    s.search_bg_color = value.empty() ? std::string() : normalize_color_value(value);
    return;
}

void read_list_playing_bg_color(ConfigRead& r) { // empty = no colour (a theme may have none)
    Settings& s = r.s;
    const std::string& value = r.value;
    s.list_playing_bg_color = value.empty() ? std::string() : normalize_color_value(value);
    return;
}

void read_queue_playing_bg_color(ConfigRead& r) { // empty = no colour (a theme may have none)
    Settings& s = r.s;
    const std::string& value = r.value;
    s.queue_playing_bg_color = value.empty() ? std::string() : normalize_color_value(value);
    return;
}

void read_bars_style(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    const std::string v = trim_ws(unquote(value));
    s.bars_style = (v == "hifi" || v == "hi-fi" || v == "1") ? 1 : 0;
    return;
}

void read_hifi_resolution(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    const std::string v = trim_ws(unquote(value));
    s.hifi_resolution = (v == "rough" || v == "1") ? 1 : 0;
    return;
}

void read_hifi_channels(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    const std::string v = trim_ws(unquote(value));
    s.hifi_channels = (v == "mono" || v == "1") ? 1 : 0;
    return;
}

void read_hifi_scale(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    const std::string v = trim_ws(unquote(value));
    s.hifi_scale = (v == "full" || v == "0") ? 0 : (v == "low" || v == "2") ? 2 : (v == "very low" || v == "3") ? 3 : 1;
    return;
}

void read_hifi_fscale(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    const std::string v = trim_ws(unquote(value));
    s.hifi_fscale = v == "linear" ? 0 : (v == "logarithmic" || v == "log") ? 1 : v == "bark" ? 3 : v == "erb" ? 4 : 2;
    return;
}

void read_hifi_adapt(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    const std::string v = trim_ws(unquote(value));
    s.hifi_adapt = (v == "on" || v == "1") ? 1 : 0;
    return;
}

void read_hifi_split(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    const std::string v = trim_ws(unquote(value));
    s.hifi_split = (v == "remove" || v == "0") ? 0 : 1;
    return;
}

void read_hifi_color(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    const std::string v = trim_ws(unquote(value));
    s.hifi_color = (v == "corresponding" || v == "1") ? 1 : 0;
    return;
}

void read_theme_name(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    s.theme_name = value;
    return;
}

void read_play_mode(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    if (const auto n_ = mousiki::parse_int(value)) { s.play_mode = std::clamp(*n_, 0, 5) == 5 ? 2 : std::clamp(*n_, 0, 5); }
    return;
}

void read_waveform_smooth(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    s.waveform_smooth = parse_bool(value);
    return;
}

void read_ConsoleVerbosity(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    std::string v = unquote(value);
    for (char& c : v) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    s.console_verbosity = (v == "verbose") ? 1 : 0;
    return;
}

void read_ReplaceEmoji(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    std::string lv = value;
    for (char& ch : lv) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    s.emoji_mode = lv == "safe" ? 1 : (parse_bool(value) ? 2 : 0);
    return;
}

void read_NormalizeTargetLufs(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    if (const auto n_ = mousiki::parse_double(value)) { s.normalize_target_lufs = std::clamp(*n_, -40.0, 0.0); }
    return;
}

void read_NormalizeMaxBoostDb(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    if (const auto n_ = mousiki::parse_double(value)) { s.normalize_max_boost_db = std::clamp(*n_, 0.0, 24.0); }
    return;
}

void read_EqualizerBands(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    // "0,3,-2,..." -- ten comma-separated dB values. Anything short or
    // malformed is ignored as a whole rather than half-applied.
    EqGains g{};
    size_t pos = 0;
    int n = 0;
    bool ok = true;
    while (pos <= value.size() && n < kEqBands) {
        size_t comma = value.find(',', pos);
        std::string tok = value.substr(pos, comma == std::string::npos ? std::string::npos : comma - pos);
        try {
            g[n++] = std::clamp(std::stof(tok), kEqMinDb, kEqMaxDb);
        } catch (...) {
            ok = false;
            break;
        }
        if (comma == std::string::npos) break;
        pos = comma + 1;
    }
    if (ok && n == kEqBands) s.eq_gains = g;
    return;
}

void read_EqualizerPreset(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    // "<ten comma-separated gains>|<name>" -- one line per custom
    // preset. The gains come first so the name may contain any
    // character (a '|' included). A malformed line, an empty name,
    // a name that a built-in preset already uses, a repeated name
    // and anything past the limit are skipped, never half-applied.
    const size_t bar = value.find('|');
    if (bar == std::string::npos) return;
    const std::string gains_part = value.substr(0, bar);
    std::string name = trim_ws(value.substr(bar + 1));
    if (name.empty() || eq_name_reserved(name)) return;
    if (s.eq_custom_presets.size() >= kEqMaxCustomPresets) return;
    bool dup = false;
    for (const auto& cp : s.eq_custom_presets)
        if (eq_name_equal(cp.name, name)) {
            dup = true;
            break;
        }
    if (dup) return;
    EqCustomPreset cp;
    size_t pos = 0;
    int n = 0;
    bool ok = true;
    while (pos <= gains_part.size() && n < kEqBands) {
        size_t comma = gains_part.find(',', pos);
        std::string tok = gains_part.substr(pos, comma == std::string::npos ? std::string::npos : comma - pos);
        try {
            cp.gains[n++] = std::clamp(std::stof(tok), kEqMinDb, kEqMaxDb);
        } catch (...) {
            ok = false;
            break;
        }
        if (comma == std::string::npos) break;
        pos = comma + 1;
    }
    if (ok && n == kEqBands) {
        cp.name = std::move(name);
        s.eq_custom_presets.push_back(std::move(cp));
    }
    return;
}

void read_SidPlayLength(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    if (const auto n_ = mousiki::parse_int(trim_ws(unquote(value)))) { s.sid_play_length = std::clamp(*n_, 10, 1800); }
    return;
}

void read_KaraokeLyricsSize(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    if (const auto n_ = mousiki::parse_int(trim_ws(unquote(value)))) { s.karaoke_lyrics_size = std::clamp(*n_, 1, 5); }
    return;
}

void read_TranslateService(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    std::string v = trim_ws(unquote(value));
    for (char& ch : v) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    if (v == "google" || v == "mymemory") s.translate_service = v; // (LibreTranslate was dropped: it needs a paid API key)
    return;
}

void read_TranslateTo(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& key = r.key;
    const std::string& value = r.value;
    std::string v = trim_ws(unquote(value));
    for (char& ch : v) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    if (!v.empty() && v.size() <= 8) (key == "TranslateTo" ? s.translate_to : s.translate_from) = v;
    if (s.translate_to == "auto") s.translate_to = "en";
    return;
}

void read_TranslateUrl(ConfigRead& /*r*/) {

    return; // retired with LibreTranslate: old configs may still hold them
}

void read_AutoSaveDelayInSec(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    if (const auto n_ = mousiki::parse_int(value)) { s.autosave_delay_sec = std::max(1, *n_); }
    return;
}

void read_AutoSaveChr(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    // Only one character allowed: keep just the first UTF-8
    // codepoint of whatever was typed there, not the first byte
    // (a multi-byte glyph like "•" would otherwise get sliced).
    std::string v = unquote(value);
    if (!v.empty()) {
        unsigned char c0 = static_cast<unsigned char>(v[0]);
        size_t len = 1;
        if ((c0 & 0x80) == 0x00) len = 1;
        else if ((c0 & 0xE0) == 0xC0) len = 2;
        else if ((c0 & 0xF0) == 0xE0) len = 3;
        else if ((c0 & 0xF8) == 0xF0) len = 4;
        s.autosave_chr = v.substr(0, std::min(len, v.size()));
    }
    return;
}

void read_AutoSaveIndicatorType(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    std::string v = unquote(value);
    for (char& c : v) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    s.autosave_indicator_type = (v == "color") ? 1 : 0; // "blink" or anything unrecognized
    return;
}

void read_AutoSaveC1(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    if (!unquote(value).empty()) s.autosave_c1 = normalize_color_value(unquote(value));
    return;
}

void read_AutoSaveC2(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    if (!unquote(value).empty()) s.autosave_c2 = normalize_color_value(unquote(value));
    return;
}

void read_LocalMusicPath(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    std::string path = trim_ws(unquote(value));
    if (!path.empty()) {
        if (path[0] == '~') {
            const char* home = std::getenv("HOME");
            if (home) path = std::string(home) + path.substr(1);
        }
        s.local_music_paths.push_back(path);
    }
    return;
}

void read_MilkDropExtraPresets(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    std::string path = trim_ws(unquote(value));
    if (!path.empty()) {
        if (path[0] == '~') {
            const char* home = std::getenv("HOME");
            if (home) path = std::string(home) + path.substr(1);
        }
        s.milkdrop_extra_paths.push_back(path);
    }
    return;
}

void read_PlaylistsPath(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    std::string path = trim_ws(unquote(value));
    if (!path.empty() && path[0] == '~') {
        const char* home = std::getenv("HOME");
        if (home) path = std::string(home) + path.substr(1);
    }
    if (!path.empty() && s.playlists_paths.empty()) s.playlists_paths.push_back(path); // ONE playlist folder: further lines are ignored
    return;
}

void read_PlaylistExportPath(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    std::string path = trim_ws(unquote(value));
    if (!path.empty() && path[0] == '~') {
        const char* home = std::getenv("HOME");
        if (home) path = std::string(home) + path.substr(1);
    }
    if (!path.empty()) s.playlist_export_path = path;
    return;
}

void read_PlaylistImportPath(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    std::string path = trim_ws(unquote(value));
    if (!path.empty() && path[0] == '~') {
        const char* home = std::getenv("HOME");
        if (home) path = std::string(home) + path.substr(1);
    }
    if (!path.empty()) s.playlist_import_path = path;
    return;
}

void read_ConversionExportPath(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    std::string path = trim_ws(unquote(value));
    if (!path.empty() && path[0] == '~') {
        const char* home = std::getenv("HOME");
        if (home) path = std::string(home) + path.substr(1);
    }
    if (!path.empty()) s.conversion_export_path = path;
    return;
}

void read_HistoryPath(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    std::string path = trim_ws(unquote(value));
    if (!path.empty() && path[0] == '~') {
        const char* home = std::getenv("HOME");
        if (home) path = std::string(home) + path.substr(1);
    }
    if (!path.empty()) s.history_path = path;
    return;
}

void read_DownloadFolder(ConfigRead& r) {
    Settings& s = r.s;
    const std::string& value = r.value;
    std::string path = trim_ws(unquote(value));
    if (!path.empty() && path[0] == '~') {
        const char* home = std::getenv("HOME");
        if (home) path = std::string(home) + path.substr(1);
    }
    if (!path.empty()) s.download_folder = path;
    return;
}

struct CustomSetting {
    const char* key; // the key the reader looks for (the internal name of the old CamelCase keys, see kKeyAliases)
    const char* written; // the key as written into config.txt (nullptr: only read)
    void (*read)(ConfigRead&);
    void (*write)(std::ostream& out, const Settings& s); // nullptr: only read, or written together with others
};
const CustomSetting kCustomSettings[] = {
    {"ColorCodes", nullptr, read_ColorCodes, nullptr},
    {"VideoBaseDefault", nullptr, read_VideoBaseDefault, nullptr},
    {"VolumeIndicator", "VolumeIndicator", read_VolumeIndicator,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "VolumeIndicator=" << kVolIndicatorNames[std::clamp(s.volume_indicator, 0, kVolStyleCount - 1)]
             << "\n## # , \xE2\xA0\xB6 , \xE2\xA3\xBF , \xE2\xA1\xBE\xE2\xA3\xBD , disk -- what the VOLUME BAR is drawn with (\xE2\xA1\xBE\xE2\xA3\xBD is a "
                "fixed row that does not repeat; disk follows the braille effect of the disk)\n";
     }},
    {"WaveformStyle", "WaveformStyle", read_WaveformStyle,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "WaveformStyle=" << (s.waveform_smooth ? "smooth" : "raw") << "\n## raw , smooth\n";
     }},
    {"TerminalFont", "TerminalFont", read_TerminalFont,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "TerminalFont=" << s.terminal_font
             << "\n## the font of Mousiki's window where the terminal allows it (Windows Terminal: the profile \"Mousiki\"; macOS Terminal.app, iTerm2, the "
                "old Windows console): a font installed on the computer; Mousiki Mono (which Mousiki installs) is the default\n";
     }},
    {"BookSpeed", nullptr, read_BookSpeed, nullptr},
    {"LyricsNameVariants", "LyricsNameVariants", read_LyricsNameVariants,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "LyricsNameVariants=" << tf(s.lyrics_name_variants)
             << "\n## true , false -- a lyrics search (also the refetch) that finds nothing tries other spellings: the Latin-letters spelling, the title / "
                "artist without their Latin or without their Japanese part, the title alone\n";
     }},
    {"LatinMacrons", "LatinMacrons", read_LatinMacrons,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "LatinMacrons=" << tf(s.latin_macrons)
             << "\n## true , false -- Latin letters (SHIFT+'): Japanese long vowels with a macron (koohii -> koohii off, kōhī on; ou -> ō); off = spelled out "
                "(ou, uu)\n";
     }},
    {"LatinWo", "LatinWo", read_LatinMacrons,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "LatinWo=" << tf(s.latin_wo) << "\n## true , false -- Latin letters (SHIFT+'): the particle を as \"wo\" (on) or \"o\" (off)\n";
     }},
    {"LyricsBetterSource", "LyricsBetterSource", read_LyricsBetterSource,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "LyricsBetterSource=" << tf(s.lyrics_better_source)
             << "\n## true , false -- lyrics: besides LRCLIB (lrclib.net) the lyrics service lyrics-api.boidu.dev (\"Better Lyrics\", word by word timing) is "
                "asked too; every lyrics search sends the TITLE and ARTIST of the track to each service. false = only LRCLIB (line by line timing)\n";
     }},
    {"LatinHanziDefault", "LatinHanziDefault", read_LatinHanziDefault,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "LatinHanziDefault="
             << (s.latin_hanzi == 1       ? "chinese"
                     : s.latin_hanzi == 2 ? "japanese"
                                          : "leave")
             << "\n## leave , chinese , japanese -- Latin letters (SHIFT+'): Chinese characters of which nothing says whether the text is Japanese or Chinese "
                "(the same in both writings, e.g. 東京): leave them, read them as Chinese (pinyin), or as Japanese (they stay as they are unless the optional "
                "kanji reader, see the manual, knows their reading)\n";
     }},
    {"LatinLetters", "LatinLetters", read_LatinLetters,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "LatinLetters=" << tf(s.latin_letters)
             << "\n## true , false -- Japanese, Korean and Chinese titles, tags and lyrics are shown in Latin letters (switch with SHIFT+' on a US keyboard, "
                "see HKeyTranslit)\n";
     }},
    {"CoverMode", "CoverMode", read_CoverMode,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "CoverMode="
             << (s.cover_mode == 0       ? "cover"
                     : s.cover_mode == 1 ? "gradient"
                     : s.cover_mode == 3 ? "disk2"
                     : s.cover_mode == 4 ? "full"
                     : s.cover_mode == 5 ? "ascii"
                     : s.cover_mode == 6 ? "ascii2"
                                         : "disk")
             << "\n## cover (just the cover) , gradient (the cover in the disk's gradient colours, as a wave moving diagonally from the upper left to the "
                "lower right) , disk (the cover behind the disk: the disk's dots are pinholes that let the full cover shine through; the dots stay on their "
                "grid, only the pattern turns) , disk2 (the same, but the dots themselves turn) , full (the disk's full animation, the dots that come and go "
                "as it turns) , ascii (the cover as braille dots in its own colours, also where the terminal could show a picture) , ascii2 (the same in the "
                "disk's gradient)\n";
     }},
    {"CoverSearch", "CoverSearch", read_CoverSearch,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "CoverSearch="
             << (s.cover_search == 1       ? "folder first"
                     : s.cover_search == 2 ? "file first"
                     : s.cover_search == 3 ? "folder only"
                     : s.cover_search == 4 ? "file only"
                                           : "default")
             << "\n## default (the picture inside the file, else the closest-named picture in the folder) , folder first , file first (inside the file, else "
                "only a closely named folder picture) , folder only , file only -- every search except file only ends with any picture of the folder (the "
                "first by name) when nothing else gave one\n";
     }},
    {"TrackBufferMB", "TrackBufferMB", read_TrackBufferMB,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "TrackBufferMB=" << s.track_buffer_mb
             << "\n## 8 up to a quarter of the RAM, at most 16384 (default 24) -- the audio of a track is decoded into RAM: a track whose decoded audio is "
                "smaller than this many MB (about 21 MB per minute of CD-quality stereo, double at 96 kHz; 24 MB = about 70 seconds) is held whole, a longer "
                "one in a moving window of that size (at least 20 seconds, at most 2 minutes) that the decoder keeps filled ahead of the playing position (3/4 "
                "ahead, 1/4 behind). Seeking inside the window is instant, a jump outside it takes about 10 ms (MP3, FLAC) to 60 ms (other formats): not "
                "noticeable. A bigger value = more RAM, a smaller one less (8 = a window of about 24 seconds). A track in a window is read a second time in "
                "the background for its waveform and loudness (about 0.1 s of CPU)\n";
     }},
    {"TerminalCols", nullptr, read_TerminalCols, nullptr},
    {"TerminalRows", nullptr, read_TerminalCols, nullptr},
    {"FullScreen", "FullScreen", read_FullScreen,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "FullScreen=" << (s.full_screen ? "true" : "false")
             << "\n## true , false -- ask the terminal for full screen when Mousiki starts (overrides TerminalCols / TerminalRows while on)\n";
     }},
    {"UseTerminalSettings", "UseTerminalSettings", read_FullScreen,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "UseTerminalSettings=" << (s.use_terminal_settings ? "true" : "false")
             << "\n## true , false -- true: Mousiki leaves the terminal as it is (its own window size and full screen), whatever TerminalCols / TerminalRows / "
                "FullScreen say\n";
     }},
    {"VideoFullSource", "VideoFullSource", read_VideoFullSource,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "VideoFullSource=" << (s.vfull_milkdrop ? "milkdrop" : "video")
             << "\n## what the big video overlay shows (its m key): video | milkdrop (the MilkDrop visuals, when projectM is installed)\n";
     }},
    {"Gapless", "Gapless", read_Gapless,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "Gapless="
             << (s.gapless == 2       ? "full"
                     : s.gapless == 1 ? "album"
                                      : "off")
             << "\n## off , album , full (default off) -- album: a track goes on into the next one without a gap when the next one (the track that follows in "
                "the play order) is of the same album (album tag and the same artist or folder; untagged files: the same folder) and has the same sample rate "
                "and channel count; full: every automatic change to the next local track (a different sample rate is resampled to the one that plays); off: "
                "the audio device is opened anew for every track (a short gap). Not for online tracks, the radio and audio books\n";
     }},
    {"RemoteApp", "RemoteApp", read_RemoteApp,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "RemoteApp=" << (s.remote_app ? "true" : "false")
             << "\n## true , false -- the remote app (Android app or phone browser) can control Mousiki over the home network (off by default; player and "
                "radio)\n";
     }},
    {"RemoteAppHosts", "RemoteAppHosts", read_RemoteAppHosts,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "RemoteAppHosts=" << s.remote_hosts
             << "\n## names (comma separated, e.g. mousiki.home,nas) the remote app's web server answers to besides IP addresses and localhost; a request with "
                "any other Host is refused (DNS rebinding protection). Empty (default): addresses only\n";
     }},
    {"RemoteAppCli", "RemoteAppCli", read_RemoteAppCli,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "RemoteAppCli=" << (s.remote_cli ? "true" : "false")
             << "\n## true , false (default false) -- the remote app's web server also answers /api/cli: a command line of `mousiki --cli` with its reply "
                "(Home Assistant, scripts on other computers; needs the PIN, a restricted set: no quit, set, edit, alias, force, clear-queue)\n";
     }},
    {"RemoteAppSharedRange", "RemoteAppSharedRange", read_RemoteAppSharedRange,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "RemoteAppSharedRange=" << (s.remote_shared ? "true" : "false")
             << "\n## true , false (default false) -- the remote app's web server also answers addresses of 100.64.0.0/10: Tailscale and some phone hotspots "
                "use them, but so does carrier-grade NAT, where other customers of the same internet provider share that range. Turn it on for Tailscale; read "
                "at the start\n";
     }},
    {"RemoteAppPort", "RemoteAppPort", read_RemoteAppPort,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "RemoteAppPort=" << s.remote_port << "\n## 1024 - 65535 -- the network port of the remote app (default 4747)\n";
     }},
    {"StartMode", "StartMode", read_StartMode,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "StartMode="
             << (s.start_mode == "radio"           ? "radio"
                     : s.start_mode == "audiobook" ? "audiobook"
                                                   : "player")
             << "\n## player , radio , audiobook -- the mode Mousiki starts in (SHIFT and + / SHIFT and - switch while it runs; set in Settings -> GENERAL -> "
                "MODES)\n";
     }},
    {"BookAnimation", nullptr, read_BookAnimation, nullptr},
    {"ModeOrder", "ModeOrder", read_ModeOrder,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "ModeOrder=" << mode_order_text(s.mode_order)
             << "\n## the order SHIFT and + walks through the modes (player, radio, audiobook in any order); SHIFT and - goes back; Settings -> GENERAL -> "
                "MODES -> Mode Order 1..3\n";
     }},
    {"AudioBookPath", nullptr, read_AudioBookPath, nullptr},
    {"PlaybackMode", "PlaybackMode", read_PlaybackMode,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "PlaybackMode=" << play_mode_name(s.play_mode) << "\n## list , loop , shuffle , stop , queue then stop\n"
             << "## with titles in the queue list becomes LQ (the queue in its order; locked: it loops; unlocked: it is played once, then playback stops) and "
                "shuffle becomes SQ (a random title of the queue, every title once per round); queue then stop plays it once. n always plays the next title in "
                "order, # picks a random one\n";
     }},
    {"video_lyrics", "VideoLyrics", read_video_lyrics,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "VideoLyrics=" << (s.video_lyrics == 1 ? "lyrics" : s.video_lyrics == 2 ? "both" : s.video_lyrics == 3 ? "translation" : "none") << "\n";
     }},
    {"video_cover", "VideoCover", read_video_cover,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "VideoCover=" << (s.video_cover == 1 ? "thumbnail" : s.video_cover == 2 ? "disk" : s.video_cover == 3 ? "fallback" : "cover") << "\n";
     }},
    {"video_size", "VideoSize", read_video_size,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "VideoSize=" << (s.video_size == 1 ? "cropped" : s.video_size == 2 ? "full" : s.video_size == 3 ? "framed" : "regular") << "\n";
     }},
    {"video_hardware_decoding", "VideoHardwareDecoding", read_video_hardware_decoding,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "VideoHardwareDecoding=" << tf(s.video_hw) << "\n";
     }},
    {"extra_window_bar", "ExtraWindowBar", read_extra_window_bar,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "ExtraWindowBar=" << s.window_bar << "\n";
     }},
    {"processing_threads", "ProcessingThreads", read_processing_threads,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "ProcessingThreads=" << (s.proc_threads <= 0 ? std::string("auto") : std::to_string(s.proc_threads)) << "\n";
     }},
    {"video_mp3", "VideoMp3", read_video_mp3,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "VideoMp3=" << tf(s.video_mp3)
             << "\n## yt-dlp mp3 from mp4: SEARCH YT also saves the sound of a downloaded video as an mp3 song in the download folder when no song is the "
                "target (CTRL+o in SEARCH YT changes it per download): true | false\n";
     }},
    {"video_clap", "VideoClap", read_video_clap,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "VideoClap="
             << (s.video_clap == 2       ? "none"
                     : s.video_clap == 0 ? "text note"
                                         : "clap")
             << "\n## Show Clap Loading: what shows while a video loads, in the small field and in the big video overlay: text note (\"video: starting ...\") "
                "| clap (a small clapperboard in the border colours) | none\n";
     }},
    {"video_round", "VideoRound", read_video_round,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "VideoRound=" << tf(s.video_round)
             << "\n## Rounded Corners: the corners of the video's picture are cut round like the corners of the UI (a track can have its own: individual video "
                "settings): true | false\n";
     }},
    {"video_base", "VideoBase", read_video_base,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "VideoBase=" << base_name(s.video_base)
             << "\n## the structure of the screen under the tube looks (CRT, VHS, Glitch, Quiet Glitch, Phosphor Green / Amber / Green Glow): scanlines | "
                "aperture grille | shadow mask | slot mask | clean (default) (a track can have its own: individual video settings)\n";
     }},
    {"video_fxc", "VideoEffectContrast", read_video_fxc,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "VideoEffectContrast=" << fxc_name(s.video_fxc)
             << "\n## how hard the blacks and whites of the photographic video looks are (Scanlines, CRT, VHS, Glitch, Quiet Glitch, Pixel, Gradient, Film, "
                "Silent Film, Interlace, Technicolor, LaserDisc): full (no softening: the deepest blacks) | reduced (default: the blacks lifted a little, the "
                "whites lowered a little) | low (blacks lifted more, whites lowered more: the shadows keep their detail). The palette and mask looks (Game "
                "Boy, Dither, CGA, ASCII, Neon Edge ...) need their hard blacks and are never touched; for Halftone CMYK and its High-Res version it is the "
                "strength of the print: full 100 %, reduced 70 %, low 50 % over the picture (a track can have its own: individual video settings)\n";
     }},
    {"video_dither", "VideoDither", read_video_dither,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "VideoDither=" << dither_name(s.video_dither)
             << "\n## the pattern of the dots where a look dithers (Game Boy, EGA 16, Dither B/W and Gradient) and where the picture is reduced to the 256 "
                "colours of a terminal's picture protocol (e.g. sixel): auto (each look's own) | blue noise | bayer 2x2 | bayer 4x4 | bayer 8x8 | interleaved "
                "noise (default) | golden ratio (a track can have its own: individual video settings)\n";
     }},
    {"video_chroma", "VideoChroma", read_video_chroma,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "VideoChroma=" << chroma_name(s.video_chroma)
             << "\n## chromatic aberration of the video's picture (red and blue pushed apart, more towards the corners; works with every effect): off | subtle "
                "| medium | strong\n";
     }},
    {"cover_chroma", "CoverChroma", read_cover_chroma,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "CoverChroma=" << chroma_name(s.cover_chroma)
             << "\n## chromatic aberration of a cover that shows its own colours (Just Cover, Cover Colors above 0, the ASCII looks): off | subtle | medium | "
                "strong\n";
     }},
    {"video_resolution", "VideoResolution", read_video_resolution,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "VideoResolution=" << video_res_name(s.video_res) << "\n";
     }},
    {"video_frame_rate", "VideoFrameRate", read_video_frame_rate,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "VideoFrameRate=" << (s.video_fps >= 60 ? 60 : 25) << "\n";
     }},
    {"video_buffer", "VideoBuffer", read_video_buffer,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "VideoBuffer=" << s.video_buffer << "\n";
     }},
    {"video_fx", "VideoFx", read_video_fx,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "VideoFx=" << video_fx_key(s.video_fx) << "\n";
     }},
    {"MilkDropDither", "MilkDropDither", read_MilkDropDither,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "MilkDropDither=" << dither_name(s.milkdrop_dither)
             << "\n## the pattern of the dots where the MilkDrop effect dithers (Game Boy, EGA 16, Dither B/W and Gradient) and where the picture is reduced "
                "to the 256 colours of a terminal's picture protocol (e.g. sixel): auto (default; each look's own) | blue noise | bayer 2x2 | bayer 4x4 | "
                "bayer 8x8 | interleaved noise | golden ratio -- its own, the video's pattern (VideoDither) belongs to the video\n";
     }},
    {"MilkDropEffect", "MilkDropEffect", read_MilkDropEffect,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "MilkDropEffect=" << video_fx_key(s.milkdrop_fx)
             << "\n## off (default) or a video effect name (as VideoFx=) -- an effect over the MilkDrop pictures, their own (the video's effect belongs to the "
                "track's video)\n";
     }},
    {"MilkDropAspectRatio", "MilkDropAspectRatio", read_MilkDropAspectRatio,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "MilkDropAspectRatio=" << milkdrop_ratio_name(s.milkdrop_ratio)
             << "\n## auto (default) , 1:1 , 5:4 , 4:3 , 3:2 , 16:10 , 16:9 , 2:1 , 21:9 -- the shape of the MilkDrop picture (with Aspect Correction on): the "
                "whole picture, never cropped, centred in its place with bars where it does not fill it; auto = the place's own shape but no wider than 16:9. "
                "Also the shape of the extra MilkDrop window\n";
     }},
    {"MilkDropSixelColors", "MilkDropSixelColors", read_MilkDropSixelColors,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "MilkDropSixelColors=" << (s.milkdrop_fixed_colors ? "fixed" : "adaptive")
             << "\n## adaptive (default) , fixed -- the colours of the MilkDrop pictures on Sixel (and Kitty at standard resolution): adaptive = up to 240 "
                "colours taken from each picture (smooth gradients, a little more CPU), fixed = the fixed 256-colour palette of the videos\n";
     }},
    {"video_full_lyrics", nullptr, read_video_full_lyrics, nullptr},
    {"VideoFullTranslation", nullptr, read_VideoFullTranslation, nullptr},
    {"VideoLayoutOsciStyle", "VideoLayoutOsciStyle", read_VideoLayoutOsciStyle,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "VideoLayoutOsciStyle=" << (s.vl_osci_style < 0 ? "default" : s.vl_osci_style == 1 ? "image" : "braille") << "\n";
     }},
    {"VideoLayoutSpectroStyle", "VideoLayoutSpectroStyle", read_VideoLayoutOsciStyle,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "VideoLayoutSpectroStyle=" << (s.vl_spec_style < 0 ? "default" : s.vl_spec_style == 1 ? "image" : "braille") << "\n";
     }},
    {"VideoLayoutOsciMode", "VideoLayoutOsciMode", read_VideoLayoutOsciStyle,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "VideoLayoutOsciMode=" << (s.vl_osci_mode < 0 ? "default" : s.vl_osci_mode == 1 ? "yt" : "xy") << "\n";
     }},
    {"VideoLayoutSpectroView", "VideoLayoutSpectroView", read_VideoLayoutOsciStyle,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "VideoLayoutSpectroView=" << (s.vl_spec_view < 0 ? "default" : s.vl_spec_view == 1 ? "waterfall" : "spectrogram") << "\n";
     }},
    {"VizOrder", nullptr, read_VizOrder, nullptr},
    {"Eliment_lyrics_placeholder_ball", nullptr, read_Eliment_lyrics_placeholder_ball, nullptr},
    {"Element_lyrics_placeholder_ball", nullptr, read_Eliment_lyrics_placeholder_ball, nullptr},
    {"lyric_viz", "LyricViz", read_lyric_viz,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "LyricViz=" << (s.lyric_viz == 1 ? "osci" : s.lyric_viz == 2 ? "spectro" : s.lyric_viz == 6 ? "chladni" : "sphere") << "\n";
     }},
    {"viz_default", "VizDefault", read_viz_default,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "VizDefault=" << viz_default_name(s.viz_default) << "\n";
     }},
    {"nolyrics_viz", "NoLyricsViz", read_nolyrics_viz,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "NoLyricsViz="
             << (s.nolyrics_viz == 1       ? "osci"
                     : s.nolyrics_viz == 2 ? "spectro"
                     : s.nolyrics_viz == 3 ? "none"
                     : s.nolyrics_viz == 4 ? "video"
                     : s.nolyrics_viz == 5 ? "milkdrop"
                     : s.nolyrics_viz == 6 ? "chladni"
                                           : "sphere")
             << "\n";
     }},
    {"novideo_viz", "NoVideoViz", read_novideo_viz,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "NoVideoViz="
             << (s.novideo_viz == 0       ? "sphere"
                     : s.novideo_viz == 1 ? "osci"
                     : s.novideo_viz == 2 ? "spectro"
                     : s.novideo_viz == 3 ? "none"
                     : s.novideo_viz == 5 ? "milkdrop"
                     : s.novideo_viz == 6 ? "chladni"
                                          : "lyrics")
             << "\n";
     }},
    {"osci_stereo", nullptr, read_osci_stereo, nullptr},
    {"lyrics_alignment", "LyricsAlignment", read_lyrics_alignment,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "LyricsAlignment=" << (s.lyrics_alignment == 1 ? "left" : s.lyrics_alignment == 2 ? "right" : "center") << "\n## center , left , right\n";
     }},
    {"lyrics_animation", nullptr, read_lyrics_animation, nullptr},
    {"seprator", nullptr, read_seprator, nullptr},
    {"separator", nullptr, read_seprator, nullptr},
    {"viz_style", nullptr, read_viz_style, nullptr},
    {"viz_bands", nullptr, read_viz_bands, nullptr},
    {"viz_density", nullptr, read_viz_density, nullptr},
    {"disk_color_gradient", nullptr, read_disk_color_gradient, nullptr},
    {"disk_rotation_speed", "DiskRotationSpeed", read_disk_rotation_speed,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "DiskRotationSpeed=" << s.disk_rotation_speed << "\n## 0.01x to 1.00x\n";
     }},
    {"focus_color", "ColorFocus", read_focus_color,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "ColorFocus=" << s.focus_color << "\n";
     }},
    {"BorderGradient", "BorderGradient", read_BorderGradient,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "BorderGradient=" << (s.border_smooth ? "smooth" : "rough") << "\n";
     }},
    {"border_gradient", nullptr, read_BorderGradient, nullptr},
    {"search_bg_color", "ColorSearchBg", read_search_bg_color,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "ColorSearchBg=" << s.search_bg_color << "\n";
     }},
    {"list_playing_bg_color", "ColorListPlayingBg", read_list_playing_bg_color,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "ColorListPlayingBg=" << s.list_playing_bg_color << "\n";
     }},
    {"queue_playing_bg_color", "ColorQueuePlayingBg", read_queue_playing_bg_color,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "ColorQueuePlayingBg=" << s.queue_playing_bg_color << "\n";
     }},
    {"bars_style", "VisualizerStyle", read_bars_style,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "VisualizerStyle=" << (s.bars_style == 1 ? "hifi" : "classic")
             << "\n## classic , hifi -- the spectrum bars under the meta data: classic, or Hi-Fi (a braille column per frequency step, stereo, at the "
                "program's frame rate)\n";
     }},
    {"hifi_resolution", "HifiResolution", read_hifi_resolution,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "HifiResolution=" << (s.hifi_resolution == 1 ? "rough" : "fine")
             << "\n## fine , rough -- Hi-Fi: a band per dot column, or per two dot columns\n";
     }},
    {"hifi_channels", "HifiChannels", read_hifi_channels,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "HifiChannels=" << (s.hifi_channels == 1 ? "mono" : "stereo")
             << "\n## stereo , mono -- Hi-Fi: the left channel on the left and the right one on the right (bass in the middle), or one mix across the width\n";
     }},
    {"hifi_scale", "HifiScale", read_hifi_scale,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "HifiScale="
             << (s.hifi_scale == 0       ? "full"
                     : s.hifi_scale == 2 ? "low"
                     : s.hifi_scale == 3 ? "very low"
                                         : "medium")
             << "\n## full , medium , low , very low -- Hi-Fi: the height of the bars (the lower, the lower the middle levels; the peaks stay visible)\n";
     }},
    {"hifi_fscale", "HifiFrequencyScale", read_hifi_fscale,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "HifiFrequencyScale="
             << (s.hifi_fscale == 0       ? "linear"
                     : s.hifi_fscale == 1 ? "logarithmic"
                     : s.hifi_fscale == 3 ? "bark"
                     : s.hifi_fscale == 4 ? "erb"
                                          : "mel")
             << "\n## linear , logarithmic , mel , bark , erb -- Hi-Fi: the frequency scale of the bars\n";
     }},
    {"hifi_adapt", "HifiAdapt", read_hifi_adapt,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "HifiAdapt=" << (s.hifi_adapt == 1 ? "on" : "off")
             << "\n## on , off -- Hi-Fi: adapts the height to the song (dense, compressed music with a full frequency range is lowered more)\n";
     }},
    {"hifi_split", "HifiSplit", read_hifi_split,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "HifiSplit=" << (s.hifi_split == 0 ? "remove" : "add")
             << "\n## add , remove -- Hi-Fi: an empty dot column between the left and the right channel\n";
     }},
    {"hifi_color", "HifiColor", read_hifi_color,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "HifiColor=" << (s.hifi_color == 1 ? "corresponding" : "gradient")
             << "\n## gradient , corresponding -- Hi-Fi: the bar colours from left to right, or the colours of the spectrogram by height\n";
     }},
    {"theme_name", nullptr, read_theme_name, nullptr},
    {"play_mode", nullptr, read_play_mode, nullptr},
    {"waveform_smooth", nullptr, read_waveform_smooth, nullptr},
    {"ConsoleVerbosity", "ConsoleVerbosity", read_ConsoleVerbosity,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "ConsoleVerbosity=" << (s.console_verbosity == 1 ? "verbose" : "basic") << "\n## basic , verbose\n";
     }},
    {"ReplaceEmoji", "ReplaceEmoji", read_ReplaceEmoji,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "ReplaceEmoji=" << (s.emoji_mode == 1 ? "safe" : s.emoji_mode == 2 ? "true" : "false") << "\n";
     }},
    {"NormalizeTargetLufs", "NormalizeTargetLufs", read_NormalizeTargetLufs,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "NormalizeTargetLufs=" << s.normalize_target_lufs << "\n";
     }},
    {"NormalizeMaxBoostDb", "NormalizeMaxBoostDb", read_NormalizeMaxBoostDb,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "NormalizeMaxBoostDb=" << s.normalize_max_boost_db << "\n";
     }},
    {"EqualizerBands", nullptr, read_EqualizerBands, nullptr},
    {"EqualizerPreset", nullptr, read_EqualizerPreset, nullptr},
    {"SidPlayLength", "SidPlayLength", read_SidPlayLength,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "SidPlayLength=" << s.sid_play_length << "\n## SID tunes (C64) are rendered by sidplayfp for this many seconds (10 .. 1800)\n";
     }},
    {"KaraokeLyricsSize", "KaraokeLyricsSize", read_KaraokeLyricsSize,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "KaraokeLyricsSize=" << s.karaoke_lyrics_size
             << "\n## karaoke overlay (k): lyrics size 1 (normal text) .. 5, SHIFT and + / SHIFT and - change it there\n";
     }},
    {"TranslateService", "TranslateService", read_TranslateService,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "TranslateService=" << s.translate_service << "\n## READ LYRICS (CTRL+L) translation service, picked with [t] there: google | mymemory\n";
     }},
    {"TranslateTo", "TranslateTo", read_TranslateTo,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "TranslateTo=" << s.translate_to
             << "\n## language the lyrics are translated INTO (a code such as en, de, fr, es ...), picked with [t] in READ LYRICS\n";
     }},
    {"TranslateFrom", "TranslateFrom", read_TranslateTo,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "TranslateFrom=" << s.translate_from
             << "\n## language OF the lyrics: auto = the service detects it, or a code such as de, ja ... (picked with [t])\n";
     }},
    {"TranslateUrl", nullptr, read_TranslateUrl, nullptr},
    {"TranslateKey", nullptr, read_TranslateUrl, nullptr},
    {"AutoSaveDelayInSec", "AutoSaveDelayInSec", read_AutoSaveDelayInSec,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "AutoSaveDelayInSec=" << s.autosave_delay_sec << "\n";
     }},
    {"AutoSaveChr", "AutoSaveChr", read_AutoSaveChr,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "AutoSaveChr=" << s.autosave_chr << "\n## exactly one character is used, even if you paste more\n";
     }},
    {"AutoSaveIndicatorType", "AutoSaveIndicatorType", read_AutoSaveIndicatorType,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "AutoSaveIndicatorType=" << (s.autosave_indicator_type == 1 ? "color" : "blink") << "\n## blink , color\n";
     }},
    {"AutoSaveC1", "AutoSaveC1", read_AutoSaveC1,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "AutoSaveC1=" << s.autosave_c1 << "\n";
     }},
    {"AutoSaveC2", "AutoSaveC2", read_AutoSaveC2,
     [](std::ostream& out, const Settings& s) {
         (void)s;
         out << "AutoSaveC2=" << s.autosave_c2 << "\n";
     }},
    {"LocalMusicPath", nullptr, read_LocalMusicPath, nullptr},
    {"local_music_path", nullptr, read_LocalMusicPath, nullptr},
    {"MilkDropExtraPresets", nullptr, read_MilkDropExtraPresets, nullptr},
    {"PlaylistsPath", nullptr, read_PlaylistsPath, nullptr},
    {"playlists_path", nullptr, read_PlaylistsPath, nullptr},
    {"PlaylistExportPath", nullptr, read_PlaylistExportPath, nullptr},
    {"playlist_export_path", nullptr, read_PlaylistExportPath, nullptr},
    {"PlaylistImportPath", nullptr, read_PlaylistImportPath, nullptr},
    {"playlist_import_path", nullptr, read_PlaylistImportPath, nullptr},
    {"ConversionExportPath", nullptr, read_ConversionExportPath, nullptr},
    {"conversion_export_path", nullptr, read_ConversionExportPath, nullptr},
    {"HistoryPath", nullptr, read_HistoryPath, nullptr},
    {"history_path", nullptr, read_HistoryPath, nullptr},
    {"DownloadFolder", nullptr, read_DownloadFolder, nullptr},
    {"download_folder", nullptr, read_DownloadFolder, nullptr},
};
const CustomSetting* find_custom_setting(const std::string& key) {
    for (const CustomSetting& e : kCustomSettings)
        if (key == e.key) return &e;
    return nullptr;
}
const CustomSetting* find_custom_written(const std::string& written) {
    for (const CustomSetting& e : kCustomSettings)
        if (e.written && written == e.written && e.write) return &e;
    return nullptr;
}
} // namespace

// Which custom entries write_settings() has written so far (each must be written exactly once: see write_settings()).
static thread_local std::set<const CustomSetting*>* g_custom_written = nullptr;
static void write_custom_setting(std::ostream& out, const Settings& s, const char* written) {
    const CustomSetting* e = find_custom_written(written);
    if (!e) return;
    if (g_custom_written) g_custom_written->insert(e);
    e->write(out, s);
}

static Settings load_from_config(const fs::path& path) {
    Settings s;
    bool have_viz_default = false; // no VizDefault= line (a config from before): start with the view it was left on
    bool focus_color_set = false; // no ColorFocus= line: the focus indicator follows the header color
    std::ifstream in(path, std::ios::binary);
    if (!in.is_open()) return s;

    // Skip a UTF-8 byte-order mark if one is present. Several Windows
    // editors (older Notepad, and some "Save As" dialogs even in current
    // versions) write one when saving as UTF-8, which would otherwise
    // land as three bytes glued onto the front of the first key on the
    // first line (e.g. "\xEF\xBB\xBFElimentDisk=true") and make it fail
    // to match anything below.
    {
        unsigned char bom[3] = {0, 0, 0};
        in.read(reinterpret_cast<char*>(bom), 3);
        std::streamsize got = in.gcount();
        // UTF-16 (either byte order) is the other thing a Windows editor's
        // "Save"/"Save As" can silently pick -- and unlike a UTF-8 BOM,
        // there's no way to transparently paper over it here: every ASCII
        // byte below is now followed by a NUL, so nothing would match and
        // the file would parse as entirely empty with no indication why.
        // Fail loudly and specifically instead.
        if (got >= 2 && ((bom[0] == 0xFF && bom[1] == 0xFE) || (bom[0] == 0xFE && bom[1] == 0xFF))) {
            throw std::runtime_error("this file is saved as UTF-16, not UTF-8 -- re-save it as UTF-8 "
                                     "(in Notepad: File > Save As > Encoding: UTF-8)");
        }
        if (!(got == 3 && bom[0] == 0xEF && bom[1] == 0xBB && bom[2] == 0xBF)) {
            in.clear();
            in.seekg(0);
        }
    }

    std::string line;
    while (std::getline(in, line)) {
        std::string t = trim_ws(line);
        if (t.empty() || t[0] == '#') continue;

        // Font block
        if (t.find("font_en") != std::string::npos && t.find('{') != std::string::npos) {
            parse_font_block(in, s);
            continue;
        }
        // About App text block
        if (t.find("ClassTextAboutApp") != std::string::npos && t.find('{') != std::string::npos) {
            skip_about_app_block(in);
            continue;
        }

        // Try "key : value" (element toggles)
        size_t colon = t.find(':');
        // Try "key == value" (colors, hotkeys, viz)
        size_t eq2 = t.find("==");
        // Try 'key="value"' (border chars)
        size_t eq1 = t.find('=');

        std::string key, value;

        if (eq2 != std::string::npos && (colon == std::string::npos || eq2 < colon)) {
            // "key == value" format
            key = trim_ws(t.substr(0, eq2));
            value = trim_ws(t.substr(eq2 + 2));
        } else if (colon != std::string::npos && (eq1 == std::string::npos || colon < eq1)) {
            // "key : value" format
            key = trim_ws(t.substr(0, colon));
            value = trim_ws(t.substr(colon + 1));
        } else if (eq1 != std::string::npos) {
            // "key=value" or 'key="value"' format
            key = trim_ws(t.substr(0, eq1));
            value = trim_ws(t.substr(eq1 + 1));
        } else {
            continue;
        }

        // --- New CamelCase config key names (current config.txt format) --
        // map straight onto the existing internal keys below, so the rest
        // of this loop doesn't need to change at all. Old-format keys
        // (still handled further down) keep working too, for anyone with
        // an existing config file.
        static const std::unordered_map<std::string, std::string> kKeyAliases = {
            {"ColorBorderTop", "border_color"},
            {"ColorBorderBottom", "border_color_bottom"},
            {"ColorDiskTop", "disk_color"},
            {"ColorDiskBottom", "disk_color_end"},
            {"ColorMetadataKey", "meta_key_color"},
            {"ColorMetadataVal", "meta_val_color"},
            {"ColorVizLeft", "visualizer_color"},
            {"ColorVizRight", "visualizer_color_end"},
            {"ColorProgressBarPlayed", "progress_played_color"},
            {"ColorProgressBarPending", "progress_remaining_color"},
            {"ColorSearchFg", "search_text_color"},
            {"ColorSearchBg", "search_bg_color"},
            {"ColorSearchInactiveFg", "search_inactive_text_color"},
            {"ColorSearchInactiveBg", "search_inactive_bg_color"},
            {"ColorListInactiveFg", "list_color"},
            {"ColorListInactiveBg", "list_inactive_bg_color"},
            {"ColorListPlayingFg", "list_playing_color"},
            {"ColorListPlayingBg", "list_playing_bg_color"},
            {"ColorListCursorFg", "list_cursor_color"},
            {"ColorListCursorBg", "list_cursor_bg_color"},
            {"ColorQueueInactiveFg", "queue_color"},
            {"ColorQueueInactiveBg", "queue_inactive_bg_color"},
            {"ColorQueuePlayingFg", "queue_playing_color"},
            {"ColorQueuePlayingBg", "queue_playing_bg_color"},
            {"ColorQueueCursorFg", "queue_cursor_color"},
            {"ColorQueueCursorBg", "queue_cursor_bg_color"},
            {"ColorLyricsInactiveFg", "inactive_line_color"},
            {"ColorLyricsInactiveBg", "inactive_line_bg_color"},
            {"ColorLyricsActiveLineFg", "active_line_color"},
            {"ColorLyricsActiveLineBg", "active_line_bg_color"},
            {"ColorLyricsActiveWordFg", "active_word_color"},
            {"ColorLyricsActiveWordBg", "active_word_bg_color"},
            {"ColorHeader", "header_color"},
            {"ColorLegend", "legend_color"},
            {"ColorLegendCommand", "legend_cmd_color"},
            {"ColorInfo", "info_color"},
            {"ColorTabCurrent", "tab_current_color"},
            {"ColorTabOther", "tab_other_color"},
            {"ColorChangeFg", "change_text_color"},
            {"ColorChangeBg", "change_bg_color"},
            {"ColorFocus", "focus_color"},
            {"MetaDataOnly", "meta_only"},
            {"ElimentDisk", "Eliment_disk"},
            {"ElimentDummyButtons", "Element_dummy_buttons"},
            {"ElimentQueue", "Eliment_queue"},
            {"ElimentWaveForm", "Eliment_waveform_progress_bar"},
            {"ElimentLyrics", "Eliment_lyrics"},
            {"VizLyricsField", "Eliment_vizfield"},
            {"LyricsPlaceholderBall", "Eliment_lyrics_placeholder_ball"},
            {"LyricViz", "lyric_viz"},
            {"NoLyricsViz", "nolyrics_viz"},
            {"VizDefault", "viz_default"},
            {"NoVideoViz", "novideo_viz"},
            {"VideoMode", "video_mode"},
            {"VideoHardwareDecoding", "video_hardware_decoding"},
            {"ProcessingThreads", "processing_threads"},
            {"ExtraWindowBar", "extra_window_bar"},
            {"VideoLyrics", "video_lyrics"},
            {"VideoAuto", "video_auto"},
            {"VideoCover", "video_cover"},
            {"VideoSize", "video_size"},
            {"VideoFx", "video_fx"},
            {"VideoResolution", "video_resolution"},
            {"VideoContrast", "video_contrast"},
            {"VideoColors", "video_colors"},
            {"VideoChroma", "video_chroma"},
            {"VideoDither", "video_dither"},
            {"VideoBase", "video_base"},
            {"VideoEffectContrast", "video_fxc"},
            {"VideoRound", "video_round"},
            {"VideoBrightness", "video_brightness"},
            {"VideoClap", "video_clap"},
            {"CoverChroma", "cover_chroma"},
            {"VideoBuffer", "video_buffer"},
            {"VideoFrameRate", "video_frame_rate"},
            {"VideoMp3", "video_mp3"},
            {"VideoFullLyrics", "video_full_lyrics"},
            {"VideoDownHeight", "video_down_height"},
            {"VideoView", "video_view"},
            {"Visualizer", "Eliment_visualizer"},
            {"VisualizerFluidity", "visualizer_fluidity"},
            {"DiskRotationSpeed", "disk_rotation_speed"},
            {"VisualizerDegradationSpeed", "visualizer_degradation_speed"},
            {"VisualizerViscosity", "visualizer_viscosity"},
            {"VisualizerStyle", "bars_style"},
            {"HifiResolution", "hifi_resolution"},
            {"HifiChannels", "hifi_channels"},
            {"HifiColor", "hifi_color"},
            {"HifiScale", "hifi_scale"},
            {"HifiAdapt", "hifi_adapt"},
            {"HifiFluidity", "hifi_fluidity"},
            {"HifiDegradationSpeed", "hifi_degradation"},
            {"HifiViscosity", "hifi_viscosity"},
            {"HifiFrequencyScale", "hifi_fscale"},
            {"HifiGain", "hifi_gain"},
            {"HifiRange", "hifi_range"},
            {"HifiSplit", "hifi_split"},
            {"LyricsAlignment", "lyrics_alignment"},
            {"LyricsAnimation", "lyrics_animation"},
            {"UpperLeftCorner", "upper_left_corner"},
            {"UpperRightCorner", "upper_right_corner"},
            {"BottomLeftCorner", "bottom_left_corner"},
            {"LowerRightCorner", "lower_right_corner"},
            {"Vertical", "vertical"},
            {"Horizontal", "horizontal"},
            {"Seprator", "seprator"},
            {"ListSeparator", "list_separator"},
        };
        if (osci_config_key(s, key, value)) continue;
        if (apply_simple_setting(s, key, value)) continue;
        if (spectro_profile_key(s, key, value)) continue;
        if (spectro_config_key(s.spectro, key, value)) continue;
        if (chladni_config_key(s.chladni, key, value)) continue;
        {
            auto it = kKeyAliases.find(key);
            if (it != kKeyAliases.end()) key = it->second;
        }
        // the keys with a reader of their own (kCustomSettings above)
        if (const CustomSetting* ce = find_custom_setting(key)) {
            ConfigRead r{s, key, value, have_viz_default, focus_color_set};
            ce->read(r);
            continue;
        }

        // --- Element toggles ---

        // --- Border characters ---

        // --- Visualizer tuning ---

        // --- Colors (ANSI 256,brightness format) ---
        auto set_color = [&](const std::string& k, const std::string& v, std::string& field) {
            if (key == k) {
                field = parse_ansi256_brightness(unquote(v));
                return true;
            }
            return false;
        };
        if (set_color("border", value, s.border_color)) continue;
        if (set_color("title", value, s.meta_val_color)) continue;
        if (set_color("meta_key", value, s.meta_key_color)) continue;
        if (set_color("meta_val", value, s.meta_val_color)) continue;
        if (set_color("header", value, s.header_color)) continue;
        if (set_color("progress", value, s.progress_played_color)) continue;
        if (set_color("progress_bg", value, s.progress_remaining_color)) continue;
        if (set_color("status", value, s.status_color)) continue;
        if (set_color("playlist", value, s.list_color)) continue;
        if (set_color("pl_active_fg", value, s.list_cursor_color)) continue;
        if (set_color("pl_active_bg", value, s.pl_active_bg_color)) continue;
        if (set_color("viz", value, s.visualizer_color)) continue;
        if (set_color("viz_left", value, s.viz_left_color)) continue;
        if (set_color("viz_center", value, s.viz_center_color)) continue;
        if (set_color("viz_right", value, s.viz_right_color)) continue;
        if (set_color("lyr_inactive", value, s.lyr_inactive_color)) continue;
        if (set_color("lyr_active_line", value, s.lyr_active_line_color)) continue;
        if (set_color("lyr_active_word", value, s.lyr_active_word_color)) continue;

        // --- Extended color fields (direct name=value for compatibility) ---

        // --- Console logging -------------------------------------------

        // --- Emoji handling ---------------------------------------------

        // --- Stereo ------------------------------------------------------

        // --- Loudness normalisation -------------------------------------

        // --- Equaliser ---------------------------------------------------

        // --- Autosave / session snapshot --------------------------------

        // --- Local music library paths ---
        // Each LocalMusicPath= line appends one directory.
        // A leading ~ is expanded to $HOME so users can write:
        //   LocalMusicPath=~/Music/Rock

        // --- More MilkDrop preset folders (Settings -> PATHS -> MILKDROP PRESET PATH): one folder a line, ~ is expanded ---

        // --- Playlists folder override ---
        // Each PlaylistsPath= line adds one folder, independent of
        // local_music_paths[0] (the first one is where playlists get
        // saved/deleted; all of them are searched when listing/loading).
        // Same ~ expansion as LocalMusicPath, above.

        // --- Download folder (single) ---
        // Where yt-dlp writes its output: one folder, not a list. Empty
        // stays empty on purpose -- an unset DownloadFolder means "the
        // built-in cache folder", and keeping it unset (rather than
        // materialising the default into the file) is what lets a changed
        // default take effect without rewriting anyone's config.txt.
        // Same ~ expansion as LocalMusicPath, above.

        // --- Hotkeys ---
        if (key.substr(0, 4) == "HKEY" || key.substr(0, 4) == "KHEY" || key.substr(0, 4) == "HKey") {
            s.hotkeys[key] = unquote(value);
            continue;
        }
    }

    if (!focus_color_set) s.focus_color = s.header_color;
    spectro_profiles_finish(s);
    s.mode_normalize();
    // The field starts with the default view. A config from before VizDefault existed starts with the view it was left on.
    if (!have_viz_default) s.viz_default = 4;
    if (s.viz_default <= 3) { // 4 = last used: the view the "." key left (ElimentLyrics / LyricViz) stays
        s.element_lyrics = s.viz_default == 3;
        if (s.viz_default < 3) s.lyric_viz = s.viz_default;
        s.video_view = false;
    } else if (s.viz_default == 5) { // video: the lyrics view with the picture (needs the Video mode, else it is just the lyrics)
        s.element_lyrics = true;
        s.video_view = true;
    } else if (s.viz_default == 6) { // MilkDrop: the field starts with the visuals (when they are switched on)
        s.element_lyrics = false;
        s.video_view = false;
        s.milkdrop_view = s.use_milkdrop;
    } else if (s.viz_default == 7) { // Chladni figures
        s.element_lyrics = false;
        s.video_view = false;
        if (s.use_chladni) s.lyric_viz = 6;
    }
    if (!s.video_mode) s.video_view = false;
    if (!s.element_lyrics) s.video_view = false;
    return s;
}

// =====================================================================
// Legacy settings.txt loader (for migration)
// =====================================================================

static Settings load_from_legacy(const fs::path& path) {
    Settings s;
    std::ifstream in(path);
    if (!in.is_open()) return s;

    std::unordered_map<std::string, std::string> kv;
    std::string line;
    while (std::getline(in, line)) {
        auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        kv[trim_ws(line.substr(0, eq))] = trim_ws(line.substr(eq + 1));
    }

    auto get = [&](const char* key, std::string& field) {
        if (kv.count(key)) field = kv[key];
    };
    auto get_int = [&](const char* key, int& field) {
        if (kv.count(key)) {
            if (const auto n_ = mousiki::parse_int(kv[key])) { field = *n_; }
        }
    };
    auto get_dbl = [&](const char* key, double& field) {
        if (kv.count(key)) {
            if (const auto n_ = mousiki::parse_double(kv[key])) { field = *n_; }
        }
    };

    get_int("visualizer_fluidity", s.visualizer_fluidity);
    get("disk_color", s.disk_color);
    get("disk_color_end", s.disk_color_end);
    get_dbl("disk_rotation_speed", s.disk_rotation_speed);
    get("border_color", s.border_color);
    get("active_line_color", s.active_line_color);
    get("active_word_color", s.active_word_color);
    get("inactive_line_color", s.inactive_line_color);
    get("progress_remaining_color", s.progress_remaining_color);
    get("progress_played_color", s.progress_played_color);
    get("list_color", s.list_color);
    get("list_playing_color", s.list_playing_color);
    get("list_cursor_color", s.list_cursor_color);
    get("queue_color", s.queue_color);
    get("queue_playing_color", s.queue_playing_color);
    get("button_color", s.button_color);
    get("visualizer_color", s.visualizer_color);
    get("visualizer_color_end", s.visualizer_color_end);
    get("theme_name", s.theme_name);
    get_int("play_mode", s.play_mode);
    if (kv.count("queue_visible")) s.element_queue = (kv["queue_visible"] == "1" || kv["queue_visible"] == "true");
    if (kv.count("waveform_smooth")) s.waveform_smooth = (kv["waveform_smooth"] == "1" || kv["waveform_smooth"] == "true");

    s.visualizer_fluidity = std::clamp(s.visualizer_fluidity, 1, 10);
    s.play_mode = s.play_mode == 5 ? 2 : std::clamp(s.play_mode, 0, 4);
    return s;
}

// =====================================================================
// Public load/save
// =====================================================================

std::string read_start_mode() {
    std::ifstream in(config_path());
    std::string line, mode = "player";
    while (std::getline(in, line)) {
        if (line.compare(0, 10, "StartMode=") != 0) continue;
        std::string v = trim_ws(unquote(line.substr(10)));
        for (char& c : v) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        mode = (v == "radio") ? "radio" : (v == "audiobook") ? "audiobook" : "player";
    }
    // a mode that is switched off cannot be the start mode: the first one that is on takes over
    const ModeConfig mc = read_mode_config();
    const int m = mode_index(mode);
    if (m >= 0 && !mc.use[m])
        for (int i = 0; i < 3; ++i)
            if (mc.use[mc.order[i]]) {
                mode = kModeNames[mc.order[i]];
                break;
            }
    return mode;
}

bool read_black_background() {
    std::ifstream in(config_path());
    std::string line;
    while (std::getline(in, line)) {
        if (line.compare(0, 16, "BlackBackground=") != 0) continue;
        std::string v = trim_ws(line.substr(16));
        for (char& c : v) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return !(v == "false" || v == "0" || v == "off" || v == "no");
    }
    return true;
}

RemoteAppConfig read_remote_app() {
    RemoteAppConfig rc;
    std::ifstream in(config_path());
    std::string line;
    while (std::getline(in, line)) {
        const size_t eq = line.find('=');
        if (line.empty() || line[0] == '#' || eq == std::string::npos) continue;
        const std::string k = trim_ws(line.substr(0, eq));
        std::string v = trim_ws(unquote(line.substr(eq + 1)));
        if (k == "RemoteApp") {
            for (char& ch : v) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
            rc.enabled = v == "true" || v == "1" || v == "on" || v == "yes";
        } else if (k == "RemoteAppPort") {
            const int pt = mousiki::atoi_safe(v.c_str());
            if (pt >= 1024 && pt <= 65535) rc.port = pt;
        } else if (k == "RemoteAppPin") rc.pin = v;
        else if (k == "RemoteAppHosts") rc.hosts = v;
        else if (k == "RemoteAppCli") {
            for (char& ch : v) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
            rc.cli = v == "true" || v == "1" || v == "on" || v == "yes";
        } else if (k == "RemoteAppSharedRange") {
            for (char& ch : v) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
            rc.shared = v == "true" || v == "1" || v == "on" || v == "yes";
        }
    }
    return rc;
}

bool write_remote_app(RemoteAppConfig& rc) {
    if (rc.enabled && rc.pin.empty()) {
        std::random_device rd;
        std::uniform_int_distribution<int> d(0, 999999);
        char b[8];
        std::snprintf(b, sizeof b, "%06d", d(rd));
        rc.pin = b;
    }
    const fs::path p = config_path();
    std::vector<std::string> lines;
    {
        std::ifstream in(p);
        std::string line;
        while (std::getline(in, line)) lines.push_back(line);
    }
    const std::pair<std::string, std::string> want[3] = {
        {"RemoteApp", rc.enabled ? "true" : "false"}, {"RemoteAppPort", std::to_string(rc.port)}, {"RemoteAppPin", rc.pin}};
    for (const auto& [k, v] : want) {
        bool done = false;
        for (auto& l : lines) {
            const size_t eq = l.find('=');
            if (!done && !l.empty() && l[0] != '#' && eq != std::string::npos && trim_ws(l.substr(0, eq)) == k) {
                l = k + "=" + v;
                done = true;
            }
        }
        if (!done) lines.push_back(k + "=" + v);
    }
    std::error_code ec;
    fs::create_directories(p.parent_path(), ec);
    std::string text;
    for (const auto& l : lines) text += l + "\n";
    return write_text_atomic(p, text);
}

bool read_share_profiles() {
    std::ifstream in(config_path());
    std::string line;
    while (std::getline(in, line)) {
        if (line.compare(0, 14, "ShareProfiles=") != 0) continue;
        std::string v = trim_ws(unquote(line.substr(14)));
        for (char& ch : v) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        return v == "true" || v == "1" || v == "on" || v == "yes";
    }
    return false;
}

bool read_update_check() {
    std::ifstream in(config_path());
    std::string line;
    while (std::getline(in, line)) {
        if (line.compare(0, 12, "UpdateCheck=") != 0) continue;
        std::string v = trim_ws(unquote(line.substr(12)));
        for (char& ch : v) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        return !(v == "false" || v == "0" || v == "off" || v == "no");
    }
    return true;
}

bool read_media_keys() {
    std::ifstream in(config_path());
    std::string line;
    while (std::getline(in, line)) {
        if (line.compare(0, 10, "MediaKeys=") != 0) continue;
        std::string v = trim_ws(unquote(line.substr(10)));
        for (char& ch : v) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        return !(v == "false" || v == "0" || v == "off" || v == "no");
    }
    return true;
}

bool read_player_viz(VizPrefs& out) {
    std::error_code ec;
    if (!fs::exists(config_path(), ec)) return false;
    const Settings s = load_settings();
    out.take_shared_from(s); // (keeps out's own grid colour)
    return true;
}

bool write_player_viz(const VizPrefs& v) {
    std::error_code ec;
    if (!fs::exists(config_path(), ec)) return false;
    Settings s = load_settings();
    s.take_shared_from(v); // (keeps the player's own grid colour)
    save_settings(s);
    return true;
}

bool write_latin_letters(bool on) {
    const std::string want = std::string("LatinLetters=") + (on ? "true" : "false");
    const fs::path p = config_path();
    std::error_code ec;
    if (!fs::exists(p, ec)) return false; // the player owns config.txt: nothing to keep yet
    std::vector<std::string> lines;
    {
        std::ifstream in(p);
        std::string line;
        while (std::getline(in, line)) lines.push_back(line);
    }
    bool done = false;
    for (auto& l : lines)
        if (!done && l.compare(0, 13, "LatinLetters=") == 0) {
            l = want;
            done = true;
        }
    if (!done) lines.push_back(want);
    std::string text;
    for (const auto& l : lines) text += l + "\n";
    return write_text_atomic(p, text);
}

bool write_start_mode(const std::string& mode) {
    const std::string want = std::string("StartMode=") + (mode == "radio" ? "radio" : "player");
    const fs::path p = config_path();
    std::vector<std::string> lines;
    {
        std::ifstream in(p);
        std::string line;
        while (std::getline(in, line)) lines.push_back(line);
    }
    bool done = false;
    for (auto& l : lines)
        if (!done && l.compare(0, 10, "StartMode=") == 0) {
            l = want;
            done = true;
        }
    if (!done) lines.push_back(want);
    std::error_code ec;
    fs::create_directories(p.parent_path(), ec);
    std::string text;
    for (const auto& l : lines) text += l + "\n";
    return write_text_atomic(p, text);
}

// A config.txt from before "ColorCodes=palette": 30-37 / 90-97 in text fields and 40-47 / 100-107 in background fields were plain
// 16-colour terminal codes. They become the palette numbers that look the same (black = 16, since 0 means "no colour").
// The ends of colour fades (disk, visualizer) were always palette numbers and stay.
static void migrate_legacy_colors(Settings& s) {
    using themes::ColorRole;
    for (std::string* f : {&s.border_color,
                           &s.border_color_bottom,
                           &s.meta_key_color,
                           &s.meta_val_color,
                           &s.progress_played_color,
                           &s.progress_remaining_color,
                           &s.progress_timestamp_color,
                           &s.search_text_color,
                           &s.search_inactive_text_color,
                           &s.list_color,
                           &s.list_playing_color,
                           &s.list_cursor_color,
                           &s.queue_color,
                           &s.queue_playing_color,
                           &s.queue_cursor_color,
                           &s.inactive_line_color,
                           &s.active_line_color,
                           &s.active_word_color,
                           &s.header_color,
                           &s.legend_color,
                           &s.legend_cmd_color,
                           &s.info_color,
                           &s.tab_current_color,
                           &s.tab_other_color,
                           &s.change_text_color,
                           &s.focus_color,
                           &s.button_color,
                           &s.status_color,
                           &s.lyr_inactive_color,
                           &s.lyr_active_line_color,
                           &s.lyr_active_word_color})
        *f = themes::legacy_to_palette(*f, ColorRole::Text);
    for (std::string* f : {&s.search_bg_color, &s.search_inactive_bg_color, &s.list_inactive_bg_color, &s.list_playing_bg_color, &s.list_cursor_bg_color,
                           &s.queue_inactive_bg_color, &s.queue_playing_bg_color, &s.queue_cursor_bg_color, &s.inactive_line_bg_color, &s.active_line_bg_color,
                           &s.active_word_bg_color, &s.change_bg_color, &s.pl_active_bg_color})
        *f = themes::legacy_to_palette(*f, ColorRole::Background);
}

// A config.txt that cannot be parsed is replaced by the next save: the file as it was is kept beside it first.
static void keep_unreadable_config(const fs::path& cfg) {
    std::error_code ec;
    fs::path kept = cfg;
    kept += ".unreadable";
    fs::copy_file(cfg, kept, fs::copy_options::overwrite_existing, ec);
    if (ec) return;
    fs::permissions(kept, fs::perms::owner_read | fs::perms::owner_write, fs::perm_options::replace, ec); // (it may hold the PIN)
    std::cerr << "A copy of your file is kept as " << path_utf8(kept) << "; fix it and copy it back.\n";
}

Settings load_settings() {
    fs::path cfg = config_path();
    std::error_code ec;

    Settings s;
    bool loaded_ok = false;
    if (fs::exists(cfg, ec)) {
        // Defensive: load_from_config() is a hand-written parser that
        // has to tolerate a human editing config.txt directly -- and a
        // hand edit can introduce anything from a stray character to a
        // whole different text encoding (Windows Notepad, in particular,
        // silently re-saves as UTF-16 unless told otherwise, which turns
        // every ASCII byte into byte+NUL and would previously make the
        // app disappear with no explanation, indistinguishable from any
        // other startup failure). Whatever load_from_config() throws (or
        // whatever we throw ourselves, below) is caught here and reported
        // instead of propagating out of App's constructor -- config.txt
        // is meant to be hand-edited, so a bad edit should fall back to
        // defaults with a visible reason, never take the whole app down.
        try {
            s = load_from_config(cfg);
            loaded_ok = true;
        } catch (const std::exception& e) {
            std::cerr << "mousiki: couldn't parse " << path_utf8(cfg) << " (" << e.what() << ") -- using defaults for this session.\n";
            keep_unreadable_config(cfg);
            s = Settings();
        } catch (...) {
            std::cerr << "mousiki: couldn't parse " << path_utf8(cfg) << " -- using defaults for this session.\n";
            keep_unreadable_config(cfg);
            s = Settings();
        }
    } else if (fs::exists(legacy_settings_path(), ec)) {
        // Migrate from legacy format
        s = load_from_legacy(legacy_settings_path());
    }
    // else: all defaults

    apply_default_hotkeys(s);
    bool resave = false;
    if (!s.colors_palette) {
        // An older config.txt: convert its colours, and write the file once so that it carries the marker from now on (otherwise a
        // palette number typed by hand later would be converted again).
        migrate_legacy_colors(s);
        s.colors_palette = true;
        resave = loaded_ok;
    }
    if (!s.base_default_clean) {
        // A config.txt from before "clean" was the default Base Layer holds the old default (scanlines) as a value it saved by itself, so it
        // is read as clean this once; the file is written again with VideoBaseDefault=clean, and from then on a Base Layer chosen (or typed by
        // hand) stays.
        if (loaded_ok) {
            s.video_base = kBaseLayers - 1;
            resave = true;
        }
        s.base_default_clean = true;
    }
    if (resave) save_settings(s);
    return s;
}

static void write_settings_body(std::ostream& out, const Settings& s) {
    out << "# Mousiki Configuration File\n";
    out << config_stamp_line() << "  (the first save by a newer version keeps the previous file as config.txt.bak)\n";
    out << "# Location: $HOME/.config/mousiki/config.txt\n";
    out << "\n";

    out << "##-------------------------------------------\n";
    out << "##              PANEL 1: COLORS\n";
    out << "##-------------------------------------------\n\n";
    out << "# Colour numbers are numbers of the 256-colour terminal palette (1-255) in every field; 0 or empty = no colour (the terminal's own).\n";
    out << "# 16-255 look the same in every terminal; 1-15 are the terminal's 16 base colours and change with its colour scheme (10 is green in CMD, maybe "
           "yellow in yours).\n";
    out << "ColorCodes=palette\n\n";
    out << "# Frame & Controls\n";
    write_simple_setting(out, s, "ColorBorderTop");
    write_simple_setting(out, s, "ColorBorderBottom");
    out << "# BorderGradient: smooth = the frame fades line by line from the top to the bottom colour, rough = only the bottom border line has the bottom "
           "colour\n";
    write_custom_setting(out, s, "BorderGradient");
    write_simple_setting(out, s, "ColorDiskTop");
    write_simple_setting(out, s, "ColorDiskBottom");
    write_simple_setting(out, s, "ColorMetadataKey");
    write_simple_setting(out, s, "ColorMetadataVal");
    write_simple_setting(out, s, "ColorVizLeft");
    write_simple_setting(out, s, "ColorVizRight");
    write_simple_setting(out, s, "ColorProgressBarPlayed");
    write_simple_setting(out, s, "ColorProgressBarPending");
    out << "\n# Section headers (the REFERENCE tab's category titles and the\n";
    out << "# LOCAL PATH / DOWNLOAD PATH / PLAYLIST PATH titles on the PATHS tab) -- 0 = no color, plain bold text\n";
    write_simple_setting(out, s, "ColorHeader");
    out << "\n# Key command legends (the grey hint lines such as \"[ESC] close\" in the Settings, the big\n";
    out << "# list / queue overlays, the playlist / meta editor and the history) -- 0 = terminal default\n";
    write_simple_setting(out, s, "ColorLegend");
    out << "# ... and the descriptions behind those keys (\"Close\" in \"[ESC] Close\")\n";
    write_simple_setting(out, s, "ColorLegendCommand");
    out << "# The info row at the bottom of the main screen (title, artist ... of the highlighted track, then the legend of the big menus)\n";
    write_simple_setting(out, s, "ColorInfo");
    write_simple_setting(out, s, "ColorTabCurrent");
    write_simple_setting(out, s, "ColorTabOther");
    out << "\n# \"This field is actively being typed into\" (a PATHS row, a hex colour value, a\n";
    out << "# hotkey, a meta editor tag) -- 0 = terminal default\n";
    write_simple_setting(out, s, "ColorChangeFg");
    write_simple_setting(out, s, "ColorChangeBg");
    out << "\n# Pane focus indicator (the little triangle after the title of the pane that has the keys) -- 0 = plain bold\n";
    write_custom_setting(out, s, "ColorFocus");
    out << "\n# Search bar: typed query (highlighted behind the query text only) and the idle bar\n# (empty FG = same as List Inactive; empty BG = none)\n";
    write_simple_setting(out, s, "ColorSearchFg");
    write_custom_setting(out, s, "ColorSearchBg");
    write_simple_setting(out, s, "ColorSearchInactiveFg");
    write_simple_setting(out, s, "ColorSearchInactiveBg");
    out << "\n# List\n";
    write_simple_setting(out, s, "ColorListInactiveFg");
    write_simple_setting(out, s, "ColorListInactiveBg");
    write_simple_setting(out, s, "ColorListPlayingFg");
    write_custom_setting(out, s, "ColorListPlayingBg");
    write_simple_setting(out, s, "ColorListCursorFg");
    write_simple_setting(out, s, "ColorListCursorBg");
    out << "\n# Queue\n";
    write_simple_setting(out, s, "ColorQueueInactiveFg");
    write_simple_setting(out, s, "ColorQueueInactiveBg");
    write_simple_setting(out, s, "ColorQueuePlayingFg");
    write_custom_setting(out, s, "ColorQueuePlayingBg");
    write_simple_setting(out, s, "ColorQueueCursorFg");
    write_simple_setting(out, s, "ColorQueueCursorBg");
    out << "\n# Lyrics\n";
    write_simple_setting(out, s, "ColorLyricsInactiveFg");
    write_simple_setting(out, s, "ColorLyricsInactiveBg");
    write_simple_setting(out, s, "ColorLyricsActiveLineFg");
    write_simple_setting(out, s, "ColorLyricsActiveLineBg");
    write_simple_setting(out, s, "ColorLyricsActiveWordFg");
    write_simple_setting(out, s, "ColorLyricsActiveWordBg");
    out << "\n";

    out << "##-------------------------------------------\n";
    out << "##              PANEL 2: GENERAL\n";
    out << "##-------------------------------------------\n\n";
    write_simple_setting(out, s, "ElimentDisk");
    write_simple_setting(out, s, "ElimentDiskBorder");
    write_simple_setting(out, s, "SharpCorners");
    write_simple_setting(out, s, "ThickBorders");
    write_simple_setting(out, s, "TopPaneStyle");
    write_custom_setting(out, s, "LatinLetters");
    write_custom_setting(out, s, "LyricsNameVariants");
    write_custom_setting(out, s, "LatinMacrons");
    write_custom_setting(out, s, "LatinWo");
    write_custom_setting(out, s, "LyricsBetterSource");
    write_simple_setting(out, s, "LatinNameLookup");
    write_custom_setting(out, s, "LatinHanziDefault");
    write_simple_setting(out, s, "AlbumCover");
    write_custom_setting(out, s, "CoverMode");
    write_simple_setting(out, s, "CoverContrast");
    write_simple_setting(out, s, "CoverBrightness");
    write_simple_setting(out, s, "CoverColors");
    write_simple_setting(out, s, "CoverGradientSaturation");
    write_simple_setting(out, s, "DiskVividness");
    write_simple_setting(out, s, "WaveformVividness");
    write_simple_setting(out, s, "ScopeVividness");
    write_simple_setting(out, s, "SpectrogramVividness");
    write_simple_setting(out, s, "BarsVividness");
    write_simple_setting(out, s, "VolumeBarVividness");
    write_simple_setting(out, s, "CoverVividness");
    write_simple_setting(out, s, "BulkAddSave");
    write_simple_setting(out, s, "BulkAddVideo");
    write_custom_setting(out, s, "CoverChroma");
    write_custom_setting(out, s, "CoverSearch");
    write_simple_setting(out, s, "ElimentDummyButtons");
    write_simple_setting(out, s, "ElimentQueue");
    write_simple_setting(out, s, "ElimentWaveForm");
    write_custom_setting(out, s, "VolumeIndicator");
    write_simple_setting(out, s, "VolumeGradient");
    write_simple_setting(out, s, "VizLyricsField");
    out << "## false = no Viz/Lyrics field right of the meta data at all (the meta data take its width; no lyrics are fetched for it)\n";
    write_simple_setting(out, s, "ElimentLyrics");
    out << "## true = the field shows the lyrics (needs UseLyrics=true), false = it shows the visual of LyricViz. The \".\" key switches it.\n";
    write_custom_setting(out, s, "LyricViz");
    out << "## sphere = the audio-reactive ball | osci = the oscilloscope (both drawn in the VIZ colors) | spectro = the spectrogram | chladni = Chladni "
           "figures\n";
    out << "## (LyricViz and ElimentLyrics are where the \".\" key left the field; the next start begins with VizDefault, see below; VizDefault=last keeps "
           "them.)\n";
    write_custom_setting(out, s, "VizDefault");
    out << "## The view the field starts with when Mousiki opens: sphere | osci | spectro | lyrics | video | milkdrop | chladni (video and milkdrop when the "
           "Video mode / MilkDrop are on) | last (= the view it was left on, \"last used\" in Settings -> ANIMA/VIZ -> Lyrics/Viz Default)\n";
    write_custom_setting(out, s, "VideoLyrics");
    out << "## Include Lyrics (the & overlay): none | lyrics | both (lyrics + translation) | translation = what is shown under the video's picture (true / "
           "false of older versions still work)\n";
    out << "## (with a translation shown, the last row under the picture is used first, then the lyric block grows upwards: the picture gets smaller)\n";
    write_simple_setting(out, s, "VideoAuto");
    write_simple_setting(out, s, "BigVideoMilkdropNoVideo");
    out << "## true = a track that has a video switches the field to the video view, a track without one to the Lyrics/Viz Default view\n";
    write_custom_setting(out, s, "VideoCover");
    out << "## cover = the disk shows the track's cover; thumbnail = a frame of the track's video (the cover, then the disk, when it has no video); disk = a "
           "track with a video shows the plain disk (no cover, no thumbnail)\n";
    write_custom_setting(out, s, "VideoSize");
    out << "## the video's picture in the small field: regular = the whole picture | cropped = two columns cut off each side | full = fills the field (the "
           "oscilloscope's space), cropped to fit, the lyric line as a small black box over it\n";
    write_custom_setting(out, s, "VideoFx");
    out << "## a retro effect on the video's picture (small field and full screen): off | scanlines | crt | vhs | laserdisc | interlace | glitch | quiet "
           "glitch | phosphor green | phosphor green glow | phosphor amber | thermal | vector | neon edge | neon edge gradient | film | silent film | "
           "technicolor | risograph | halftone | halftone cmyk | halftone cmyk high-res | dither b/w | dither gradient | pixel | gradient | game boy high-res "
           "(+ gradient, b/w) | game boy low-res (+ gradient, b/w) | ega 16 | cga | zx spectrum | amstrad cpc | c64 | amiga ham | teletext | teletext high-res "
           "| ascii | ascii high-res\n";
    write_simple_setting(out, s, "VideoEffectOn");
    write_simple_setting(out, s, "VideoContrast");
    write_simple_setting(out, s, "VideoBrightness");
    write_simple_setting(out, s, "VideoColors");
    write_simple_setting(out, s, "VideoGradientSaturation");
    write_simple_setting(out, s, "VideoGradientVividness");
    write_custom_setting(out, s, "VideoRound");
    write_custom_setting(out, s, "VideoClap");
    write_custom_setting(out, s, "VideoChroma");
    write_custom_setting(out, s, "VideoBase");
    out << "VideoBaseDefault=clean\n## set by Mousiki, leave it as it is: it tells a newer version that this file knows clean as the default Base Layer (a "
           "file without this line, from before that, has its VideoBase read as clean once)\n";
    write_custom_setting(out, s, "VideoEffectContrast");
    write_custom_setting(out, s, "VideoDither");
    write_custom_setting(out, s, "VideoResolution");
    out << "## the sharpness of the video's picture: standard (up to 640 px wide, Sixel 480; the soft look) | high (1280 px, Sixel 720; Kitty in true colour) "
           "| full (1920 px, Sixel 960; Kitty in true colour). Wider pictures need more of the terminal and the processor\n";
    write_custom_setting(out, s, "VideoFrameRate");
    out << "## pictures a second the video is decoded at: 25 (every video at 25, as it always was: light on the processor and the terminal; a 30 fps video "
           "loses every sixth picture) | 60 (the video's own rate, up to 60: smoother motion for 30, 50 and 60 fps videos, up to 2.4 times the decoding, "
           "effect and terminal work; the buffer holds fewer seconds)\n";
    write_custom_setting(out, s, "VideoHardwareDecoding");
    out << "## true | false (default false) -- the video is decoded by the graphics card where the system and the video allow it (ffmpeg -hwaccel auto; the "
           "processor does the rest as before). Takes effect with the next video or seek. Helps most with large H.264 / HEVC videos; if a video shows garbage "
           "or green pictures, set it to false\n";
    write_custom_setting(out, s, "ExtraWindowBar");
    out << "## always (default: the system's title bar and border on the extra windows: oscilloscope, spectrogram, MilkDrop, Chladni, video) | auto (no bar; "
           "it comes when the mouse touches the top edge of a window and goes when the mouse leaves) | never (no bar at all: ESC or Q close, F is the full "
           "screen). Without a bar a click on the picture and a drag moves the window, and its edges resize it (in auto mode not the top edge). Takes effect "
           "with the next window you open.\n";
    write_custom_setting(out, s, "ProcessingThreads");
    out << "## auto (default: half of the processor's cores, at most 4) | 1 .. 16 -- how many threads share the work on the video (the picture's looks and "
           "effects, the Sixel encoding, the ffmpeg decoder). More cores smooth a video on a busy machine; the sound is never held back by it. "
           "(MOUSIKI_FX_THREADS= in the environment overrides it)\n";
    write_custom_setting(out, s, "VideoBuffer");
    out << "## megabytes of decoded video frames kept ahead of the picture: 8 | 16 | 32 | 64 | 128 | 256 (a wider picture holds fewer seconds in it)\n";
    write_custom_setting(out, s, "VideoMp3");
    write_simple_setting(out, s, "VideoLayout");
    out << "## the layout of the full screen video (SHIFT+UP / SHIFT+DOWN there): 0 video | 1 video + oscilloscope | 2 video + spectrogram | 3 video + "
           "oscilloscope + spectrogram | 4 quartet (oscilloscope top left, MilkDrop top right, video bottom left, spectrogram bottom right; needs MilkDrop)\n";
    write_custom_setting(out, s, "VideoFullSource");
    write_simple_setting(out, s, "VideoFullMilkDropLayout");
    out << "## its layout with MilkDrop (SHIFT+UP / SHIFT+DOWN there): 0 MilkDrop | 1 MilkDrop + oscilloscope | 2 MilkDrop + oscilloscope + spectrogram | 3 "
           "quartet | 4 video + MilkDrop\n";
    write_custom_setting(out, s, "VideoLayoutOsciStyle");
    write_custom_setting(out, s, "VideoLayoutOsciMode");
    write_custom_setting(out, s, "VideoLayoutSpectroStyle");
    write_custom_setting(out, s, "VideoLayoutSpectroView");
    out << "## the oscilloscope's and the spectrogram's own picture style (braille | image) and version (XY | YT, spectrogram | waterfall) in those layouts; "
           "default = as in their options (SHIFT+o / SHIFT+i)\n";
    write_simple_setting(out, s, "VideoLayoutScales");
    out << "## the grid of the oscilloscope and the scales of the spectrogram in those layouts (SHIFT+g there)\n";
    write_simple_setting(out, s, "VideoDownHeight");
    out << "## the highest picture height of a video that Search YT downloads (into <download folder>/video_down)\n";
    write_simple_setting(out, s, "VideoMode");
    out << "## true = video files (mp4, mkv, mov, avi, webm ...) are listed too and the \"video\" view joins the \".\" cycle after the lyrics: it plays the "
           "picture of the track's video in the field with the current lyric line under it. HKeyVideo (\"&\" = SHIFT+6 on a German keyboard, SHIFT+y "
           "elsewhere) switches it.\n";
    write_simple_setting(out, s, "VideoView");
    out << "## true = the field is on the video view right now (VizDefault=last keeps it; VizDefault=video starts with it)\n";
    write_custom_setting(out, s, "NoVideoViz");
    out << "## what the video view shows while the track has no video: lyrics, sphere, osci, spectro, milkdrop or none\n";
    write_custom_setting(out, s, "NoLyricsViz");
    out << "## What the field shows while the lyrics view is on but no lyrics are available (sphere | osci | spectro | none | video | milkdrop).\n";
    out << "## Picking one turns its \"Use ...\" switch below on; switching that off again moves this pick to the next visual that is on.\n";
    write_simple_setting(out, s, "UseLyrics");
    write_simple_setting(out, s, "BookForceNote");
    write_simple_setting(out, s, "MultiViz");
    write_simple_setting(out, s, "MultiVizMain");
    write_simple_setting(out, s, "MultiViz2");
    write_simple_setting(out, s, "MultiViz3");
    write_simple_setting(out, s, "UseOscilloscope");
    write_simple_setting(out, s, "UseSpectrogram");
    write_simple_setting(out, s, "UseChladni");
    write_simple_setting(out, s, "UseSphere");
    for (const char* k : {"UseMilkDrop",
                          "MilkDropView",
                          "MilkDropPresets",
                          "MilkDropDefaultPreset",
                          "MilkDropGpu",
                          "MilkDropFrameRate",
                          "MilkDropResolution",
                          "MilkDropWindowResolution",
                          "MilkDropPresetDuration",
                          "MilkDropAuto",
                          "MilkDropAutoVideoWas",
                          "MilkDropShuffle",
                          "MilkDropShuffleFavourites",
                          "MilkDropHardCutSensitivity",
                          "MilkDropHardCuts",
                          "MilkDropHardCutInterval",
                          "MilkDropLockPreset",
                          "MilkDropTransition",
                          "MilkDropShowName",
                          "MilkDropAspectCorrection",
                          "MilkDropMeshDetail",
                          "MilkDropDurationVariance",
                          "MilkDropCleanStart",
                          "MilkDropBrightness",
                          "MilkDropSaturation",
                          "MilkDropContrast",
                          "MilkDropShuffleFolder"})
        write_simple_setting(out, s, k);
    write_custom_setting(out, s, "MilkDropEffect");
    write_simple_setting(out, s, "MilkDropEffectOn");
    write_custom_setting(out, s, "MilkDropDither");
    write_custom_setting(out, s, "MilkDropAspectRatio");
    write_custom_setting(out, s, "MilkDropSixelColors");
    out << "## false = left out of the lyrics area: not in the \".\" cycle. The windows\n";
    out << "## (SHIFT+8 spectrogram, SHIFT+9 oscilloscope) and the full screen (SHIFT+u) work either way.\n";
    {
        static const char* const viz_names[7] = {"sphere", "osci", "spectro", "lyrics", "video", "milkdrop", "chladni"};
        out << "VizOrder=";
        for (int i = 0; i < 7; ++i) out << (i ? "," : "") << viz_names[std::clamp(s.viz_order[i], 0, 6)];
        out << "\n## the order of the views when you press \".\" (sphere, osci, spectro, lyrics, video, milkdrop, chladni in any order); set it on Settings -> "
               "ANIMA/VIZ -> Viz Order 1..7\n";
    }
    osci_config_write(out, s, "##");
    spectro_config_write(out, s.spectro, "##");
    chladni_config_write(out, s.chladni, "##");
    spectro_profiles_write(out, s, "##");
    out << "## Tune all of these live with SHIFT+o in the main UI\n";
    write_simple_setting(out, s, "Visualizer");
    write_simple_setting(out, s, "MetaDataOnly");
    out << "## true  = the (search-)lists show embedded metadata only -- the title tag is used\n";
    out << "##         instead of the filename (files without a title tag keep their filename)\n";
    out << "## false = lists show filename AND metadata\n";
    out << "## Toggleable live with HKeyToggleMetaOnly (SHIFT+n).\n";
    out << "\n";

    out << "##-------------------------------------------\n";
    out << "##             PANEL 3: ANIMA/VIZ\n";
    out << "##-------------------------------------------\n\n";
    write_simple_setting(out, s, "VisualizerFluidity");
    write_custom_setting(out, s, "WaveformStyle");
    write_custom_setting(out, s, "DiskRotationSpeed");
    write_custom_setting(out, s, "StartMode");
    write_simple_setting(out, s, "UseModePlayer");
    write_simple_setting(out, s, "UseModeRadio");
    write_simple_setting(out, s, "UseModeAudiobook");
    out << "## false = the mode is left out of the mode switch (one mode always stays on); set in Settings -> GENERAL -> MODES\n";
    write_custom_setting(out, s, "ModeOrder");
    write_simple_setting(out, s, "BlackBackground");
    write_custom_setting(out, s, "RemoteApp");
    write_custom_setting(out, s, "RemoteAppPort");
    write_simple_setting(out, s, "RemoteAppPin");
    write_simple_setting(out, s, "ShareProfiles");
    write_simple_setting(out, s, "SpectroHistory");
    write_simple_setting(out, s, "BookmarkAsk");
    write_simple_setting(out, s, "BookCoverWave");
    write_simple_setting(out, s, "TerminalDefaultFont");
    write_custom_setting(out, s, "TerminalFont");
    write_simple_setting(out, s, "AudioDevice");
    {
        char sp[16];
        std::snprintf(sp, sizeof sp, "%.2f", s.book_speed);
        out << "BookSpeed=" << sp
            << "\n## 0.50 - 3.00 -- audio book mode: playback speed (steps of 0.05; the pitch stays the same). CTRL+LEFT / CTRL+RIGHT change it while you "
               "listen\n";
    }
    write_simple_setting(out, s, "BookCover");
    write_simple_setting(out, s, "UpdateCheck");
    write_custom_setting(out, s, "TrackBufferMB");
    out << "TerminalCols=" << s.terminal_cols << "\nTerminalRows=" << s.terminal_rows
        << "\n## columns and rows (default 120 x 32; at least 100 x 28, at most what fits on the screen; 0 in either = leave the terminal as it is) -- Mousiki "
           "asks the terminal for this size when it starts and when you change it in Settings -> GENERAL -> TERMINAL -> Terminal Size. Terminals decide for "
           "themselves: xterm, GNOME Terminal, iTerm2, Terminal.app and recent versions of Windows Terminal usually obey, others (Konsole, kitty, Alacritty, "
           "tmux, tiling window managers) ignore it\n";
    write_custom_setting(out, s, "UseTerminalSettings");
    write_custom_setting(out, s, "FullScreen");
    write_simple_setting(out, s, "ReduceMotionWhenPaused");
    write_simple_setting(out, s, "ReduceMotionUnfocused");
    write_simple_setting(out, s, "ReduceMotionDelay");
    write_simple_setting(out, s, "LowResourceMode");
    write_simple_setting(out, s, "RateCap96");
    write_simple_setting(out, s, "PauseFade");
    write_simple_setting(out, s, "AutoPlay");
    write_simple_setting(out, s, "YtDlpAndroidClient");
    write_simple_setting(out, s, "YtDlpForceIpv4");
    write_simple_setting(out, s, "YtDlpForceFormat");
    write_simple_setting(out, s, "YtDlpRetry");
    write_simple_setting(out, s, "YtDlpCookies");
    write_simple_setting(out, s, "YtDlpNightly");
    write_custom_setting(out, s, "Gapless");
    write_simple_setting(out, s, "PauseSphere");
    write_simple_setting(out, s, "MediaKeys");
    write_custom_setting(out, s, "RemoteAppCli");
    write_custom_setting(out, s, "RemoteAppSharedRange");
    write_custom_setting(out, s, "RemoteAppHosts");
    write_custom_setting(out, s, "PlaybackMode");
    write_simple_setting(out, s, "LeaveOutDeletedFiles");
    write_simple_setting(out, s, "ShowModeText");
    write_simple_setting(out, s, "VisualizerDegradationSpeed");
    write_simple_setting(out, s, "VisualizerViscosity");
    write_custom_setting(out, s, "VisualizerStyle");
    write_custom_setting(out, s, "HifiResolution");
    write_custom_setting(out, s, "HifiChannels");
    write_custom_setting(out, s, "HifiScale");
    write_custom_setting(out, s, "HifiFrequencyScale");
    write_simple_setting(out, s, "HifiGain");
    write_simple_setting(out, s, "HifiRange");
    write_simple_setting(out, s, "HifiFluidity");
    write_simple_setting(out, s, "HifiDegradationSpeed");
    write_simple_setting(out, s, "HifiViscosity");
    write_custom_setting(out, s, "HifiAdapt");
    write_custom_setting(out, s, "HifiSplit");
    write_custom_setting(out, s, "HifiColor");
    write_custom_setting(out, s, "LyricsAlignment");
    {
        const char* anim_name = "full";
        if (s.lyrics_animation == 1) anim_name = "word by word";
        else if (s.lyrics_animation == 2) anim_name = "letter by letter";
        else if (s.lyrics_animation == 3) anim_name = "active line only";
        else if (s.lyrics_animation == 4) anim_name = "active word only";
        else if (s.lyrics_animation == 5) anim_name = "line by line";
        out << "LyricsAnimation=" << anim_name << "\n";
        out << "## full , word by word , line by line , letter by letter\n";
        out << "## active line only , active word only\n";
    }
    out << "\n";

    out << "##-------------------------------------------\n";
    out << "##             EMOJI IN TITLES\n";
    out << "##-------------------------------------------\n\n";
    write_custom_setting(out, s, "ReplaceEmoji");
    out << "## true  = an emoji in a title is drawn as a single \"?\" so the box borders always stay aligned\n";
    out << "## false = draw the real emoji (alignment then depends on how your terminal measures emoji)\n";
    out << "\n";

    out << "##-------------------------------------------\n";
    out << "##             MARQUEE SCROLLING\n";
    out << "##-------------------------------------------\n\n";
    write_simple_setting(out, s, "MarqueeScrolling");
    out << "## true  = a title that is too long for its column scrolls (the row under the cursor, Name / Artist / Album of the\n";
    out << "##         metadata block, the playlist editor lists)\n";
    out << "## false = nothing scrolls, a too long text is cut off with \"...\"\n";
    out << "\n";

    out << "##-------------------------------------------\n";
    out << "##             STEREO\n";
    out << "##-------------------------------------------\n\n";
    write_simple_setting(out, s, "StereoPlayback");
    out << "## true  = play tracks in stereo (uses about twice the memory per loaded track)\n";
    out << "## false = mono: left and right are folded together\n";
    out << "## Turning it off takes effect immediately; turning it on applies from the next track.\n";
    out << "\n";

    out << "##-------------------------------------------\n";
    out << "##             LOUDNESS NORMALIZATION\n";
    out << "##-------------------------------------------\n\n";
    write_simple_setting(out, s, "NormalizeVolume");
    write_simple_setting(out, s, "FadeIn");
    write_simple_setting(out, s, "FadeOut");
    write_simple_setting(out, s, "Crossfade");
    write_simple_setting(out, s, "FadeLength");
    write_simple_setting(out, s, "FadeCurve");
    write_simple_setting(out, s, "TrimSilence");
    write_simple_setting(out, s, "TrimThreshold");
    write_custom_setting(out, s, "NormalizeTargetLufs");
    write_custom_setting(out, s, "NormalizeMaxBoostDb");
    out << "## Each track is measured (LUFS) while it decodes and played at NormalizeTargetLufs.\n";
    out << "## Quiet tracks are raised (at most NormalizeMaxBoostDb), loud/compressed ones lowered.\n";
    out << "## -14 matches YouTube/Spotify; -16 leaves more headroom. Lower number = quieter overall.\n";
    out << "## Tune all three live with SHIFT+v in the main UI (the on/off switch is also on the ANIMA/VIZ tab and the `v` key)\n";
    out << "\n";

    out << "##-------------------------------------------\n";
    out << "##             EQUALIZER (Shift+E)\n";
    out << "##-------------------------------------------\n\n";
    write_simple_setting(out, s, "EqualizerEnabled");
    out << "EqualizerBands=";
    for (int b = 0; b < kEqBands; ++b) out << (b ? "," : "") << s.eq_gains[b];
    out << "\n";
    out << "## Ten gains in dB (-12 to 12) for 31, 62, 125, 250, 500 Hz, 1, 2, 4, 8, 16 kHz.\n";
    out << "## Easier to change with the overlay (Shift+E), which also has presets.\n";
    for (const auto& cp : s.eq_custom_presets) {
        out << "EqualizerPreset=";
        for (int b = 0; b < kEqBands; ++b) out << (b ? "," : "") << cp.gains[b];
        out << "|" << cp.name << "\n";
    }
    out << "## EqualizerPreset=<ten gains>|<name> is one custom preset (same band order as above), up to " << kEqMaxCustomPresets << ".\n";
    out << "## Create and delete them in the overlay: S saves the current curve under a name, DEL/X deletes the selected one.\n";
    out << "\n";

    out << "##-------------------------------------------\n";
    out << "##             CONSOLE / LOGGING\n";
    out << "##-------------------------------------------\n\n";
    write_custom_setting(out, s, "ConsoleVerbosity");
    out << "## basic   = every command mousiki ran (yt-dlp/ffprobe/ffmpeg/lyrics-fetch) + its raw output\n";
    out << "## verbose = basic, plus internal/OS-level events (terminal resize, audio device init, spawn errors, ...)\n";
    out << "## Log file: $HOME/.cache/mousiki/logs/console.log -- wiped fresh at the start of every session.\n";
    out << "\n";

    out << "##-------------------------------------------\n";
    out << "##             AUTOSAVE / SESSION SNAPSHOT\n";
    out << "##-------------------------------------------\n\n";
    write_simple_setting(out, s, "SleepFade");
    write_simple_setting(out, s, "MenuIndexClassic");
    write_simple_setting(out, s, "WizardSeen");
    write_custom_setting(out, s, "SidPlayLength");
    write_custom_setting(out, s, "KaraokeLyricsSize");
    write_custom_setting(out, s, "TranslateService");
    write_custom_setting(out, s, "TranslateTo");
    write_custom_setting(out, s, "TranslateFrom");
    write_simple_setting(out, s, "AutoSave");
    write_simple_setting(out, s, "AutoSaveIndicator");
    write_custom_setting(out, s, "AutoSaveDelayInSec");
    write_custom_setting(out, s, "AutoSaveChr");
    write_custom_setting(out, s, "AutoSaveIndicatorType");
    write_custom_setting(out, s, "AutoSaveC1");
    write_custom_setting(out, s, "AutoSaveC2");
    out << "\n";

    out << "##-------------------------------------------\n";
    out << "##             PANEL 4: REFERENCE\n";
    out << "##-------------------------------------------\n\n";
    out << "font_en={\n";
    for (char c = 'A'; c <= 'Z'; ++c) {
        auto it = s.font_map.find(c);
        std::string upper(1, c), lower(1, static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
        if (it != s.font_map.end()) {
            upper = it->second.first;
            lower = it->second.second;
        }
        out << "          " << c << "={" << upper << "," << lower << "},\n";
    }
    out << "        };\n\n";
    write_simple_setting(out, s, "UpperLeftCorner");
    write_simple_setting(out, s, "UpperRightCorner");
    write_simple_setting(out, s, "BottomLeftCorner");
    write_simple_setting(out, s, "LowerRightCorner");
    write_simple_setting(out, s, "Vertical");
    write_simple_setting(out, s, "Horizontal");
    out << "Seprator=\"" << s.meta_separator << "\"\n";
    write_simple_setting(out, s, "ListSeparator");
    out << "\n# GENERAL\n";
    {
        std::string setting_key = s.hotkeys.count("HKeySetting") ? s.hotkeys.at("HKeySetting") : "s";
        out << "HKeySetting=\"" << setting_key << "\"\n";
    }
    out << "\n# Local Music Paths\n";
    for (const auto& path : s.local_music_paths) {
        // Blank entries are skipped rather than written out as an empty
        // "LocalMusicPath=" line: an abandoned "+ new path" edit in the
        // GENERAL tab can leave one behind in memory, and the loader skips
        // empty values anyway, so writing it would only litter the file.
        if (path.empty()) continue;
        out << "LocalMusicPath=" << path << "\n";
    }
    out << "\n# More MilkDrop preset folders (optional; MilkDropPresets= is the first one). One line per folder: their presets join the list.\n";
    for (const auto& path : s.milkdrop_extra_paths)
        if (!path.empty()) out << "MilkDropExtraPresets=" << path << "\n";
    out << "\n# Playlists folder(s) (optional -- overrides the LocalMusicPath[0]/playlists default).\n";
    out << "# One line per folder: playlists are listed/loaded from all of them, while saving\n";
    out << "# and deleting uses the first one.\n";
    for (const auto& path : s.playlists_paths) {
        if (!path.empty()) out << "PlaylistsPath=" << path << "\n";
    }
    if (!s.playlist_export_path.empty()) {
        out << "\n# Where playlists are exported as M3U8 / M3U (one folder; unset means the \"export\" folder inside the playlist folder).\n";
        out << "PlaylistExportPath=" << s.playlist_export_path << "\n";
    }
    if (!s.playlist_import_path.empty()) {
        out << "\n# Where playlists are imported from (M3U8 / M3U; one folder; unset means the \"import\" folder inside the playlist folder).\n";
        out << "# The files stay; a copy of each list lands in the imported_lists folder of the playlist folder.\n";
        out << "PlaylistImportPath=" << s.playlist_import_path << "\n";
    }
    if (!s.conversion_export_path.empty()) {
        out << "\n# Where the file conversion overlay (SHIFT+c) writes converted files (one folder; unset means the\n";
        out << "# \"conversion-export\" folder inside the download folder).\n";
        out << "ConversionExportPath=" << s.conversion_export_path << "\n";
    }
    if (!s.audiobook_path.empty()) {
        out << "\n# The folder of the audio books (one folder; every folder below it with audio files is one book).\n";
        out << "# Mousiki keeps a .cue file beside each book that records where you last stopped listening.\n";
        out << "AudioBookPath=" << s.audiobook_path << "\n";
    }
    if (!s.history_path.empty()) {
        out << "\n# Folder of the listening history (history.json; one folder, unset means ~/.cache/mousiki/history).\n";
        out << "HistoryPath=" << s.history_path << "\n";
    }
    if (!s.download_folder.empty()) {
        out << "\n# Where yt-dlp downloads go (one folder; unset means ~/.cache/mousiki).\n";
        out << "# The folder below is also added to the local music paths automatically.\n";
        out << "DownloadFolder=" << s.download_folder << "\n";
    }

    out << "\n# Navigation\n";
    // Write every mapped hotkey, stable order, whatever the key is named.
    static const char* hkey_order[] = {
        "HKeyNavigateUp",
        "HKeyNavigateDown",
        "HKeyPlay",
        "HKeyPlayNextSong",
        "HKeyPlayPreviousSong",
        "HKeyTogglePlayPause",
        "HKeyCyclePlayMode",
        "HKeyCyclePlayModeBack",
        "HKeySearch",
        "HKeySeekForward",
        "HKeySeekBackward",
        "HKeyIncreaseVolume",
        "HKeyDecreaseVolume",
        "HKeyAddHoveringSongToQueue",
        "HKeyRemoveHoveringSongFromQueue",
        "HKeySwitchBetweenCards",
        "HKeyFilterForFolder",
        "HKeyClearFilter",
        "HKeyQuit",
        "HKeyDownloadStream",
        "HKeyToggleNormalize",
        "HKeyToggleMetaOnly",
        "HKeyMetaEditor",
        "HKeyHistory",
        "HKeyEqualizer",
    };
    for (const char* name : hkey_order) {
        auto it = s.hotkeys.find(name);
        if (it != s.hotkeys.end()) out << name << "=\"" << it->second << "\"\n";
    }
    // the others in the order of their names (the map has none of its own: the file came out in a different order from save to save)
    std::vector<std::pair<std::string, std::string>> rest;
    for (const auto& [k, v] : s.hotkeys) {
        if (k == "HKeySetting") continue;
        bool found = false;
        for (const char* name : hkey_order) {
            if (k == name) {
                found = true;
                break;
            }
        }
        if (!found) rest.emplace_back(k, v);
    }
    std::sort(rest.begin(), rest.end());
    for (const auto& [k, v] : rest) out << k << "=\"" << v << "\"\n";
    out << "\n";
}

// A setting in the kSimpleSettings table is always saved: write_settings_body() puts each one where its line belongs in the file (it
// names them with write_simple_setting), and one that no line names -- a new entry whose write call was forgotten -- is added here at
// the end, so it is never lost on the next save. (The example config.txt test then tells where it should stand.)
static void write_settings(std::ostream& out, const Settings& s) {
    std::set<const SimpleSetting*> done;
    std::set<const CustomSetting*> custom_done;
    g_simple_written = &done;
    g_custom_written = &custom_done;
    write_settings_body(out, s);
    g_simple_written = nullptr;
    g_custom_written = nullptr;
    bool header = false;
    for (const SimpleSetting& e : kSimpleSettings) {
        if (done.count(&e)) continue;
        if (!std::strcmp(e.key, "progress_timestamp_color") || !std::strcmp(e.key, "button_color")) continue; // (read only on purpose: see the table)
        if (!header) {
            out << "# More settings\n";
            header = true;
        }
        write_simple_setting(out, s, e.key);
    }
    for (const CustomSetting& e : kCustomSettings) { // (the same for an entry of kCustomSettings that no line of the layout names)
        if (!e.write || custom_done.count(&e) || find_custom_written(e.written) != &e) continue;
        if (!header) {
            out << "# More settings\n";
            header = true;
        }
        e.write(out, s);
    }
    if (header) out << "\n";
}

std::vector<std::string> config_table_keys() {
    std::vector<std::string> keys;
    for (const SimpleSetting& e : kSimpleSettings) {
        if (!std::strcmp(e.key, "progress_timestamp_color") || !std::strcmp(e.key, "button_color")) continue; // (read only on purpose)
        keys.push_back(e.key);
    }
    for (const CustomSetting& e : kCustomSettings)
        if (e.write && find_custom_written(e.written) == &e) keys.push_back(e.written);
    return keys;
}

std::string settings_to_text(const Settings& s) {
    std::ostringstream out;
    write_settings(out, s);
    return out.str();
}

std::string config_stamp_line() { return std::string("# Written by Mousiki v") + MOUSIKI_VERSION; }

std::string config_written_by(const fs::path& p) {
    std::ifstream in(p);
    std::string line;
    const std::string tag = "# Written by Mousiki v";
    for (int i = 0; i < 12 && std::getline(in, line); ++i) {
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
        if (line.compare(0, tag.size(), tag) == 0) {
            std::string v = line.substr(tag.size());
            return v.substr(0, v.find_first_of(" \t")); // the version, without the note behind it
        }
    }
    return std::string();
}

bool backup_config_if_older(const fs::path& p) {
    std::error_code ec;
    if (!fs::exists(p, ec) || fs::file_size(p, ec) == 0) return false;
    if (config_written_by(p) == MOUSIKI_VERSION) return false; // written by this version already: nothing to keep
    fs::path bak = p;
    bak += ".bak";
    fs::copy_file(p, bak, fs::copy_options::overwrite_existing, ec);
    if (ec) return false;
    std::error_code e2; // (the copy keeps the old file's permissions: a config.txt of an old version was readable by others, and it holds the PIN)
    fs::permissions(bak, fs::perms::owner_read | fs::perms::owner_write, fs::perm_options::replace, e2);
    return true;
}

// ---- one look per mode (see settings.h) ----
void copy_look(const Settings& src, Settings& dst) {
    static_cast<VizPrefs&>(dst) = static_cast<const VizPrefs&>(src); // oscilloscope / spectrogram
#define MOUSIKI_LOOK(f) dst.f = src.f
    // colours
    MOUSIKI_LOOK(theme_name);
    MOUSIKI_LOOK(border_color);
    MOUSIKI_LOOK(border_color_bottom);
    MOUSIKI_LOOK(border_smooth);
    MOUSIKI_LOOK(disk_color);
    MOUSIKI_LOOK(disk_color_end);
    MOUSIKI_LOOK(disk_color_gradient);
    MOUSIKI_LOOK(active_line_color);
    MOUSIKI_LOOK(active_line_bg_color);
    MOUSIKI_LOOK(active_word_color);
    MOUSIKI_LOOK(active_word_bg_color);
    MOUSIKI_LOOK(inactive_line_color);
    MOUSIKI_LOOK(inactive_line_bg_color);
    MOUSIKI_LOOK(progress_remaining_color);
    MOUSIKI_LOOK(progress_played_color);
    MOUSIKI_LOOK(progress_timestamp_color);
    MOUSIKI_LOOK(search_text_color);
    MOUSIKI_LOOK(search_bg_color);
    MOUSIKI_LOOK(search_inactive_text_color);
    MOUSIKI_LOOK(search_inactive_bg_color);
    MOUSIKI_LOOK(list_color);
    MOUSIKI_LOOK(list_inactive_bg_color);
    MOUSIKI_LOOK(list_playing_color);
    MOUSIKI_LOOK(list_cursor_color);
    MOUSIKI_LOOK(list_playing_bg_color);
    MOUSIKI_LOOK(list_cursor_bg_color);
    MOUSIKI_LOOK(queue_color);
    MOUSIKI_LOOK(queue_inactive_bg_color);
    MOUSIKI_LOOK(queue_playing_color);
    MOUSIKI_LOOK(queue_playing_bg_color);
    MOUSIKI_LOOK(queue_cursor_color);
    MOUSIKI_LOOK(queue_cursor_bg_color);
    MOUSIKI_LOOK(button_color);
    MOUSIKI_LOOK(header_color);
    MOUSIKI_LOOK(legend_color);
    MOUSIKI_LOOK(legend_cmd_color);
    MOUSIKI_LOOK(info_color);
    MOUSIKI_LOOK(tab_current_color);
    MOUSIKI_LOOK(tab_other_color);
    MOUSIKI_LOOK(change_text_color);
    MOUSIKI_LOOK(change_bg_color);
    MOUSIKI_LOOK(focus_color);
    MOUSIKI_LOOK(visualizer_color);
    MOUSIKI_LOOK(visualizer_color_end);
    MOUSIKI_LOOK(meta_key_color);
    MOUSIKI_LOOK(meta_val_color);
    MOUSIKI_LOOK(status_color);
    MOUSIKI_LOOK(pl_active_bg_color);
    MOUSIKI_LOOK(viz_left_color);
    MOUSIKI_LOOK(viz_center_color);
    MOUSIKI_LOOK(viz_right_color);
    MOUSIKI_LOOK(lyr_inactive_color);
    MOUSIKI_LOOK(lyr_active_line_color);
    MOUSIKI_LOOK(lyr_active_word_color);
    // elements and visualizations
    MOUSIKI_LOOK(element_disk);
    MOUSIKI_LOOK(disk_border);
    MOUSIKI_LOOK(top_pane_style);
    MOUSIKI_LOOK(sharp_corners);
    MOUSIKI_LOOK(focus_highlight);
    MOUSIKI_LOOK(thick_borders);
    MOUSIKI_LOOK(element_dummy_buttons);
    MOUSIKI_LOOK(element_queue);
    MOUSIKI_LOOK(element_waveform);
    MOUSIKI_LOOK(volume_indicator);
    MOUSIKI_LOOK(volume_gradient);
    MOUSIKI_LOOK(element_vizfield);
    MOUSIKI_LOOK(element_lyrics);
    MOUSIKI_LOOK(lyric_viz);
    MOUSIKI_LOOK(nolyrics_viz);
    MOUSIKI_LOOK(use_lyrics);
    MOUSIKI_LOOK(book_force_note);
    MOUSIKI_LOOK(multiviz);
    MOUSIKI_LOOK(mv_main);
    MOUSIKI_LOOK(top_pane_ratio);
    MOUSIKI_LOOK(mv_ratio);
    MOUSIKI_LOOK(wide_spectrum);
    MOUSIKI_LOOK(mv_2);
    MOUSIKI_LOOK(mv_3);
    MOUSIKI_LOOK(use_osci);
    MOUSIKI_LOOK(use_spectro);
    MOUSIKI_LOOK(use_milkdrop);
    MOUSIKI_LOOK(milkdrop_view);
    MOUSIKI_LOOK(milkdrop_presets);
    MOUSIKI_LOOK(milkdrop_extra_paths);
    MOUSIKI_LOOK(milkdrop_gpu);
    MOUSIKI_LOOK(milkdrop_lock);
    MOUSIKI_LOOK(milkdrop_hcd);
    MOUSIKI_LOOK(milkdrop_aspect);
    MOUSIKI_LOOK(milkdrop_ratio);
    MOUSIKI_LOOK(milkdrop_mesh);
    MOUSIKI_LOOK(milkdrop_var);
    MOUSIKI_LOOK(milkdrop_clean);
    MOUSIKI_LOOK(milkdrop_fps);
    MOUSIKI_LOOK(milkdrop_res);
    MOUSIKI_LOOK(milkdrop_win_res);
    MOUSIKI_LOOK(milkdrop_preset_secs);
    MOUSIKI_LOOK(milkdrop_shuffle);
    MOUSIKI_LOOK(milkdrop_fav_shuffle);
    MOUSIKI_LOOK(milkdrop_auto);
    MOUSIKI_LOOK(milkdrop_auto_video_was);
    MOUSIKI_LOOK(milkdrop_fx);
    MOUSIKI_LOOK(milkdrop_dither);
    MOUSIKI_LOOK(milkdrop_fixed_colors);
    MOUSIKI_LOOK(milkdrop_cut_sens);
    MOUSIKI_LOOK(milkdrop_fx_on);
    MOUSIKI_LOOK(milkdrop_default_preset);
    MOUSIKI_LOOK(milkdrop_hard_cuts);
    MOUSIKI_LOOK(milkdrop_transition);
    MOUSIKI_LOOK(milkdrop_show_name);
    MOUSIKI_LOOK(use_sphere);
    MOUSIKI_LOOK(viz_default);
    MOUSIKI_LOOK(element_visualizer);
    MOUSIKI_LOOK(waveform_smooth);
    for (int i = 0; i < 7; ++i) dst.viz_order[i] = src.viz_order[i];
    MOUSIKI_LOOK(use_chladni);
    dst.chladni = src.chladni;
    MOUSIKI_LOOK(meta_only);
    MOUSIKI_LOOK(visualizer_fluidity);
    MOUSIKI_LOOK(visualizer_degradation_speed);
    MOUSIKI_LOOK(visualizer_viscosity);
    MOUSIKI_LOOK(bars_style);
    MOUSIKI_LOOK(hifi_resolution);
    MOUSIKI_LOOK(hifi_channels);
    MOUSIKI_LOOK(hifi_color);
    MOUSIKI_LOOK(hifi_scale);
    MOUSIKI_LOOK(hifi_adapt);
    MOUSIKI_LOOK(hifi_fluidity);
    MOUSIKI_LOOK(hifi_degradation);
    MOUSIKI_LOOK(hifi_viscosity);
    MOUSIKI_LOOK(hifi_fscale);
    MOUSIKI_LOOK(hifi_gain);
    MOUSIKI_LOOK(hifi_range);
    MOUSIKI_LOOK(hifi_split);
    MOUSIKI_LOOK(viz_style);
    MOUSIKI_LOOK(viz_bands);
    MOUSIKI_LOOK(viz_density);
    MOUSIKI_LOOK(disk_rotation_speed);
    // border characters
    MOUSIKI_LOOK(box_upper_left);
    MOUSIKI_LOOK(box_upper_right);
    MOUSIKI_LOOK(box_lower_left);
    MOUSIKI_LOOK(box_lower_right);
    MOUSIKI_LOOK(box_vertical);
    MOUSIKI_LOOK(box_horizontal);
    MOUSIKI_LOOK(meta_separator);
    MOUSIKI_LOOK(list_separator);
    MOUSIKI_LOOK(play_mode);
    // the sound of the mode: a book is speech, so loudness, equaliser and stereo / mono are its own
    MOUSIKI_LOOK(normalize);
    MOUSIKI_LOOK(normalize_target_lufs);
    MOUSIKI_LOOK(normalize_max_boost_db);
    MOUSIKI_LOOK(eq_enabled);
    MOUSIKI_LOOK(eq_gains);
    MOUSIKI_LOOK(stereo);
#undef MOUSIKI_LOOK
}

void sync_shared(const Settings& from, Settings& to) {
    if (&from == &to) return;
    Settings merged = from;
    copy_look(to, merged); // the look of `to` stays
    merged.book_profile = to.book_profile;
    to = std::move(merged);
}

int Settings::track_buffer_cap_mb() {
    static const int cap = [] {
        const long long ram = physical_memory_mb();
        if (ram <= 0) return kTrackBufferMaxMB;
        return static_cast<int>(std::clamp<long long>(ram / 4, kTrackBufferMinMB, kTrackBufferMaxMB));
    }();
    return cap;
}

fs::path book_config_path() { return config_path().parent_path() / "audiobook_config.txt"; }

static bool is_look_key(const std::string& key); // (below)

// The look lines of a settings object as text: two profiles that give the same text look the same.
static std::string look_text(const Settings& s) {
    std::istringstream in(settings_to_text(s));
    std::string line, out;
    while (std::getline(in, line)) {
        const std::string t = trim_ws(line);
        if (t.empty() || t[0] == '#') continue;
        const size_t cut = t.find_first_of("=:");
        if (cut != std::string::npos && is_look_key(trim_ws(t.substr(0, cut)))) out += t + "\n";
    }
    return out;
}

Settings load_book_settings(const Settings& player, bool* wants_default_theme) {
    if (wants_default_theme) *wants_default_theme = false;
    Settings s = player;
    s.book_profile = true;
    s.element_disk = true; // the picture field of the audio book mode is always there
    std::error_code ec;
    const fs::path p = book_config_path();
    if (!fs::exists(p, ec)) {
        if (wants_default_theme) *wants_default_theme = true;
        return s;
    } // not saved yet: the caller gives it the default theme of the mode
    try {
        const Settings file = load_from_config(p);
        copy_look(file, s);
        s.element_disk = true;
        // A profile that is still an untouched copy of the music player's look (what the first version of the mode saved) gets the default
        // theme too; one that was changed on purpose stays as it is.
        if (wants_default_theme && look_text(s) == look_text(player)) *wants_default_theme = true;
    } catch (const std::exception& e) {
        std::cerr << "mousiki: couldn't parse " << path_utf8(p) << " (" << e.what() << ") -- the audio book mode uses the player's look this session.\n";
    } catch (...) { std::cerr << "mousiki: couldn't parse " << path_utf8(p) << " -- the audio book mode uses the player's look this session.\n"; }
    return s;
}

// The keys of config.txt that belong to the look (see copy_look): only these go into audiobook_config.txt.
static bool is_look_key(const std::string& key) {
    static const char* const prefixes[] = {"Color",
                                           "BorderGradient",
                                           "Eliment",
                                           "Volume",
                                           "VizLyricsField",
                                           "LyricViz",
                                           "VizDefault",
                                           "NoLyricsViz",
                                           "UseLyrics",
                                           "BookForceNote",
                                           "MultiViz",
                                           "UseOscilloscope",
                                           "UseSpectrogram",
                                           "UseChladni",
                                           "Chladni",
                                           "UseSphere",
                                           "UseMilkDrop",
                                           "MilkDrop",
                                           "VizOrder",
                                           "Osci",
                                           "Scope",
                                           "Spectro",
                                           "Visualizer",
                                           "Hifi",
                                           "TopPane",
                                           "SharpCorners",
                                           "ThickBorders",
                                           "WaveformStyle",
                                           "DiskRotationSpeed",
                                           "MetaDataOnly",
                                           "PlaybackMode",
                                           "UpperLeftCorner",
                                           "UpperRightCorner",
                                           "BottomLeftCorner",
                                           "LowerRightCorner",
                                           "Vertical",
                                           "Horizontal",
                                           "Seprator",
                                           "ListSeparator",
                                           "Normalize",
                                           "EqualizerEnabled",
                                           "EqualizerBands",
                                           "StereoPlayback"};
    for (const char* p : prefixes)
        if (key.compare(0, std::strlen(p), p) == 0) return true;
    return false;
}

// A save in the audio book mode: the look into audiobook_config.txt, everything else into config.txt (that file keeps the
// music player's look: it is read, the shared values of `s` are put in, and it is written again).
static void save_book_profile(const Settings& s) {
    std::error_code ec;
    const fs::path bp = book_config_path();
    fs::create_directories(bp.parent_path(), ec);
    {
        std::ostringstream all;
        write_settings(all, s);
        std::ostringstream out;
        {
            out << "# Mousiki Configuration File -- AUDIO BOOK MODE\n";
            out << config_stamp_line() << "\n";
            out << "# Only the look of the audio book mode is kept here: colours, elements, visualizations, borders, play mode.\n";
            out << "# Everything else (paths, hotkeys, sound, the mode switches ...) is shared by all modes and lives in config.txt.\n";
            out << "# Same notation as config.txt: colour numbers of the 256-colour palette, 0 or empty = no colour.\n\n";
            std::istringstream in(all.str());
            std::string line;
            while (std::getline(in, line)) {
                const std::string t = trim_ws(line);
                if (t.empty() || t[0] == '#') continue;
                const size_t cut = t.find_first_of("=:");
                if (cut == std::string::npos) continue;
                if (is_look_key(trim_ws(t.substr(0, cut)))) out << line << "\n";
            }
        }
        write_text_atomic(bp, out.str());
    }
    Settings base = load_settings(); // the file as the music player left it
    Settings merged = s;
    copy_look(base, merged); // its look stays the player's
    merged.book_profile = false;
    const fs::path p = config_path();
    backup_config_if_older(p);
    std::ostringstream out;
    write_settings(out, merged);
    write_text_atomic(p, out.str());
}

std::string config_value(const std::string& key) {
    std::ifstream in(config_path());
    std::string line;
    while (std::getline(in, line)) {
        const std::string t = trim_ws(line);
        if (t.empty() || t[0] == '#') continue;
        const size_t eq = t.find('=');
        if (eq != std::string::npos && trim_ws(t.substr(0, eq)) == key) return trim_ws(unquote(t.substr(eq + 1)));
    }
    return "";
}

bool set_config_value(const std::string& key, const std::string& value) {
    const fs::path p = config_path();
    std::vector<std::string> lines;
    {
        std::ifstream in(p);
        std::string line;
        while (std::getline(in, line)) lines.push_back(line);
    }
    bool found = false;
    for (std::string& l : lines) {
        const std::string t = trim_ws(l);
        if (t.empty() || t[0] == '#') continue;
        const size_t eq = t.find('=');
        if (eq != std::string::npos && trim_ws(t.substr(0, eq)) == key) {
            l = key + "=" + value;
            found = true;
            break;
        }
    }
    if (!found) lines.push_back(key + "=" + value);
    std::error_code ec;
    fs::create_directories(p.parent_path(), ec);
    std::string text;
    for (const std::string& l : lines) text += l + "\n";
    return write_text_atomic(p, text);
}

void save_settings(const Settings& s) {
    if (s.book_profile) {
        save_book_profile(s);
        return;
    }
    fs::path p = config_path();
    std::error_code ec;
    fs::create_directories(p.parent_path(), ec);
    backup_config_if_older(p); // the first save by a newer version keeps the old file as config.txt.bak

    std::ostringstream out;
    write_settings(out, s);
    write_text_atomic(p, out.str());
}

} // namespace mousiki
