// The Settings screen: its tabs, the colour themes (picker, creator, import / export) and the PATHS and REFERENCE rows.
// Split out of app.cpp. Member functions of App (declared in app.h); the tables are in app_settings_tables.h.
#include "app.h"
#include "milkdrop.h"
#include "app_state_theme.h"
#include "text_edit.h"
#include "overlay_common.h"
#include "terminal_font.h"
#include "remote_server.h"
#include "remote_control.h"
#include "about_text.h"
#include "border_gradient.h"
#include "mode_switch.h"
#include "keyboard_layout.h"
#include "path_utf8.h"
#include "utf8_util.h"
#include "console_log.h"
#include "karaoke_font.h"
#include "glyph_raster.h"
#include "chiptune.h"
#include "scope_big.h"
#include "scope_window.h"
#include "wizard.h"
#include "creator.h"
#include "mic_capture.h"
#include "process_util.h"
#include "update_check.h"
#include "app_internal.h"
#include "app_settings_shared.h"
#include "app_settings_tables.h"
#include "app_settings_ref.h"
#include "app_state_cliov.h"
#include <cstring>
#include <algorithm>
#include <cctype>
#include <chrono>
#include <string_view>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <map>
#include <random>
#include <sstream>
#include <thread>
#include <unordered_set>
#include <sys/types.h>
#include <sys/stat.h>   // file_added_time(): stat() / _wstat64()
#if defined(_WIN32)
#include "win_compat.h"
#else
#include <unistd.h>
#include <sys/utsname.h>
#endif
#if defined(__APPLE__)
#include <mach-o/dyld.h>
#endif
#include "app_internal.h"
#include "string_util.h"

namespace muisc {

namespace {
constexpr int kFadeLenChoices[] = {1000, 2000, 3000, 4000, 5000, 6000, 8000, 10000, 12000, 15000, 20000};
std::string fade_len_label(int ms) { return std::to_string((ms + 500) / 1000) + " s"; }
std::string info_legend_name(int m) { return m == 2 ? "on (perm.)" : m == 1 ? "on (temp.)" : "off"; }
std::string fade_curve_name(int c) { return c == 1 ? "exponential" : c == 2 ? "logarithmic" : c == 3 ? "logistic (S-curve)" : "linear"; }
}  // namespace

void App::settings_open() {
    text_disengage();
    settings_snapshot_ = settings_;
    settings_snapshot_text_ = settings_to_text(settings_);
    settings_dirty_ = false;
    leave_prompt_ = 0;
    theme_->ui = 0;
    theme_->list = themes::load_all();
}

void App::settings_update_dirty() {
    settings_dirty_ = settings_to_text(settings_) != settings_snapshot_text_;
}

// `s`: write config.txt and leave. ESC / q: leave and put back everything the screen changed.
void App::settings_close(bool save) {
    settings_preview_end();
    if (save) {
        save_settings(settings_);
        status_line_ = "SAVED";
    } else {
        settings_update_dirty();
        if (settings_dirty_) {
            const Settings before = settings_;
            settings_ = settings_snapshot_;
            // what was applied live while the screen was open
            cache_.set_download_dir(path_from_utf8(settings_.download_folder));
            if (before.history_path != settings_.history_path) {
                history_end_current_play();
                history_.save();
                history_.set_dir(settings_.history_path);
                if (history_.file_exists()) history_.load(); else history_.save();
            }
            player_.set_stereo(settings_.stereo);
            player_.set_pause_fade(settings_.pause_fade);
            apply_fade_options();
            player_.set_normalization(settings_.normalize, static_cast<float>(settings_.normalize_target_lufs),
                                      static_cast<float>(settings_.normalize_max_boost_db));
            set_emoji_mode(settings_.emoji_mode);
            if (before.local_music_paths != settings_.local_music_paths || before.download_folder != settings_.download_folder)
                rescan_library();
            force_redraw_ = true;
        }
        status_line_.clear();
    }
    settings_dirty_ = false;
    theme_->ui = 0;
    remote_ov_ = remote_ui::State{};
    mode_ = Mode::Browse;
    remote_app_apply();   // a discarded Remote App switch is undone here
}

// Rebuilds the row list of the PATHS tab: a "LOCAL PATH" header +
// one row per configured local music path + a "+ new path" row, then the
// single DOWNLOAD PATH row, then the same three for the playlist paths.
// Headers are display-only (sel stays -1); everything else gets the next
// selectable index in order, starting at 0.
//
// A section whose vector is still empty still shows one (empty) row: an
// unset path has to be an editable blank field, not a missing one,
// otherwise there'd be nowhere to type the very first path.
std::vector<App::PathRow> App::build_path_rows() const {
    std::vector<PathRow> rows;
    rows.reserve(10);

    int sel = 0;

    auto add_path_section = [&](const char* header, bool playlist) {
        PathRow h;
        h.kind = PathRow::Kind::Header;
        h.label = header;
        rows.push_back(h);

        const std::vector<std::string>& paths = playlist ? settings_.playlists_paths
                                                         : settings_.local_music_paths;
        int count = std::max(1, static_cast<int>(paths.size()));
        for (int i = 0; i < count; ++i) {
            PathRow p;
            p.kind = PathRow::Kind::Path;
            p.sel = sel++;
            p.path_index = i;
            p.playlist_path = playlist;
            rows.push_back(p);
        }

        PathRow add;
        add.kind = PathRow::Kind::AddPath;
        add.sel = sel++;
        add.playlist_path = playlist;
        add.label = "+ new path";
        rows.push_back(add);
    };

    add_path_section("LOCAL PATH", false);

    // DOWNLOAD PATH: yt-dlp's single output folder, deliberately NOT run
    // through add_path_section() -- there is only ever one place downloads
    // land, so there is nothing to list and no "+ new path" to add. Reads
    // and writes settings_.download_folder (see settings_get_value() /
    // settings_commit_edit()) and is auto-injected into the local paths at
    // load/rescan, so setting it is all it takes for downloads to appear
    // in the library.
    {
        PathRow d;
        d.label = "DOWNLOAD PATH";
        d.kind = PathRow::Kind::Path;
        d.sel = sel++;
        d.path_index = -1; // no vector index: d.download_folder says who owns it
        d.download_folder = true;
        rows.push_back(d);
    }

    // (the audio book mode has no playlists: its PATHS tab leaves the three playlist folders out)
    if (!g_settings_book_layout) {
      // PLAYLIST PATH: ONE folder (stored as playlists_paths[0]), like the download folder: no list, no "+ new path".
      {
          PathRow p;
          p.label = "PLAYLIST PATH";
          p.kind = PathRow::Kind::Path;
          p.sel = sel++;
          p.path_index = 0;
          p.playlist_path = true;
          rows.push_back(p);

          PathRow n;
          n.kind = PathRow::Kind::Note;
          n.label = "Changing it copies the existing playlists to the new folder.";
          rows.push_back(n);
      }

      // PLAYLIST EXPORT PATH: ONE folder (settings_.playlist_export_path) that 'e' on the Saved Playlists tab exports to.
      {
          PathRow p;
          p.label = "PLAYLIST EXPORT PATH";
          p.kind = PathRow::Kind::Path;
          p.sel = sel++;
          p.path_index = -1;
          p.export_folder = true;
          rows.push_back(p);

          PathRow n;
          n.kind = PathRow::Kind::Note;
          n.label = "Where [e] on the Saved Playlists tab exports M3U8 / M3U files (default: export, inside the playlist folder).";
          rows.push_back(n);
      }

      // PLAYLIST IMPORT PATH: ONE folder (settings_.playlist_import_path) that 'i' on the Saved Playlists tab reads from.
      {
          PathRow p;
          p.label = "PLAYLIST IMPORT PATH";
          p.kind = PathRow::Kind::Path;
          p.sel = sel++;
          p.path_index = -1;
          p.import_folder = true;
          rows.push_back(p);

          PathRow n;
          n.kind = PathRow::Kind::Note;
          n.label = "Where [i] looks for M3U8 / M3U files (default: import, inside the playlist folder).";
          rows.push_back(n);
          PathRow n2;
          n2.kind = PathRow::Kind::Note;
          n2.label = "The files stay there; imported lists are copied into the imported_lists folder of the playlist folder.";
          rows.push_back(n2);
      }
    }

    // CONVERSION EXPORT PATH: ONE folder (settings_.conversion_export_path) the conversion overlay (SHIFT+c) writes to.
    {
        PathRow p;
        p.label = "CONVERSION EXPORT PATH";
        p.kind = PathRow::Kind::Path;
        p.sel = sel++;
        p.path_index = -1;
        p.conversion_folder = true;
        rows.push_back(p);

        PathRow n;
        n.kind = PathRow::Kind::Note;
        n.label = "Where the file conversion (SHIFT+c) saves converted files (empty = \"conversion-export\" in the download folder).";
        rows.push_back(n);
    }

    // HISTORY PATH: ONE folder (settings_.history_path) that holds history.json.
    {
        PathRow p;
        p.label = "HISTORY PATH";
        p.kind = PathRow::Kind::Path;
        p.sel = sel++;
        p.path_index = -1;
        p.history_folder = true;
        rows.push_back(p);

        PathRow n;
        n.kind = PathRow::Kind::Note;
        n.label = "An existing history.json in the new folder is used, otherwise the current one is copied there.";
        rows.push_back(n);
    }

    // AUDIO BOOK PATH: ONE folder (settings_.audiobook_path) -- the library of the audio book mode (SHIFT and +).
    {
        PathRow p;
        p.label = "AUDIO BOOK PATH";
        p.kind = PathRow::Kind::Path;
        p.sel = sel++;
        p.path_index = -1;
        p.audiobook_folder = true;
        rows.push_back(p);

        PathRow n;
        n.kind = PathRow::Kind::Note;
        n.label = "Audio books: every folder in it with audio files is one book.";
        rows.push_back(n);
        PathRow n2;
        n2.kind = PathRow::Kind::Note;
        n2.label = "A .cue file beside each book records where you last stopped listening.";
        rows.push_back(n2);
    }

    // MILKDROP PRESET PATH: the regular folder first (empty = the usual places; shown as the folder in effect), then any number of
    // further folders -- their presets join the list of the visuals.
    {
        PathRow h;
        h.kind = PathRow::Kind::Header;
        h.label = "MILKDROP PRESET PATH";
        rows.push_back(h);
        PathRow m;
        m.kind = PathRow::Kind::Path;
        m.sel = sel++;
        m.path_index = -1;
        m.milkdrop_path = true;
        m.milkdrop_main = true;
        rows.push_back(m);
        for (int i = 0; i < static_cast<int>(settings_.milkdrop_extra_paths.size()); ++i) {
            PathRow p;
            p.kind = PathRow::Kind::Path;
            p.sel = sel++;
            p.path_index = i;
            p.milkdrop_path = true;
            rows.push_back(p);
        }
        PathRow add;
        add.kind = PathRow::Kind::AddPath;
        add.sel = sel++;
        add.milkdrop_path = true;
        add.label = "+ new path";
        rows.push_back(add);
        PathRow n;
        n.kind = PathRow::Kind::Note;
        n.label = "The first is the regular folder (emptied: the usual places).";
        rows.push_back(n);
        PathRow n2;
        n2.kind = PathRow::Kind::Note;
        n2.label = "The presets of every folder join one list (restarts the visuals).";
        rows.push_back(n2);
    }

    return rows;
}

App::PathRow App::path_row(int selectable_row) const {
    PathRow none; // sel == -1 == "no such row"
    if (selectable_row < 0) return none;
    for (const PathRow& r : build_path_rows()) if (r.sel == selectable_row) return r;
    return none;
}

int App::path_row_count() const {
    int n = 0;
    for (const PathRow& r : build_path_rows()) if (r.sel >= 0) ++n;
    return n;
}

bool App::path_row_is_text(int selectable_row) const {
    PathRow r = path_row(selectable_row);
    return r.sel >= 0 && r.kind == PathRow::Kind::Path;
}

// Maps a selectable PATHS row to the line it is drawn on, once the section
// headers (a blank spacer above the title plus the title itself, i.e. two
// lines each) are accounted for. Used by both the render block and the
// ColorEdit cursor placement, so the two always agree on where a given
// row lands.
// Number of display lines of the whole PATHS list (headers 2, notes and rows 1).
int App::path_display_total() const {
    int disp = 0;
    for (const PathRow& r : build_path_rows()) disp += (r.kind == PathRow::Kind::Header || (r.kind == PathRow::Kind::Path && (r.label && *r.label))) ? 2 : 1;
    return disp;
}

int App::path_display_row(int selectable_row) const {
    int disp = 0;
    for (const PathRow& r : build_path_rows()) {
        if (r.kind == PathRow::Kind::Header) { disp += 2; continue; }
        if (r.kind == PathRow::Kind::Note) { disp++; continue; }
        if (r.sel == selectable_row) return disp + (r.kind == PathRow::Kind::Path && (r.label && *r.label) ? 1 : 0);
        disp += (r.kind == PathRow::Kind::Path && (r.label && *r.label)) ? 2 : 1;
    }
    return disp; // out of range: one past the end
}

// Maps a selectable REFERENCE row -- kRefStart..kRefEnd-1 for the hotkeys,
// then the font-map letters -- to the row it's actually drawn on, once the
// section header/divider lines inserted along the way (one for the
// read-only note at the top, one above each hotkey category, one above the
// font map) are accounted for. Every header contributes two display rows
// (a blank spacer above it plus the title itself). Used by both the render
// block and the ColorEdit cursor placement below.
int App::ref_display_row(int selectable_row) const {
    int headers = 0;
    for (int i = 0; i <= selectable_row; ++i) {
        if (i < kRefEnd) {
            if (i == 0) headers += 2;            // the read-only note (blank + text), just before the reset line
            if (i >= kRefStart && kRefRows[i - kRefStart].header) headers += 2;
        } else {
            if (i == kRefEnd) headers += 2;      // "FONT / CHARACTER MAP"
        }
    }
    return selectable_row + headers;
}

std::string* color_cell(Settings& s, int row, int col) {
    switch (row) {
        case 0: return col == 0 ? &s.border_color : &s.border_color_bottom;
        case 1: return col == 0 ? &s.disk_color : &s.disk_color_end;
        case 2: return col == 0 ? &s.meta_key_color : &s.meta_val_color;
        case 3: return col == 0 ? &s.visualizer_color : &s.visualizer_color_end;
        case 4: return col == 0 ? &s.progress_played_color : &s.progress_remaining_color;
        case 5: return col == 0 ? &s.search_text_color : &s.search_bg_color; // SEARCH: search bar input
        case 6: return col == 0 ? &s.search_inactive_text_color : &s.search_inactive_bg_color; // SEARCH INACTIVE: the idle bar
        case 7: return col == 0 ? &s.list_color : &s.list_inactive_bg_color;
        case 8: return col == 0 ? &s.list_playing_color : &s.list_playing_bg_color;
        case 9: return col == 0 ? &s.list_cursor_color : &s.list_cursor_bg_color;
        case 10: return col == 0 ? &s.queue_color : &s.queue_inactive_bg_color;
        case 11: return col == 0 ? &s.queue_playing_color : &s.queue_playing_bg_color;
        case 12: return col == 0 ? &s.queue_cursor_color : &s.queue_cursor_bg_color;
        case 13: return col == 0 ? &s.inactive_line_color : &s.inactive_line_bg_color;
        case 14: return col == 0 ? &s.active_line_color : &s.active_line_bg_color;
        case 15: return col == 0 ? &s.active_word_color : &s.active_word_bg_color;
        case 16: return col == 0 ? &s.header_color : nullptr; // HEADER: text color only, no background cell
        case 17: return col == 0 ? &s.legend_color : &s.legend_cmd_color; // LEGEND: KEY-CMD (the keys) | COMMAND (their descriptions), both text colors
        case 18: return col == 0 ? &s.tab_current_color : &s.tab_other_color; // TAB NAMES: current / other (both text colours)
        case 19: return col == 0 ? &s.change_text_color : &s.change_bg_color; // CHANGE: a field actively being typed into
        case 20: return col == 0 ? &s.focus_color : nullptr; // FOCUS: the pane focus indicator, text color only
        case 21: return col == 0 ? &s.info_color : nullptr; // INFO: the info row at the bottom of the main screen, text color only
        default: return nullptr;
    }
}

// The Colors tab, top to bottom: row 0 = THEME | CREATE THEME, row 1 = BORDER_COLOR, row 2 = SMOOTHNESS (rough /
// smooth), rows 3.. = the other colour rows. color_cell() and the theme creator count the colour rows alone (0..21).
int color_row_of_tab(int t) { return t == 1 ? 0 : (t >= 3 ? t - 2 : -1); }
int tab_row_of_color(int c) { return c == 0 ? 1 : c + 2; }
// The Colours tab is 26 lines long (THEME, a rule, 22 colour rows, SMOOTHNESS and one more rule). A window that is too short for
// all of them shows a part, scrolled so that the chosen row stays in view (the same rule as the PATHS tab: the row in the middle).
int colors_line_of(int c) { return 2 + c + (c >= 1 ? 1 : 0) + (c >= 5 ? 1 : 0); }   // the line of colour row c (0 = the first line of the tab)
int colors_sel_line(int settings_row) {
    if (settings_row <= 0) return 0;
    if (settings_row == 2) return 3;   // SMOOTHNESS
    for (int c = 0; c < 22; ++c) if (tab_row_of_color(c) == settings_row) return colors_line_of(c);
    return 0;
}
int colors_first_line(int settings_row, int visible) {
    return std::clamp(colors_sel_line(settings_row) - visible / 2, 0, std::max(0, kColorsLines - visible));
}

std::string* App::color_field_ptr(int row, int col) {
    const int c = color_row_of_tab(row);
    return c < 0 ? nullptr : color_cell(settings_, c, col);
}

// ---- colour themes: the Settings fields a theme sets, keyed like config.txt ------------------------------
namespace {
struct ThemeKey { const char* key; std::string Settings::* p; };
const ThemeKey kThemeKeys[] = {
    {"ColorBorderTop", &Settings::border_color},            {"ColorBorderBottom", &Settings::border_color_bottom},
    {"ColorDiskTop", &Settings::disk_color},                {"ColorDiskBottom", &Settings::disk_color_end},
    {"ColorMetadataKey", &Settings::meta_key_color},        {"ColorMetadataVal", &Settings::meta_val_color},
    {"ColorVizLeft", &Settings::visualizer_color},          {"ColorVizRight", &Settings::visualizer_color_end},
    {"ColorProgressBarPlayed", &Settings::progress_played_color}, {"ColorProgressBarPending", &Settings::progress_remaining_color},
    {"ColorSearchFg", &Settings::search_text_color},        {"ColorSearchBg", &Settings::search_bg_color},
    {"ColorSearchInactiveFg", &Settings::search_inactive_text_color}, {"ColorSearchInactiveBg", &Settings::search_inactive_bg_color},
    {"ColorListInactiveFg", &Settings::list_color},         {"ColorListInactiveBg", &Settings::list_inactive_bg_color},
    {"ColorListPlayingFg", &Settings::list_playing_color},  {"ColorListPlayingBg", &Settings::list_playing_bg_color},
    {"ColorListCursorFg", &Settings::list_cursor_color},    {"ColorListCursorBg", &Settings::list_cursor_bg_color},
    {"ColorQueueInactiveFg", &Settings::queue_color},       {"ColorQueueInactiveBg", &Settings::queue_inactive_bg_color},
    {"ColorQueuePlayingFg", &Settings::queue_playing_color}, {"ColorQueuePlayingBg", &Settings::queue_playing_bg_color},
    {"ColorQueueCursorFg", &Settings::queue_cursor_color},  {"ColorQueueCursorBg", &Settings::queue_cursor_bg_color},
    {"ColorLyricsInactiveFg", &Settings::inactive_line_color}, {"ColorLyricsInactiveBg", &Settings::inactive_line_bg_color},
    {"ColorLyricsActiveLineFg", &Settings::active_line_color}, {"ColorLyricsActiveLineBg", &Settings::active_line_bg_color},
    {"ColorLyricsActiveWordFg", &Settings::active_word_color}, {"ColorLyricsActiveWordBg", &Settings::active_word_bg_color},
    {"ColorHeader", &Settings::header_color},               {"ColorLegend", &Settings::legend_color}, {"ColorLegendCommand", &Settings::legend_cmd_color},
    {"ColorTabCurrent", &Settings::tab_current_color},      {"ColorTabOther", &Settings::tab_other_color},
    {"ColorChangeFg", &Settings::change_text_color},        {"ColorChangeBg", &Settings::change_bg_color},
    {"ColorFocus", &Settings::focus_color},
    {"ColorInfo", &Settings::info_color},
};

themes::Theme theme_capture(const Settings& s, themes::Theme base) {
    base.builtin = false;
    for (const ThemeKey& k : kThemeKeys) base.set(k.key, s.*(k.p));
    return base;
}

} // namespace

// (declared in app_settings_shared.h: the theme screen is in app_settings_screen.cpp)
bool theme_matches(const Settings& s, const themes::Theme& t) {
    int known = 0;
    for (const ThemeKey& k : kThemeKeys) {
        const std::string* v = t.get(k.key, false);
        if (!v) continue;
        ++known;
        if (*v != s.*(k.p)) return false;
    }
    return known > 0;
}

// (declared in app_internal.h: app.cpp applies a theme too)
void theme_apply(Settings& s, const themes::Theme& t) {
    for (const ThemeKey& k : kThemeKeys) if (const std::string* v = t.get(k.key, false)) s.*(k.p) = *v;
    // a theme written before the focus indicator had a color of its own: it gets the theme's header color
    if (!t.get("ColorFocus", false) && t.get("ColorHeader", false)) s.focus_color = s.header_color;
}

// The theme the audio book mode starts with, until a theme is picked there.
void apply_book_default_theme(Settings& s) {
    const std::vector<themes::Theme> all = themes::load_all();
    const int i = themes::find_name(all, "Rose Pine");
    if (i >= 0) theme_apply(s, all[static_cast<size_t>(i)]);
}

int App::theme_current_index() const {
    // a theme of your own wins over a built-in one with exactly the same colours (a renamed copy keeps its new name)
    for (size_t i = 0; i < theme_->list.size(); ++i) if (!theme_->list[i].builtin && theme_matches(settings_, theme_->list[i])) return static_cast<int>(i);
    for (size_t i = 0; i < theme_->list.size(); ++i) if (theme_matches(settings_, theme_->list[i])) return static_cast<int>(i);
    return -1;
}

// Colours that are no theme (the THEME row shows "(custom)") would be gone once another theme is applied -- when it was forgotten to save them
// ([s] in the creator, or a name of their own). So they are kept as the theme "Last custom", replaced each time. True when they were saved.
bool App::theme_autosave_custom() {
    if (theme_->list.empty() || theme_current_index() >= 0) return false;
    themes::Theme t = theme_capture(settings_, theme_->list[0]);
    t.name = "Last custom";
    std::string err;
    if (!themes::save_theme(t, err)) { ConsoleLog::instance().log_basic("theme: the colours in use could not be kept as \"Last custom\": " + err); return false; }
    theme_->list = themes::load_all();
    return true;
}

void App::theme_open_picker() {
    theme_->list = themes::load_all();
    theme_->sel = std::max(0, theme_current_index());
    theme_->ui = 1;
    force_redraw_ = true;
}

// edit_current (key [e]): the creator opens on the colours in use. If they are a theme of your own, its name is already in the
// NAME field and saving overwrites it (after a question); a built-in theme (or colours that match no theme) needs a new name.
void App::theme_open_creator(bool edit_current) {
    theme_->list = themes::load_all();
    const int cur = theme_current_index();
    theme_->base = theme_->list[static_cast<size_t>(cur >= 0 ? cur : 0)];
    theme_->draft = settings_;
    theme_->draft_text = settings_to_text(theme_->draft);
    leave_prompt_ = 0;
    theme_->name.clear();
    status_line_.clear();
    if (edit_current) {
        if (cur >= 0 && !theme_->list[static_cast<size_t>(cur)].builtin) theme_->name = theme_->list[static_cast<size_t>(cur)].name;
        else status_line_ = cur >= 0 ? "\"" + theme_->list[static_cast<size_t>(cur)].name + "\" is built in and cannot be overwritten: give your edit a new name"
                                     : "these colors are not a saved theme: give them a name";
    }
    theme_->name_initial = theme_->name;
    theme_->row = -1;
    theme_->col = 0;
    theme_->ui = 2;
    force_redraw_ = true;
}

// [s] in the creator: a name is needed, a built-in theme cannot be overwritten, and overwriting a theme of your own is asked first
// (leave_prompt_ 3; [y] then calls theme_save_new()).
void App::theme_try_save() {
    const std::string name = themes::sanitize_name(theme_->name);
    if (name.empty()) { status_line_ = "give the theme a name first (NAME row), then [s]"; force_redraw_ = true; return; }
    const std::vector<themes::Theme> all = themes::load_all();
    const int at = themes::find_name(all, name);
    if (at >= 0) {
        const themes::Theme& t = all[static_cast<size_t>(at)];
        if (t.builtin) { status_line_ = "\"" + t.name + "\" is a built-in theme and cannot be overwritten -- pick another name"; force_redraw_ = true; return; }
        leave_prompt_ = 3;
        force_redraw_ = true;
        return;
    }
    theme_save_new();
}

void App::theme_delete_selected() {
    if (theme_->sel < 0 || theme_->sel >= static_cast<int>(theme_->list.size())) return;
    const std::string name = theme_->list[static_cast<size_t>(theme_->sel)].name;
    std::string err;
    if (!themes::delete_theme(name, err)) { status_line_ = err; return; }
    theme_->list = themes::load_all();
    theme_->sel = std::clamp(theme_->sel, 0, std::max(0, static_cast<int>(theme_->list.size()) - 1));
    status_line_ = "THEME \"" + name + "\" DELETED";
}

void App::theme_save_new() {
    themes::Theme t = theme_capture(theme_->draft, theme_->base);
    t.name = themes::sanitize_name(theme_->name);
    std::string err;
    if (!themes::save_theme(t, err)) { status_line_ = err; return; }
    theme_->list = themes::load_all();
    theme_apply(settings_, t);
    theme_->ui = 0;
    status_line_ = "THEME \"" + t.name + "\" SAVED AND APPLIED (s saves the settings)";
    force_redraw_ = true;
}

std::filesystem::path theme_dir_path(std::string dir) {
    if (!dir.empty() && dir[0] == '~' && (dir.size() == 1 || dir[1] == '/' || dir[1] == '\\')) {
        const char* home = std::getenv("HOME");
        if (!home || !*home) home = std::getenv("USERPROFILE");
        if (home) dir = std::string(home) + dir.substr(1);
    }
    return path_from_utf8(dir);
}

void App::theme_open_export() {
    theme_->list = themes::load_all();
    const int cur = theme_current_index();
    theme_->io_name = cur >= 0 ? theme_->list[static_cast<size_t>(cur)].name : std::string("My Theme");
    if (theme_->io_dir.empty()) theme_->io_dir = path_utf8(themes::exchange_dir());
    theme_->io_row = 0;
    theme_->ui = 4;
    force_redraw_ = true;
}

void App::ThemeState::theme_io_rescan() {
    io_files = themes::list_theme_files(theme_dir_path(io_dir));
    io_sel = std::clamp(io_sel, 0, std::max(0, static_cast<int>(io_files.size()) - 1));
}

void App::theme_open_import() {
    theme_->list = themes::load_all();
    if (theme_->io_dir.empty()) theme_->io_dir = path_utf8(themes::exchange_dir());
    theme_->io_sel = 0;
    theme_->theme_io_rescan();
    theme_->io_row = theme_->io_files.empty() ? 0 : 1;
    theme_->ui = 5;
    force_redraw_ = true;
}

void App::theme_import_files(const std::vector<std::filesystem::path>& files) {
    int n = 0;
    std::string last, err;
    for (const auto& f : files)
        for (themes::Theme& t : themes::read_theme_file(f)) {
            const std::string name = themes::import_theme(t, err);
            if (!name.empty()) { ++n; last = name; }
        }
    theme_->list = themes::load_all();
    theme_->ui = 0;
    status_line_ = n == 0 ? (err.empty() ? std::string("no theme found in that file") : err)
                          : "IMPORTED " + std::to_string(n) + " THEME" + (n == 1 ? "" : "S") + (n == 1 ? ": " + last : std::string()) + " -- pick it in the THEME row";
    force_redraw_ = true;
}

void App::handle_theme_key(int key) {
    const int n = static_cast<int>(theme_->list.size());
    if (theme_->ui == 4) { // export the current colours as a theme file
        if (key == 27 || key == 'q' || key == 'Q') { theme_->ui = 0; status_line_.clear(); force_redraw_ = true; return; }
        if (key == 'A') { theme_->io_row = 0; return; }
        if (key == 'B') { theme_->io_row = 1; return; }
        if (key == '\r' || key == '\n') {
            color_edit_buffer_ = theme_->io_row == 0 ? theme_->io_name : theme_->io_dir;
            edit_caret_ = edit_anchor_ = color_edit_buffer_.size();
            edit_owner_ = "settings";
            mode_ = Mode::ColorEdit;
            return;
        }
        if (key == 's' || key == 'S' || key == kKeyCtrlS) {
            const std::string name = themes::sanitize_name(theme_->io_name);
            if (name.empty()) { status_line_ = "give the theme a name first"; return; }
            const int cur = theme_current_index();
            themes::Theme t = theme_capture(settings_, theme_->list[static_cast<size_t>(cur >= 0 ? cur : 0)]);
            t.name = name;
            const std::filesystem::path file = theme_dir_path(theme_->io_dir) / themes::file_name_for(name);
            std::string err;
            if (!themes::write_theme_file(file, t, err)) { status_line_ = err; return; }
            theme_->ui = 0;
            status_line_ = "EXPORTED " + path_utf8(file);
            force_redraw_ = true;
        }
        return;
    }
    if (theme_->ui == 5) { // import theme files from a folder
        const int nf = static_cast<int>(theme_->io_files.size());
        if (key == 27 || key == 'q' || key == 'Q') { theme_->ui = 0; status_line_.clear(); force_redraw_ = true; return; }
        if (key == 'A') { if (theme_->io_row == 1 && theme_->io_sel > 0) --theme_->io_sel; else theme_->io_row = 0; return; }
        if (key == 'B') {
            if (theme_->io_row == 0) { if (nf > 0) theme_->io_row = 1; }
            else if (theme_->io_sel < nf - 1) ++theme_->io_sel;
            return;
        }
        if (key == '\r' || key == '\n') {
            if (theme_->io_row == 0) {
                color_edit_buffer_ = theme_->io_dir;
                edit_caret_ = edit_anchor_ = color_edit_buffer_.size();
                edit_owner_ = "settings";
                mode_ = Mode::ColorEdit;
            } else if (theme_->io_sel >= 0 && theme_->io_sel < nf) {
                theme_import_files({theme_->io_files[static_cast<size_t>(theme_->io_sel)]});
            }
            return;
        }
        if (key == 'a' || key == kKeyCtrlS) { if (nf > 0) theme_import_files(theme_->io_files); return; }
        return;
    }
    if (theme_->ui == 1 || theme_->ui == 3) {
        if (theme_->peek && last_key_was_arrow() && (key == 'A' || key == 'B')) {   // UP / DOWN in the open preview: the previous / next theme, shown at once
            if (key == 'A') { if (theme_->sel > 0) --theme_->sel; }
            else if (theme_->sel < n - 1) ++theme_->sel;
            peek_frame_.clear(); force_redraw_ = true;
            return;
        }
        if (theme_->peek) { theme_->peek = false; peek_frame_.clear(); force_redraw_ = true; return; }   // any other key closes the preview
        if (key == 'P' && !last_key_was_arrow() && theme_->sel >= 0 && theme_->sel < n) { theme_->peek = true; peek_frame_.clear(); force_redraw_ = true; return; }
        if (key == 27 || key == 'q' || key == 'Q') { theme_->ui = (theme_->ui == 3) ? 2 : 0; return; }
        if ((key == 'A' || key == 'B') && last_key_was_arrow() && last_key_was_shifted()) {   // SHIFT+up / down: a page
            const int page = std::max(1, theme_->page - 1);
            theme_->sel = std::clamp(theme_->sel + (key == 'A' ? -page : page), 0, std::max(0, n - 1));
            return;
        }
        if (key == 'A') { if (theme_->sel > 0) --theme_->sel; return; }
        if (key == 'B') { if (theme_->sel < n - 1) ++theme_->sel; return; }
        if (key == kKeyHome) { theme_->sel = 0; return; }
        if (key == kKeyEnd) { theme_->sel = std::max(0, n - 1); return; }
        if (theme_->ui == 1 && key == 'D' && !last_key_was_arrow() && theme_->sel >= 0 && theme_->sel < n) {   // SHIFT+d: delete a theme of your own
            const themes::Theme& t = theme_->list[static_cast<size_t>(theme_->sel)];
            if (t.builtin) status_line_ = "\"" + t.name + "\" is a built-in theme and cannot be deleted";
            else leave_prompt_ = 4;   // "Do you want to delete theme?" ([y] calls theme_delete_selected())
            force_redraw_ = true;
            return;
        }
        if ((key == '\r' || key == '\n') && theme_->sel >= 0 && theme_->sel < n) {
            const themes::Theme& t = theme_->list[static_cast<size_t>(theme_->sel)];
            if (theme_->ui == 1) {
                const std::string picked = t.name;   // (the list is read again when "Last custom" is saved: `t` must not be used after it)
                themes::Theme chosen = t;
                const bool kept = theme_autosave_custom();
                theme_apply(settings_, chosen);
                theme_->ui = 0;
                status_line_ = kept ? "Kept as \"Last custom\". THEME: " + picked + " (s saves the settings)"   // (the note first: a long theme name must not push it off a narrow screen)
                             : "THEME: " + picked + " (s saves the settings)";
            } else {
                theme_apply(theme_->draft, t);
                theme_->base = t;
                theme_->ui = 2;
                status_line_ = "template: " + t.name;
            }
            force_redraw_ = true;
        }
        return;
    }
    // --- the CREATE THEME overlay ---
    if (key == 27 || key == 'q' || key == 'Q') {
        // anything made here is lost on ESC: ask first (the theme is only kept by [s])
        if (theme_->name != theme_->name_initial || settings_to_text(theme_->draft) != theme_->draft_text) { leave_prompt_ = 2; force_redraw_ = true; return; }
        theme_->ui = 0; status_line_.clear(); force_redraw_ = true; return;
    }
    if (key == 's' || key == 'S' || key == kKeyCtrlS) { theme_try_save(); return; }
    if (key == 'A') {
        if (theme_->row >= 0) { --theme_->row; if (theme_->row < 0) theme_->col = 0; }
        return;
    }
    if (key == 'B') {
        if (theme_->row < 21) { ++theme_->row; if (theme_->col == 1 && !color_cell(theme_->draft, theme_->row, 1)) theme_->col = 0; }
        return;
    }
    if (key == 'C') {
        if (theme_->row < 0) theme_->col = 1;
        else if (color_cell(theme_->draft, theme_->row, 1)) theme_->col = 1;
        return;
    }
    if (key == 'D') { theme_->col = 0; return; }
    if (key == '\r' || key == '\n') {
        if (theme_->row < 0 && theme_->col == 1) { theme_->ui = 3; theme_->sel = 0;
            for (int i = 0; i < n; ++i) if (theme_->list[static_cast<size_t>(i)].name == theme_->base.name) theme_->sel = i;
            return; }
        if (theme_->row < 0) color_edit_buffer_ = theme_->name;
        else { std::string* c = color_cell(theme_->draft, theme_->row, theme_->col); color_edit_buffer_ = c ? *c : ""; }
        edit_caret_ = edit_anchor_ = color_edit_buffer_.size();
        edit_owner_ = "settings";
        mode_ = Mode::ColorEdit;
        return;
    }
}

// Tabs 1 and 2 are a list of category headers and rows that can be longer than the panel: the first line shown is
// chosen so that the selected row is in the middle (and its category header stays visible when it is right below it).
int App::settings_tab_first_line(int /*W*/, int visible) const {
    const auto& lay = settings_layout(settings_tab_);
    const int total = static_cast<int>(lay.size());
    const int cur = settings_item_line(settings_tab_, settings_row_);
    int first = std::clamp(cur - visible / 2, 0, std::max(0, total - visible));
    const int need = (cur > 0 && lay[static_cast<size_t>(cur - 1)].header) ? cur - 1 : cur;
    if (first > need) first = need;
    return std::max(0, first);
}

int App::settings_max_row() const {
    // Matches get_max_row(): SCHEMA.size() - 1 for each tab, extended for
    // the Reference tab's appended font-map rows and the About tab's
    // scrollable text (both computed dynamically, not hardcoded, so they
    // track the actual font_map/about_app_text() content).
    switch (settings_tab_) {
        case 0: return 23; // THEME row + 22 colour rows + the SMOOTHNESS row (the extras are SEARCH, SEARCH INACTIVE, HEADER, LEGEND, TAB NAMES, CHANGE, FOCUS and INFO)
        case 1: case 2: return settings_item_count(settings_tab_) - 1; // GENERAL / ANIMA/VIZ: the rows of the layout
        case 3: return path_row_count() - 1; // PATHS: every selectable path/"+ new path" row
        case 4: {
            int letters = 0;
            for (char c = 'A'; c <= 'Z'; ++c) if (settings_.font_map.count(c)) ++letters;
            return kRefEnd + letters - 1; // hotkeys + N font-map rows
        }
        case 5: {
            int MAX_Y = std::max(term_rows_ - 2, 11);
            int visible = std::max(1, MAX_Y - 3);
            int total = static_cast<int>(about_app_text().size());
            return std::max(0, total - visible); // scroll range, not a field cursor
        }
        default: return 0;
    }
}

// The place (0-based) of the "." cycle a "Viz Order n" row stands for (kSidOrder7 is not next to the others in SetId), -1 for any other row.
static int viz_order_row(int id) { return id >= kSidOrder1 && id <= kSidOrder6 ? id - kSidOrder1 : id == kSidOrder7 ? 6 : -1; }

static std::string vivid_text(int v) { return v < 0 ? std::string("as disk") : std::to_string(std::clamp(v, 0, 150)) + "%"; }   // (an element's vividness: -1 = as the disk)

std::string App::settings_get_value(int row, int col) const {
    // Matches getVal(k): config value if set, else the hardcoded default
    // for the 7 keys that have one, else "___" (unset). Colors format
    // their own "___"-equivalent as "none" at render time instead.
    if (settings_tab_ == 0) {
        if (row == 2) return col == 0 ? (settings_.border_smooth ? "smooth" : "rough") : "";
        std::string* p = const_cast<App*>(this)->color_field_ptr(row, col);
        return p ? *p : "";
    }
    if (settings_tab_ == 1 || settings_tab_ == 2) {
        // The toggle rows read straight off their bool; the pick rows return the name of their choice.
        bool v = false;
        const int vid = settings_item_id(settings_tab_, row);
        if (vid >= kSidChStyle && vid <= kSidChWinRes) return chladni_row_value(settings_.chladni, kChStyle + vid - kSidChStyle);
        switch (vid) {
            case kSidDisk: return settings_.element_disk ? "Show Disk / Cover" : "Remove Field";
            case kSidDummy: v = settings_.element_dummy_buttons; break;
            case kSidDiskBorder: v = settings_.disk_border; break;
            case kSidSharpCorners: v = settings_.sharp_corners; break;
            case kSidQueue: v = settings_.element_queue; break;
            case kSidInfoBar: v = settings_.info_bar; break;
            case kSidWave: v = settings_.element_waveform; break;
            case kSidVizField: v = settings_.element_vizfield; break;
            case kSidLyricsEngine: v = settings_.element_lyrics; break;
            // "Lyrics/Viz Default" isn't a bool: it cycles sphere / osci / spectro / lyrics (see settings_options_for() and settings_commit_edit()).
            case kSidLyricViz: return settings_.viz_default == 4 ? "last used" : settings_.viz_default == 5 ? "video" : settings_.viz_default == 6 ? "milkdrop" : settings_.viz_default == 7 ? "chladni" : viz_row_name(settings_.viz_default);
            case kSidVisualizer: v = settings_.element_visualizer; break;
            case kSidNoVideoViz: return settings_.novideo_viz == 0 ? "sphere" : settings_.novideo_viz == 1 ? "osci" : settings_.novideo_viz == 2 ? "spectro" : settings_.novideo_viz == 3 ? "none" : settings_.novideo_viz == 5 ? "milkdrop" : settings_.novideo_viz == 6 ? "chladni" : "lyrics";
            case kSidVideoLyrics: return lyr_mode_name(settings_.video_lyrics);
            case kSidVideoSize: return settings_.video_size == 1 ? "cropped" : settings_.video_size == 2 ? "full" : settings_.video_size == 3 ? "framed" : "regular";
            case kSidVideoFx: return video_fx_name(settings_.video_fx);
            case kSidVideoContrast: return std::to_string(std::clamp(settings_.video_contrast, 0, 100)) + "%";
            case kSidVideoBrightness: return std::to_string(std::clamp(settings_.video_brightness, 0, 100)) + "%";
            case kSidVideoColors: return std::to_string(std::clamp(settings_.video_colors, 0, 100)) + "%";
            case kSidVideoChroma: return chroma_name(settings_.video_chroma);
            case kSidVideoDither: return dither_name(settings_.video_dither);
            case kSidVideoBase: return base_name(settings_.video_base);
            case kSidVideoFxContrast: return fxc_name(settings_.video_fxc);
            case kSidVideoGradSat: return std::to_string(std::clamp(settings_.video_grad_sat, 0, 100)) + "%";
            case kSidVideoGradVivid: return std::to_string(std::clamp(settings_.video_grad_vivid, 0, 100)) + "%";
            case kSidWaveVivid: return std::to_string(std::clamp(settings_.wave_vivid, 0, 150)) + "%";
            case kSidDiskVivid: return std::to_string(std::clamp(settings_.disk_vivid, 0, 150)) + "%";
            case kSidScopeVivid: return vivid_text(settings_.scope_vivid);
            case kSidSpectroVivid: return vivid_text(settings_.spectro_vivid);
            case kSidBarsVivid: return vivid_text(settings_.bars_vivid);
            case kSidVolVivid: return vivid_text(settings_.volume_vivid);
            case kSidVideoRound: return settings_.video_round ? "on" : "off";
            case kSidMdFps: return std::to_string(settings_.milkdrop_fps);
            case kSidMdRes: return std::to_string(settings_.milkdrop_res);
            case kSidMdDuration: return settings_.milkdrop_preset_secs <= 0 ? std::string("off") : std::to_string(settings_.milkdrop_preset_secs) + " s";
            case kSidMdCutSens: { char b[8]; std::snprintf(b, sizeof b, "%.1f", std::clamp(settings_.milkdrop_cut_sens, 5, 60) / 10.0); return b; }
            case kSidMdPreset: return (settings_.milkdrop_default_preset.empty() ? std::string("none (one from the list)") : truncate_str(path_utf8(path_from_utf8(settings_.milkdrop_default_preset).stem()), 40)) + "  [ENTER] choose";
            case kSidMdBrowse: return "[ENTER] open";
            case kSidMdRandom: return "[ENTER] random";
            case kSidMdGpu: return milkdrop_gpu_label(settings_.milkdrop_gpu);
            case kSidMdHcd: return std::to_string(std::clamp(settings_.milkdrop_hcd, 3, 120)) + " s";
            case kSidMdMesh: return mesh_name(settings_.milkdrop_mesh);
            case kSidMdRatio: return milkdrop_ratio_name(settings_.milkdrop_ratio);
            case kSidMdBright: return std::to_string(std::clamp(settings_.milkdrop_bright, 0, 100)) + "%";
            case kSidMdSat: return std::to_string(std::clamp(settings_.milkdrop_sat, 0, 100)) + "%";
            case kSidMdContrast: return std::to_string(std::clamp(settings_.milkdrop_contrast, 0, 100)) + "%";
            case kSidMdFolder: return md_shuffle_label();
            case kSidMdVar: return settings_.milkdrop_var <= 0 ? std::string("off") : std::to_string(std::clamp(settings_.milkdrop_var, 0, 30)) + " s";
            case kSidMdTransition: return settings_.milkdrop_transition <= 0 ? std::string("cut") : std::to_string(settings_.milkdrop_transition) + " s";
            case kSidMdFx: return video_fx_name(video_fx_canon(settings_.milkdrop_fx));
            case kSidMdDither: return dither_name(settings_.milkdrop_dither);
            case kSidReduceDelay: return std::to_string(settings_.effective_reduce_delay()) + " s";
            case kSidMdColors: return settings_.milkdrop_fixed_colors ? "fixed" : "adaptive";
            case kSidVideoCover: return settings_.video_cover == 1 ? "thumbnail" : settings_.video_cover == 2 ? "disk" : settings_.video_cover == 3 ? "thumbnail fallback" : "cover";
            case kSidVideoClap: return settings_.video_clap == 2 ? "none" : settings_.video_clap == 0 ? "text note" : "clap";
            case kSidCoverChroma: return chroma_name(settings_.cover_chroma);
            case kSidVideoRes: return video_res_label(settings_.video_res, gfxs_.proto == GfxProto::Sixel);
            case kSidVideoBuffer: return std::to_string(settings_.video_buffer) + " MB";
            case kSidVideoFps: return settings_.video_fps >= 60 ? "60" : "25";
            case kSidVideoHw: return settings_.video_hw ? "true" : "false";
            case kSidWindowBar: return settings_.window_bar;
            case kSidProcThreads: return settings_.proc_threads <= 0 ? "auto" : std::to_string(settings_.proc_threads);
            case kSidGapless: return settings_.gapless == 2 ? "full" : settings_.gapless == 1 ? "album" : "off";
            case kSidVideoMp3: return settings_.video_mp3 ? "true" : "false";
            case kSidUseVideo: v = settings_.video_mode; break;
            case kSidNoLyricsViz: return settings_.nolyrics_viz == 1 ? "osci" : settings_.nolyrics_viz == 2 ? "spectro" : settings_.nolyrics_viz == 3 ? "none" : settings_.nolyrics_viz == 4 ? "video" : settings_.nolyrics_viz == 5 ? "milkdrop" : settings_.nolyrics_viz == 6 ? "chladni" : "sphere";
            case kSidStereo: v = settings_.stereo; break;
            case kSidPauseFade: v = settings_.pause_fade; break;
            case kSidAutoPlay: v = settings_.auto_play; break;
            case kSidPauseSphere: v = settings_.pause_sphere; break;
            case kSidMultiViz: v = settings_.multiviz; break;
            case kSidWideSpectrum: v = settings_.wide_spectrum; break;
            case kSidMvMain: case kSidMvSecond: case kSidMvThird: return mv_pick_name(vid == kSidMvMain ? settings_.mv_main : vid == kSidMvSecond ? settings_.mv_2 : settings_.mv_3, vid == kSidMvMain);
            case kSidUseMilkdrop: v = settings_.use_milkdrop; break;
            case kSidMdShuffle: v = settings_.milkdrop_shuffle; break;
            case kSidMdFavShuffle: v = settings_.milkdrop_fav_shuffle; break;
            case kSidMdHardCuts: v = settings_.milkdrop_hard_cuts; break;
            case kSidMdAspect: v = settings_.milkdrop_aspect; break;
            case kSidMdLock: v = settings_.milkdrop_lock; break;
            case kSidMdClean: v = settings_.milkdrop_clean; break;
            case kSidMdShowName: v = settings_.milkdrop_show_name; break;
            case kSidMdUseFx: v = settings_.milkdrop_fx_on; break;
            case kSidVideoFxOn: v = settings_.video_fx_on; break;
            case kSidMdAuto: v = settings_.milkdrop_auto; break;
            case kSidBlackBg: v = settings_.black_background; break;
            case kSidShareProfiles: v = settings_.share_profiles; break;
            case kSidSpectroHistory: v = settings_.spectro_history; break;
            case kSidBookAsk: v = settings_.book_ask_bookmark; break;
            case kSidAlbumCover: v = settings_.album_cover; break;
            case kSidCoverMode: return settings_.cover_mode == 0 ? "Just Cover" : settings_.cover_mode == 1 ? "Cover with Gradient" : settings_.cover_mode == 4 ? "Cover behind Disk (Full Anima)" : settings_.cover_mode == 5 ? "Cover ASCII" : settings_.cover_mode == 6 ? "Cover ASCII with Gradient" : settings_.cover_mode == 3 ? "Cover behind Disk v2" : "Cover behind Disk";
            case kSidCoverContrast: return std::to_string(std::clamp(settings_.cover_contrast, 0, 200)) + "%";
            case kSidCoverBrightness: return std::to_string(std::clamp(settings_.cover_brightness, 0, 100)) + "%";
            case kSidCoverColors: return std::to_string(std::clamp(settings_.cover_colors, 0, 100)) + "%";
            case kSidCoverGradSat: return std::to_string(std::clamp(settings_.cover_grad_sat, 0, 100)) + "%";
            case kSidCoverVivid: return vivid_text(settings_.cover_vivid);
            case kSidCoverSearch: {
                static const char* names[] = {"Default", "Folder First", "Within File First", "Image in Folder Only", "Within File Only"};
                return names[std::clamp(settings_.cover_search, 0, 4)];
            }
            case kSidBookCover: v = settings_.book_cover; break;
            case kSidBookCoverWave: v = settings_.book_cover_wave; break;
            case kSidUpdateCheck: v = settings_.update_check; break;
            case kSidMediaKeys: v = settings_.media_keys; break;
            case kSidRateCap: v = settings_.rate_cap_96; break;
            case kSidFullScreen: v = settings_.full_screen; break;
            case kSidReduceMotion: v = settings_.reduce_motion_paused; break;
            case kSidReduceUnfocused: v = settings_.reduce_motion_unfocused; break;
            case kSidLowResource: v = settings_.low_resource; break;
            case kSidUseTermSettings: v = settings_.use_terminal_settings; break;
            case kSidTermSize: return col == 1 ? std::to_string(settings_.terminal_rows) : std::to_string(settings_.terminal_cols);   // "cols x rows": two fields
            case kSidLatinLookup: v = settings_.latin_lookup; break;
            case kSidLatinMacrons: v = settings_.latin_macrons; break;
            case kSidLatinWo: v = settings_.latin_wo; break;
            case kSidLatinHanzi: return settings_.latin_hanzi == 1 ? "Chin." : settings_.latin_hanzi == 2 ? "Jap." : "Leave";
            case kSidModeText: v = settings_.show_mode_text; break;
            case kSidLeaveOut: v = settings_.leave_out_deleted; break;
            case kSidLyricsVariants: v = settings_.lyrics_name_variants; break;
            case kSidLibReport: case kSidLibDups: return "[ENTER] open";   // the MESSY LIBRARY? overlays
            case kSidCliScripts: return "[ENTER] open";   // the script overlay (the command line's library and editor)
            case kSidRemoteApp: return settings_.remote_app ? "on   [ENTER] settings" : "off  [ENTER] settings";   // opens the REMOTE APP overlay
            case kSidCheckUpdate: return update_check::check_busy() ? std::string("checking ...") : std::string("[ENTER] to check");
            case kSidBookSpeed: return speed_label(settings_.book_speed);
            case kSidAudioDevice: return audio_device_label() + "  [ENTER] choose";
            case kSidNormalize: v = settings_.normalize; break;
            case kSidVideoAuto: v = settings_.video_auto; break;
            case kSidBigMdNoVideo: v = settings_.vfull_md_novideo; break;
            case kSidFadeIn: v = settings_.fade_in; break;
            case kSidFadeOut: v = settings_.fade_out; break;
            case kSidFadeCross: v = settings_.fade_cross; break;
            case kSidFadeTrim: v = settings_.fade_trim; break;
            case kSidFadeLen: return fade_len_label(settings_.fade_len_ms);
            case kSidFadeCurve: return fade_curve_name(settings_.fade_curve);
            case kSidInfoLegend: return info_legend_name(settings_.info_legend);
            case kSidFadeThr: return std::to_string(settings_.fade_trim_db) + " dB";
            case kSidMetaOnly: v = settings_.meta_only; break;
            case kSidEmoji: return settings_.emoji_mode == 1 ? "Safe" : settings_.emoji_mode == 2 ? "All" : "Off";
            case kSidMarquee: v = settings_.marquee; break;
            case kSidTermDefaultFont: v = settings_.terminal_default_font; break;
            case kSidUseLyrics: v = settings_.use_lyrics; break;
            case kSidBookForceNote: v = settings_.book_force_note; break;
            case kSidUseOsci: v = settings_.use_osci; break;
            case kSidUseSpectro: v = settings_.use_spectro; break;
            case kSidUseChladni: v = settings_.use_chladni; break;
            case kSidUseSphere: v = settings_.use_sphere; break;
            case kSidOrder1: case kSidOrder2: case kSidOrder3: case kSidOrder4: case kSidOrder5: case kSidOrder6: case kSidOrder7:   // which view comes at that place of the "." cycle
                return viz_row_name(settings_.viz_order[viz_order_slot(settings_.viz_order, viz_order_row(settings_item_id(settings_tab_, row)))]);
            case kSidUseModePlayer: v = settings_.use_mode[0]; break;
            case kSidUseModeRadio: v = settings_.use_mode[1]; break;
            case kSidUseModeBook: v = settings_.use_mode[2]; break;
            case kSidModeOrder1: case kSidModeOrder2: case kSidModeOrder3:   // which mode comes at that place of the SHIFT and + cycle
                return mode_row_name(settings_.mode_order[settings_item_id(settings_tab_, row) - kSidModeOrder1]);
            case kSidPlayback: {
                return play_mode_name(settings_.play_mode);
            }
            case kSidStartMode: return start_mode_row_name(std::max(0, mode_index(settings_.start_mode)));
            case kSidVolIndicator: return kVolIndicatorNames[std::clamp(settings_.volume_indicator, 0, kVolStyleCount - 1)];
            case kSidVisFluidity: return std::to_string(settings_.bar_fluidity());
            case kSidBarBehavior: return bars_preset_name(bars_preset_of(settings_.bar_fluidity(), settings_.bar_degradation(), settings_.bar_viscosity()));
            case kSidBarStyle: return settings_.bars_style == 1 ? "hi-fi" : "classic";
            case kSidHifiRes: return settings_.hifi_resolution == 1 ? "rough" : "fine";
            case kSidHifiChan: return settings_.hifi_channels == 1 ? "mono" : "stereo";
            case kSidHifiColor: return settings_.hifi_color == 1 ? "corresponding" : "gradient";
            case kSidHifiScale: return settings_.hifi_scale == 0 ? "full" : settings_.hifi_scale == 2 ? "low" : settings_.hifi_scale == 3 ? "very low" : "medium";
            case kSidHifiAdapt: return settings_.hifi_adapt == 1 ? "on" : "off";
            case kSidHifiSplit: return settings_.hifi_split == 0 ? "remove" : "add";
            case kSidHifiFScale: { static const char* n[] = {"linear", "logarithmic", "mel", "bark", "erb"}; return n[std::clamp(settings_.hifi_fscale, 0, 4)]; }
            case kSidHifiGain: return std::to_string(settings_.hifi_gain);
            case kSidHifiRange: return std::to_string(settings_.hifi_range);
            case kSidWaveStyle: return settings_.waveform_smooth ? "smooth" : "raw";
            case kSidPaneStyle: { static const char* n[] = {"one box", "three panes I", "three panes II", "three panes III", "two panes", "gap", "three panes T"}; return n[std::clamp(settings_.top_pane_style, 0, 6)]; }
            case kSidTopPaneRatio: { static const char* n[] = {"(Keep top pane row size)", "1:2", "1:1", "3:2", "2:1"}; return n[std::clamp(settings_.top_pane_ratio, 0, 4)]; }
            case kSidMvRatio: { static const char* n[] = {"off", "1:2", "1:1", "3:2", "2:1"}; return n[std::clamp(settings_.mv_ratio, 0, 4)]; }
            case kSidThickBorders: return settings_.thick_borders > 0 ? "thick" : "off";
            case kSidDiskSpeed: return std::to_string(settings_.disk_rotation_speed).substr(0, 4);
            case kSidTrackBuffer: return std::to_string(settings_.track_buffer_mb);
            case kSidVisDegr: return std::to_string(settings_.bar_degradation());
            case kSidVisVisc: return std::to_string(settings_.bar_viscosity());
            case kSidLyrAlign: return settings_.lyrics_alignment == 1 ? "left" : settings_.lyrics_alignment == 2 ? "right" : "center";
            case kSidLyrAnim: {
                static const char* names[] = {"full", "word by word", "letter by letter", "active line only", "active word only", "line by line"};
                return names[std::clamp(settings_.lyrics_animation, 0, 5)];
            }
            default: return "";
        }
        return v ? "true" : "false";
    }
    if (settings_tab_ == 4 && row == 0) return "[ENTER] reset";
    if (settings_tab_ == 4 && row >= kRefStart && row < kRefEnd) {
        auto it = settings_.hotkeys.find(kRefRows[row - kRefStart].action);
        return it != settings_.hotkeys.end() ? it->second : "";
    }
    if (settings_tab_ == 3) {
        // The path rows (LOCAL PATH / DOWNLOAD PATH / PLAYLIST PATH): the
        // string at their index in the owning vector, which is "" both for
        // a not-yet-set path and for a placeholder row shown while the
        // vector is still empty.
        PathRow r = path_row(row);
        if (r.sel < 0) return "";
        if (r.kind == PathRow::Kind::Path) {
            if (r.history_folder) return settings_.history_path.empty() ? history_.effective_dir() : settings_.history_path;
            if (r.export_folder) return settings_.playlist_export_path.empty() ? path_utf8(playlists_dir() / "export") : settings_.playlist_export_path;
            if (r.import_folder) return settings_.playlist_import_path.empty() ? path_utf8(playlists_dir() / "import") : settings_.playlist_import_path;
            if (r.conversion_folder) return conversion_export_dir();
            if (r.audiobook_folder) return settings_.audiobook_path;
            if (r.milkdrop_main) {   // the regular folder: what is set, else the folder in effect (the usual places)
                if (!settings_.milkdrop_presets.empty()) return settings_.milkdrop_presets;
                const std::string d = Milkdrop::instance().find_presets_dir();
                return d.empty() ? std::string() : d;
            }
            if (r.milkdrop_path) {
                const std::vector<std::string>& e = settings_.milkdrop_extra_paths;
                return r.path_index >= 0 && r.path_index < static_cast<int>(e.size()) ? e[static_cast<size_t>(r.path_index)] : std::string();
            }
            if (r.download_folder) {
                // Show what is actually in effect: while nothing has been
                // configured that is the default cache folder, and the point
                // of this row is that you can see -- and change -- where
                // downloads land, not that you face a blank field.
                return settings_.download_folder.empty() ? path_utf8(cache_.cache_dir())
                                                         : settings_.download_folder;
            }
            const std::vector<std::string>& paths = r.playlist_path ? settings_.playlists_paths
                                                                    : settings_.local_music_paths;
            if (r.path_index >= 0 && r.path_index < static_cast<int>(paths.size()))
                return paths[r.path_index];
            if (r.playlist_path) return path_utf8(playlists_dir());   // nothing configured: show the folder in effect
            return "";
        }
        return ""; // AddPath: the row IS the button, it has no value
    }
    return "";
}

// Matches g_options: the fixed value lists that Left/Right cycles
// through. Empty return = not cyclable (Colors and Reference rows,
// exactly like the reference's g_options map has no entries for those).
std::vector<std::string> App::settings_options_for(int tab, int row) const {
    if (tab == 1 || tab == 2) {
        // Bool toggles cycle true / false; the pick rows have lists of their own.
        const int oid = settings_item_id(tab, row);
        switch (oid) {
            case -1: return {};
            case kSidDisk: return {"Show Disk / Cover", "Remove Field"};   // (true / false)
            // (video and milkdrop are offered while the Video mode / MilkDrop are on; a pick that is set stays in the list)
            case kSidLyricViz: {   // the view the field starts with, not a bool
                std::vector<std::string> o = {"sphere", "osci", "spectro", viz_row_name(3)};
                if (settings_.video_mode || settings_.viz_default == 5) o.push_back("video");
                if (settings_.use_milkdrop || settings_.viz_default == 6) o.push_back("milkdrop");
                if (settings_.use_chladni || settings_.viz_default == 7) o.push_back("chladni");
                o.push_back("last used");
                return o;
            }
            case kSidNoLyricsViz: {
                std::vector<std::string> o = {"sphere", "osci", "spectro", "none"};
                if (settings_.video_mode || settings_.nolyrics_viz == 4) o.push_back("video");
                if (settings_.use_milkdrop || settings_.nolyrics_viz == 5) o.push_back("milkdrop");
                if (settings_.use_chladni || settings_.nolyrics_viz == 6) o.push_back("chladni");
                return o;
            }
            case kSidMvMain: case kSidMvSecond: case kSidMvThird: {   // (video and milkdrop are offered while they can run; a pick that is set stays in the list)
                const int cur = oid == kSidMvMain ? settings_.mv_main : oid == kSidMvSecond ? settings_.mv_2 : settings_.mv_3;
                std::vector<std::string> o = {mv_pick_name(0, oid == kSidMvMain), mv_pick_name(1, false), mv_pick_name(2, false), mv_pick_name(3, false)};
                if ((settings_.video_mode && !audiobook_) || cur == 4) o.push_back(mv_pick_name(4, false));
                if (settings_.use_milkdrop || cur == 5) o.push_back(mv_pick_name(5, false));
                if (settings_.use_chladni || cur == 6) o.push_back(mv_pick_name(6, false));
                return o;
            }
            case kSidNoVideoViz: {
                std::vector<std::string> o = {"lyrics", "sphere", "osci", "spectro"};
                if (settings_.use_milkdrop || settings_.novideo_viz == 5) o.push_back("milkdrop");
                o.push_back("none");
                return o;
            }
            case kSidVideoLyrics: return {"none", "lyrics", "lyrics+transl.", "transl."};
            case kSidVideoSize: return {"regular", "cropped", "full", "framed"};
            case kSidVideoFx: { std::vector<std::string> o; for (int i = 0; i < kVideoFxShown; ++i) o.push_back(video_fx_name(kVideoFxOrder[i])); return o; }
            case kSidMdBright: case kSidMdSat: case kSidMdContrast: case kSidVideoContrast: case kSidVideoBrightness: case kSidVideoColors: case kSidVideoGradSat: case kSidVideoGradVivid: { std::vector<std::string> o; for (int i = 0; i <= 100; i += 5) o.push_back(std::to_string(i) + "%"); return o; }
            case kSidVideoChroma: case kSidCoverChroma: return {"off", "subtle", "medium", "strong"};
            case kSidVideoDither: { std::vector<std::string> o; for (int i = 0; i < kDitherPatterns; ++i) o.push_back(dither_name(i)); return o; }
            case kSidVideoBase: { std::vector<std::string> o; for (int i = 0; i < kBaseLayers; ++i) o.push_back(base_name(i)); return o; }
            case kSidVideoFxContrast: { std::vector<std::string> o; for (int i = 0; i < kFxContrasts; ++i) o.push_back(fxc_name(i)); return o; }
            case kSidVideoRound: return {"off", "on"};
            case kSidVideoCover: return {"cover", "thumbnail", "disk", "thumbnail fallback"};
            case kSidVideoClap: return {"text note", "clap", "none"};
            case kSidVideoRes: return {video_res_label(0, gfxs_.proto == GfxProto::Sixel), video_res_label(1, gfxs_.proto == GfxProto::Sixel), video_res_label(2, gfxs_.proto == GfxProto::Sixel)};
            case kSidVideoMp3: return {"false", "true"};
            case kSidVideoFps: return {"25", "60"};
            case kSidVideoHw: return {"false", "true"};
            case kSidWindowBar: return {"always", "auto", "never"};
            case kSidProcThreads: { std::vector<std::string> o = {"auto"}; for (int i = 1; i <= 16; ++i) o.push_back(std::to_string(i)); return o; }
            case kSidGapless: return {"off", "album", "full"};
            case kSidFadeLen: { std::vector<std::string> o; for (int ms : kFadeLenChoices) o.push_back(fade_len_label(ms)); return o; }
            case kSidFadeCurve: return {"linear", "exponential", "logarithmic", "logistic (S-curve)"};
            case kSidInfoLegend: return {"on (temp.)", "on (perm.)", "off"};
            case kSidFadeThr: return {"-40 dB", "-50 dB", "-60 dB", "-70 dB", "-80 dB"};
            case kSidVideoBuffer: { std::vector<std::string> o; for (int c : kVideoBufferChoices) o.push_back(std::to_string(c) + " MB"); return o; }
            case kSidOrder1: case kSidOrder2: case kSidOrder3: case kSidOrder4: case kSidOrder5: case kSidOrder6: case kSidOrder7:
                if (g_settings_book_layout) return {"sphere", "osci", "spectro", viz_row_name(3), "milkdrop", "chladni"};   // (no video view in the audio book)
                return {"sphere", "osci", "spectro", viz_row_name(3), "video", "milkdrop", "chladni"};
            case kSidChFx: { std::vector<std::string> o; for (int i = 0; i < kVideoFxShown; ++i) o.push_back(video_fx_name(kVideoFxOrder[i])); return o; }
            case kSidChStyle: case kSidChShape: case kSidChGrains: case kSidChVoices: case kSidChMorph: case kSidChAgit: case kSidChLineW: case kSidChGlow: case kSidChPersist: case kSidChMinF: case kSidChMaxF:
            case kSidChComplex: case kSidChLayout: case kSidChPalette: case kSidChFps: case kSidChThresh: case kSidChUseFx: case kSidChDither: case kSidChWinRes:
                return chladni_row_options(kChStyle + oid - kSidChStyle);
            case kSidMdFps: return {"15", "20", "25", "30", "45", "60"};
            case kSidMdRes: return {"320", "480", "640", "960", "1280"};
            case kSidMdDuration: return {"off", "10 s", "15 s", "20 s", "25 s", "30 s", "45 s", "60 s", "90 s", "120 s", "180 s", "300 s"};
            case kSidMdCutSens: { std::vector<std::string> o; for (int i = 5; i <= 60; ++i) { char b[8]; std::snprintf(b, sizeof b, "%.1f", i / 10.0); o.push_back(b); } return o; }
            case kSidMdHcd: return {"3 s", "5 s", "10 s", "15 s", "20 s", "30 s", "45 s", "60 s", "90 s", "120 s"};
            case kSidMdMesh: return {mesh_name(0), mesh_name(1), mesh_name(2), mesh_name(3)};
            case kSidMdRatio: { std::vector<std::string> o; for (int i = 0; i < kMilkRatioCount; ++i) o.push_back(milkdrop_ratio_name(i)); return o; }
            case kSidMdFolder: return md_folder_choices();
            case kSidMdVar: return {"off", "2 s", "5 s", "10 s", "15 s", "20 s", "30 s"};
            case kSidMdGpu: { std::vector<std::string> o{"automatic"}; for (const MilkdropGpu& g : Milkdrop::gpus()) o.push_back(g.label); return o; }
            case kSidMdPreset: case kSidMdBrowse: case kSidMdRandom: return {};   // not a switch: ENTER opens the preset overlay
            case kSidMdTransition: { std::vector<std::string> o; for (int i = 0; i <= 10; ++i) o.push_back(i == 0 ? std::string("cut") : std::to_string(i) + " s"); return o; }
            case kSidMdFx: { std::vector<std::string> o; for (int i = 0; i < kVideoFxShown; ++i) o.push_back(video_fx_name(kVideoFxOrder[i])); return o; }
            case kSidReduceDelay: return {"1 s", "2 s", "3 s", "5 s", "10 s", "20 s", "30 s", "60 s", "120 s", "300 s", "600 s"};
            case kSidMdDither: { std::vector<std::string> o; for (int i = 0; i < kDitherPatterns; ++i) o.push_back(dither_name(i)); return o; }
            case kSidMdColors: return {"adaptive", "fixed"};
            case kSidModeOrder1: case kSidModeOrder2: case kSidModeOrder3: return {mode_row_name(0), mode_row_name(1), mode_row_name(2)};
            case kSidPlayback: return {"list", "loop", "shuffle", "stop", "queue then stop"};
            case kSidStartMode: {   // only modes that are switched on can start
                std::vector<std::string> o;
                for (int i = 0; i < 3; ++i) if (settings_.use_mode[settings_.mode_order[i]]) o.push_back(start_mode_row_name(settings_.mode_order[i]));
                return o;
            }
            case kSidVolIndicator: return {kVolIndicatorNames[0], kVolIndicatorNames[1], kVolIndicatorNames[2], kVolIndicatorNames[3], kVolIndicatorNames[4]};
            case kSidCoverMode: return {"Just Cover", "Cover with Gradient", "Cover behind Disk", "Cover behind Disk v2", "Cover behind Disk (Full Anima)", "Cover ASCII", "Cover ASCII with Gradient"};
            case kSidWaveVivid: case kSidDiskVivid: { std::vector<std::string> o; for (int i = 0; i <= 150; i += 5) o.push_back(std::to_string(i) + "%"); return o; }
            case kSidScopeVivid: case kSidSpectroVivid: case kSidBarsVivid: case kSidVolVivid: case kSidCoverVivid: { std::vector<std::string> o{"as disk"}; for (int i = 0; i <= 150; i += 5) o.push_back(std::to_string(i) + "%"); return o; }
            case kSidCoverBrightness: case kSidCoverColors: case kSidCoverGradSat: { std::vector<std::string> o; for (int i = 0; i <= 100; i += 5) o.push_back(std::to_string(i) + "%"); return o; }
            case kSidCoverContrast: { std::vector<std::string> o; for (int i = 0; i <= 200; i += 5) o.push_back(std::to_string(i) + "%"); return o; }
            case kSidCoverSearch: return {"Default", "Folder First", "Within File First", "Image in Folder Only", "Within File Only"};
            case kSidTrackBuffer: return {};   // a number (ENTER types it) and a "Set back to default" button (RIGHT, then ENTER)
            case kSidLibReport: case kSidLibDups: return {};   // actions: ENTER opens the overlay
            case kSidCliScripts: return {};   // an action: ENTER opens the script overlay
            case kSidRemoteApp: return {};   // not a switch: ENTER / LEFT / RIGHT open the REMOTE APP overlay
            case kSidCheckUpdate: return {};   // an action: ENTER asks GitHub (handle_settings_key)
            case kSidAudioDevice: return {};   // not a switch: ENTER opens the CHOOSE AUDIO DEVICE overlay
            case kSidBookSpeed: {   // 0.5x .. 3.0x in steps of 0.05
                std::vector<std::string> o;
                for (int h = 50; h <= 300; h += 5) o.push_back(speed_label(h / 100.0));
                return o;
            }
            case kSidBarBehavior: return {"lively", "default", "smooth", "slow"};
            case kSidVisFluidity: case kSidVisDegr: case kSidVisVisc: return {"1", "2", "3", "4", "5", "6", "7", "8", "9", "10"};
            case kSidLatinHanzi: return {"Leave", "Chin.", "Jap."};
            case kSidEmoji: return {"Off", "Safe", "All"};
            case kSidTermSize: return {};   // two typed numbers (ENTER types the one that is lit)
            case kSidWaveStyle: return {"raw", "smooth"};
            case kSidPaneStyle: return {"one box", "three panes I", "three panes II", "three panes III", "two panes", "gap", "three panes T"};
            case kSidTopPaneRatio: return {"1:2", "1:1", "3:2", "2:1", "(Keep top pane row size)"};   // (the ratios first; the stored number 0 is the last one)
            case kSidMvRatio: return {"off", "1:2", "1:1", "3:2", "2:1"};
            case kSidThickBorders: return {"off", "thick"};
            case kSidBarStyle: return {"classic", "hi-fi"};
            case kSidHifiRes: return {"fine", "rough"};
            case kSidHifiChan: return {"stereo", "mono"};
            case kSidHifiColor: return {"gradient", "corresponding"};
            case kSidHifiScale: return {"full", "medium", "low", "very low"};
            case kSidHifiAdapt: return {"off", "on"};
            case kSidHifiSplit: return {"add", "remove"};
            case kSidHifiFScale: return {"linear", "logarithmic", "mel", "bark", "erb"};
            case kSidHifiGain: { std::vector<std::string> g; for (int i = -20; i <= 20; i += 2) g.push_back(std::to_string(i)); return g; }
            case kSidHifiRange: { std::vector<std::string> g; for (int i = 40; i <= 100; i += 4) g.push_back(std::to_string(i)); return g; }
            case kSidDiskSpeed: return {"0.01", "0.05", "0.10", "0.17", "0.25", "0.50", "0.75", "1.00"};
            case kSidLyrAlign: return {"left", "center", "right"};
            case kSidLyrAnim: return {"full", "word by word", "line by line", "letter by letter", "active line only", "active word only"};
            default: return {"true", "false"};
        }
    }
    return {};
}

// True when the row on the GENERAL / ANIMA/VIZ tabs is a switch or a pick from a list of words, so ENTER can simply change it. A row whose
// choices are numbers (percentages, seconds, dB, frame rates ... -- at most one word such as "off" among them) is typed as text instead.
bool App::settings_row_is_pick(int tab, int row) const {
    if (tab != 1 && tab != 2) return false;
    const std::vector<std::string> o = settings_options_for(tab, row);
    if (o.empty()) return false;
    size_t numeric = 0;
    for (const std::string& t : o) {
        size_t i = 0;
        while (i < t.size() && (t[i] == '-' || t[i] == '+' || t[i] == ' ')) ++i;
        if (i < t.size() && std::isdigit(static_cast<unsigned char>(t[i])) && t.find(':') == std::string::npos) ++numeric;   // (a ratio such as 1:2 is a word)
    }
    return numeric + 1 < o.size() || o.size() <= 2;   // (numbers all but one at most: a number row)
}

// Matches g_config[k] = edit_buffer -- stored close to verbatim, no
// clamping. A bool/enum field that doesn't recognize the typed text
// just leaves the setting unchanged, since there's no way to store
// arbitrary text in a typed field the way the reference's string map can.
// Every change on the GENERAL and ANIMA/VIZ tabs goes through here: the value is stored, then the switches that depend on
// each other are brought in line (enforce_visual_switches()), and the lyrics are fetched when they have just come back.
void App::settings_commit_edit() {
    const bool rows_tab = settings_tab_ == 1 || settings_tab_ == 2;
    const int id = rows_tab ? settings_item_id(settings_tab_, settings_row_) : -1;
    const bool lyrics_before = settings_.lyrics_on();
    settings_commit_edit_impl();
    if (!rows_tab) return;
    settings_note_ = enforce_visual_switches(id);
    if (!lyrics_before && settings_.lyrics_on()) lyrics_view_nudge();   // lyrics switched on: fetch them for the track that plays now
}

void App::settings_commit_edit_impl() {
    const std::string& buf = color_edit_buffer_;
    auto to_lower = [](std::string v) { for (char& c : v) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); return v; };

    if (theme_->ui == 4) { if (theme_->io_row == 0) theme_->io_name = themes::sanitize_name(buf); else theme_->io_dir = buf; return; }
    if (theme_->ui == 5) { theme_->io_dir = buf; theme_->theme_io_rescan(); theme_->io_sel = 0; theme_->io_row = theme_->io_files.empty() ? 0 : 1; return; }
    if (theme_->ui == 2) { // the CREATE THEME overlay edits its own draft
        if (theme_->row < 0) theme_->name = themes::sanitize_name(buf);
        else if (std::string* c = color_cell(theme_->draft, theme_->row, theme_->col)) *c = buf;
        return;
    }
    if (settings_tab_ == 0) {
        std::string* p = color_field_ptr(settings_row_, settings_col_);
        if (p) *p = buf;
    } else if (settings_tab_ == 1 || settings_tab_ == 2) {
        const int id = settings_item_id(settings_tab_, settings_row_);
        std::string v = to_lower(buf);
        // "Lyrics/Viz Default" and "When No Lyrics Show" are picks among views (sphere / osci / spectro, plus lyrics or none), not
        // bools: they have to be handled BEFORE the true/false gate below, or their values would bounce off it and the row
        // would never change.
        if (id >= kSidChStyle && id <= kSidChWinRes) {   // the Chladni rows: the same code as the overlay's rows
            const int crow = kChStyle + id - kSidChStyle;
            if (crow == kChFx) settings_.chladni.fx = video_fx_from(v);
            else chladni_row_set(settings_.chladni, crow, v);
            chladni_pic_key_.clear();
            return;
        }
        if (id == kSidVideoLyrics) { settings_.video_lyrics = v == "lyrics" ? 1 : v == "lyrics+transl." ? 2 : v == "transl." ? 3 : 0; video_pic_key_.clear(); return; }
        if (id == kSidVideoSize) { settings_.video_size = v == "cropped" ? 1 : v == "full" ? 2 : v == "framed" ? 3 : 0; video_pic_key_.clear(); return; }
        if (id == kSidVideoFx) { settings_.video_fx = video_fx_from(v); video_pic_key_.clear(); return; }
        if (id == kSidMdBright || id == kSidMdSat || id == kSidMdContrast) {
            std::string d = v;
            if (!d.empty() && d.back() == '%') d.pop_back();
            (id == kSidMdBright ? settings_.milkdrop_bright : id == kSidMdSat ? settings_.milkdrop_sat : settings_.milkdrop_contrast) = std::clamp((muisc::atoi_safe(d.c_str()) + 2) / 5 * 5, 0, 100);
            milkdrop_pic_key_.clear();
            return;
        }
        if (id == kSidScopeVivid || id == kSidSpectroVivid || id == kSidBarsVivid || id == kSidVolVivid || id == kSidCoverVivid) {   // "as disk" (-1) or a percent
            std::string d = v;
            if (!d.empty() && d.back() == '%') d.pop_back();
            const int n = v.rfind("as", 0) == 0 ? -1 : std::clamp((muisc::atoi_safe(d.c_str()) + 2) / 5 * 5, 0, 150);
            (id == kSidScopeVivid ? settings_.scope_vivid : id == kSidSpectroVivid ? settings_.spectro_vivid : id == kSidBarsVivid ? settings_.bars_vivid : id == kSidCoverVivid ? settings_.cover_vivid : settings_.volume_vivid) = n;
            return;
        }
        if (id == kSidVideoContrast || id == kSidVideoBrightness || id == kSidVideoColors || id == kSidVideoGradSat || id == kSidVideoGradVivid || id == kSidDiskVivid || id == kSidWaveVivid) {
            std::string d = v;
            if (!d.empty() && d.back() == '%') d.pop_back();
            (id == kSidVideoContrast ? settings_.video_contrast : id == kSidVideoBrightness ? settings_.video_brightness : id == kSidVideoGradSat ? settings_.video_grad_sat : id == kSidVideoGradVivid ? settings_.video_grad_vivid : id == kSidDiskVivid ? settings_.disk_vivid : id == kSidWaveVivid ? settings_.wave_vivid : settings_.video_colors) = std::clamp((muisc::atoi_safe(d.c_str()) + 2) / 5 * 5, 0, (id == kSidDiskVivid || id == kSidWaveVivid) ? 150 : 100);
            video_pic_key_.clear();
            return;
        }
        if (id == kSidVideoCover) {
            settings_.video_cover = v == "thumbnail" ? 1 : v == "disk" ? 2 : v == "thumbnail fallback" ? 3 : 0;
            if ((settings_.video_cover == 1 || settings_.video_cover == 3) && !settings_.album_cover) settings_.album_cover = true;   // (the Album Cover look draws the picture)
            ++video_rev_; snap_track_.clear(); video_pic_key_.clear(); return;
        }
        if (id == kSidVideoClap) { settings_.video_clap = v == "none" ? 2 : v == "text note" ? 0 : 1; video_pic_key_.clear(); return; }
        if (id == kSidVideoRound) { settings_.video_round = v == "on"; video_pic_key_.clear(); return; }
        if (id == kSidMdFps) { settings_.milkdrop_fps = std::clamp(muisc::atoi_safe(v.c_str()), 10, 60); return; }
        if (id == kSidMdGpu) {
            settings_.milkdrop_gpu.clear();
            for (const MilkdropGpu& g : Milkdrop::gpus()) if (g.label == v) settings_.milkdrop_gpu = g.id;
            status_line_ = settings_.milkdrop_gpu.empty() ? "MilkDrop GPU: automatic -- what the system gives (on a laptop usually the integrated one)"
                                                           : "MilkDrop GPU: " + v + " -- the visuals restart on it";
            return;
        }
        if (id == kSidMdHcd) { settings_.milkdrop_hcd = std::clamp(muisc::atoi_safe(v.c_str()), 3, 120); return; }
        if (id == kSidMdRatio) { settings_.milkdrop_ratio = milkdrop_ratio_from(v); return; }
        if (id == kSidMdMesh) { for (int i = 0; i < 4; ++i) if (v == mesh_name(i)) settings_.milkdrop_mesh = i; return; }
        if (id == kSidMdFolder) { settings_.milkdrop_shuffle_folder = v == "Favourites" ? std::string() : v; return; }
        if (id == kSidMdVar) { settings_.milkdrop_var = v == "off" ? 0 : std::clamp(muisc::atoi_safe(v.c_str()), 0, 30); return; }
        if (id == kSidMdRes) { settings_.milkdrop_res = std::clamp(muisc::atoi_safe(v.c_str()), 160, 1920); milkdrop_pic_key_.clear(); return; }
        if (id == kSidMdDuration) { settings_.milkdrop_preset_secs = v == "off" ? 0 : std::clamp(muisc::atoi_safe(v.c_str()), 0, 600); return; }
        if (id == kSidMdCutSens) { settings_.milkdrop_cut_sens = std::clamp(static_cast<int>(std::lround(std::atof(v.c_str()) * 10.0)), 5, 60); return; }
        if (id == kSidMdTransition) { settings_.milkdrop_transition = v == "cut" ? 0 : std::clamp(muisc::atoi_safe(v.c_str()), 0, 10); return; }
        if (id == kSidMdFx) { settings_.milkdrop_fx = video_fx_from(v); milkdrop_pic_key_.clear(); return; }
        if (id == kSidReduceDelay) { settings_.reduce_motion_delay = std::clamp(muisc::atoi_safe(v.c_str()), Settings::kReduceDelayMin, Settings::kReduceDelayMax); return; }
        if (id == kSidMdDither) { settings_.milkdrop_dither = dither_from(v); milkdrop_pic_key_.clear(); return; }
        if (id == kSidMdColors) { settings_.milkdrop_fixed_colors = v == "fixed"; milkdrop_pic_key_.clear(); return; }
        if (id == kSidVideoChroma) { settings_.video_chroma = chroma_from(v); video_pic_key_.clear(); return; }
        if (id == kSidVideoDither) { settings_.video_dither = dither_from(v); video_pic_key_.clear(); return; }
        if (id == kSidVideoBase) { settings_.video_base = base_from(v); video_pic_key_.clear(); return; }
        if (id == kSidVideoFxContrast) { settings_.video_fxc = fxc_from(v); video_pic_key_.clear(); return; }
        if (id == kSidCoverChroma) { settings_.cover_chroma = chroma_from(v); cover_pic_key_.clear(); return; }
        if (id == kSidVideoRes) { settings_.video_res = video_res_from(v); video_pic_key_.clear(); return; }
        if (id == kSidVideoMp3) { settings_.video_mp3 = v == "true"; return; }
        if (id == kSidVideoFps) { settings_.video_fps = v == "60" ? 60 : 25; return; }
        if (id == kSidVideoHw) { settings_.video_hw = v == "true"; return; }
        if (id == kSidWindowBar) { settings_.window_bar = (v == "auto" || v == "never") ? v : "always"; return; }
        if (id == kSidProcThreads) { settings_.proc_threads = v == "auto" ? 0 : std::clamp(std::atoi(v.c_str()), 1, 16); return; }
        if (id == kSidFadeLen) { settings_.fade_len_ms = std::clamp(static_cast<int>(std::lround(std::atof(v.c_str()) * 1000.0)), 500, 20000); apply_fade_options(); return; }
        if (id == kSidInfoLegend) { settings_.info_legend = v == "on (perm.)" ? 2 : v == "off" ? 0 : 1; return; }
        if (id == kSidFadeCurve) { settings_.fade_curve = v == "exponential" ? 1 : v == "logarithmic" ? 2 : v.rfind("logistic", 0) == 0 ? 3 : 0; apply_fade_options(); return; }
        if (id == kSidFadeThr) { settings_.fade_trim_db = std::clamp(muisc::atoi_safe(v.c_str()), -90, -20); apply_fade_options(); return; }
        if (id == kSidGapless) { settings_.gapless = v == "full" ? 2 : v == "album" ? 1 : 0; return; }
        if (id == kSidVideoBuffer) { const int mb = muisc::atoi_safe(v.c_str()); int best = kVideoBufferChoices[0]; for (int c : kVideoBufferChoices) if (mb >= c) best = c; settings_.video_buffer = best; return; }
        if (id == kSidMvMain || id == kSidMvSecond || id == kSidMvThird) {
            int pick = 0;
            for (int k = 0; k <= 6; ++k) if (v == mv_pick_name(k, id == kSidMvMain)) pick = k;
            (id == kSidMvMain ? settings_.mv_main : id == kSidMvSecond ? settings_.mv_2 : settings_.mv_3) = pick;
            if (pick == 6) settings_.use_chladni = true;
            if (pick == 5) settings_.use_milkdrop = true;   // (picking a visual that is switched off turns it on, as the other picks do)
            if (pick >= 1 && pick <= 3) { if (pick == 1) settings_.use_sphere = true; else if (pick == 2) settings_.use_osci = true; else settings_.use_spectro = true; }
            force_redraw_ = true;
            return;
        }
        if (id == kSidNoVideoViz) {
            if (v == "lyrics") settings_.novideo_viz = 4;
            else if (v == "sphere") settings_.novideo_viz = 0;
            else if (v == "osci" || v == "oscilloscope") settings_.novideo_viz = 1;
            else if (v == "spectro" || v == "spectrogram") settings_.novideo_viz = 2;
            else if (v == "none" || v == "nothing") settings_.novideo_viz = 3;
            else if (v == "milkdrop") settings_.novideo_viz = 5;
            else if (v == "chladni") settings_.novideo_viz = 6;
            return;
        }
        if (id == kSidLyricViz || id == kSidNoLyricsViz) {
            int& pick = id == kSidLyricViz ? settings_.viz_default : settings_.nolyrics_viz;
            if (v == "sphere") pick = 0;
            else if (v == "osci" || v == "oscilloscope") pick = 1;
            else if (v == "spectro" || v == "spectrogram") pick = 2;
            else if (v == "none" && id == kSidNoLyricsViz) pick = 3;
            else if (v == "video" && id == kSidNoLyricsViz) pick = 4;
            else if (v == "milkdrop") pick = id == kSidLyricViz ? 6 : 5;
            else if (v == "chladni") pick = id == kSidLyricViz ? 7 : 6;
            else if ((v == "lyrics" || v == "notes") && id == kSidLyricViz) pick = 3;
            else if (v == "video" && id == kSidLyricViz) pick = 5;       // the lyrics view with the video picture (needs the Video mode)
            else if (v == "last used" && id == kSidLyricViz) pick = 4;   // starts with the view it was left on
            if (id == kSidLyricViz && settings_.viz_default <= 3) {   // the default is also the view shown now ("last used" changes nothing)
                settings_.element_lyrics = settings_.viz_default == 3;
                if (settings_.viz_default < 3) settings_.lyric_viz = settings_.viz_default;
                settings_.video_view = false;
            } else if (id == kSidLyricViz && settings_.viz_default == 5) {
                settings_.element_lyrics = true;
                settings_.video_view = settings_.video_mode;
            } else if (id == kSidLyricViz && settings_.viz_default == 6) {   // the field shows the MilkDrop visuals now
                settings_.element_lyrics = false;
                settings_.video_view = false;
                settings_.milkdrop_view = settings_.use_milkdrop;
            } else if (id == kSidLyricViz && settings_.viz_default == 7) {   // the field shows the Chladni figures now
                settings_.element_lyrics = false;
                settings_.video_view = false;
                settings_.milkdrop_view = false;
                settings_.use_chladni = true;
                settings_.lyric_viz = 6;
            }
            return; // anything unrecognized leaves the pick as it was
        }
        // "Viz Order 1..4": naming a view puts it at this place; the view that was there takes the place it left
        // (so the order stays a permutation of the four).
        if (viz_order_row(id) >= 0) {
            int want = -1;
            for (int i = 0; i < 7; ++i) if (v == kVizNames[i]) want = i;
            if (v == "notes") want = 3;
            if (v == "oscilloscope") want = 1;
            if (v == "spectrogram") want = 2;
            if (want < 0 || (want == 4 && g_settings_book_layout)) return;
            const int place = viz_order_slot(settings_.viz_order, viz_order_row(id));
            order_swap_from_ = -1;
            for (int i = 0; i < 7; ++i)
                if (settings_.viz_order[i] == want) {
                    if (i != place) order_swap_from_ = i;
                    std::swap(settings_.viz_order[i], settings_.viz_order[place]);
                    break;
                }
            return;
        }
        // "Mode Order 1..3": naming a mode puts it at this place; the mode that was there takes the place it left.
        if (id >= kSidModeOrder1 && id <= kSidModeOrder3) {
            const int want = mode_index(v);
            if (want < 0) return;
            const int place = id - kSidModeOrder1;
            for (int i = 0; i < 3; ++i)
                if (settings_.mode_order[i] == want) { std::swap(settings_.mode_order[i], settings_.mode_order[place]); break; }
            return;
        }
        switch (id) {   // the rows that are neither bools nor views
            case kSidPlayback:
                settings_.play_mode = play_mode_from_name(v);
                queue_reset_lap();
                return;
            case kSidCoverMode:
                settings_.cover_mode = v == "just cover" ? 0 : v == "cover with gradient" ? 1 : v == "cover behind disk" ? 2 : v == "cover behind disk v2" ? 3 : v == "cover behind disk (full anima)" ? 4 : v == "cover ascii" ? 5 : v == "cover ascii with gradient" ? 6 : settings_.cover_mode;
                return;
            case kSidCoverContrast: {
                std::string d = v;
                if (!d.empty() && d.back() == '%') d.pop_back();
                settings_.cover_contrast = std::clamp((muisc::atoi_safe(d.c_str()) + 2) / 5 * 5, 0, 200);
                return;
            }
            case kSidCoverBrightness: case kSidCoverColors: case kSidCoverGradSat: {   // behind the disk: brightness floor / the cover's own colours / the gradient's saturation
                std::string d = v;
                if (!d.empty() && d.back() == '%') d.pop_back();
                (id == kSidCoverBrightness ? settings_.cover_brightness : id == kSidCoverColors ? settings_.cover_colors : settings_.cover_grad_sat) = std::clamp((muisc::atoi_safe(d.c_str()) + 2) / 5 * 5, 0, id == kSidCoverVivid ? 150 : 100);
                return;
            }
            case kSidCoverSearch:
                settings_.cover_search = v == "default" ? 0 : v == "folder first" ? 1 : v == "within file first" ? 2
                                       : v == "image in folder only" ? 3 : v == "within file only" ? 4 : settings_.cover_search;
                return;
            case kSidTermSize: {   // typed "columns" / "rows" (the field that is lit); 0 = leave the terminal as it is
                const bool is_cols = settings_col_ == 0;
                const TerminalLimits L = terminal_size_limits();
                try {
                    std::string d = buf;
                    d.erase(std::remove_if(d.begin(), d.end(), [](unsigned char ch) { return std::isspace(ch) != 0; }), d.end());
                    const int typed = d.empty() ? 0 : std::stoi(d);
                    const int lo = is_cols ? L.min_cols : L.min_rows, hi = is_cols ? L.max_cols : L.max_rows;
                    const int use = typed <= 0 ? 0 : std::clamp(typed, lo, hi);
                    (is_cols ? settings_.terminal_cols : settings_.terminal_rows) = use;
                    status_line_ = std::string("terminal ") + (is_cols ? "columns" : "rows") + ": " + (use == 0 ? "0 -- the terminal is left as it is" : std::to_string(use));
                    if (use != 0 && use != typed) status_line_ += " (allowed: " + std::to_string(lo) + " - " + std::to_string(hi) + (L.screen_known ? ", what fits on the screen)" : ")");
                    if (settings_.terminal_cols > 0 && settings_.terminal_rows > 0 && !settings_.full_screen && !settings_.use_terminal_settings) {
                        terminal_apply_size(settings_.terminal_cols, settings_.terminal_rows, false);
                        status_line_ += " -- asked the terminal for " + std::to_string(settings_.terminal_cols) + " x " + std::to_string(settings_.terminal_rows) + " (it may refuse)";
                    }
                } catch (...) { status_line_ = "terminal size: type a number (0 = leave the terminal as it is)"; }
                return;
            }
            case kSidEmoji:   // Off / Safe (keep plain emoji, "?" for the risky ones) / All
                settings_.emoji_mode = v == "safe" ? 1 : v == "all" ? 2 : v == "off" ? 0 : settings_.emoji_mode;
                set_emoji_mode(settings_.emoji_mode);   // every width calculation follows from the next frame on
                force_redraw_ = true;
                break;
            case kSidLatinHanzi:   // Chinese characters that could be Japanese or Chinese (東京): leave / pinyin / kanji reading
                settings_.latin_hanzi = v == "chin." ? 1 : v == "jap." ? 2 : v == "leave" ? 0 : settings_.latin_hanzi;
                translit_set_default_hanzi(settings_.latin_hanzi);
                force_redraw_ = true;
                return;
            case kSidStartMode: { const int m = mode_index(v); if (m >= 0 && settings_.use_mode[m]) settings_.start_mode = kModeNames[m]; return; }
            case kSidBookSpeed: {   // "1.25x" or a typed "1.25"
                std::string d = v;
                if (!d.empty() && d.back() == 'x') d.pop_back();
                try { book_speed_set(std::stod(d), false); } catch (...) { status_line_ = "playback speed: type a number between 0.5 and 3.0"; }
                return;
            }
            case kSidVolIndicator:
                settings_.volume_indicator = std::max(0, volume_style_from_name(v));
                return;
            case kSidVisFluidity: if (const auto n_ = muisc::parse_int(buf)) { settings_.bar_fluidity() = std::clamp(*n_, 1, 10); } return;
            case kSidBarBehavior: for (int i = 0; i < 4; ++i) if (v == kBarsPresets[i].name) {
                settings_.bar_fluidity() = kBarsPresets[i].fluidity; settings_.bar_degradation() = kBarsPresets[i].degradation; settings_.bar_viscosity() = kBarsPresets[i].viscosity; }
                return;
            case kSidWaveStyle: settings_.waveform_smooth = (v == "smooth"); return;
            case kSidPaneStyle: { static const char* n[] = {"one box", "three panes I", "three panes II", "three panes III", "two panes", "gap", "three panes T"}; for (int i = 0; i < 7; ++i) if (v == to_lower(n[i])) settings_.top_pane_style = i; return; }   // (v is lower case) }
            case kSidTopPaneRatio: { static const char* n[] = {"(keep top pane row size)", "1:2", "1:1", "3:2", "2:1"}; for (int i = 0; i < 5; ++i) if (v == n[i]) settings_.top_pane_ratio = i; force_redraw_ = true; return; }   // (v is lower case)
            case kSidMvRatio: { static const char* n[] = {"off", "1:2", "1:1", "3:2", "2:1"}; for (int i = 0; i < 5; ++i) if (v == n[i]) settings_.mv_ratio = i; force_redraw_ = true; return; }
            case kSidThickBorders: { if (v == "off") settings_.thick_borders = 0; else if (v == "thick") settings_.thick_borders = 1; force_redraw_ = true; return; }
            case kSidBarStyle: settings_.bars_style = (v == "hi-fi") ? 1 : 0; g_settings_hifi_rows = settings_.bars_style == 1; return;
            case kSidHifiRes: settings_.hifi_resolution = (v == "rough") ? 1 : 0; return;
            case kSidHifiChan: settings_.hifi_channels = (v == "mono") ? 1 : 0; return;
            case kSidHifiColor: settings_.hifi_color = (v == "corresponding") ? 1 : 0; return;
            case kSidHifiScale: settings_.hifi_scale = v == "full" ? 0 : v == "low" ? 2 : v == "very low" ? 3 : 1; return;
            case kSidHifiAdapt: settings_.hifi_adapt = v == "on" ? 1 : 0; return;
            case kSidHifiSplit: settings_.hifi_split = v == "remove" ? 0 : 1; return;
            case kSidHifiFScale: settings_.hifi_fscale = v == "linear" ? 0 : v == "logarithmic" ? 1 : v == "bark" ? 3 : v == "erb" ? 4 : 2; return;
            case kSidHifiGain: if (const auto n_ = muisc::parse_int(v)) { settings_.hifi_gain = std::clamp(*n_, -20, 20); } return;
            case kSidHifiRange: if (const auto n_ = muisc::parse_int(v)) { settings_.hifi_range = std::clamp(*n_, 40, 100); } return;
            case kSidDiskSpeed: if (const auto n_ = muisc::parse_double(buf)) { settings_.disk_rotation_speed = *n_; } return;
            case kSidTrackBuffer: {   // typed MB; the next track that is loaded uses it
                try {
                    const int mb = std::stoi(buf);
                    settings_.track_buffer_mb = std::clamp(mb, Settings::kTrackBufferMinMB, Settings::track_buffer_cap_mb());   // (at most a quarter of the RAM)
                    status_line_ = "track buffer: " + std::to_string(settings_.track_buffer_mb) + " MB" +
                                   (mb != settings_.track_buffer_mb ? " (allowed here: " + std::to_string(Settings::kTrackBufferMinMB) + " - " + std::to_string(Settings::track_buffer_cap_mb()) + ", a quarter of the RAM)" : "") +
                                   " -- applies to the next track that is loaded";
                } catch (...) { status_line_ = "track buffer: type a number of MB"; }
                return;
            }
            case kSidVisDegr: if (const auto n_ = muisc::parse_int(buf)) { settings_.bar_degradation() = std::clamp(*n_, 1, 10); } return;
            case kSidVisVisc: if (const auto n_ = muisc::parse_int(buf)) { settings_.bar_viscosity() = std::clamp(*n_, 0, 10); } return;
            case kSidDisk: if (v == "show disk / cover" || v == "true") settings_.element_disk = true; else if (v == "remove field" || v == "false") settings_.element_disk = false; return;
            case kSidLyrAlign: settings_.lyrics_alignment = (v == "left") ? 1 : (v == "right") ? 2 : 0; return;
            case kSidLyrAnim:
                if (v == "word by word") settings_.lyrics_animation = 1;
                else if (v == "letter by letter") settings_.lyrics_animation = 2;
                else if (v == "active line only") settings_.lyrics_animation = 3;
                else if (v == "active word only") settings_.lyrics_animation = 4;
                else if (v == "line by line") settings_.lyrics_animation = 5;
                else settings_.lyrics_animation = 0;
                return;
            default: break;
        }
        bool is_true = (v == "true"), is_false = (v == "false");
        if (!is_true && !is_false) return;
        switch (id) {
            case kSidDisk: settings_.element_disk = is_true; break;
            case kSidAlbumCover: settings_.album_cover = is_true; break;
            case kSidDummy: settings_.element_dummy_buttons = is_true; break;
            case kSidDiskBorder: settings_.disk_border = is_true; break;
            case kSidSharpCorners: settings_.sharp_corners = is_true; force_redraw_ = true; break;
            case kSidReduceMotion: settings_.reduce_motion_paused = is_true; break;
            case kSidReduceUnfocused: settings_.reduce_motion_unfocused = is_true; break;
            case kSidLowResource: settings_.low_resource = is_true; force_redraw_ = true; break;
            case kSidAutoPlay: settings_.auto_play = is_true; break;
            case kSidPauseSphere: settings_.pause_sphere = is_true; break;
            case kSidMultiViz: settings_.multiviz = is_true; force_redraw_ = true; break;
            case kSidWideSpectrum: settings_.wide_spectrum = is_true; force_redraw_ = true; break;
            case kSidUseMilkdrop: settings_.use_milkdrop = is_true; if (!is_true && settings_.milkdrop_view) settings_.milkdrop_view = false; break;
            case kSidMdShuffle: settings_.milkdrop_shuffle = is_true; break;
            case kSidMdFavShuffle: settings_.milkdrop_fav_shuffle = is_true; break;
            case kSidMdHardCuts: settings_.milkdrop_hard_cuts = is_true; break;
            case kSidMdAspect: settings_.milkdrop_aspect = is_true; break;
            case kSidMdLock: settings_.milkdrop_lock = is_true; Milkdrop::instance().set_locked(is_true); break;
            case kSidMdClean: settings_.milkdrop_clean = is_true; break;
            case kSidMdShowName: settings_.milkdrop_show_name = is_true; break;
            case kSidMdUseFx: settings_.milkdrop_fx_on = is_true; milkdrop_pic_key_.clear(); break;
            case kSidVideoFxOn: settings_.video_fx_on = is_true; video_pic_key_.clear(); break;
            case kSidMdAuto: milkdrop_auto_set(is_true); break;
            case kSidQueue: settings_.element_queue = is_true; break;
            case kSidInfoBar: settings_.info_bar = is_true; break;
            case kSidWave: settings_.element_waveform = is_true; break;
            case kSidVizField: settings_.element_vizfield = is_true; break;
            case kSidLyricsEngine: settings_.element_lyrics = is_true; break;
            case kSidVisualizer: settings_.element_visualizer = is_true; break;
            case kSidVideoAuto:
                settings_.video_auto = is_true;
                if (is_true && settings_.milkdrop_auto) { settings_.milkdrop_auto = false; settings_.milkdrop_auto_video_was = false; }   // (the two take turns)
                if (is_true) video_auto_apply();
                break;
            case kSidBigMdNoVideo: settings_.vfull_md_novideo = is_true; vfull_user_path_.clear(); video_pic_key_.clear(); milkdrop_pic_key_.clear(); break;
            case kSidFadeIn: settings_.fade_in = is_true; apply_fade_options(); break;
            case kSidFadeOut: settings_.fade_out = is_true; apply_fade_options(); break;
            case kSidFadeCross: settings_.fade_cross = is_true; apply_fade_options(); gap_.last_why.clear(); break;
            case kSidFadeTrim: settings_.fade_trim = is_true; apply_fade_options(); break;
            case kSidPauseFade:
                settings_.pause_fade = is_true;
                player_.set_pause_fade(is_true);
                break;
            case kSidStereo:
                settings_.stereo = is_true;
                player_.set_stereo(is_true); // audible immediately for a stereo-decoded track
                break;
            case kSidNormalize:
                settings_.normalize = is_true;
                player_.set_normalization(settings_.normalize,
                                          static_cast<float>(settings_.normalize_target_lufs),
                                          static_cast<float>(settings_.normalize_max_boost_db));
                break;
            case kSidMetaOnly: settings_.meta_only = is_true; break;
            case kSidMarquee: settings_.marquee = is_true; break;
            case kSidTermDefaultFont:   // applied and saved at once (one value for all modes), like the audio device
                settings_.terminal_default_font = is_true;
                set_config_value("TerminalDefaultFont", is_true ? "true" : "false");
                settings_snapshot_.terminal_default_font = is_true;
                settings_snapshot_text_ = settings_to_text(settings_snapshot_);
                terminal_font::apply(is_true ? std::string(terminal_font::kTerminalDefault) : settings_.terminal_font);
                break;
            case kSidBlackBg: settings_.black_background = is_true; break;   // the render loop applies it
            case kSidShareProfiles: settings_.share_profiles = is_true; break;   // the radio reads it when it starts
            case kSidSpectroHistory: settings_.spectro_history = is_true; break;   // the main loop acts on it every frame (app.cpp)
            case kSidBookAsk: settings_.book_ask_bookmark = is_true; break;
            case kSidBookCover: settings_.book_cover = is_true; break;
            case kSidBookCoverWave: settings_.book_cover_wave = is_true; break;
            case kSidUpdateCheck: settings_.update_check = is_true; break;   // read at the next start
            case kSidRateCap: settings_.rate_cap_96 = is_true; break;        // the next track that is loaded uses it
            case kSidMediaKeys: settings_.media_keys = is_true; break;       // read at the next start
            case kSidFullScreen: settings_.full_screen = is_true; if (!settings_.use_terminal_settings) terminal_apply_size(settings_.terminal_cols, settings_.terminal_rows, is_true); force_redraw_ = true; break;
            case kSidUseTermSettings:   // true: the terminal is left alone (full screen is given back); false: Terminal Size / Full Screen apply again
                settings_.use_terminal_settings = is_true;
                if (is_true) terminal_apply_size(0, 0, false);
                else terminal_apply_size(settings_.terminal_cols, settings_.terminal_rows, settings_.full_screen);
                force_redraw_ = true;
                break;
            case kSidLatinLookup: settings_.latin_lookup = is_true; name_lookup_broken_ = false; break;
            case kSidLatinMacrons: settings_.latin_macrons = is_true; translit_set_style(settings_.latin_macrons, settings_.latin_wo); force_redraw_ = true; break;
            case kSidModeText: settings_.show_mode_text = is_true; mode_flash_until_ = {}; break;
            case kSidLeaveOut: settings_.leave_out_deleted = is_true; break;
            case kSidLyricsVariants: settings_.lyrics_name_variants = is_true; set_lyrics_name_variants(is_true); break;
            case kSidLatinWo: settings_.latin_wo = is_true; translit_set_style(settings_.latin_macrons, settings_.latin_wo); force_redraw_ = true; break;
            case kSidRemoteApp:
                settings_.remote_app = is_true;
                if (is_true && settings_.remote_pin.empty()) settings_.remote_pin = remote::net::make_pin();
                remote_app_apply();   // starts / stops the web server right away
                break;
            case kSidUseVideo: if (settings_.video_mode != is_true) video_toggle(); break;   // the same as the hotkey (lists the videos, rescans)
            case kSidUseLyrics: settings_.use_lyrics = is_true; break;
            case kSidBookForceNote: settings_.book_force_note = is_true; break;
            case kSidUseOsci: settings_.use_osci = is_true; break;
            case kSidUseSpectro: settings_.use_spectro = is_true; break;
            case kSidUseChladni: settings_.use_chladni = is_true; break;
            case kSidUseSphere: settings_.use_sphere = is_true; break;
            case kSidUseModePlayer: case kSidUseModeRadio: case kSidUseModeBook: {
                const int m = id - kSidUseModePlayer;
                if (!is_true && !settings_.use_mode[(m + 1) % 3] && !settings_.use_mode[(m + 2) % 3]) {   // the last one stays on
                    status_line_ = "one mode always stays on";
                    return;
                }
                settings_.use_mode[m] = is_true;
                settings_.mode_normalize();   // a start mode that went off moves to the first one that is on
                break;
            }
            default: break;
        }
    } else if (settings_tab_ == 4 && settings_row_ >= kRefStart && settings_row_ < kRefEnd) {
        settings_.hotkeys[kRefRows[settings_row_ - kRefStart].action] = buf;
    } else if (settings_tab_ == 3) {
        PathRow r = path_row(settings_row_);
        if (r.kind == PathRow::Kind::Path && r.sel >= 0) {
            // A path row commits a string instead of a bool. Trim the stray
            // spaces a careless Enter can leave behind (a trailing one would
            // otherwise point at a directory that doesn't exist) and expand
            // a leading ~ exactly the way load_settings() does, so
            // "~/Music" means the same thing whether it was typed into this
            // field or written into config.txt by hand. Committing an empty
            // value deletes the line rather than storing a blank
            // LocalMusicPath=/PlaylistsPath= -- which is also what keeps
            // the placeholder row a still-empty list shows harmless.
            std::string p = buf;
            while (!p.empty() && (p.front() == ' ' || p.front() == '\t')) p.erase(p.begin());
            while (!p.empty() && (p.back() == ' ' || p.back() == '\t')) p.pop_back();
            if (!p.empty() && p[0] == '~') {
                const char* home = std::getenv("HOME");
                if (home) p = std::string(home) + p.substr(1);
            }
            if (r.milkdrop_path) {
                // The regular preset folder (emptied: the usual places), or one of the further folders (emptied: removed).
                Milkdrop& md = Milkdrop::instance();
                if (r.milkdrop_main) {
                    settings_.milkdrop_presets = p;
                    status_line_ = p.empty() ? "preset folder: the usual places" : "preset folder: " + p;
                } else {
                    std::vector<std::string>& e = settings_.milkdrop_extra_paths;
                    if (static_cast<int>(e.size()) <= r.path_index) e.resize(static_cast<size_t>(r.path_index) + 1);
                    if (p.empty()) { e.erase(e.begin() + r.path_index); status_line_ = "preset path removed"; }
                    else { e[static_cast<size_t>(r.path_index)] = p; status_line_ = "preset path: " + p; }
                }
                milkdrop_apply_settings();
                (void)md;
                milkdrop_pic_key_.clear();
                settings_row_ = std::min(settings_row_, settings_max_row());
                return;
            }
            if (r.export_folder) {
                // One folder, nothing moves: only where the next export goes (empty = export, inside the playlist folder).
                settings_.playlist_export_path = p;
                status_line_ = p.empty() ? "playlist export folder: export, inside the playlist folder" : "playlist export folder: " + p;
                return;
            }
            if (r.import_folder) {
                // One folder, nothing moves: only where the next import looks (empty = import, inside the playlist folder).
                settings_.playlist_import_path = p;
                status_line_ = p.empty() ? "playlist import folder: import, inside the playlist folder" : "playlist import folder: " + p;
                return;
            }
            if (r.audiobook_folder) {
                // One folder: the audio book library. Nothing moves; the audio book mode scans it (when it is the running mode,
                // right away, otherwise the next time it opens).
                if (book_path_conflicts(settings_.local_music_paths, p)) {
                    status_line_ = "CONFLICT: that folder is also a LOCAL MUSIC PATH. Pick a sub folder of it (the music player then leaves it out) or another folder";
                    return;
                }
                settings_.audiobook_path = p;
                status_line_ = p.empty() ? "audio book folder removed" : "audio book folder: " + p;
                rescan_library();   // the music player's library leaves the book folder out, the book player lists it
                return;
            }
            if (r.conversion_folder) {
                // One folder, nothing moves: only where the next conversion writes (empty = conversion-export in the download folder).
                settings_.conversion_export_path = p;
                status_line_ = "conversion export folder: " + conversion_export_dir();
                return;
            }
            if (r.history_folder) {
                // One folder: the history moves with it (an existing history.json there is read, otherwise the current one is written there).
                history_end_current_play();
                history_.save();
                settings_.history_path = p;
                history_.set_dir(p);
                if (history_.file_exists()) history_.load(); else history_.save();
                status_line_ = p.empty() ? "history folder: default" : "history folder: " + p;
                return;
            }
            if (r.download_folder) {
                // One folder, never a list: store it (an emptied field goes
                // back to the default cache folder), point yt-dlp at it right
                // away, and -- when one is set -- add it to the local paths so
                // the rescan below picks it up. That injection is the whole
                // "no extra LocalMusicPath line needed" half of this setting.
                if (same_folder_path(p, settings_.audiobook_path)) {
                    status_line_ = "CONFLICT: that folder is the AUDIO BOOK PATH (the download folder is a music folder)";
                    return;
                }
                settings_.download_folder = p;
                const fs::path old_archive = cache_.download_archive_path();
                cache_.set_download_dir(path_from_utf8(p));
                {   // the shared yt-dlp archive (history/downloaded_history.txt) is COPIED along, never moved; one that
                    // already exists in the new folder is left alone
                    std::error_code aec;
                    const fs::path new_archive = cache_.download_archive_path();
                    if (old_archive != new_archive && fs::exists(old_archive, aec) && !fs::exists(new_archive, aec)) {
                        fs::create_directories(new_archive.parent_path(), aec);
                        fs::copy_file(old_archive, new_archive, aec);
                    }
                }
                if (p.empty()) {
                    status_line_ = "download folder: default (cache dir)";
                } else {
                    if (std::find(settings_.local_music_paths.begin(), settings_.local_music_paths.end(), p)
                        == settings_.local_music_paths.end())
                        settings_.local_music_paths.push_back(p);
                    status_line_ = "download folder: " + p;
                }
                rescan_library(); // a path row that does not rescan is a path row you have to restart for
                return;
            }
            if (!r.playlist_path && same_folder_path(p, settings_.audiobook_path)) {
                status_line_ = "CONFLICT: that folder is the AUDIO BOOK PATH. A local music path may not be the audio book folder (a folder around it is fine)";
                return;
            }
            std::vector<std::string>& paths = r.playlist_path ? settings_.playlists_paths
                                                              : settings_.local_music_paths;
            // A changed PLAYLIST path takes its playlists along: the .txt files of the folder it replaces are COPIED to the
            // new one (only ones missing there, nothing is overwritten or deleted). Music and download folders are never copied.
            fs::path copy_from;
            if (r.playlist_path && !p.empty()) {
                if (r.path_index < static_cast<int>(paths.size()) && !paths[r.path_index].empty()) copy_from = path_from_utf8(paths[r.path_index]);
                else if (paths.empty() || r.path_index == 0) copy_from = playlists_dir();   // the default folder it replaces
            }
            if (static_cast<int>(paths.size()) <= r.path_index) paths.resize(r.path_index + 1);
            if (p.empty()) {
                paths.erase(paths.begin() + r.path_index);
                status_line_ = r.playlist_path ? "playlist path removed" : "local path removed";
            } else {
                paths[r.path_index] = p;
                status_line_ = std::string(r.playlist_path ? "playlist path: " : "local path: ") + p;
                if (!copy_from.empty()) {
                    const fs::path to = path_from_utf8(p);
                    std::error_code ec;
                    int copied = 0;
                    if (fs::is_directory(copy_from, ec) && copy_from != to) {
                        fs::create_directories(to, ec);
                        std::error_code iter_ec;   // (an explicit loop: the range-for's operator++ throws on an I/O error half way)
                        const fs::directory_iterator iter_end;
                        for (fs::directory_iterator it(copy_from, iter_ec); !iter_ec && it != iter_end; it.increment(iter_ec)) {
                            const fs::directory_entry& e = *it;
                            if (!e.is_regular_file(ec) || ascii_lower_str(path_utf8(e.path().extension())) != ".txt") continue;
                            const fs::path dst = to / e.path().filename();
                            if (fs::exists(dst, ec)) continue;
                            std::error_code cec;
                            fs::copy_file(e.path(), dst, cec);
                            if (!cec) ++copied;
                        }
                    }
                    if (copied > 0) status_line_ += "  (" + std::to_string(copied) + " playlist" + (copied == 1 ? "" : "s") + " copied from the old folder)";
                }
            }
            if (!r.playlist_path) rescan_library(); // the whole point: paths apply without a restart
            settings_row_ = std::min(settings_row_, settings_max_row()); // the list may have shrunk by one
            return;
        }
    }
}

// Matches cycle_option(): find the current value's index in its options
// list and step by `dir`, wrapping. No-op if this row has no options
// list at all.
void App::settings_cycle(int dir) {
    auto opts = settings_options_for(settings_tab_, settings_row_);
    if (opts.empty()) return;
    const int id = (settings_tab_ == 1 || settings_tab_ == 2) ? settings_item_id(settings_tab_, settings_row_) : -1;   // the row, as its SetId
    std::string cur = settings_get_value(settings_row_, 0);
    int idx = -1;
    for (size_t i = 0; i < opts.size(); ++i) if (opts[i] == cur) { idx = static_cast<int>(i); break; }
    idx = (idx == -1) ? 0 : (idx + dir + static_cast<int>(opts.size())) % static_cast<int>(opts.size());
    color_edit_buffer_ = opts[idx];
    edit_caret_ = edit_anchor_ = color_edit_buffer_.size(); // the buffer was replaced, not edited
    settings_commit_edit();
    status_line_ = "TOGGLED -> " + opts[idx];
    if (id == kSidWaveStyle) recompute_waveform_for_current_track();
    const std::string note = settings_note_.empty() ? std::string() : "  (" + settings_note_ + ")";
    if (id == kSidLyricViz) {
        status_line_ = settings_.viz_default == 4
            ? "starts with: the view it was left on" + note
            : settings_.viz_default == 5
            ? std::string("starts with: video") + (settings_.video_mode ? std::string() : std::string(" (switch the Video mode on with ") + hotkey_text("HKeyVideo", "&") + ", until then it shows the lyrics)") + note
            : settings_.viz_default == 6
            ? "starts with: MilkDrop" + note
            : settings_.viz_default == 7
            ? "starts with: the Chladni figures" + note
            : std::string("starts with: ") + kVizNames[std::clamp(settings_.viz_default, 0, 3)] + " (the \".\" key changes the view while Mousiki runs)" + note;
    }
    if (id == kSidNoLyricsViz) {
        static const char* const names[7] = {"sphere", "oscilloscope", "spectrogram", "nothing", "the video (when the track has one)", "MilkDrop", "Chladni figures"};
        status_line_ = std::string("no lyrics: ") + names[std::clamp(settings_.nolyrics_viz, 0, 6)] + " is shown" + note;
    }
    if (id == kSidVideoLyrics) status_line_ = std::string("include lyrics: ") + lyr_mode_name(settings_.video_lyrics) + " (under the video picture of the lyrics field; the last row under the picture is used for the translation first)";
    if (id == kSidVideoSize) status_line_ = std::string("video size: ") + (settings_.video_size == 1 ? "cropped -- two columns are cut off each side of the picture" : settings_.video_size == 2 ? "full -- the picture fills the field, cropped to fit, the lyric line as a small box over it" : settings_.video_size == 3 ? "framed -- like full, one row and two columns smaller on every side" : "regular -- the whole picture") + note;
    if (id == kSidVideoContrast) status_line_ = "video contrast: " + std::to_string(settings_.video_contrast) + "% -- more contrast for the video's picture (0 = as it is)" + note;
    if (id == kSidVideoBrightness) status_line_ = "video brightness: " + std::to_string(settings_.video_brightness) + "% -- 50 = as it is, lower = darker, higher = brighter" + note;
    if (id == kSidVideoColors) status_line_ = "video colors: " + std::to_string(settings_.video_colors) + "% -- 0 = greyscale, 100 = the video's own colours" + note;
    if (id == kSidVideoCover) status_line_ = settings_.video_cover == 2 ? "disk/cover/thumbnail: the plain disk for a track with a video -- no cover, no thumbnail (a track without a video keeps its cover)" : settings_.video_cover == 1 ? "cover or thumbnail: a frame of the track's video, else its cover (needs the Video mode; turns Album Cover on)" : settings_.video_cover == 3 ? "cover or thumbnail: the track's cover, a frame of its video only when there is no cover (needs the Video mode; turns Album Cover on)" : "cover or thumbnail: the track's cover";
    if (id == kSidVideoClap) status_line_ = settings_.video_clap == 1 ? "show clap loading: clap -- a small clapperboard shows while a video loads" : settings_.video_clap == 0 ? "show clap loading: text note -- the text \"video: starting ...\" shows while a video loads" : "show clap loading: none -- nothing shows while a video loads";
    if (id == kSidVideoRound) status_line_ = settings_.video_round ? "video rounded corners: on -- the corners of the picture are cut round like the corners of the UI" : "video rounded corners: off";
    if (id == kSidVideoChroma) status_line_ = std::string("video chromatic aberration: ") + chroma_name(settings_.video_chroma) + " -- red and blue are pushed apart, more towards the corners; works with every effect" + note;
    if (id == kSidVideoGradSat) status_line_ = "video gradient saturation: " + std::to_string(settings_.video_grad_sat) + "% -- how saturated the colours of the gradient looks (Gradient, Dither Gradient, Neon Edge Gradient, Game Boy gradient) are (100 = as they are, 0 = grey)" + note;
    if (id == kSidVideoFxContrast) status_line_ = std::string("video effect contrast: ") + fxc_name(settings_.video_fxc) + " -- how hard the blacks and whites of Scanlines, CRT, VHS, Glitch, Pixel, Gradient, Film, Silent Film, Interlace, Technicolor and LaserDisc are: full (no softening: the deepest blacks), reduced (the default), low (the shadows keep their detail); the palette looks (Game Boy, Dither, CGA ...) are never touched" + note;
    if (id == kSidVideoBase) status_line_ = std::string("video base layer: ") + base_name(settings_.video_base) + " -- the structure under CRT, VHS, Glitch and the Phosphor looks: scanlines, aperture grille, shadow mask, slot mask, or clean (none, the default)" + note;
    if (id == kSidVideoDither) status_line_ = std::string("video dither pattern: ") + dither_name(settings_.video_dither) + " -- the dots of the looks that dither (Game Boy, EGA 16, Dither B/W / Gradient) and of the 256-colour picture (sixel); auto = each look's own" + note;
    if (id == kSidVideoGradVivid) status_line_ = "video gradient vividness: " + std::to_string(settings_.video_grad_vivid) + "% -- makes the colours of the gradient looks (Gradient, Dither Gradient, Neon Edge Gradient, Game Boy gradient) fuller and brighter (0 = as before)" + note;
    if (id == kSidScopeVivid || id == kSidSpectroVivid || id == kSidBarsVivid || id == kSidVolVivid) {
        const int own = id == kSidScopeVivid ? settings_.scope_vivid : id == kSidSpectroVivid ? settings_.spectro_vivid : id == kSidBarsVivid ? settings_.bars_vivid : settings_.volume_vivid;
        status_line_ = std::string("gradient vividness of the ") + (id == kSidScopeVivid ? "braille oscilloscope" : id == kSidSpectroVivid ? "braille spectrogram" : id == kSidBarsVivid ? "spectrum bars" : "volume bar") + ": "
                       + (own < 0 ? "as disk (" + std::to_string(settings_.disk_vivid) + "%, Disk Gradient Vividness)" : std::to_string(own) + "%") + " -- fuller and brighter gradient colours (0 = as before)" + note;
    }
    if (id == kSidWaveVivid) status_line_ = "progress waveform vividness: " + std::to_string(settings_.wave_vivid) + "% -- fuller, brighter played / remaining colours of the waveform (its own value, separate from the others; 0 = as before)" + note;
    if (id == kSidDiskVivid) status_line_ = "disk gradient vividness: " + std::to_string(settings_.disk_vivid) + "% -- makes the gradient colours of the plain disk fuller and brighter, like the neon edge looks of the video (0 = as before)" + note;
    if (id == kSidCoverVivid) status_line_ = "cover gradient vividness: " + (settings_.cover_vivid < 0 ? "as disk (" + std::to_string(settings_.disk_vivid) + "%)" : std::to_string(settings_.cover_vivid) + "%") + " -- lifts the dots of the disk and the cover behind it towards the full colours of the disk gradient and away from grey, like the neon edge looks of the video and MilkDrop (0 = as before); the effect itself is not applied to the cover" + note;
    if (id == kSidCoverGradSat) status_line_ = "cover gradient saturation: " + std::to_string(settings_.cover_grad_sat) + "% -- how vivid the disk's gradient is between its two colours (0 = the plain blend, which fades to grey in the middle); the picture itself stays as it is" + note;
    if (id == kSidCoverChroma) status_line_ = std::string("cover chromatic aberration: ") + chroma_name(settings_.cover_chroma) + " -- for a cover that shows its own colours (Just Cover, Cover Colors above 0, the ASCII looks)" + note;
    if (id == kSidVideoRes) status_line_ = std::string("video resolution: ") + video_res_label(settings_.video_res, gfxs_.proto == GfxProto::Sixel) + (settings_.video_res == 0 ? " -- the soft look, light on the terminal" : gfxs_.proto == GfxProto::Kitty ? " -- a sharper picture in true colour; needs more of the terminal and the processor" : " -- a wider picture (Sixel has at most 256 colours)") + note;
    if (id == kSidVideoHw) status_line_ = settings_.video_hw ? "video hardware decoding: true -- the graphics card decodes the video where it can (the next video or seek; if a picture shows garbage, set it to false)" : "video hardware decoding: false -- the processor decodes the video";
    if (id == kSidWindowBar) status_line_ = settings_.window_bar == "auto" ? "extra window bar: auto -- no title bar; it comes when the mouse touches the top edge of a window (the next window you open)" : settings_.window_bar == "never" ? "extra window bar: never -- no title bar (drag the picture to move the window, ESC or Q close it)" : "extra window bar: always -- the system's title bar";
    if (id == kSidProcThreads) status_line_ = settings_.proc_threads <= 0 ? "processing threads: auto -- half of the cores, at most 4, share the work on the video" : "processing threads: " + std::to_string(settings_.proc_threads) + " share the work on the video (the looks, the Sixel encoding, the decoder)";
    if (id == kSidVideoBuffer) status_line_ = "video buffer: " + std::to_string(settings_.video_buffer) + " MB of decoded frames kept ahead (about " + std::to_string(video_buffer_seconds(settings_.video_buffer, settings_.video_res, gfxs_.proto == GfxProto::Sixel, settings_.video_fps)) + " s of a 16:9 picture at this resolution and frame rate)" + note;
    if (id == kSidVideoFps) status_line_ = settings_.video_fps >= 60 ? "video frame rate: 60 -- the video's own rate, up to 60 pictures a second: smoother motion; up to 2.4 times the decoding, effect and terminal work" + note
                                                                 : "video frame rate: 25 -- every video at 25 pictures a second (light on the processor and the terminal)" + note;
    if (id == kSidVideoMp3) status_line_ = settings_.video_mp3 ? "yt-dlp mp3 from mp4: true -- SEARCH YT also saves the sound of a video as an mp3 song when no song is the target (CTRL+o in SEARCH YT changes it for one download)" : "yt-dlp mp3 from mp4: false -- SEARCH YT downloads only the video (CTRL+o in SEARCH YT asks for the mp3 for one download; CTRL+3 in FETCH VIDEOS -> VIDEO FILES makes one from a file)";
    if (id == kSidUseChladni) status_line_ = settings_.use_chladni ? "chladni: in the \".\" cycle" + note : "chladni: switched off (not in the \".\" cycle; full screen and the window still work)" + note;
    if (id >= kSidChStyle && id <= kSidChWinRes) status_line_ = "chladni " + std::string(chladni_row_label(kChStyle + id - kSidChStyle)) + ": " + chladni_row_value(settings_.chladni, kChStyle + id - kSidChStyle) + note;
    if (id == kSidVideoFxOn) status_line_ = settings_.video_fx_on ? "video effect toggle: on -- the effect (Video Effect) is on the video" : "video effect toggle: off -- no effect on the video (the choice stays; a track's own effect is not touched)";
    if (id == kSidVideoFx) status_line_ = std::string("video effect: ") + video_fx_name(settings_.video_fx) + note;
    if (id == kSidNoVideoViz) {
        static const char* const names[7] = {"the sphere", "the oscilloscope", "the spectrogram", "nothing", "the lyrics", "MilkDrop", "the Chladni figures"};
        status_line_ = std::string("no video: the video view shows ") + names[std::clamp(settings_.novideo_viz, 0, 6)] + note;
    }
    if (id == kSidUseVideo) {
        status_line_ = settings_.video_mode ? "video: on -- video files are listed, the video view is in the \".\" cycle" + note
                                            : "video: off -- no video files in the lists, no video view" + note;
    }
    if (id == kSidVizField) {
        status_line_ = settings_.element_vizfield ? "viz/lyrics field: on" + note
                                                  : "viz/lyrics field: off -- the meta data take its place, no lyrics are fetched for it";
    }
    if (id == kSidBookForceNote)
        status_line_ = settings_.book_force_note ? "force note: on -- a note in the field shows alone, without a picture behind it" + note
                                                 : "force note: off -- a shown note is not displayed while MilkDrop fills the field" + note;
    if (id == kSidUseLyrics) {
        status_line_ = settings_.use_lyrics ? "lyrics engine: on (lyrics are fetched when the field shows them)" + note
                                            : "lyrics engine: off, no lyrics are fetched" + note;
    }
    if (id == kSidStereo) {
        // A track that was decoded as mono can't become stereo without being
        // decoded again, so switching stereo ON only applies from the next
        // track. Switching it OFF is immediate.
        if (settings_.stereo && has_track_ && current_.pcm && current_.pcm->channels == 1)
            status_line_ = "stereo: on -- applies from the next track";
        else
            status_line_ = settings_.stereo ? "stereo: on" : "stereo: off";
    }
    if (id == kSidUseMilkdrop) {
        std::string why;
        status_line_ = !settings_.use_milkdrop ? "milkdrop: left out of the \".\" cycle"
                     : Milkdrop::instance().available(&why) ? "milkdrop: in the \".\" cycle (" + visuals_key_text() + " opens its options)"
                     : "milkdrop: in the \".\" cycle once it can run here -- " + why;
    }
    if (id == kSidGapless) status_line_ = settings_.gapless == 2 ? "gapless: full -- every automatic change to the next local track goes on without a gap (another sample rate is resampled)"
                                      : settings_.gapless == 1 ? "gapless: album -- the next track of the same album (same sample rate and channels) follows without a gap"
                                      : "gapless: off -- the audio device is opened anew for every track";
    if (id == kSidVideoAuto) status_line_ = settings_.video_auto ? "auto video: a track with a video shows it by itself, one without it the Lyrics/Viz Default (Auto MilkDrop goes off)" : "auto video: off";
    if (id == kSidBigMdNoVideo) status_line_ = settings_.vfull_md_novideo ? "big video overlay: a track without a video shows the MilkDrop visuals (a track set to \"never\" keeps the video view)" : "big video overlay: it opens on the video, or on what the field shows";
    if (id == kSidFadeIn) status_line_ = settings_.fade_in ? "fade in: on -- a track fades in at its start" : "fade in: off";
    if (id == kSidFadeOut) status_line_ = settings_.fade_out ? "fade out: on -- a track fades out at its end" : "fade out: off";
    if (id == kSidFadeCross) status_line_ = settings_.fade_cross ? "crossfade: on -- the end of a track and the start of the next one overlap (the next track is loaded early, as for gapless full)" : "crossfade: off";
    if (id == kSidFadeLen) status_line_ = "fade length: " + fade_len_label(settings_.fade_len_ms) + " -- a track that is too short gets a shorter fade";
    if (id == kSidInfoLegend) status_line_ = "info legend: " + info_legend_name(settings_.info_legend) + (settings_.info_legend == 2 ? " -- the legend of the basic commands shows whenever the info row has nothing else to say" : settings_.info_legend == 1 ? " -- the legend shows for 5 seconds after the other texts" : " -- no legend");
    if (id == kSidFadeCurve) status_line_ = "fade curve: " + fade_curve_name(settings_.fade_curve);
    if (id == kSidFadeTrim) status_line_ = settings_.fade_trim ? "cut silence: on -- the silence at the start and the end of a track is not played" : "cut silence: off";
    if (id == kSidFadeThr) status_line_ = "silence below " + std::to_string(settings_.fade_trim_db) + " dB counts as silence";
    if (id == kSidAutoPlay) status_line_ = settings_.auto_play ? "auto-play: on -- the track the music player opens with starts playing at once (next start)" : "auto-play: off -- the track the music player opens with stands paused at its place (the play / pause key (p) starts it; next start)";
    if (id == kSidMultiViz)
        status_line_ = settings_.multiviz ? "Multi-Viz: on -- on a wide screen the field shows up to three visuals side by side (about 40 columns each; narrower: only as many as fit)" + note
                                          : "Multi-Viz: off -- the field shows one view" + note;
    if (id == kSidMvMain || id == kSidMvSecond || id == kSidMvThird) {
        const int pick = id == kSidMvMain ? settings_.mv_main : id == kSidMvSecond ? settings_.mv_2 : settings_.mv_3;
        status_line_ = std::string(id == kSidMvMain ? "main viz: " : id == kSidMvSecond ? "2nd viz: " : "3rd viz: ") + mv_pick_name(pick, id == kSidMvMain) +
                       (pick == 0 ? (id == kSidMvMain ? " -- the first pane shows what the Lyrics/Viz settings say" : " -- no pane") : " -- a visual that another pane shows already is not shown twice") +
                       (settings_.multiviz ? std::string() : "  (Multi-Viz is off)") + note;
    }
    if (id == kSidTopPaneRatio) {
        static const char* const n[] = {"keep top pane row size", "1:2", "1:1", "3:2", "2:1"};
        const int r = std::clamp(settings_.top_pane_ratio, 0, 4);
        status_line_ = r == 0 ? "top pane ratio: keep the row size -- the top pane is as tall as the disk"
                              : std::string("top pane ratio: ") + n[r] + " -- the top pane and the list below it share the rows like this (never smaller than the disk)" + note;
    }
    if (id == kSidMvRatio) {
        static const char* const n[] = {"off", "1:2", "1:1", "3:2", "2:1"};
        const int r = std::clamp(settings_.mv_ratio, 0, 4);
        status_line_ = r == 0 ? "multi-viz ratio override: off -- Top Pane Ratio is used"
                              : std::string("multi-viz ratio override: ") + n[r] + " -- used instead of Top Pane Ratio while two or more Multi-Viz panes fit" + (settings_.multiviz ? std::string() : "  (Multi-Viz is off)") + note;
    }
    if (id == kSidWideSpectrum) status_line_ = settings_.wide_spectrum ? "wide spectrum bar: on -- meta data and spectrum bar are as wide as the viz field (1:1)" : "wide spectrum bar: off -- the meta data column is at most 42 columns wide";
    if (id == kSidLowResource) status_line_ = settings_.low_resource
        ? "low resource mode: on -- Track Buffer at most 8 MB (the next track), no spectrogram history, at most 15 pictures a second, Reduce Motion When Paused on"
        : "low resource mode: off -- the Track Buffer, Keep Spectrogram History and Reduce Motion When Paused count as they are set";
    if (id == kSidReduceMotion) status_line_ = settings_.reduce_motion_paused
        ? "reduce motion when paused: on -- paused (or nothing playing) and untouched for 3 seconds: about 10 pictures a second, 4 when nothing moves"
        : std::string("reduce motion when paused: off") + (settings_.low_resource ? " (Low Resource Mode keeps it on)" : " -- the screen keeps its full frame rate while paused");
    if (id == kSidReduceUnfocused) status_line_ = settings_.reduce_motion_unfocused
        ? "reduce motion when unfocused: on -- another window has the focus and nothing was touched for " + std::to_string(settings_.effective_reduce_delay()) + " s: about 10 pictures a second (a video keeps its rate)"
        : std::string("reduce motion when unfocused: off") + (settings_.low_resource ? " (Low Resource Mode keeps it on)" : " -- the screen keeps its frame rate while the window is behind another");
    if (id == kSidReduceDelay) status_line_ = "reduce motion delay: " + std::to_string(settings_.effective_reduce_delay()) + " s -- nothing touched for that long, then Reduce Motion When Paused / Unfocused calm the screen";
    if (id == kSidMdDither) status_line_ = std::string("milkdrop dither pattern: ") + dither_name(settings_.milkdrop_dither) + " -- the dots of the effects that dither (Game Boy, EGA 16, Dither B/W / Gradient) and of the 256-colour picture (sixel) of the MilkDrop visuals; auto = each look's own" + note;
    if (id == kSidPauseSphere) status_line_ = settings_.pause_sphere ? "pause sphere: on -- the sphere stops turning while the track is paused" : "pause sphere: off -- the sphere goes on turning while the track is paused";
    if (id == kSidPauseFade) status_line_ = settings_.pause_fade ? "pause fade: on -- pause and resume fade over about 8 ms (no click)" : "pause fade: off -- pause cuts the sound at once (a click is possible)";
    if (id == kSidCliScripts) status_line_ = "cli scripts: [ENTER] opens the script overlay (library and editor of the command line's scripts; ESC comes back here)";
    if (id == kSidNormalize) {
        status_line_ = settings_.normalize ? "normalize: on" : "normalize: off";
    }
    if (id == kSidMetaOnly) {
        status_line_ = settings_.meta_only ? "lists: metadata only (no filename)"
                                           : "lists: filename + metadata";
        resort_local_view_keep_selection();
    }
    if (id == kSidTermDefaultFont)
        status_line_ = settings_.terminal_default_font ? "terminal default font: on -- Mousiki leaves the terminal's own font alone"
                                                       : "terminal default font: off -- Mousiki's window uses " + settings_.terminal_font + " (Windows Terminal: the profile \"Mousiki\")";
    if (id == kSidMarquee) {
        status_line_ = settings_.marquee ? "marquee: long titles scroll" : "marquee: off, long titles are cut with ...";
    }
    if (id == kSidEmoji) {
        status_line_ = settings_.emoji_mode == 2 ? "emoji: all drawn as a single ? (layout stays aligned)"
                     : settings_.emoji_mode == 1 ? "emoji: plain ones are kept, joined / flag / skin-tone / keycap ones drawn as a single ?"
                                                 : "emoji: drawn as they are (alignment depends on your terminal)";
    }
    if (id >= kSidUseLyrics && id <= kSidUseSphere) {
        static const char* const names[4] = {"lyrics", "oscilloscope", "spectrogram", "sphere"};
        const int r = id - kSidUseLyrics;
        const bool on = id == kSidUseLyrics ? settings_.use_lyrics : id == kSidUseOsci ? settings_.use_osci : id == kSidUseSpectro ? settings_.use_spectro : settings_.use_sphere;
        status_line_ = std::string(names[r]) + (on ? ": in the \".\" cycle" : ": switched off (not in the \".\" cycle; full screen and the windows " +
                              hotkey_text("HKeySpectroWindow", "(") + " / " + hotkey_text("HKeyScopeWindow", ")") + " still work)") + note;
    }
    if (viz_order_row(id) >= 0) {
        std::string o = "\".\" cycle: ";
        bool first = true;
        for (int i = 0; i < 7; ++i) {
            if (g_settings_book_layout && settings_.viz_order[i] == 4) continue;   // (the audio book has no video view)
            o += std::string(first ? "" : " > ") + viz_row_name(settings_.viz_order[i]);
            first = false;
        }
        // every view is in the cycle once: the one that held the place now holds the place the chosen view left
        int swap_row = order_swap_from_;   // (the audio book's rows skip the video's place)
        if (g_settings_book_layout && swap_row >= 0) { int n = 0; for (int i = 0; i < order_swap_from_; ++i) if (settings_.viz_order[i] != 4) ++n; swap_row = n; }
        if (order_swap_from_ >= 0) o += "   (Viz Order " + std::to_string(swap_row + 1) + " took " + viz_row_name(settings_.viz_order[order_swap_from_]) + " in return)";
        status_line_ = o;
    }
    if (id == kSidPlayback) {
        static const char* const kInfo[] = {
            "list (L): plays along the list. With titles in the queue it is LQ: the queue in its order, looping while it is locked; unlocked, it is played once and playback stops (Q)",
            "loop (R): repeats the current track; the queue is not touched",
            "shuffle (S): a random track of the list, every track once per round. With titles in the queue it is SQ: a random title of the queue, every title once per round",
            "stop (O): plays the track, then stops",
            "queue then stop (Q): plays the queue once, then stops; it never falls through to the library"};
        status_line_ = std::string("playback: ") + kInfo[std::clamp(settings_.play_mode, 0, 4)];
    }
    if (id == kSidModeText) status_line_ = settings_.show_mode_text ? "show outwritten mode: on -- for 2.5 s after the play mode changes, the mode box grows and spells it out (\"Shuffle Library List\", \"Queue (locked) List\" ...)"
                                                                      : "show outwritten mode: off -- the mode box shows only its letter (L, LQ, R, S, SQ, O, Q)";
    if (id == kSidLeaveOut) status_line_ = settings_.leave_out_deleted ? "leave out deleted files: on -- the memory of size and length (it finds renamed / moved files) forgets a file that has been missing for 60 days; a drive that is not connected never counts"
                                                                       : "leave out deleted files: off -- the memory of missing files is kept for ever";
    if (id == kSidBlackBg) status_line_ = settings_.black_background ? "black background: on -- the terminal is black while Mousiki runs (given back on exit)"
                                                                     : "black background: off -- the terminal keeps its own background";
    if (id == kSidShareProfiles) status_line_ = settings_.share_profiles ? "modes share settings: on -- the radio uses these oscilloscope / spectrogram settings (its own come back when this is off)"
                                                                         : "modes share settings: off -- the radio keeps its own oscilloscope / spectrogram settings";
    if (id == kSidSpectroHistory) status_line_ = settings_.spectro_history ? "keep spectrogram history: on -- the spectrogram analyses the sound while a track plays, shown or not (a complete picture when opened; about 11 MB of RAM)"
                                                                           : "keep spectrogram history: off -- it analyses only while a spectrogram is shown and gives its memory back after 10 s without one (less RAM; it starts empty when opened)";
    if (id == kSidBookCover) status_line_ = settings_.book_cover ? "book cover: on"
                                                                 : "book cover: off -- the standard picture";
    if (id == kSidBookCoverWave) status_line_ = settings_.book_cover_wave ? "book gradient wave: true -- colour wave over the cover"
                                                                          : "book gradient wave: false -- the cover in its own colours";
    if ((id == kSidBookCover || id == kSidBookCoverWave) && settings_.book_cover) status_line_ += " | " + book_cover_report();
    if (id == kSidBookAsk) status_line_ = settings_.book_ask_bookmark ? "ask for bookmark: on -- leaving a chapter, the mode or the program asks first (the audio pauses meanwhile)"
                                                                      : "ask for bookmark: off -- only SHIFT+b sets a bookmark";
    if (id == kSidUpdateCheck) status_line_ = settings_.update_check ? "update notice: on -- at start-up Mousiki looks once a day for a newer release and tells you once (nothing is installed)"
                                                                     : "update notice: off -- no check for a newer release";
    if (id == kSidLibReport) status_line_ = "library report: [ENTER] checks the library for duplicates (the same bytes, the same download, the same song by artist + title + length) and for per-track data (plays, styles) of files that went missing; it can be written to a .txt file. Nothing is changed";
    if (id == kSidLibDups) status_line_ = "clean up duplicates: [ENTER] lists the duplicates. Nothing is deleted: you mark files, type MOVE, and they are only set aside in a folder (and can be put back); [r] lets a deliberate copy rest";
    if (id == kSidCheckUpdate) status_line_ = "check update: [ENTER] asks GitHub for the newest release now (needs Python 3 and a network connection)";
    if (id == kSidBookSpeed) status_line_ = "playback speed: " + speed_label(settings_.book_speed) + " -- the voice keeps its pitch; SHIFT+LEFT / SHIFT+RIGHT change it while you listen";
    if (id == kSidAudioDevice) status_line_ = "choose audio device: " + audio_device_label() + " -- [ENTER] lists the devices (also % on the main screen)";
    if (id == kSidLatinLookup) status_line_ = settings_.latin_lookup ? "latin name lookup: on -- artists written in Chinese characters are looked up on MusicBrainz in the background (their name is sent to musicbrainz.org, one at a time)"
                                                                    : "latin name lookup: off -- nothing is sent anywhere";
    if (id == kSidLatinMacrons) status_line_ = settings_.latin_macrons ? "latin macrons: on -- Japanese long vowels as macrons (koohii -> kōhī, ou -> ō)" : "latin macrons: off -- Japanese long vowels spelled out (ou, uu, koohii)";
    if (id == kSidLyricsVariants) status_line_ = settings_.lyrics_name_variants ? "lyrics name variants: on -- a search that finds nothing also tries the Latin spelling, the title / artist without their Latin or Japanese part, and the title alone" : "lyrics name variants: off -- only the title and artist as they are";
    if (id == kSidLatinHanzi) status_line_ = settings_.latin_hanzi == 1 ? "translit. kanji: Chin. -- Chinese characters that could be Japanese or Chinese (東京) are read as Chinese (pinyin)"
                                           : settings_.latin_hanzi == 2 ? "translit. kanji: Jap. -- such characters are read as Japanese (they stay as they are unless the optional kanji reader knows their reading)"
                                           : "translit. kanji: Leave -- such characters are left as they are (Japanese kana and Korean are still converted)";
    if (id == kSidLatinWo) status_line_ = settings_.latin_wo ? "latin wo: on -- the particle を is written \"wo\"" : "latin wo: off -- the particle を is written \"o\"";
    if (id == kSidUseTermSettings) status_line_ = settings_.use_terminal_settings ? "use terminal settings: true -- Mousiki leaves the terminal as it is; Terminal Size and Full Screen are ignored (they keep their values)"
                                                                                   : "use terminal settings: false -- the terminal gets the Terminal Size / Full Screen below";
    if (id == kSidFullScreen) status_line_ = settings_.full_screen ? "full screen: on -- the terminal is asked for full screen (now and at every start); Terminal Size is ignored meanwhile (the terminal may refuse)"
                                                                 : "full screen: off -- the terminal gets the Terminal Size";
    if (id == kSidRateCap) status_line_ = settings_.rate_cap_96 ? "rate cap at 96 kHz: on -- a track above 96 kHz is brought down to 96 kHz (the next track that is loaded)"
                                                                 : "rate cap at 96 kHz: off -- a track plays at its own rate: more RAM, and the audio device has to accept it (the next track that is loaded)";
    if (id == kSidMediaKeys) status_line_ = settings_.media_keys ? "media keys: on -- Mousiki shows in the system's now-playing and answers its media keys (from the next start)"
                                                                 : "media keys: off -- Mousiki stays out of the system's media controls (from the next start)";
    if (id == kSidRemoteApp) {
        const std::string err = remote::net::last_error();
        status_line_ = !settings_.remote_app ? "remote app: off"
                     : !err.empty() ? "remote app: " + err
                     : "remote app: " + remote::net::url() + "  PIN " + settings_.remote_pin + "  (Mousiki Remote app or the phone's browser, same network; s saves)";
    }
    if (id == kSidStartMode) status_line_ = settings_.start_mode == "radio" ? "Mousiki starts in the radio (SHIFT and + / SHIFT and - switch modes)"
                                       : settings_.start_mode == "audiobook" ? "Mousiki starts with the audio books (SHIFT and + / SHIFT and - switch modes)"
                                       : "Mousiki starts with the music player (SHIFT and + / SHIFT and - switch modes)";
    if (id >= kSidUseModePlayer && id <= kSidUseModeBook) {
        const int m = id - kSidUseModePlayer;
        status_line_ = std::string(mode_row_name(m)) + (settings_.use_mode[m] ? ": in the SHIFT and + cycle" : ": left out of the SHIFT and + cycle") + " (one mode always stays on)";
    }
    if (id >= kSidModeOrder1 && id <= kSidModeOrder3) {
        std::string o = "SHIFT and + cycle: ";
        for (int i = 0; i < 3; ++i) o += std::string(i ? " > " : "") + mode_row_name(settings_.mode_order[i]);
        status_line_ = o + "  (SHIFT and - goes back)";
    }
}

// ---- REFERENCE tab: reset to default + undo (the radio settings work the same way) ----
void App::ref_undo_push(int row) {
    ref_undo_.push_back({settings_.hotkeys, row});
    if (ref_undo_.size() > 5) ref_undo_.erase(ref_undo_.begin());
}

void App::ref_reset_keys(int row) {
    Settings defaults;
    apply_default_hotkeys(defaults);
    ref_undo_push(row);
    const auto before = settings_.hotkeys;
    for (int i = 0; i < kRefRowCount; ++i) {
        if (row != 0 && kRefStart + i != row) continue;
        auto it = defaults.hotkeys.find(kRefRows[i].action);
        if (it != defaults.hotkeys.end()) settings_.hotkeys[kRefRows[i].action] = it->second;
    }
    if (settings_.hotkeys == before) {
        ref_undo_.pop_back();
        status_line_ = row == 0 ? "all keys already have their default" : "this key already has its default";
        return;
    }
    status_line_ = row == 0 ? "ALL KEYS RESET TO DEFAULT (Ctrl+Shift+U undoes it)"
                            : std::string("default key restored for ") + kRefRows[row - kRefStart].label;
}

void App::ref_undo_pop() {
    if (ref_undo_.empty()) { status_line_ = "nothing to undo"; return; }
    const RefUndo u = ref_undo_.back();
    ref_undo_.pop_back();
    int where = u.row;
    if (where == 0) {   // a full reset: go to the first key that comes back
        for (int i = 0; i < kRefRowCount; ++i) {
            auto a = u.hotkeys.find(kRefRows[i].action);
            auto b = settings_.hotkeys.find(kRefRows[i].action);
            const std::string va = a == u.hotkeys.end() ? "" : a->second, vb = b == settings_.hotkeys.end() ? "" : b->second;
            if (va != vb) { where = kRefStart + i; break; }
        }
    }
    settings_.hotkeys = u.hotkeys;
    settings_tab_ = 4;
    settings_col_ = 0;
    settings_row_ = std::clamp(where, 0, kRefEnd - 1);
    status_line_ = u.row == 0 ? "UNDONE: reset of all keys"
                              : std::string("UNDONE: ") + kRefRows[u.row - kRefStart].label + " is now \"" + settings_get_value(u.row, 0) + "\"";
    force_redraw_ = true;
}

void App::handle_settings_key(int key) {
    g_settings_hifi_rows = settings_.bars_style == 1;   // (the Hi-Fi rows of SPECTRUM BARS are listed only with that style)
    if (ssearch_.active && mode_ == Mode::Settings) { settings_search_key(key); return; }   // the search field has the keyboard (app_settings_search.cpp)
    if (mdb_open_ && mode_ == Mode::Settings) { handle_mdb_key(key); return; }   // (the preset overlay of Default Preset / Preset Overlay)
    if (mode_ == Mode::Settings && settings_tab_ == 2 && leave_prompt_ == 0) {
        const int sid = settings_item_id(2, settings_row_);
        if ((sid == kSidMdPreset || sid == kSidMdBrowse) && (key == '\r' || key == '\n' || (last_key_was_arrow() && (key == 'C' || key == 'D') && sid == kSidMdPreset))) {
            mdb_open_default();
            if (!mdb_open_) force_redraw_ = true;
            return;
        }
        if (sid == kSidMdRandom && (key == '\r' || key == '\n' || (last_key_was_arrow() && (key == 'C' || key == 'D')))) {
            std::string why;
            if (!Milkdrop::instance().available(&why)) status_line_ = "random preset: MilkDrop is not available here -- " + why;
            else if (!Milkdrop::instance().running()) status_line_ = "random preset: the visuals are not running now (they run while the MilkDrop view shows)";
            else { Milkdrop::instance().random_preset(); status_line_ = "random preset: another one is shown"; }
            return;
        }
        if (sid == kSidMdPreset && !last_key_was_arrow() && (key == 'd' || key == 'D' || key == kKeyDelete || key == 127 || key == 8)) {
            settings_.milkdrop_default_preset.clear();
            settings_update_dirty();
            status_line_ = "default preset: none -- the visuals start with one from the list (s saves)";
            milkdrop_apply_settings();
            return;
        }
    }
    if (leave_prompt_ != 0 && mode_ != Mode::ColorEdit) {
        // "unsaved changes" question: [s] / ENTER save, [d] discard, anything else (ESC) goes back to editing
        const int kind = leave_prompt_;
        leave_prompt_ = 0;
        force_redraw_ = true;
        const bool save = key == 's' || key == 'S' || key == '\r' || key == '\n' || key == kKeyCtrlS;
        const bool discard = key == 'd' || key == 'D';
        if (kind == 3) { if (key == 'y' || key == 'Y') theme_save_new(); return; }
        if (kind == 4) { if (key == 'y' || key == 'Y') theme_delete_selected(); return; }   // "delete the theme?": only y says yes   // "overwrite the theme?": only y says yes
        if (kind == 1) { if (save) settings_close(true); else if (discard) settings_close(false); }
        else if (save) theme_try_save();   // may ask once more (overwriting a theme of your own)
        else if (discard) { theme_->ui = 0; status_line_.clear(); }
        return;
    }
    if (theme_->ui != 0 && mode_ != Mode::ColorEdit) { handle_theme_key(key); return; }
    if (remote_ov_.open) {   // the REMOTE APP overlay has the keys
        remote_ui::Values v{settings_.remote_app, settings_.remote_port, settings_.remote_pin};
        bool close = false;
        if (remote_ui::key(remote_ov_, v, key, last_key_was_arrow(), close)) {
            settings_.remote_app = v.enabled; settings_.remote_port = v.port; settings_.remote_pin = v.pin;
            remote_app_apply();
            settings_update_dirty();
        }
        if (close) { remote_ov_ = remote_ui::State{}; status_line_ = settings_.remote_app ? "remote app on (s saves)" : "remote app off (s saves)"; }
        force_redraw_ = true;
        return;
    }
    if (mode_ == Mode::Settings && settings_tab_ == 1 && settings_item_id(1, settings_row_) == kSidAudioDevice &&
        (key == '\r' || key == '\n')) {
        audio_device_open(true);   // drawn over this screen; ESC comes back here
        return;
    }
    if (mode_ == Mode::Settings && settings_tab_ == 1 && (settings_item_id(1, settings_row_) == kSidLibReport || settings_item_id(1, settings_row_) == kSidLibDups) &&
        (key == '\r' || key == '\n')) {
        libcheck_open(settings_item_id(1, settings_row_) == kSidLibDups ? 1 : 0);   // drawn over this screen; ESC comes back here
        return;
    }
    if (mode_ == Mode::Settings && settings_tab_ == 1 && settings_item_id(1, settings_row_) == kSidCliScripts &&
        (key == '\r' || key == '\n')) {
        cliov_->from_settings = true;   // ESC in the overlay comes back to the settings
        cliov_open("", "");
        return;
    }
    if (mode_ == Mode::Settings && settings_tab_ == 1 && settings_item_id(1, settings_row_) == kSidCheckUpdate &&
        (key == '\r' || key == '\n')) {
        status_line_ = update_check::check_now(locate_script("check_update.py")) ? "checking for a newer release ..."
                                                                                  : "a check is already running";
        force_redraw_ = true;
        return;
    }
    if (mode_ == Mode::Settings && settings_tab_ == 1 && settings_item_id(1, settings_row_) == kSidRemoteApp &&
        (key == '\r' || key == '\n' || ((key == 'C' || key == 'D') && last_key_was_arrow()))) {
        remote_ov_ = remote_ui::State{};
        remote_ov_.open = true;
        force_redraw_ = true;
        return;
    }
    if (mode_ == Mode::ColorEdit) {
        // The caret can be stale by one keypress after the buffer was
        // replaced wholesale (an option cycle, a rejected hotkey) -- clamp
        // before anything reads it, exactly like the meta editor does.
        le_clamp(color_edit_buffer_, edit_caret_, edit_anchor_);
        if (key == 27) { mode_ = Mode::Settings; return; } // cancel, discard buffer
        // A modifier combination (ALT+L, CTRL+L, CTRL+SHIFT+U / Z) cannot be typed as a character: pressing it in a
        // key field of the REFERENCE tab writes its name into the field.
        if (settings_tab_ == 4 && settings_row_ >= kRefStart && settings_row_ < kRefEnd) {
            const std::string cn = combo_key_name(key);
            if (!cn.empty()) { color_edit_buffer_ = cn; edit_caret_ = edit_anchor_ = cn.size(); return; }
        }
        if (key == '\r' || key == '\n') {
            std::string key_name = (settings_tab_ == 4 && settings_row_ >= kRefStart && settings_row_ < kRefEnd)
                                  ? kRefRows[settings_row_ - kRefStart].action : "";
            // Hotkey overlap fix: if this is a Reference-tab hotkey being
            // rebound and the typed key is already owned by a different
            // action, reject the commit instead of silently creating a
            // collision where two actions fire on the same key. Clear the
            // buffer, force a redraw, and stay in ColorEdit mode so the
            // user can just repeat entry with a different key -- same
            // flow as a normal edit, just not accepted yet.
            if (!key_name.empty()) {
                // What was typed has to be something the key reader can produce: one character, or one of the names
                // (hotkey_string_to_key()). Empty = unbound. "*" and ESC stay reserved: the first switches to the
                // radio mode and the second is the "back to the home view" key, both caught before any binding.
                color_edit_buffer_ = normalize_hotkey_string(color_edit_buffer_);
                edit_caret_ = edit_anchor_ = color_edit_buffer_.size();
                const std::string reject =
                    (!color_edit_buffer_.empty() && hotkey_string_to_key(color_edit_buffer_) == 0)
                        ? std::string("NOT A KEY -- one character, or ENTER TAB SPACE BACKSPACE ARROW_KEY_UP/DOWN/LEFT/RIGHT; "
                                      "press the combination itself for ") + pretty_key("ALT+L") + " / CTRL+l / CTRL+SHIFT+u / z"
                    : color_edit_buffer_ == "ESC"
                        ? std::string("\"ESC\" IS RESERVED (back to the home view) -- try another key")
                        : std::string();
                if (!reject.empty()) {
                    status_line_ = reject;
                    color_edit_buffer_.clear();
                    edit_caret_ = edit_anchor_ = 0;
                    force_redraw_ = true;
                    return;
                }
                std::string conflict = hotkey_conflict(color_edit_buffer_, key_name);
                if (!conflict.empty()) {
                    std::string who = conflict;   // shown by its label on this tab ("Read and Translate Overlay"), the action name otherwise
                    for (int i = 0; i < kRefRowCount; ++i) if (conflict == kRefRows[i].action) who = kRefRows[i].label;
                    status_line_ = "KEY \"" + pretty_key(color_edit_buffer_) + "\" ALREADY USED BY \"" + who + "\" -- try another key";
                    color_edit_buffer_.clear();
                    edit_caret_ = edit_anchor_ = 0;
                    force_redraw_ = true;
                    return; // stay in ColorEdit: redraw and repeat
                }
            }
            // Path commits write their own status (which path changed, that
            // the library was rescanned) -- don't bury it under the generic
            // "UPDATED".
            bool wrote_own_status = (settings_tab_ == 3 && path_row_is_text(settings_row_)) ||
                                    (settings_tab_ == 1 && (settings_item_id(1, settings_row_) == kSidTermSize || settings_item_id(1, settings_row_) == kSidTrackBuffer));   // (the track buffer names its range)
            if (!key_name.empty()) ref_undo_push(settings_row_);
            const auto hk_before = settings_.hotkeys;
            settings_commit_edit();
            if (!key_name.empty() && settings_.hotkeys == hk_before && !ref_undo_.empty()) ref_undo_.pop_back();   // nothing changed
            if (!wrote_own_status) {
                std::string what = key_name;   // the row's label, not the action name
                for (int i = 0; i < kRefRowCount; ++i) if (key_name == kRefRows[i].action) what = kRefRows[i].label;
                status_line_ = key_name.empty() ? "UPDATED" : ("UPDATED " + what);
            }
            mode_ = Mode::Settings;
            return;
        }
        // --- caret, selection, clipboard ---------------------------------
        // Shift+arrows mark, Ctrl+C/X/V copy/cut/paste, Home/End jump. These
        // are modifier combinations that arrive as their own sentinel values
        // (terminal_ui.h) precisely because the bare ones are already taken:
        // an arrow press collapses to the letter it would otherwise type, and
        // a typed 'c' has to stay a typed 'c'.
        if (le_undo_key(&color_edit_buffer_, color_edit_buffer_, edit_caret_, edit_anchor_, key, &status_line_)) return;   // CTRL+z / CTRL+y
        LeUndoScope undo_scope(&color_edit_buffer_, color_edit_buffer_, edit_caret_, key);
        if (key == kKeyHome) { edit_caret_ = edit_anchor_ = 0; return; }
        if (key == kKeyEnd) { edit_caret_ = edit_anchor_ = color_edit_buffer_.size(); return; }
        if (key == kKeyShiftLeft) { le_move(color_edit_buffer_, edit_caret_, edit_anchor_, -1, true); return; }
        if (key == kKeyShiftRight) { le_move(color_edit_buffer_, edit_caret_, edit_anchor_, +1, true); return; }
        if (key == kKeyDelete) { le_delete_forward(color_edit_buffer_, edit_caret_, edit_anchor_); return; }
        if (key == kKeyCtrlC) {
            size_t a = 0, b = 0;
            le_range(edit_caret_, edit_anchor_, a, b);
            std::string t = (a == b) ? color_edit_buffer_ : color_edit_buffer_.substr(a, b - a);
            clipboard_set(t);
            status_line_ = t.empty() ? "nothing selected" : "COPIED";
            return;
        }
        if (key == kKeyCtrlX) {
            size_t a = 0, b = 0;
            le_range(edit_caret_, edit_anchor_, a, b);
            if (a == b) return; // no selection: cut must never empty the field
            clipboard_set(color_edit_buffer_.substr(a, b - a));
            le_erase_selection(color_edit_buffer_, edit_caret_, edit_anchor_);
            status_line_ = "CUT";
            return;
        }
        if (key == kKeyCtrlV) {
            // A path gets far more room than a color/hotkey field does --
            // the same cap typing enforces below.
            const int limit = ((theme_->ui == 2 && theme_->row < 0) || (theme_->ui == 4 && theme_->io_row == 0)) ? themes::kMaxNameLen
                              : (theme_->ui == 4 || theme_->ui == 5) ? 240
                              : (settings_tab_ == 3 && path_row_is_text(settings_row_)) ? 240
                              : (settings_tab_ == 1 && settings_item_id(1, settings_row_) == kSidTrackBuffer) ? 5 : 18;
            le_paste(color_edit_buffer_, edit_caret_, edit_anchor_, clipboard_get(), static_cast<size_t>(limit));
            status_line_ = "PASTED";
            return;
        }
        if (key == 127 || key == 8) { le_backspace(color_edit_buffer_, edit_caret_, edit_anchor_); return; }
        // Arrow keys collapse to the letters 'A'-'D' (same collision as
        // Mode::Search below), which sit inside 32-126 and would otherwise
        // be typed as literal letters -- for a hotkey rebind that would
        // mean an arrow press could silently become the new binding. The
        // value on its own can't tell a real capital A from an Up press,
        // so ask the input layer instead: a genuinely typed A-D goes into
        // the buffer now (without it a Windows path could never be
        // entered -- "C:\" has no way past this check), while an arrow
        // press moves the caret instead (Left/Right) or is dropped (Up/Down
        // -- a single line has nowhere to go vertically).
        if (last_key_was_arrow() && (key == 'A' || key == 'B')) return;
        if (last_key_was_arrow() && (key == 'C' || key == 'D')) {
            le_move(color_edit_buffer_, edit_caret_, edit_anchor_, key == 'D' ? -1 : +1, false);
            return;
        }
        // A path needs far more room than a color/hotkey field does.
        const int edit_limit = ((theme_->ui == 2 && theme_->row < 0) || (theme_->ui == 4 && theme_->io_row == 0)) ? themes::kMaxNameLen
                             : (theme_->ui == 4 || theme_->ui == 5) ? 240
                             : (settings_tab_ == 3 && path_row_is_text(settings_row_)) ? 240
                             : (settings_tab_ == 1 && settings_item_id(1, settings_row_) == kSidTrackBuffer) ? 5 : 18;   // Track Buffer (MB): 5 digits at most (16384)
        if (is_text_key(key)) {
            le_insert(color_edit_buffer_, edit_caret_, edit_anchor_, static_cast<char>(key),
                      static_cast<size_t>(edit_limit));
        }
        return;
    }

    // "/" (SHIFT+7 on a German keyboard): search the options of every tab
    if (mode_ == Mode::Settings && leave_prompt_ == 0 && !last_key_was_arrow() && key_is("HKeySearch", key)) { settings_search_open(); return; }
    // SHIFT+up / down: a page, on every tab that scrolls
    if ((key == 'A' || key == 'B') && last_key_was_arrow() && last_key_was_shifted()) {
        const int visible = std::max(1, std::max(term_rows_ - 2, 11) - 3);
        const int page = std::max(1, visible - 1);
        settings_row_ = std::clamp(settings_row_ + (key == 'A' ? -page : page), 0, settings_max_row());
        if (settings_tab_ != 0) settings_col_ = 0;
        return;
    }
    if (key == kKeyCtrlShiftU) { ref_undo_pop(); return; }   // undo the last key change (up to 5, newest first)
    if (key == kKeyDelete && settings_tab_ == 4 && settings_row_ >= kRefStart && settings_row_ < kRefEnd) {
        ref_reset_keys(settings_row_);                           // the default key of this row
        return;
    }
    if (key == kKeyShiftLeft || key == kKeyShiftRight || ((key == 'C' || key == 'D') && last_key_was_arrow() && last_key_was_shifted())) {   // SHIFT+left / right: the previous / next tab
        const bool left = key == kKeyShiftLeft || key == 'D';
        settings_tab_ = (settings_tab_ + (left ? kSettingsTabCount - 1 : 1)) % kSettingsTabCount;
        settings_row_ = 0;
        settings_col_ = 0;
        return;
    }
    if (key == 9) { // Tab
        settings_tab_ = (settings_tab_ + 1) % kSettingsTabCount;
        settings_row_ = 0;
        settings_col_ = 0;
        return;
    }
    // Explicit spec from the user, overriding the reference's own
    // key semantics for this exact case (reference's 's' saves without
    // closing; here 's' saves AND exits, Esc/q just exits without saving).
    if (key == 's' || key == 'S') { settings_close(true); return; }
    if (key == 27 || key == 'q' || key == 'Q') {
        settings_update_dirty();
        if (settings_dirty_) { leave_prompt_ = 1; force_redraw_ = true; return; }   // unsaved changes: ask first
        settings_close(false);
        return;
    }
    if (settings_tab_ == 5) {
        // About App: no fields to edit, but Up/Down still scroll the text.
        if (key == 'A') { if (settings_row_ > 0) --settings_row_; return; }
        if (key == 'B') { if (settings_row_ < settings_max_row()) ++settings_row_; return; }
        return;
    }

    if (settings_tab_ == 0 && !last_key_was_arrow()) {   // [e] edit the theme in use, SHIFT+e / SHIFT+i: export / import a theme
        if (key == 'e') { theme_open_creator(true); return; }
        if (key == 'E') { theme_open_export(); return; }
        if (key == 'I') { theme_open_import(); return; }
    }
    if (key == '\r' || key == '\n') {
        // Reference tab: the hotkeys (kRefStart..kRefEnd-1) are editable;
        // the note above them and the font-map rows after them are
        // read-only display and never enter ColorEdit at all.
        if (settings_tab_ == 4 && settings_row_ == 0) { ref_reset_keys(0); return; }
        if (settings_tab_ == 4 && settings_row_ >= kRefEnd) {
            return;
        }
        // PATHS tab: every path row edits in place; "+ new path" adds a
        // line first.
        if (settings_tab_ == 3) {
            PathRow r = path_row(settings_row_);
            if (r.kind == PathRow::Kind::AddPath && r.sel >= 0) {
                // "+ new path": append an empty line to the list this row
                // belongs to and go straight into editing it. No row
                // bookkeeping needed -- build_path_rows() gives the new
                // entry exactly the selectable index this AddPath row just
                // vacated (every row after it shifts down by one), so
                // settings_row_ already points at the new empty field.
                std::vector<std::string>& paths = r.milkdrop_path ? settings_.milkdrop_extra_paths
                                                : r.playlist_path ? settings_.playlists_paths
                                                                  : settings_.local_music_paths;
                paths.push_back("");
                color_edit_buffer_.clear();
                edit_caret_ = edit_anchor_ = 0;
                edit_owner_ = "settings"; // claim the shared caret -- see edit_focus()
                mode_ = Mode::ColorEdit;
                status_line_ = r.milkdrop_path ? "new preset path -- type it, ENTER to confirm"
                    : r.playlist_path
                    ? "new playlist path -- type it, ENTER to confirm"
                    : "new local music path -- type it, ENTER to confirm";
                force_redraw_ = true;
                return;
            }
        }
        if (settings_tab_ == 1 && settings_item_id(1, settings_row_) == kSidTermSize && settings_col_ == 2) {   // "Set back to default"
            settings_.terminal_cols = Settings::kTermColsDefault;
            settings_.terminal_rows = Settings::kTermRowsDefault;
            settings_col_ = 0;
            status_line_ = "terminal size: back to the default, " + std::to_string(Settings::kTermColsDefault) + " x " + std::to_string(Settings::kTermRowsDefault);
            if (!settings_.full_screen && !settings_.use_terminal_settings) {
                terminal_apply_size(settings_.terminal_cols, settings_.terminal_rows, false);
                status_line_ += " -- asked the terminal for it (it may refuse)";
            }
            return;
        }
        if (settings_tab_ == 1 && settings_item_id(1, settings_row_) == kSidTrackBuffer && settings_col_ == 1) {   // "Set back to default"
            settings_.track_buffer_mb = Settings::kTrackBufferDefaultMB;
            settings_col_ = 0;
            status_line_ = "track buffer: back to the default, " + std::to_string(Settings::kTrackBufferDefaultMB) + " MB -- applies to the next track that is loaded";
            return;
        }
        if ((settings_tab_ == 1 || settings_tab_ == 2) && settings_item_id(settings_tab_, settings_row_) == kSidVolIndicator) {   // ENTER changes the value that is lit
            if (settings_col_ == 1) {
                settings_.volume_gradient = !settings_.volume_gradient;
                status_line_ = settings_.volume_gradient ? "volume bar: gradient (the VIZ colours from left to right)" : "volume bar: no gradient (one colour)";
            } else {
                settings_cycle(1);
            }
            return;
        }
        if (settings_tab_ == 0 && settings_row_ == 2) { settings_.border_smooth = !settings_.border_smooth; return; }   // SMOOTHNESS
        if (settings_tab_ == 0 && settings_row_ == 0) { // THEME | CREATE THEME
            if (settings_col_ == 0) theme_open_picker(); else theme_open_creator();
            return;
        }
        if ((settings_tab_ == 1 || settings_tab_ == 2) && settings_item_id(settings_tab_, settings_row_) == kSidVideoFx) { fxpick_open(0); return; }   // the list of all effects (two columns and a preview)
        // A switch or a pick from a list (true / false, a look, a mode ...): ENTER changes it, as RIGHT does -- typing "true" into a field
        // helps nobody. Rows that take a number (percentages, seconds, sizes, ...) and the text rows keep the input field.
        if ((settings_tab_ == 1 || settings_tab_ == 2) && settings_row_is_pick(settings_tab_, settings_row_)) { settings_cycle(1); return; }
        color_edit_buffer_ = settings_get_value(settings_row_, settings_col_);
        edit_caret_ = edit_anchor_ = color_edit_buffer_.size(); // caret starts at the end, as usual
        edit_owner_ = "settings"; // claim the shared caret -- see edit_focus()
        mode_ = Mode::ColorEdit;
        return;
    }
    if (key == 'A') { if (settings_row_ > 0) --settings_row_; if (settings_tab_ != 0) settings_col_ = 0; return; }
    if (key == 'B') { if (settings_row_ < settings_max_row()) ++settings_row_; if (settings_tab_ != 0) settings_col_ = 0; return; }
    if ((settings_tab_ == 1 || settings_tab_ == 2) && settings_item_id(settings_tab_, settings_row_) == kSidVolIndicator && (key == 'C' || key == 'D')) {
        settings_col_ = key == 'C' ? 1 : 0;   // the look | gradient / no gradient
        status_line_ = "[ENTER] changes the value that is lit; [<-] [->] switch between the look and the gradient";
        return;
    }
    if (settings_tab_ == 1 && settings_item_id(1, settings_row_) == kSidTermSize && (key == 'C' || key == 'D')) {
        settings_col_ = std::clamp(settings_col_ + (key == 'C' ? 1 : -1), 0, 2);   // the columns | the rows | the "Set back to default" button
        status_line_ = "[ENTER] types the number that is lit (or sets the size back to the default); [<-] [->] switch between columns, rows and the button; 0 = leave the terminal as it is";
        return;
    }
    if (settings_tab_ == 1 && settings_item_id(1, settings_row_) == kSidTrackBuffer && (key == 'C' || key == 'D')) {
        settings_col_ = key == 'C' ? 1 : 0;   // the number | the "Set back to default" button
        return;
    }
    if (key == 'C') { // right
        if (settings_tab_ == 0) {
            if (settings_row_ == 2) settings_.border_smooth = !settings_.border_smooth;
            else if (color_field_ptr(settings_row_, 1) || settings_row_ == 0) settings_col_ = 1;
        }
        else settings_cycle(1);
        return;
    }
    if (key == 'D') { // left
        if (settings_tab_ == 0) {
            if (settings_row_ == 2) settings_.border_smooth = !settings_.border_smooth;
            else settings_col_ = 0;
        }
        else settings_cycle(-1);
        return;
    }
}

} // namespace muisc
