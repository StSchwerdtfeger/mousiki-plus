// The Settings screen: its tabs, the colour themes (picker, creator, import / export) and the PATHS and REFERENCE rows.
// Split out of app.cpp. Member functions of App (declared in app.h); the tables are in app_settings_tables.h.
#include "app.h"
#include "ytdlp_options.h"
#include "ytdlp_update.h"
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

namespace mousiki {

namespace {
constexpr int kFadeLenChoices[] = {1000, 2000, 3000, 4000, 5000, 6000, 8000, 10000, 12000, 15000, 20000};
std::string fade_len_label(int ms) { return std::to_string((ms + 500) / 1000) + " s"; }
std::string fade_curve_name(int c) { return c == 1 ? "exponential" : c == 2 ? "logarithmic" : c == 3 ? "logistic (S-curve)" : "linear"; }
}  // namespace

void App::settings_open() {
    text_disengage();
    settings_snapshot_ = settings_;
    settings_snapshot_text_ = settings_to_text(settings_);
    sscreen_.open();
    theme_->ui = 0;
    theme_->list = themes::load_all();
}

void App::settings_update_dirty() { sscreen_.dirty = settings_to_text(settings_) != settings_snapshot_text_; }

// `s`: write config.txt and leave. ESC / q: leave and put back everything the screen changed.
void App::settings_close(bool save) {
    settings_preview_end();
    if (save) {
        save_settings(settings_);
        status_line_ = "SAVED";
    } else {
        settings_update_dirty();
        if (sscreen_.dirty) {
            const Settings before = settings_;
            settings_ = settings_snapshot_;
            // what was applied live while the screen was open
            cache_.set_download_dir(path_from_utf8(settings_.download_folder));
            if (before.history_path != settings_.history_path) {
                history_end_current_play();
                history_.save();
                history_.set_dir(settings_.history_path);
                if (history_.file_exists()) history_.load();
                else history_.save();
            }
            player_.set_stereo(settings_.stereo);
            player_.set_pause_fade(settings_.pause_fade);
            apply_fade_options();
            player_.set_normalization(settings_.normalize, static_cast<float>(settings_.normalize_target_lufs),
                                      static_cast<float>(settings_.normalize_max_boost_db));
            set_emoji_mode(settings_.emoji_mode);
            if (before.local_music_paths != settings_.local_music_paths || before.download_folder != settings_.download_folder) rescan_library();
            force_redraw_ = true;
        }
        status_line_.clear();
    }
    sscreen_.dirty = false;
    theme_->ui = 0;
    remote_ov_ = remote_ui::State{};
    scrobble_ov_ = scrobble_ui::State{};   // (its changes were made at once: nothing to save or undo)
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

        const std::vector<std::string>& paths = playlist ? settings_.playlists_paths : settings_.local_music_paths;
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
    if (!sscreen_.view.book) {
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
    for (const PathRow& r : build_path_rows())
        if (r.sel == selectable_row) return r;
    return none;
}

int App::path_row_count() const {
    int n = 0;
    for (const PathRow& r : build_path_rows())
        if (r.sel >= 0) ++n;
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
        if (r.kind == PathRow::Kind::Header) {
            disp += 2;
            continue;
        }
        if (r.kind == PathRow::Kind::Note) {
            disp++;
            continue;
        }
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
    for (int c = 0; c < 22; ++c)
        if (tab_row_of_color(c) == settings_row) return colors_line_of(c);
    return 0;
}
int colors_first_line(int settings_row, int visible) { return std::clamp(colors_sel_line(settings_row) - visible / 2, 0, std::max(0, kColorsLines - visible)); }

std::string* App::color_field_ptr(int row, int col) {
    const int c = color_row_of_tab(row);
    return c < 0 ? nullptr : color_cell(settings_, c, col);
}

// ---- colour themes: the Settings fields a theme sets, keyed like config.txt ------------------------------
namespace {
struct ThemeKey {
    const char* key;
    std::string Settings::*p;
};
const ThemeKey kThemeKeys[] = {
    {"ColorBorderTop", &Settings::border_color},
    {"ColorBorderBottom", &Settings::border_color_bottom},
    {"ColorDiskTop", &Settings::disk_color},
    {"ColorDiskBottom", &Settings::disk_color_end},
    {"ColorMetadataKey", &Settings::meta_key_color},
    {"ColorMetadataVal", &Settings::meta_val_color},
    {"ColorVizLeft", &Settings::visualizer_color},
    {"ColorVizRight", &Settings::visualizer_color_end},
    {"ColorProgressBarPlayed", &Settings::progress_played_color},
    {"ColorProgressBarPending", &Settings::progress_remaining_color},
    {"ColorSearchFg", &Settings::search_text_color},
    {"ColorSearchBg", &Settings::search_bg_color},
    {"ColorSearchInactiveFg", &Settings::search_inactive_text_color},
    {"ColorSearchInactiveBg", &Settings::search_inactive_bg_color},
    {"ColorListInactiveFg", &Settings::list_color},
    {"ColorListInactiveBg", &Settings::list_inactive_bg_color},
    {"ColorListPlayingFg", &Settings::list_playing_color},
    {"ColorListPlayingBg", &Settings::list_playing_bg_color},
    {"ColorListCursorFg", &Settings::list_cursor_color},
    {"ColorListCursorBg", &Settings::list_cursor_bg_color},
    {"ColorQueueInactiveFg", &Settings::queue_color},
    {"ColorQueueInactiveBg", &Settings::queue_inactive_bg_color},
    {"ColorQueuePlayingFg", &Settings::queue_playing_color},
    {"ColorQueuePlayingBg", &Settings::queue_playing_bg_color},
    {"ColorQueueCursorFg", &Settings::queue_cursor_color},
    {"ColorQueueCursorBg", &Settings::queue_cursor_bg_color},
    {"ColorLyricsInactiveFg", &Settings::inactive_line_color},
    {"ColorLyricsInactiveBg", &Settings::inactive_line_bg_color},
    {"ColorLyricsActiveLineFg", &Settings::active_line_color},
    {"ColorLyricsActiveLineBg", &Settings::active_line_bg_color},
    {"ColorLyricsActiveWordFg", &Settings::active_word_color},
    {"ColorLyricsActiveWordBg", &Settings::active_word_bg_color},
    {"ColorHeader", &Settings::header_color},
    {"ColorLegend", &Settings::legend_color},
    {"ColorLegendCommand", &Settings::legend_cmd_color},
    {"ColorTabCurrent", &Settings::tab_current_color},
    {"ColorTabOther", &Settings::tab_other_color},
    {"ColorChangeFg", &Settings::change_text_color},
    {"ColorChangeBg", &Settings::change_bg_color},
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
    for (const ThemeKey& k : kThemeKeys)
        if (const std::string* v = t.get(k.key, false)) s.*(k.p) = *v;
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
    for (size_t i = 0; i < theme_->list.size(); ++i)
        if (!theme_->list[i].builtin && theme_matches(settings_, theme_->list[i])) return static_cast<int>(i);
    for (size_t i = 0; i < theme_->list.size(); ++i)
        if (theme_matches(settings_, theme_->list[i])) return static_cast<int>(i);
    return -1;
}

// Colours that are no theme (the THEME row shows "(custom)") would be gone once another theme is applied -- when it was forgotten to save them
// ([s] in the creator, or a name of their own). So they are kept as the theme "Last custom", replaced each time. True when they were saved.
bool App::theme_autosave_custom() {
    if (theme_->list.empty() || theme_current_index() >= 0) return false;
    themes::Theme t = theme_capture(settings_, theme_->list[0]);
    t.name = "Last custom";
    std::string err;
    if (!themes::save_theme(t, err)) {
        ConsoleLog::instance().log_basic("theme: the colours in use could not be kept as \"Last custom\": " + err);
        return false;
    }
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
    sscreen_.leave_prompt = 0;
    theme_->name.clear();
    status_line_.clear();
    if (edit_current) {
        if (cur >= 0 && !theme_->list[static_cast<size_t>(cur)].builtin) theme_->name = theme_->list[static_cast<size_t>(cur)].name;
        else
            status_line_ = cur >= 0 ? "\"" + theme_->list[static_cast<size_t>(cur)].name + "\" is built in and cannot be overwritten: give your edit a new name"
                                    : "these colors are not a saved theme: give them a name";
    }
    theme_->name_initial = theme_->name;
    theme_->row = -1;
    theme_->col = 0;
    theme_->ui = 2;
    force_redraw_ = true;
}

// [s] in the creator: a name is needed, a built-in theme cannot be overwritten, and overwriting a theme of your own is asked first
// (sscreen_.leave_prompt 3; [y] then calls theme_save_new()).
void App::theme_try_save() {
    const std::string name = themes::sanitize_name(theme_->name);
    if (name.empty()) {
        status_line_ = "give the theme a name first (NAME row), then [s]";
        force_redraw_ = true;
        return;
    }
    const std::vector<themes::Theme> all = themes::load_all();
    const int at = themes::find_name(all, name);
    if (at >= 0) {
        const themes::Theme& t = all[static_cast<size_t>(at)];
        if (t.builtin) {
            status_line_ = "\"" + t.name + "\" is a built-in theme and cannot be overwritten -- pick another name";
            force_redraw_ = true;
            return;
        }
        sscreen_.leave_prompt = 3;
        force_redraw_ = true;
        return;
    }
    theme_save_new();
}

void App::theme_delete_selected() {
    if (theme_->sel < 0 || theme_->sel >= static_cast<int>(theme_->list.size())) return;
    const std::string name = theme_->list[static_cast<size_t>(theme_->sel)].name;
    std::string err;
    if (!themes::delete_theme(name, err)) {
        status_line_ = err;
        return;
    }
    theme_->list = themes::load_all();
    theme_->sel = std::clamp(theme_->sel, 0, std::max(0, static_cast<int>(theme_->list.size()) - 1));
    status_line_ = "THEME \"" + name + "\" DELETED";
}

void App::theme_save_new() {
    themes::Theme t = theme_capture(theme_->draft, theme_->base);
    t.name = themes::sanitize_name(theme_->name);
    std::string err;
    if (!themes::save_theme(t, err)) {
        status_line_ = err;
        return;
    }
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
            if (!name.empty()) {
                ++n;
                last = name;
            }
        }
    theme_->list = themes::load_all();
    theme_->ui = 0;
    status_line_ = n == 0
        ? (err.empty() ? std::string("no theme found in that file") : err)
        : "IMPORTED " + std::to_string(n) + " THEME" + (n == 1 ? "" : "S") + (n == 1 ? ": " + last : std::string()) + " -- pick it in the THEME row";
    force_redraw_ = true;
}

void App::handle_theme_key(int key) {
    if (theme_->ui == 4) return theme_key_export(key); // export the current colours as a theme file
    if (theme_->ui == 5) return theme_key_import(key); // import theme files from a folder
    if (theme_->ui == 1 || theme_->ui == 3) return theme_key_list(key); // the THEME list (1), or the list of templates of CREATE THEME (3)
    theme_key_create(key); // the CREATE THEME overlay
}

// EXPORT THEME: the name and the folder rows, s writes the file.
void App::theme_key_export(int key) {
    if (key == 27 || key == 'q' || key == 'Q') {
        theme_->ui = 0;
        status_line_.clear();
        force_redraw_ = true;
        return;
    }
    if (key == 'A') {
        theme_->io_row = 0;
        return;
    }
    if (key == 'B') {
        theme_->io_row = 1;
        return;
    }
    if (key == '\r' || key == '\n') {
        color_edit_buffer_ = theme_->io_row == 0 ? theme_->io_name : theme_->io_dir;
        edit_caret_ = edit_anchor_ = color_edit_buffer_.size();
        edit_owner_ = "settings";
        mode_ = Mode::ColorEdit;
        return;
    }
    if (key == 's' || key == 'S' || key == kKeyCtrlS) {
        const std::string name = themes::sanitize_name(theme_->io_name);
        if (name.empty()) {
            status_line_ = "give the theme a name first";
            return;
        }
        const int cur = theme_current_index();
        themes::Theme t = theme_capture(settings_, theme_->list[static_cast<size_t>(cur >= 0 ? cur : 0)]);
        t.name = name;
        const std::filesystem::path file = theme_dir_path(theme_->io_dir) / themes::file_name_for(name);
        std::string err;
        if (!themes::write_theme_file(file, t, err)) {
            status_line_ = err;
            return;
        }
        theme_->ui = 0;
        status_line_ = "EXPORTED " + path_utf8(file);
        force_redraw_ = true;
    }
}

// IMPORT THEMES: the folder row and the list of its theme files; ENTER imports one, a / CTRL+s all.
void App::theme_key_import(int key) {
    const int nf = static_cast<int>(theme_->io_files.size());
    if (key == 27 || key == 'q' || key == 'Q') {
        theme_->ui = 0;
        status_line_.clear();
        force_redraw_ = true;
        return;
    }
    if (key == 'A') {
        if (theme_->io_row == 1 && theme_->io_sel > 0) --theme_->io_sel;
        else theme_->io_row = 0;
        return;
    }
    if (key == 'B') {
        if (theme_->io_row == 0) {
            if (nf > 0) theme_->io_row = 1;
        } else if (theme_->io_sel < nf - 1) ++theme_->io_sel;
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
    if (key == 'a' || key == kKeyCtrlS) {
        if (nf > 0) theme_import_files(theme_->io_files);
        return;
    }
}

// The THEME list (ui 1: ENTER applies the theme) or the templates of CREATE THEME (ui 3: ENTER makes it the template); P previews.
void App::theme_key_list(int key) {
    const int n = static_cast<int>(theme_->list.size());
    if (theme_->peek && last_key_was_arrow() && (key == 'A' || key == 'B')) {   // UP / DOWN in the open preview: the previous / next theme, shown at once
        if (key == 'A') {
            if (theme_->sel > 0) --theme_->sel;
        } else if (theme_->sel < n - 1) ++theme_->sel;
        peek_frame_.clear();
        force_redraw_ = true;
        return;
    }
    if (theme_->peek) {
        theme_->peek = false;
        peek_frame_.clear();
        force_redraw_ = true;
        return;
    }   // any other key closes the preview
    if (key == 'P' && !last_key_was_arrow() && theme_->sel >= 0 && theme_->sel < n) {
        theme_->peek = true;
        peek_frame_.clear();
        force_redraw_ = true;
        return;
    }
    if (key == 27 || key == 'q' || key == 'Q') {
        theme_->ui = (theme_->ui == 3) ? 2 : 0;
        return;
    }
    if ((key == 'A' || key == 'B') && last_key_was_arrow() && last_key_was_shifted()) {   // SHIFT+up / down: a page
        const int page = std::max(1, theme_->page - 1);
        theme_->sel = std::clamp(theme_->sel + (key == 'A' ? -page : page), 0, std::max(0, n - 1));
        return;
    }
    if (key == 'A') {
        if (theme_->sel > 0) --theme_->sel;
        return;
    }
    if (key == 'B') {
        if (theme_->sel < n - 1) ++theme_->sel;
        return;
    }
    if (key == kKeyHome) {
        theme_->sel = 0;
        return;
    }
    if (key == kKeyEnd) {
        theme_->sel = std::max(0, n - 1);
        return;
    }
    if (theme_->ui == 1 && key == 'D' && !last_key_was_arrow() && theme_->sel >= 0 && theme_->sel < n) {   // SHIFT+d: delete a theme of your own
        const themes::Theme& t = theme_->list[static_cast<size_t>(theme_->sel)];
        if (t.builtin) status_line_ = "\"" + t.name + "\" is a built-in theme and cannot be deleted";
        else sscreen_.leave_prompt = 4;   // "Do you want to delete theme?" ([y] calls theme_delete_selected())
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
            status_line_ = kept ? "Kept as \"Last custom\". THEME: " + picked +
                    " (s saves the settings)"   // (the note first: a long theme name must not push it off a narrow screen)
                                : "THEME: " + picked + " (s saves the settings)";
        } else {
            theme_apply(theme_->draft, t);
            theme_->base = t;
            theme_->ui = 2;
            status_line_ = "template: " + t.name;
        }
        force_redraw_ = true;
    }
}

// CREATE THEME: the name, the template and the colour cells of the draft; s saves it.
void App::theme_key_create(int key) {
    const int n = static_cast<int>(theme_->list.size());
    if (key == 27 || key == 'q' || key == 'Q') {
        // anything made here is lost on ESC: ask first (the theme is only kept by [s])
        if (theme_->name != theme_->name_initial || settings_to_text(theme_->draft) != theme_->draft_text) {
            sscreen_.leave_prompt = 2;
            force_redraw_ = true;
            return;
        }
        theme_->ui = 0;
        status_line_.clear();
        force_redraw_ = true;
        return;
    }
    if (key == 's' || key == 'S' || key == kKeyCtrlS) {
        theme_try_save();
        return;
    }
    if (key == 'A') {
        if (theme_->row >= 0) {
            --theme_->row;
            if (theme_->row < 0) theme_->col = 0;
        }
        return;
    }
    if (key == 'B') {
        if (theme_->row < 21) {
            ++theme_->row;
            if (theme_->col == 1 && !color_cell(theme_->draft, theme_->row, 1)) theme_->col = 0;
        }
        return;
    }
    if (key == 'C') {
        if (theme_->row < 0) theme_->col = 1;
        else if (color_cell(theme_->draft, theme_->row, 1)) theme_->col = 1;
        return;
    }
    if (key == 'D') {
        theme_->col = 0;
        return;
    }
    if (key == '\r' || key == '\n') {
        if (theme_->row < 0 && theme_->col == 1) {
            theme_->ui = 3;
            theme_->sel = 0;
            for (int i = 0; i < n; ++i)
                if (theme_->list[static_cast<size_t>(i)].name == theme_->base.name) theme_->sel = i;
            return;
        }
        if (theme_->row < 0) color_edit_buffer_ = theme_->name;
        else {
            std::string* c = color_cell(theme_->draft, theme_->row, theme_->col);
            color_edit_buffer_ = c ? *c : "";
        }
        edit_caret_ = edit_anchor_ = color_edit_buffer_.size();
        edit_owner_ = "settings";
        mode_ = Mode::ColorEdit;
        return;
    }
}

// Tabs 1 and 2 are a list of category headers and rows that can be longer than the panel: the first line shown is
// chosen so that the selected row is in the middle (and its category header stays visible when it is right below it).
int App::settings_tab_first_line(int /*W*/, int visible) const {
    const auto& lay = settings_layout(sscreen_.view, sscreen_.tab);
    const int total = static_cast<int>(lay.size());
    const int cur = settings_item_line(sscreen_.view, sscreen_.tab, sscreen_.row);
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
    switch (sscreen_.tab) {
        case 0:
            return 23; // THEME row + 22 colour rows + the SMOOTHNESS row (the extras are SEARCH, SEARCH INACTIVE, HEADER, LEGEND, TAB NAMES, CHANGE, FOCUS and INFO)
        case 1:
        case 2: return settings_item_count(sscreen_.view, sscreen_.tab) - 1; // GENERAL / ANIMA/VIZ: the rows of the layout
        case 3: return path_row_count() - 1; // PATHS: every selectable path/"+ new path" row
        case 4: {
            int letters = 0;
            for (char c = 'A'; c <= 'Z'; ++c)
                if (settings_.font_map.count(c)) ++letters;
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


// The value texts of settings_get_value(), one function per area: the text of a row of that area, nothing for any other row.
// (the views (lyrics / viz defaults, the "." cycle, the main views, bars, waveform, disk, Chladni))
std::optional<std::string> App::settings_value_views(int vid, int row) const {
    switch (vid) {
        case kSidDisk: return settings_.element_disk ? "Show Disk / Cover" : "Remove Field";
        // "Lyrics/Viz Default" isn't a bool: it cycles sphere / osci / spectro / lyrics (see settings_options_for() and settings_commit_edit()).
        case kSidLyricViz:
            return settings_.viz_default == 4 ? "last used"
                : settings_.viz_default == 5  ? "video"
                : settings_.viz_default == 6  ? "milkdrop"
                : settings_.viz_default == 7  ? "chladni"
                                              : viz_row_name(sscreen_.view, settings_.viz_default);
        case kSidNoVideoViz:
            return settings_.novideo_viz == 0 ? "sphere"
                : settings_.novideo_viz == 1  ? "osci"
                : settings_.novideo_viz == 2  ? "spectro"
                : settings_.novideo_viz == 3  ? "none"
                : settings_.novideo_viz == 5  ? "milkdrop"
                : settings_.novideo_viz == 6  ? "chladni"
                                              : "lyrics";
        case kSidNoLyricsViz:
            return settings_.nolyrics_viz == 1 ? "osci"
                : settings_.nolyrics_viz == 2  ? "spectro"
                : settings_.nolyrics_viz == 3  ? "none"
                : settings_.nolyrics_viz == 4  ? "video"
                : settings_.nolyrics_viz == 5  ? "milkdrop"
                : settings_.nolyrics_viz == 6  ? "chladni"
                                               : "sphere";
        case kSidMvMain:
        case kSidMvSecond:
        case kSidMvThird: return mv_pick_name(vid == kSidMvMain ? settings_.mv_main : vid == kSidMvSecond ? settings_.mv_2 : settings_.mv_3, vid == kSidMvMain);
        case kSidOrder1:
        case kSidOrder2:
        case kSidOrder3:
        case kSidOrder4:
        case kSidOrder5:
        case kSidOrder6:
        case kSidOrder7: // which view comes at that place of the "." cycle
            return viz_row_name(
                sscreen_.view,
                settings_.viz_order[viz_order_slot(sscreen_.view, settings_.viz_order, viz_order_row(settings_item_id(sscreen_.view, sscreen_.tab, row)))]);
        case kSidVolIndicator: return kVolIndicatorNames[std::clamp(settings_.volume_indicator, 0, kVolStyleCount - 1)];
        case kSidVisFluidity: return std::to_string(settings_.bar_fluidity());
        case kSidBarBehavior: return bars_preset_name(bars_preset_of(settings_.bar_fluidity(), settings_.bar_degradation(), settings_.bar_viscosity()));
        case kSidHifiGain: return std::to_string(settings_.hifi_gain);
        case kSidHifiRange: return std::to_string(settings_.hifi_range);
        case kSidWaveStyle: return settings_.waveform_smooth ? "smooth" : "raw";
        case kSidDiskSpeed: return std::to_string(settings_.disk_rotation_speed).substr(0, 4);
        case kSidVisDegr: return std::to_string(settings_.bar_degradation());
        case kSidVisVisc: return std::to_string(settings_.bar_viscosity());
        default: return std::nullopt;
    }
}

// (the video rows)
std::optional<std::string> App::settings_value_video(int vid) const {
    switch (vid) {
        case kSidVideoFx: return video_fx_name(settings_.video_fx);
        case kSidVideoChroma: return chroma_name(settings_.video_chroma);
        case kSidVideoDither: return dither_name(settings_.video_dither);
        case kSidVideoBase: return base_name(settings_.video_base);
        case kSidVideoFxContrast: return fxc_name(settings_.video_fxc);
        case kSidVideoRound: return settings_.video_round ? "on" : "off";
        case kSidCoverChroma: return chroma_name(settings_.cover_chroma);
        case kSidVideoRes: return video_res_label(settings_.video_res, gfxs_.proto == GfxProto::Sixel);
        case kSidVideoBuffer: return std::to_string(settings_.video_buffer) + " MB";
        case kSidVideoFps: return settings_.video_fps >= 60 ? "60" : "25";
        case kSidVideoHw: return settings_.video_hw ? "true" : "false";
        case kSidWindowBar: return settings_.window_bar;
        case kSidProcThreads: return settings_.proc_threads <= 0 ? "auto" : std::to_string(settings_.proc_threads);
        case kSidVideoMp3: return settings_.video_mp3 ? "true" : "false";
        default: return std::nullopt;
    }
}

// (the MilkDrop rows)
std::optional<std::string> App::settings_value_milkdrop(int vid) const {
    switch (vid) {
        case kSidMdFps: return std::to_string(settings_.milkdrop_fps);
        case kSidMdRes: return std::to_string(settings_.milkdrop_res);
        case kSidMdDuration: return settings_.milkdrop_preset_secs <= 0 ? std::string("off") : std::to_string(settings_.milkdrop_preset_secs) + " s";
        case kSidMdCutSens: {
            char b[8];
            std::snprintf(b, sizeof b, "%.1f", std::clamp(settings_.milkdrop_cut_sens, 5, 60) / 10.0);
            return b;
        }
        case kSidMdPreset:
            return (settings_.milkdrop_default_preset.empty() ? std::string("none (one from the list)")
                                                              : truncate_str(path_utf8(path_from_utf8(settings_.milkdrop_default_preset).stem()), 40)) +
                "  [ENTER] choose";
        case kSidMdBrowse: return "[ENTER] open";
        case kSidMdRandom: return "[ENTER] random";
        case kSidMdGpu: return milkdrop_gpu_label(settings_.milkdrop_gpu);
        case kSidMdHcd: return std::to_string(std::clamp(settings_.milkdrop_hcd, 3, 120)) + " s";
        case kSidMdMesh: return mesh_name(settings_.milkdrop_mesh);
        case kSidMdRatio: return milkdrop_ratio_name(settings_.milkdrop_ratio);
        case kSidMdFolder: return md_shuffle_label();
        case kSidMdVar: return settings_.milkdrop_var <= 0 ? std::string("off") : std::to_string(std::clamp(settings_.milkdrop_var, 0, 30)) + " s";
        case kSidMdTransition: return settings_.milkdrop_transition <= 0 ? std::string("cut") : std::to_string(settings_.milkdrop_transition) + " s";
        case kSidMdFx: return video_fx_name(video_fx_canon(settings_.milkdrop_fx));
        case kSidMdDither: return dither_name(settings_.milkdrop_dither);
        case kSidMdColors: return settings_.milkdrop_fixed_colors ? "fixed" : "adaptive";
        default: return std::nullopt;
    }
}

// The choices of settings_options_for(), one function per area: the list of a row of that area (empty: not cycled), nothing for any other row.
// (the views (lyrics / viz defaults, the "." cycle, the main views, bars, waveform, disk, Chladni))
std::optional<std::vector<std::string>> App::settings_options_views(int oid) const {
    switch (oid) {
        case kSidDisk:
            return std::vector<std::string>{"Show Disk / Cover", "Remove Field"}; // (true / false)
        // (video and milkdrop are offered while the Video mode / MilkDrop are on; a pick that is set stays in the list)
        case kSidLyricViz: { // the view the field starts with, not a bool
            std::vector<std::string> o = {"sphere", "osci", "spectro", viz_row_name(sscreen_.view, 3)};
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
        case kSidMvMain:
        case kSidMvSecond:
        case kSidMvThird: { // (video and milkdrop are offered while they can run; a pick that is set stays in the list)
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
        case kSidOrder1:
        case kSidOrder2:
        case kSidOrder3:
        case kSidOrder4:
        case kSidOrder5:
        case kSidOrder6:
        case kSidOrder7:
            if (sscreen_.view.book)
                return std::vector<std::string>{"sphere",   "osci",   "spectro", viz_row_name(sscreen_.view, 3),
                                                "milkdrop", "chladni"}; // (no video view in the audio book)
            return std::vector<std::string>{"sphere", "osci", "spectro", viz_row_name(sscreen_.view, 3), "video", "milkdrop", "chladni"};
        case kSidChFx: {
            std::vector<std::string> o;
            for (int i = 0; i < kVideoFxShown; ++i) o.push_back(video_fx_name(kVideoFxOrder[i]));
            return o;
        }
        case kSidChStyle:
        case kSidChShape:
        case kSidChGrains:
        case kSidChVoices:
        case kSidChMorph:
        case kSidChAgit:
        case kSidChLineW:
        case kSidChGlow:
        case kSidChPersist:
        case kSidChMinF:
        case kSidChMaxF:
        case kSidChComplex:
        case kSidChLayout:
        case kSidChPalette:
        case kSidChFps:
        case kSidChThresh:
        case kSidChUseFx:
        case kSidChDither:
        case kSidChWinRes: return chladni_row_options(kChStyle + oid - kSidChStyle);
        case kSidVolIndicator:
            return std::vector<std::string>{kVolIndicatorNames[0], kVolIndicatorNames[1], kVolIndicatorNames[2], kVolIndicatorNames[3], kVolIndicatorNames[4]};
        case kSidBarBehavior: return std::vector<std::string>{"lively", "default", "smooth", "slow"};
        case kSidVisFluidity:
        case kSidVisDegr:
        case kSidVisVisc: return std::vector<std::string>{"1", "2", "3", "4", "5", "6", "7", "8", "9", "10"};
        case kSidWaveStyle: return std::vector<std::string>{"raw", "smooth"};
        case kSidHifiGain: {
            std::vector<std::string> g;
            for (int i = -20; i <= 20; i += 2) g.push_back(std::to_string(i));
            return g;
        }
        case kSidHifiRange: {
            std::vector<std::string> g;
            for (int i = 40; i <= 100; i += 4) g.push_back(std::to_string(i));
            return g;
        }
        case kSidDiskSpeed: return std::vector<std::string>{"0.01", "0.05", "0.10", "0.17", "0.25", "0.50", "0.75", "1.00"};
        default: return std::nullopt;
    }
}

// (the video rows)
std::optional<std::vector<std::string>> App::settings_options_video(int oid) const {
    switch (oid) {
        case kSidVideoFx: {
            std::vector<std::string> o;
            for (int i = 0; i < kVideoFxShown; ++i) o.push_back(video_fx_name(kVideoFxOrder[i]));
            return o;
        }
        case kSidVideoChroma:
        case kSidCoverChroma: return std::vector<std::string>{"off", "subtle", "medium", "strong"};
        case kSidVideoDither: {
            std::vector<std::string> o;
            for (int i = 0; i < kDitherPatterns; ++i) o.push_back(dither_name(i));
            return o;
        }
        case kSidVideoBase: {
            std::vector<std::string> o;
            for (int i = 0; i < kBaseLayers; ++i) o.push_back(base_name(i));
            return o;
        }
        case kSidVideoFxContrast: {
            std::vector<std::string> o;
            for (int i = 0; i < kFxContrasts; ++i) o.push_back(fxc_name(i));
            return o;
        }
        case kSidVideoRound: return std::vector<std::string>{"off", "on"};
        case kSidVideoRes:
            return std::vector<std::string>{video_res_label(0, gfxs_.proto == GfxProto::Sixel), video_res_label(1, gfxs_.proto == GfxProto::Sixel),
                                            video_res_label(2, gfxs_.proto == GfxProto::Sixel)};
        case kSidVideoMp3: return std::vector<std::string>{"false", "true"};
        case kSidVideoFps: return std::vector<std::string>{"25", "60"};
        case kSidVideoHw: return std::vector<std::string>{"false", "true"};
        case kSidWindowBar: return std::vector<std::string>{"always", "auto", "never"};
        case kSidProcThreads: {
            std::vector<std::string> o = {"auto"};
            for (int i = 1; i <= 16; ++i) o.push_back(std::to_string(i));
            return o;
        }
        case kSidVideoBuffer: {
            std::vector<std::string> o;
            for (int c : kVideoBufferChoices) o.push_back(std::to_string(c) + " MB");
            return o;
        }
        default: return std::nullopt;
    }
}

// (the MilkDrop rows)
std::optional<std::vector<std::string>> App::settings_options_milkdrop(int oid) const {
    switch (oid) {
        case kSidMdFps: return std::vector<std::string>{"15", "20", "25", "30", "45", "60"};
        case kSidMdRes: return std::vector<std::string>{"320", "480", "640", "960", "1280"};
        case kSidMdDuration: return std::vector<std::string>{"off", "10 s", "15 s", "20 s", "25 s", "30 s", "45 s", "60 s", "90 s", "120 s", "180 s", "300 s"};
        case kSidMdCutSens: {
            std::vector<std::string> o;
            for (int i = 5; i <= 60; ++i) {
                char b[8];
                std::snprintf(b, sizeof b, "%.1f", i / 10.0);
                o.push_back(b);
            }
            return o;
        }
        case kSidMdHcd: return std::vector<std::string>{"3 s", "5 s", "10 s", "15 s", "20 s", "30 s", "45 s", "60 s", "90 s", "120 s"};
        case kSidMdMesh: return std::vector<std::string>{mesh_name(0), mesh_name(1), mesh_name(2), mesh_name(3)};
        case kSidMdRatio: {
            std::vector<std::string> o;
            for (int i = 0; i < kMilkRatioCount; ++i) o.push_back(milkdrop_ratio_name(i));
            return o;
        }
        case kSidMdFolder: return md_folder_choices();
        case kSidMdVar: return std::vector<std::string>{"off", "2 s", "5 s", "10 s", "15 s", "20 s", "30 s"};
        case kSidMdGpu: {
            std::vector<std::string> o{"automatic"};
            for (const MilkdropGpu& g : Milkdrop::gpus()) o.push_back(g.label);
            return o;
        }
        case kSidMdPreset:
        case kSidMdBrowse:
        case kSidMdRandom: return std::vector<std::string>{}; // not a switch: ENTER opens the preset overlay
        case kSidMdTransition: {
            std::vector<std::string> o;
            for (int i = 0; i <= 10; ++i) o.push_back(i == 0 ? std::string("cut") : std::to_string(i) + " s");
            return o;
        }
        case kSidMdFx: {
            std::vector<std::string> o;
            for (int i = 0; i < kVideoFxShown; ++i) o.push_back(video_fx_name(kVideoFxOrder[i]));
            return o;
        }
        case kSidMdDither: {
            std::vector<std::string> o;
            for (int i = 0; i < kDitherPatterns; ++i) o.push_back(dither_name(i));
            return o;
        }
        case kSidMdColors: return std::vector<std::string>{"adaptive", "fixed"};
        default: return std::nullopt;
    }
}

std::string App::settings_get_value(int row, int col) const {
    // Matches getVal(k): config value if set, else the hardcoded default
    // for the 7 keys that have one, else "___" (unset). Colors format
    // their own "___"-equivalent as "none" at render time instead.
    if (sscreen_.tab == 0) {
        if (row == 2) return col == 0 ? (settings_.border_smooth ? "smooth" : "rough") : "";
        std::string* p = const_cast<App*>(this)->color_field_ptr(row, col);
        return p ? *p : "";
    }
    if (sscreen_.tab == 1 || sscreen_.tab == 2) {
        // The toggle rows read straight off their bool; the pick rows return the name of their choice.
        bool v = false;
        const int vid = settings_item_id(sscreen_.view, sscreen_.tab, row);
        if (vid >= kSidChStyle && vid <= kSidChWinRes) return chladni_row_value(settings_.chladni, kChStyle + vid - kSidChStyle);
        if (std::string tv; settings_row_value(vid, tv)) return tv; // the switches, picks and percentages of the table (app_settings_rows.cpp)
        if (auto t = settings_value_views(vid, row)) return *t;
        if (auto t = settings_value_video(vid)) return *t;
        if (auto t = settings_value_milkdrop(vid)) return *t;
        switch (vid) {
            case kSidReduceDelay: return std::to_string(settings_.effective_reduce_delay()) + " s";
            case kSidUseVideo: v = settings_.video_mode; break;
            case kSidMdAuto: v = settings_.milkdrop_auto; break;
            case kSidFullScreen: v = settings_.full_screen; break;
            case kSidUseTermSettings: v = settings_.use_terminal_settings; break;
            case kSidTermSize: return col == 1 ? std::to_string(settings_.terminal_rows) : std::to_string(settings_.terminal_cols); // "cols x rows": two fields
            case kSidLibReport:
            case kSidLibDups: return "[ENTER] open"; // the MESSY LIBRARY? overlays
            case kSidCliScripts: return "[ENTER] open"; // the script overlay (the command line's library and editor)
            case kSidRemoteApp: return settings_.remote_app ? "on   [ENTER] settings" : "off  [ENTER] settings"; // opens the REMOTE APP overlay
            case kSidScrobbleLastfm: return scrobble_ui::row_value(scrobble::scrobbler().view(), 0); // opens the SCROBBLING overlay
            case kSidScrobbleLb: return scrobble_ui::row_value(scrobble::scrobbler().view(), 1);
            case kSidCheckUpdate: return update_check::check_busy() ? std::string("checking ...") : std::string("[ENTER] to check");
            case kSidYtReset: return "[ENTER] reset";
            case kSidYtUpdate: return ytdlp_update::busy() ? std::string("updating ...") : std::string("[ENTER] update");
            case kSidBookSpeed: return speed_label(settings_.book_speed);
            case kSidAudioDevice: return audio_device_label() + "  [ENTER] choose";
            case kSidVideoAuto: v = settings_.video_auto; break;
            case kSidFadeLen: return fade_len_label(settings_.fade_len_ms);
            case kSidFadeCurve: return fade_curve_name(settings_.fade_curve);
            case kSidFadeThr: return std::to_string(settings_.fade_trim_db) + " dB";
            case kSidTermDefaultFont: v = settings_.terminal_default_font; break;
            case kSidUseModePlayer: v = settings_.use_mode[0]; break;
            case kSidUseModeRadio: v = settings_.use_mode[1]; break;
            case kSidUseModeBook: v = settings_.use_mode[2]; break;
            case kSidModeOrder1:
            case kSidModeOrder2:
            case kSidModeOrder3: // which mode comes at that place of the SHIFT and + cycle
                return mode_row_name(settings_.mode_order[settings_item_id(sscreen_.view, sscreen_.tab, row) - kSidModeOrder1]);
            case kSidPlayback: {
                return play_mode_name(settings_.play_mode);
            }
            case kSidStartMode: return start_mode_row_name(std::max(0, mode_index(settings_.start_mode)));
            case kSidTrackBuffer: return std::to_string(settings_.track_buffer_mb);
            default: return "";
        }
        return v ? "true" : "false";
    }
    if (sscreen_.tab == 4 && row == 0) return "[ENTER] reset";
    if (sscreen_.tab == 4 && row >= kRefStart && row < kRefEnd) {
        auto it = settings_.hotkeys.find(kRefRows[row - kRefStart].action);
        return it != settings_.hotkeys.end() ? it->second : "";
    }
    if (sscreen_.tab == 3) {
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
            if (r.milkdrop_main) { // the regular folder: what is set, else the folder in effect (the usual places)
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
                return settings_.download_folder.empty() ? path_utf8(cache_.cache_dir()) : settings_.download_folder;
            }
            const std::vector<std::string>& paths = r.playlist_path ? settings_.playlists_paths : settings_.local_music_paths;
            if (r.path_index >= 0 && r.path_index < static_cast<int>(paths.size())) return paths[r.path_index];
            if (r.playlist_path) return path_utf8(playlists_dir()); // nothing configured: show the folder in effect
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
        const int oid = settings_item_id(sscreen_.view, tab, row);
        if (std::vector<std::string> to; settings_row_options(oid, to)) return to; // the rows of the table (app_settings_rows.cpp)
        if (auto o = settings_options_views(oid)) return *o;
        if (auto o = settings_options_video(oid)) return *o;
        if (auto o = settings_options_milkdrop(oid)) return *o;
        switch (oid) {
            case -1: return {};
            case kSidFadeLen: {
                std::vector<std::string> o;
                for (int ms : kFadeLenChoices) o.push_back(fade_len_label(ms));
                return o;
            }
            case kSidFadeCurve: return {"linear", "exponential", "logarithmic", "logistic (S-curve)"};
            case kSidFadeThr: return {"-40 dB", "-50 dB", "-60 dB", "-70 dB", "-80 dB"};
            case kSidReduceDelay: return {"1 s", "2 s", "3 s", "5 s", "10 s", "20 s", "30 s", "60 s", "120 s", "300 s", "600 s"};
            case kSidModeOrder1:
            case kSidModeOrder2:
            case kSidModeOrder3: return {mode_row_name(0), mode_row_name(1), mode_row_name(2)};
            case kSidPlayback: return {"list", "loop", "shuffle", "stop", "queue then stop"};
            case kSidStartMode: { // only modes that are switched on can start
                std::vector<std::string> o;
                for (int i = 0; i < 3; ++i)
                    if (settings_.use_mode[settings_.mode_order[i]]) o.push_back(start_mode_row_name(settings_.mode_order[i]));
                return o;
            }
            case kSidTrackBuffer: return {}; // a number (ENTER types it) and a "Set back to default" button (RIGHT, then ENTER)
            case kSidLibReport:
            case kSidLibDups: return {}; // actions: ENTER opens the overlay
            case kSidCliScripts: return {}; // an action: ENTER opens the script overlay
            case kSidRemoteApp: return {}; // not a switch: ENTER / LEFT / RIGHT open the REMOTE APP overlay
            case kSidScrobbleLastfm:
            case kSidScrobbleLb: return {}; // not a switch: ENTER / LEFT / RIGHT open the SCROBBLING overlay
            case kSidCheckUpdate: return {}; // an action: ENTER asks GitHub (handle_settings_key)
            case kSidYtReset:
            case kSidYtUpdate: return {}; // actions: ENTER
            case kSidAudioDevice: return {}; // not a switch: ENTER opens the CHOOSE AUDIO DEVICE overlay
            case kSidBookSpeed: { // 0.5x .. 3.0x in steps of 0.05
                std::vector<std::string> o;
                for (int h = 50; h <= 300; h += 5) o.push_back(speed_label(h / 100.0));
                return o;
            }
            case kSidTermSize: return {}; // two typed numbers (ENTER types the one that is lit)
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
        if (i < t.size() && std::isdigit(static_cast<unsigned char>(t[i])) && t.find(':') == std::string::npos) ++numeric; // (a ratio such as 1:2 is a word)
    }
    return numeric + 1 < o.size() || o.size() <= 2; // (numbers all but one at most: a number row)
}

// Matches g_config[k] = edit_buffer -- stored close to verbatim, no
// clamping. A bool/enum field that doesn't recognize the typed text
// just leaves the setting unchanged, since there's no way to store
// arbitrary text in a typed field the way the reference's string map can.
// Every change on the GENERAL and ANIMA/VIZ tabs goes through here: the value is stored, then the switches that depend on
// each other are brought in line (enforce_visual_switches()), and the lyrics are fetched when they have just come back.
void App::settings_commit_edit() {
    const bool rows_tab = sscreen_.tab == 1 || sscreen_.tab == 2;
    const int id = rows_tab ? settings_item_id(sscreen_.view, sscreen_.tab, sscreen_.row) : -1;
    const bool lyrics_before = settings_.lyrics_on();
    settings_commit_edit_impl();
    if (!rows_tab) return;
    sscreen_.note = enforce_visual_switches(id);
    if (!lyrics_before && settings_.lyrics_on()) lyrics_view_nudge(); // lyrics switched on: fetch them for the track that plays now
}

void App::settings_commit_edit_impl() {
    const std::string& buf = color_edit_buffer_;
    auto to_lower = [](std::string v) {
        for (char& c : v) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return v;
    };

    if (theme_->ui == 4) {
        if (theme_->io_row == 0) theme_->io_name = themes::sanitize_name(buf);
        else theme_->io_dir = buf;
        return;
    }
    if (theme_->ui == 5) {
        theme_->io_dir = buf;
        theme_->theme_io_rescan();
        theme_->io_sel = 0;
        theme_->io_row = theme_->io_files.empty() ? 0 : 1;
        return;
    }
    if (theme_->ui == 2) { // the CREATE THEME overlay edits its own draft
        if (theme_->row < 0) theme_->name = themes::sanitize_name(buf);
        else if (std::string* c = color_cell(theme_->draft, theme_->row, theme_->col)) *c = buf;
        return;
    }
    if (sscreen_.tab == 0) {
        std::string* p = color_field_ptr(sscreen_.row, sscreen_.col);
        if (p) *p = buf;
    } else if (sscreen_.tab == 1 || sscreen_.tab == 2) {
        const int id = settings_item_id(sscreen_.view, sscreen_.tab, sscreen_.row);
        const std::string v = to_lower(buf);
        if (settings_commit_typed(id, v, buf)) return; // the rows that take a word, a number or a view
        const bool is_true = (v == "true"), is_false = (v == "false");
        if (!is_true && !is_false) return;
        settings_commit_switch(id, v, is_true); // the true / false rows
    } else if (sscreen_.tab == 4 && sscreen_.row >= kRefStart && sscreen_.row < kRefEnd) {
        settings_.hotkeys[kRefRows[sscreen_.row - kRefStart].action] = buf;
    } else if (sscreen_.tab == 3) {
        settings_commit_path(buf);
    }
}

// GENERAL / ANIMA/VIZ: a row that takes a word, a number or a view (the Chladni rows, the table of app_settings_rows.cpp, the rest by
// hand). True when the row was one of them (handled, or a value it does not take); false: a true / false row (settings_commit_switch()).
bool App::settings_commit_typed(int id, const std::string& v, const std::string& buf) {
    if (id >= kSidChStyle && id <= kSidChWinRes) { // the Chladni rows: the same code as the overlay's rows
        const int crow = kChStyle + id - kSidChStyle;
        if (crow == kChFx) settings_.chladni.fx = video_fx_from(v);
        else chladni_row_set(settings_.chladni, crow, v);
        chladni_pic_key_.clear();
        return true;
    }
    if (settings_row_commit(id, v)) return true; // the switches, picks and percentages of the table (app_settings_rows.cpp)
    // (each part: true when the row is one of its rows)
    return settings_commit_visual_words(id, v, buf) || settings_commit_video_words(id, v, buf) || settings_commit_views(id, v, buf) ||
        settings_commit_words(id, v, buf);
}

// The MilkDrop rows and the video effect: a word or a number typed or cycled.
bool App::settings_commit_visual_words(int id, const std::string& v, const std::string& buf) {
    (void)buf;
    (void)v;
    if (id == kSidVideoFx) {
        settings_.video_fx = video_fx_from(v);
        video_pic_key_.clear();
        return true;
    }
    if (id == kSidVideoRound) {
        settings_.video_round = v == "on";
        video_pic_key_.clear();
        return true;
    }
    if (id == kSidMdFps) {
        settings_.milkdrop_fps = std::clamp(mousiki::atoi_safe(v.c_str()), 10, 60);
        return true;
    }
    if (id == kSidMdGpu) {
        settings_.milkdrop_gpu.clear();
        for (const MilkdropGpu& g : Milkdrop::gpus())
            if (g.label == v) settings_.milkdrop_gpu = g.id;
        status_line_ = settings_.milkdrop_gpu.empty() ? "MilkDrop GPU: automatic -- what the system gives (on a laptop usually the integrated one)"
                                                      : "MilkDrop GPU: " + v + " -- the visuals restart on it";
        return true;
    }
    if (id == kSidMdHcd) {
        settings_.milkdrop_hcd = std::clamp(mousiki::atoi_safe(v.c_str()), 3, 120);
        return true;
    }
    if (id == kSidMdRatio) {
        settings_.milkdrop_ratio = milkdrop_ratio_from(v);
        return true;
    }
    if (id == kSidMdMesh) {
        for (int i = 0; i < 4; ++i)
            if (v == mesh_name(i)) settings_.milkdrop_mesh = i;
        return true;
    }
    if (id == kSidMdFolder) {
        settings_.milkdrop_shuffle_folder = v == "Favourites" ? std::string() : v;
        return true;
    }
    if (id == kSidMdVar) {
        settings_.milkdrop_var = v == "off" ? 0 : std::clamp(mousiki::atoi_safe(v.c_str()), 0, 30);
        return true;
    }
    if (id == kSidMdRes) {
        settings_.milkdrop_res = std::clamp(mousiki::atoi_safe(v.c_str()), 160, 1920);
        milkdrop_pic_key_.clear();
        return true;
    }
    if (id == kSidMdDuration) {
        settings_.milkdrop_preset_secs = v == "off" ? 0 : std::clamp(mousiki::atoi_safe(v.c_str()), 0, 600);
        return true;
    }
    if (id == kSidMdCutSens) {
        settings_.milkdrop_cut_sens = std::clamp(static_cast<int>(std::lround(std::atof(v.c_str()) * 10.0)), 5, 60);
        return true;
    }
    if (id == kSidMdTransition) {
        settings_.milkdrop_transition = v == "cut" ? 0 : std::clamp(mousiki::atoi_safe(v.c_str()), 0, 10);
        return true;
    }
    if (id == kSidMdFx) {
        settings_.milkdrop_fx = video_fx_from(v);
        milkdrop_pic_key_.clear();
        return true;
    }
    if (id == kSidReduceDelay) {
        settings_.reduce_motion_delay = std::clamp(mousiki::atoi_safe(v.c_str()), Settings::kReduceDelayMin, Settings::kReduceDelayMax);
        return true;
    }
    if (id == kSidMdDither) {
        settings_.milkdrop_dither = dither_from(v);
        milkdrop_pic_key_.clear();
        return true;
    }
    if (id == kSidMdColors) {
        settings_.milkdrop_fixed_colors = v == "fixed";
        milkdrop_pic_key_.clear();
        return true;
    }
    return false;
}

// The video, cover and fade rows that take a word or a number.
bool App::settings_commit_video_words(int id, const std::string& v, const std::string& buf) {
    (void)buf;
    (void)v;
    if (id == kSidVideoChroma) {
        settings_.video_chroma = chroma_from(v);
        video_pic_key_.clear();
        return true;
    }
    if (id == kSidVideoDither) {
        settings_.video_dither = dither_from(v);
        video_pic_key_.clear();
        return true;
    }
    if (id == kSidVideoBase) {
        settings_.video_base = base_from(v);
        video_pic_key_.clear();
        return true;
    }
    if (id == kSidVideoFxContrast) {
        settings_.video_fxc = fxc_from(v);
        video_pic_key_.clear();
        return true;
    }
    if (id == kSidCoverChroma) {
        settings_.cover_chroma = chroma_from(v);
        cover_pic_key_.clear();
        return true;
    }
    if (id == kSidVideoRes) {
        settings_.video_res = video_res_from(v);
        video_pic_key_.clear();
        return true;
    }
    if (id == kSidVideoMp3) {
        settings_.video_mp3 = v == "true";
        return true;
    }
    if (id == kSidVideoFps) {
        settings_.video_fps = v == "60" ? 60 : 25;
        return true;
    }
    if (id == kSidVideoHw) {
        settings_.video_hw = v == "true";
        return true;
    }
    if (id == kSidWindowBar) {
        settings_.window_bar = (v == "auto" || v == "never") ? v : "always";
        return true;
    }
    if (id == kSidProcThreads) {
        settings_.proc_threads = v == "auto" ? 0 : std::clamp(std::atoi(v.c_str()), 1, 16);
        return true;
    }
    if (id == kSidFadeLen) {
        settings_.fade_len_ms = std::clamp(static_cast<int>(std::lround(std::atof(v.c_str()) * 1000.0)), 500, 20000);
        apply_fade_options();
        return true;
    }
    if (id == kSidFadeCurve) {
        settings_.fade_curve = v == "exponential" ? 1 : v == "logarithmic" ? 2 : v.rfind("logistic", 0) == 0 ? 3 : 0;
        apply_fade_options();
        return true;
    }
    if (id == kSidFadeThr) {
        settings_.fade_trim_db = std::clamp(mousiki::atoi_safe(v.c_str()), -90, -20);
        apply_fade_options();
        return true;
    }
    if (id == kSidVideoBuffer) {
        const int mb = mousiki::atoi_safe(v.c_str());
        int best = kVideoBufferChoices[0];
        for (int c : kVideoBufferChoices)
            if (mb >= c) best = c;
        settings_.video_buffer = best;
        return true;
    }
    return false;
}

// The views: Multi-Viz panes, When No Video / No Lyrics Show, Lyrics/Viz Default, the viz and mode orders.
bool App::settings_commit_views(int id, const std::string& v, const std::string& buf) {
    (void)buf;
    (void)v;
    if (id == kSidMvMain || id == kSidMvSecond || id == kSidMvThird) {
        int pick = 0;
        for (int k = 0; k <= 6; ++k)
            if (v == mv_pick_name(k, id == kSidMvMain)) pick = k;
        (id == kSidMvMain ? settings_.mv_main : id == kSidMvSecond ? settings_.mv_2 : settings_.mv_3) = pick;
        if (pick == 6) settings_.use_chladni = true;
        if (pick == 5) settings_.use_milkdrop = true; // (picking a visual that is switched off turns it on, as the other picks do)
        if (pick >= 1 && pick <= 3) {
            if (pick == 1) settings_.use_sphere = true;
            else if (pick == 2) settings_.use_osci = true;
            else settings_.use_spectro = true;
        }
        force_redraw_ = true;
        return true;
    }
    if (id == kSidNoVideoViz) {
        if (v == "lyrics") settings_.novideo_viz = 4;
        else if (v == "sphere") settings_.novideo_viz = 0;
        else if (v == "osci" || v == "oscilloscope") settings_.novideo_viz = 1;
        else if (v == "spectro" || v == "spectrogram") settings_.novideo_viz = 2;
        else if (v == "none" || v == "nothing") settings_.novideo_viz = 3;
        else if (v == "milkdrop") settings_.novideo_viz = 5;
        else if (v == "chladni") settings_.novideo_viz = 6;
        return true;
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
        else if (v == "video" && id == kSidLyricViz) pick = 5; // the lyrics view with the video picture (needs the Video mode)
        else if (v == "last used" && id == kSidLyricViz) pick = 4; // starts with the view it was left on
        if (id == kSidLyricViz && settings_.viz_default <= 3) { // the default is also the view shown now ("last used" changes nothing)
            settings_.element_lyrics = settings_.viz_default == 3;
            if (settings_.viz_default < 3) settings_.lyric_viz = settings_.viz_default;
            settings_.video_view = false;
        } else if (id == kSidLyricViz && settings_.viz_default == 5) {
            settings_.element_lyrics = true;
            settings_.video_view = settings_.video_mode;
        } else if (id == kSidLyricViz && settings_.viz_default == 6) { // the field shows the MilkDrop visuals now
            settings_.element_lyrics = false;
            settings_.video_view = false;
            settings_.milkdrop_view = settings_.use_milkdrop;
        } else if (id == kSidLyricViz && settings_.viz_default == 7) { // the field shows the Chladni figures now
            settings_.element_lyrics = false;
            settings_.video_view = false;
            settings_.milkdrop_view = false;
            settings_.use_chladni = true;
            settings_.lyric_viz = 6;
        }
        return true; // anything unrecognized leaves the pick as it was
    }
    // "Viz Order 1..4": naming a view puts it at this place; the view that was there takes the place it left
    // (so the order stays a permutation of the four).
    if (viz_order_row(id) >= 0) {
        int want = -1;
        for (int i = 0; i < 7; ++i)
            if (v == kVizNames[i]) want = i;
        if (v == "notes") want = 3;
        if (v == "oscilloscope") want = 1;
        if (v == "spectrogram") want = 2;
        if (want < 0 || (want == 4 && sscreen_.view.book)) return true;
        const int place = viz_order_slot(sscreen_.view, settings_.viz_order, viz_order_row(id));
        sscreen_.order_swap_from = -1;
        for (int i = 0; i < 7; ++i)
            if (settings_.viz_order[i] == want) {
                if (i != place) sscreen_.order_swap_from = i;
                std::swap(settings_.viz_order[i], settings_.viz_order[place]);
                break;
            }
        return true;
    }
    // "Mode Order 1..3": naming a mode puts it at this place; the mode that was there takes the place it left.
    if (id >= kSidModeOrder1 && id <= kSidModeOrder3) {
        const int want = mode_index(v);
        if (want < 0) return true;
        const int place = id - kSidModeOrder1;
        for (int i = 0; i < 3; ++i)
            if (settings_.mode_order[i] == want) {
                std::swap(settings_.mode_order[i], settings_.mode_order[place]);
                break;
            }
        return true;
    }
    return false;
}

// The rows that are neither switches nor views: playback, terminal size, start mode, speed, the bars, the track buffer ...
bool App::settings_commit_words(int id, const std::string& v, const std::string& buf) {
    (void)buf;
    (void)v;
    switch (id) { // the rows that are neither bools nor views
        case kSidPlayback:
            settings_.play_mode = play_mode_from_name(v);
            queue_reset_lap();
            return true;
        case kSidTermSize: { // typed "columns" / "rows" (the field that is lit); 0 = leave the terminal as it is
            const bool is_cols = sscreen_.col == 0;
            const TerminalLimits L = terminal_size_limits();
            try {
                std::string d = buf;
                d.erase(std::remove_if(d.begin(), d.end(), [](unsigned char ch) { return std::isspace(ch) != 0; }), d.end());
                const int typed = d.empty() ? 0 : std::stoi(d);
                const int lo = is_cols ? L.min_cols : L.min_rows, hi = is_cols ? L.max_cols : L.max_rows;
                const int use = typed <= 0 ? 0 : std::clamp(typed, lo, hi);
                (is_cols ? settings_.terminal_cols : settings_.terminal_rows) = use;
                status_line_ =
                    std::string("terminal ") + (is_cols ? "columns" : "rows") + ": " + (use == 0 ? "0 -- the terminal is left as it is" : std::to_string(use));
                if (use != 0 && use != typed)
                    status_line_ += " (allowed: " + std::to_string(lo) + " - " + std::to_string(hi) + (L.screen_known ? ", what fits on the screen)" : ")");
                if (settings_.terminal_cols > 0 && settings_.terminal_rows > 0 && !settings_.full_screen && !settings_.use_terminal_settings) {
                    terminal_apply_size(settings_.terminal_cols, settings_.terminal_rows, false);
                    status_line_ += " -- asked the terminal for " + std::to_string(settings_.terminal_cols) + " x " + std::to_string(settings_.terminal_rows) +
                        " (it may refuse)";
                }
            } catch (...) { status_line_ = "terminal size: type a number (0 = leave the terminal as it is)"; }
            return true;
        }
        case kSidStartMode: {
            const int m = mode_index(v);
            if (m >= 0 && settings_.use_mode[m]) settings_.start_mode = kModeNames[m];
            return true;
        }
        case kSidBookSpeed: { // "1.25x" or a typed "1.25"
            std::string d = v;
            if (!d.empty() && d.back() == 'x') d.pop_back();
            try {
                book_speed_set(std::stod(d), false);
            } catch (...) { status_line_ = "playback speed: type a number between 0.5 and 3.0"; }
            return true;
        }
        case kSidVolIndicator: settings_.volume_indicator = std::max(0, volume_style_from_name(v)); return true;
        case kSidVisFluidity:
            if (const auto n_ = mousiki::parse_int(buf)) { settings_.bar_fluidity() = std::clamp(*n_, 1, 10); }
            return true;
        case kSidBarBehavior:
            for (int i = 0; i < 4; ++i)
                if (v == kBarsPresets[i].name) {
                    settings_.bar_fluidity() = kBarsPresets[i].fluidity;
                    settings_.bar_degradation() = kBarsPresets[i].degradation;
                    settings_.bar_viscosity() = kBarsPresets[i].viscosity;
                }
            return true;
        case kSidWaveStyle: settings_.waveform_smooth = (v == "smooth"); return true;
        case kSidHifiGain:
            if (const auto n_ = mousiki::parse_int(v)) { settings_.hifi_gain = std::clamp(*n_, -20, 20); }
            return true;
        case kSidHifiRange:
            if (const auto n_ = mousiki::parse_int(v)) { settings_.hifi_range = std::clamp(*n_, 40, 100); }
            return true;
        case kSidDiskSpeed:
            if (const auto n_ = mousiki::parse_double(buf)) { settings_.disk_rotation_speed = *n_; }
            return true;
        case kSidTrackBuffer: { // typed MB; the next track that is loaded uses it
            try {
                const int mb = std::stoi(buf);
                settings_.track_buffer_mb = std::clamp(mb, Settings::kTrackBufferMinMB, Settings::track_buffer_cap_mb()); // (at most a quarter of the RAM)
                status_line_ = "track buffer: " + std::to_string(settings_.track_buffer_mb) + " MB" +
                    (mb != settings_.track_buffer_mb ? " (allowed here: " + std::to_string(Settings::kTrackBufferMinMB) + " - " +
                             std::to_string(Settings::track_buffer_cap_mb()) + ", a quarter of the RAM)"
                                                     : "") +
                    " -- applies to the next track that is loaded";
            } catch (...) { status_line_ = "track buffer: type a number of MB"; }
            return true;
        }
        case kSidVisDegr:
            if (const auto n_ = mousiki::parse_int(buf)) { settings_.bar_degradation() = std::clamp(*n_, 1, 10); }
            return true;
        case kSidVisVisc:
            if (const auto n_ = mousiki::parse_int(buf)) { settings_.bar_viscosity() = std::clamp(*n_, 0, 10); }
            return true;
        case kSidDisk:
            if (v == "show disk / cover" || v == "true") settings_.element_disk = true;
            else if (v == "remove field" || v == "false") settings_.element_disk = false;
            return true;
        default: break;
    }
    return false;
}

// GENERAL / ANIMA/VIZ: a true / false row (`is_true`: the value typed or cycled).
void App::settings_commit_switch(int id, const std::string& v, bool is_true) {
    (void)v;
    switch (id) {
        case kSidDisk: settings_.element_disk = is_true; break;
        case kSidMdAuto: milkdrop_auto_set(is_true); break;
        case kSidVideoAuto:
            settings_.video_auto = is_true;
            if (is_true && settings_.milkdrop_auto) {
                settings_.milkdrop_auto = false;
                settings_.milkdrop_auto_video_was = false;
            } // (the two take turns)
            if (is_true) video_auto_apply();
            break;
        case kSidTermDefaultFont: // applied and saved at once (one value for all modes), like the audio device
            settings_.terminal_default_font = is_true;
            set_config_value("TerminalDefaultFont", is_true ? "true" : "false");
            settings_snapshot_.terminal_default_font = is_true;
            settings_snapshot_text_ = settings_to_text(settings_snapshot_);
            terminal_font::apply(is_true ? std::string(terminal_font::kTerminalDefault) : settings_.terminal_font);
            break;
        case kSidFullScreen:
            settings_.full_screen = is_true;
            if (!settings_.use_terminal_settings) terminal_apply_size(settings_.terminal_cols, settings_.terminal_rows, is_true);
            force_redraw_ = true;
            break;
        case kSidUseTermSettings: // true: the terminal is left alone (full screen is given back); false: Terminal Size / Full Screen apply again
            settings_.use_terminal_settings = is_true;
            if (is_true) terminal_apply_size(0, 0, false);
            else terminal_apply_size(settings_.terminal_cols, settings_.terminal_rows, settings_.full_screen);
            force_redraw_ = true;
            break;
        case kSidRemoteApp:
            settings_.remote_app = is_true;
            if (is_true && settings_.remote_pin.empty()) settings_.remote_pin = remote::net::make_pin();
            remote_app_apply(); // starts / stops the web server right away
            break;
        case kSidUseVideo:
            if (settings_.video_mode != is_true) video_toggle();
            break; // the same as the hotkey (lists the videos, rescans)
        case kSidUseModePlayer:
        case kSidUseModeRadio:
        case kSidUseModeBook: {
            const int m = id - kSidUseModePlayer;
            if (!is_true && !settings_.use_mode[(m + 1) % 3] && !settings_.use_mode[(m + 2) % 3]) { // the last one stays on
                status_line_ = "one mode always stays on";
                return;
            }
            settings_.use_mode[m] = is_true;
            settings_.mode_normalize(); // a start mode that went off moves to the first one that is on
            break;
        }
        default: break;
    }
}

// PATHS: a path row (a music folder, the playlist / download / history / book / conversion / export / import folder, a MilkDrop
// preset folder) takes the typed folder.
void App::settings_commit_path(const std::string& buf) {
    PathRow r = path_row(sscreen_.row);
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
                if (p.empty()) {
                    e.erase(e.begin() + r.path_index);
                    status_line_ = "preset path removed";
                } else {
                    e[static_cast<size_t>(r.path_index)] = p;
                    status_line_ = "preset path: " + p;
                }
            }
            milkdrop_apply_settings();
            (void)md;
            milkdrop_pic_key_.clear();
            sscreen_.row = std::min(sscreen_.row, settings_max_row());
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
                status_line_ =
                    "CONFLICT: that folder is also a LOCAL MUSIC PATH. Pick a sub folder of it (the music player then leaves it out) or another folder";
                return;
            }
            settings_.audiobook_path = p;
            status_line_ = p.empty() ? "audio book folder removed" : "audio book folder: " + p;
            rescan_library(); // the music player's library leaves the book folder out, the book player lists it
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
            if (history_.file_exists()) history_.load();
            else history_.save();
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
            { // the shared yt-dlp archive (history/downloaded_history.txt) is COPIED along, never moved; one that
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
                if (std::find(settings_.local_music_paths.begin(), settings_.local_music_paths.end(), p) == settings_.local_music_paths.end())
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
        std::vector<std::string>& paths = r.playlist_path ? settings_.playlists_paths : settings_.local_music_paths;
        // A changed PLAYLIST path takes its playlists along: the .txt files of the folder it replaces are COPIED to the
        // new one (only ones missing there, nothing is overwritten or deleted). Music and download folders are never copied.
        fs::path copy_from;
        if (r.playlist_path && !p.empty()) {
            if (r.path_index < static_cast<int>(paths.size()) && !paths[r.path_index].empty()) copy_from = path_from_utf8(paths[r.path_index]);
            else if (paths.empty() || r.path_index == 0) copy_from = playlists_dir(); // the default folder it replaces
        }
        if (static_cast<int>(paths.size()) <= r.path_index) paths.resize(r.path_index + 1);
        if (p.empty()) {
            paths.erase(paths.begin() + r.path_index);
            status_line_ = r.playlist_path ? "playlist path removed" : "local path removed";
        } else {
            paths[r.path_index] = p;
            status_line_ = std::string(r.playlist_path ? "playlist path: " : "local path: ") + p;
            if (!copy_from.empty()) {
                const int copied = PlaylistManager::copy_missing(copy_from, path_from_utf8(p));
                if (copied > 0) status_line_ += "  (" + std::to_string(copied) + " playlist" + (copied == 1 ? "" : "s") + " copied from the old folder)";
            }
        }
        if (!r.playlist_path) rescan_library(); // the whole point: paths apply without a restart
        sscreen_.row = std::min(sscreen_.row, settings_max_row()); // the list may have shrunk by one
        return;
    }
}

// Matches cycle_option(): find the current value's index in its options
// list and step by `dir`, wrapping. No-op if this row has no options
// list at all.
void App::settings_cycle(int dir) {
    auto opts = settings_options_for(sscreen_.tab, sscreen_.row);
    if (opts.empty()) return;
    const int id = (sscreen_.tab == 1 || sscreen_.tab == 2) ? settings_item_id(sscreen_.view, sscreen_.tab, sscreen_.row) : -1; // the row, as its SetId
    std::string cur = settings_get_value(sscreen_.row, 0);
    int idx = -1;
    for (size_t i = 0; i < opts.size(); ++i)
        if (opts[i] == cur) {
            idx = static_cast<int>(i);
            break;
        }
    idx = (idx == -1) ? 0 : (idx + dir + static_cast<int>(opts.size())) % static_cast<int>(opts.size());
    color_edit_buffer_ = opts[idx];
    edit_caret_ = edit_anchor_ = color_edit_buffer_.size(); // the buffer was replaced, not edited
    settings_commit_edit();
    status_line_ = "TOGGLED -> " + opts[idx];
    if (id == kSidWaveStyle) recompute_waveform_for_current_track();
    const std::string note = sscreen_.note.empty() ? std::string() : "  (" + sscreen_.note + ")";
    settings_row_status(id, note); // the rows of the table (app_settings_rows.cpp) say it themselves
    settings_cycle_status_views(id, note);
    settings_cycle_status_video(id, note);
    settings_cycle_status_other(id);
}

// The status line after a step of settings_cycle() for the rows outside the table, one function per area (each row is in one of them).
// (the views: Lyrics/Viz Defaults, No Lyrics, No Video, Chladni, the main views, the "." cycle)
void App::settings_cycle_status_views(int id, const std::string& note) {
    if (id == kSidLyricViz) {
        status_line_ = settings_.viz_default == 4 ? "starts with: the view it was left on" + note
            : settings_.viz_default == 5          ? std::string("starts with: video") +
                (settings_.video_mode ? std::string()
                                      : std::string(" (switch the Video mode on with ") + hotkey_text("HKeyVideo", "&") + ", until then it shows the lyrics)") +
                note
            : settings_.viz_default == 6 ? "starts with: MilkDrop" + note
            : settings_.viz_default == 7
            ? "starts with: the Chladni figures" + note
            : std::string("starts with: ") + kVizNames[std::clamp(settings_.viz_default, 0, 3)] + " (the \".\" key changes the view while Mousiki runs)" + note;
    }
    if (id == kSidNoLyricsViz) {
        static const char* const names[7] = {"sphere",   "oscilloscope",   "spectrogram", "nothing", "the video (when the track has one)",
                                             "MilkDrop", "Chladni figures"};
        status_line_ = std::string("no lyrics: ") + names[std::clamp(settings_.nolyrics_viz, 0, 6)] + " is shown" + note;
    }
    if (id >= kSidChStyle && id <= kSidChWinRes)
        status_line_ = "chladni " + std::string(chladni_row_label(kChStyle + id - kSidChStyle)) + ": " +
            chladni_row_value(settings_.chladni, kChStyle + id - kSidChStyle) + note;
    if (id == kSidNoVideoViz) {
        static const char* const names[7] = {"the sphere", "the oscilloscope", "the spectrogram", "nothing", "the lyrics", "MilkDrop", "the Chladni figures"};
        status_line_ = std::string("no video: the video view shows ") + names[std::clamp(settings_.novideo_viz, 0, 6)] + note;
    }
    if (id == kSidMvMain || id == kSidMvSecond || id == kSidMvThird) {
        const int pick = id == kSidMvMain ? settings_.mv_main : id == kSidMvSecond ? settings_.mv_2 : settings_.mv_3;
        status_line_ = std::string(id == kSidMvMain         ? "main viz: "
                                       : id == kSidMvSecond ? "2nd viz: "
                                                            : "3rd viz: ") +
            mv_pick_name(pick, id == kSidMvMain) +
            (pick == 0 ? (id == kSidMvMain ? " -- the first pane shows what the Lyrics/Viz settings say" : " -- no pane")
                       : " -- a visual that another pane shows already is not shown twice") +
            (settings_.multiviz ? std::string() : "  (Multi-Viz is off)") + note;
    }
    if (viz_order_row(id) >= 0) {
        std::string o = "\".\" cycle: ";
        bool first = true;
        for (int i = 0; i < 7; ++i) {
            if (sscreen_.view.book && settings_.viz_order[i] == 4) continue; // (the audio book has no video view)
            o += std::string(first ? "" : " > ") + viz_row_name(sscreen_.view, settings_.viz_order[i]);
            first = false;
        }
        // every view is in the cycle once: the one that held the place now holds the place the chosen view left
        int swap_row = sscreen_.order_swap_from; // (the audio book's rows skip the video's place)
        if (sscreen_.view.book && swap_row >= 0) {
            int n = 0;
            for (int i = 0; i < sscreen_.order_swap_from; ++i)
                if (settings_.viz_order[i] != 4) ++n;
            swap_row = n;
        }
        if (sscreen_.order_swap_from >= 0)
            o += "   (Viz Order " + std::to_string(swap_row + 1) + " took " + viz_row_name(sscreen_.view, settings_.viz_order[sscreen_.order_swap_from]) +
                " in return)";
        status_line_ = o;
    }
}

// (the video rows, the cover's chromatic aberration, the extra windows, the threads, MilkDrop's dither)
void App::settings_cycle_status_video(int id, const std::string& note) {
    if (id == kSidVideoRound)
        status_line_ = settings_.video_round ? "video rounded corners: on -- the corners of the picture are cut round like the corners of the UI"
                                             : "video rounded corners: off";
    if (id == kSidVideoChroma)
        status_line_ = std::string("video chromatic aberration: ") + chroma_name(settings_.video_chroma) +
            " -- red and blue are pushed apart, more towards the corners; works with every effect" + note;
    if (id == kSidVideoFxContrast)
        status_line_ = std::string("video effect contrast: ") + fxc_name(settings_.video_fxc) +
            " -- how hard the blacks and whites of Scanlines, CRT, VHS, Glitch, Pixel, Gradient, Film, Silent Film, Interlace, Technicolor and LaserDisc are: "
            "full (no softening: the deepest blacks), reduced (the default), low (the shadows keep their detail); the palette looks (Game Boy, Dither, CGA "
            "...) are never touched" +
            note;
    if (id == kSidVideoBase)
        status_line_ = std::string("video base layer: ") + base_name(settings_.video_base) +
            " -- the structure under CRT, VHS, Glitch and the Phosphor looks: scanlines, aperture grille, shadow mask, slot mask, or clean (none, the "
            "default)" +
            note;
    if (id == kSidVideoDither)
        status_line_ = std::string("video dither pattern: ") + dither_name(settings_.video_dither) +
            " -- the dots of the looks that dither (Game Boy, EGA 16, Dither B/W / Gradient) and of the 256-colour picture (sixel); auto = each look's own" +
            note;
    if (id == kSidCoverChroma)
        status_line_ = std::string("cover chromatic aberration: ") + chroma_name(settings_.cover_chroma) +
            " -- for a cover that shows its own colours (Just Cover, Cover Colors above 0, the ASCII looks)" + note;
    if (id == kSidVideoRes)
        status_line_ = std::string("video resolution: ") + video_res_label(settings_.video_res, gfxs_.proto == GfxProto::Sixel) +
            (settings_.video_res == 0             ? " -- the soft look, light on the terminal"
                 : gfxs_.proto == GfxProto::Kitty ? " -- a sharper picture in true colour; needs more of the terminal and the processor"
                                                  : " -- a wider picture (Sixel has at most 256 colours)") +
            note;
    if (id == kSidVideoHw)
        status_line_ = settings_.video_hw ? "video hardware decoding: true -- the graphics card decodes the video where it can (the next video or seek; if a "
                                            "picture shows garbage, set it to false)"
                                          : "video hardware decoding: false -- the processor decodes the video";
    if (id == kSidWindowBar)
        status_line_ = settings_.window_bar == "auto" ? "extra window bar: auto -- no title bar; it comes when the mouse touches the top edge of a window, the "
                                                        "other edges resize it (the next window you open)"
            : settings_.window_bar == "never"
            ? "extra window bar: never -- no title bar (drag the picture to move the window, its edges to resize it, ESC or Q close it)"
            : "extra window bar: always -- the system's title bar";
    if (id == kSidProcThreads)
        status_line_ = settings_.proc_threads <= 0
            ? "processing threads: auto -- half of the cores, at most 4, share the work on the video"
            : "processing threads: " + std::to_string(settings_.proc_threads) + " share the work on the video (the looks, the Sixel encoding, the decoder)";
    if (id == kSidVideoBuffer)
        status_line_ = "video buffer: " + std::to_string(settings_.video_buffer) + " MB of decoded frames kept ahead (about " +
            std::to_string(video_buffer_seconds(settings_.video_buffer, settings_.video_res, gfxs_.proto == GfxProto::Sixel, settings_.video_fps)) +
            " s of a 16:9 picture at this resolution and frame rate)" + note;
    if (id == kSidVideoFps)
        status_line_ = settings_.video_fps >= 60
            ? "video frame rate: 60 -- the video's own rate, up to 60 pictures a second: smoother motion; up to 2.4 times the decoding, effect and terminal "
              "work" +
                note
            : "video frame rate: 25 -- every video at 25 pictures a second (light on the processor and the terminal)" + note;
    if (id == kSidVideoMp3)
        status_line_ = settings_.video_mp3 ? "yt-dlp mp3 from mp4: true -- SEARCH YT also saves the sound of a video as an mp3 song when no song is the target "
                                             "(CTRL+o in SEARCH YT changes it for one download)"
                                           : "yt-dlp mp3 from mp4: false -- SEARCH YT downloads only the video (CTRL+o in SEARCH YT asks for the mp3 for one "
                                             "download; CTRL+3 in FETCH VIDEOS -> VIDEO FILES makes one from a file)";
    if (id == kSidVideoFx) status_line_ = std::string("video effect: ") + video_fx_name(settings_.video_fx) + note;
    if (id == kSidUseVideo) {
        status_line_ = settings_.video_mode ? "video: on -- video files are listed, the video view is in the \".\" cycle" + note
                                            : "video: off -- no video files in the lists, no video view" + note;
    }
    if (id == kSidVideoAuto)
        status_line_ = settings_.video_auto
            ? "auto video: a track with a video shows it by itself, one without it the Lyrics/Viz Default (Auto MilkDrop goes off)"
            : "auto video: off";
    if (id == kSidMdDither)
        status_line_ = std::string("milkdrop dither pattern: ") + dither_name(settings_.milkdrop_dither) +
            " -- the dots of the effects that dither (Game Boy, EGA 16, Dither B/W / Gradient) and of the 256-colour picture (sixel) of the MilkDrop visuals; "
            "auto = each look's own" +
            note;
}

// (the rest: playback, modes, fades, the terminal, the library, the online services)
void App::settings_cycle_status_other(int id) {
    if (id == kSidFadeLen) status_line_ = "fade length: " + fade_len_label(settings_.fade_len_ms) + " -- a track that is too short gets a shorter fade";
    if (id == kSidFadeCurve) status_line_ = "fade curve: " + fade_curve_name(settings_.fade_curve);
    if (id == kSidFadeThr) status_line_ = "silence below " + std::to_string(settings_.fade_trim_db) + " dB counts as silence";
    if (id == kSidReduceDelay)
        status_line_ = "reduce motion delay: " + std::to_string(settings_.effective_reduce_delay()) +
            " s -- nothing touched for that long, then Reduce Motion When Paused / Unfocused calm the screen";
    if (id == kSidCliScripts)
        status_line_ = "cli scripts: [ENTER] opens the script overlay (library and editor of the command line's scripts; ESC comes back here)";
    if (id == kSidTermDefaultFont)
        status_line_ = settings_.terminal_default_font
            ? "terminal default font: on -- Mousiki leaves the terminal's own font alone"
            : "terminal default font: off -- Mousiki's window uses " + settings_.terminal_font + " (Windows Terminal: the profile \"Mousiki\")";
    if (id == kSidPlayback) {
        static const char* const kInfo[] = {"list (L): plays along the list. With titles in the queue it is LQ: the queue in its order, looping while it is "
                                            "locked; unlocked, it is played once and playback stops (Q)",
                                            "loop (R): repeats the current track; the queue is not touched",
                                            "shuffle (S): a random track of the list, every track once per round. With titles in the queue it is SQ: a random "
                                            "title of the queue, every title once per round",
                                            "stop (O): plays the track, then stops",
                                            "queue then stop (Q): plays the queue once, then stops; it never falls through to the library"};
        status_line_ = std::string("playback: ") + kInfo[std::clamp(settings_.play_mode, 0, 4)];
    }
    if (id == kSidLibReport)
        status_line_ = "library report: [ENTER] checks the library for duplicates (the same bytes, the same download, the same song by artist + title + "
                       "length) and for per-track data (plays, styles) of files that went missing; it can be written to a .txt file. Nothing is changed";
    if (id == kSidLibDups)
        status_line_ = "clean up duplicates: [ENTER] lists the duplicates. Nothing is deleted: you mark files, type MOVE, and they are only set aside in a "
                       "folder (and can be put back); [r] lets a deliberate copy rest";
    if (id == kSidYtReset) status_line_ = "set all back to default: [ENTER] puts the YT-DLP switches back to what Mousiki always did (see the description)";
    if (id == kSidYtUpdate)
        status_line_ = std::string("update yt-dlp: [ENTER] updates it now (") + (settings_.ytdlp_nightly ? "the nightly build" : "the stable release") +
            "); an install that belongs to a package manager is not touched, the answer names its command";
    if (id == kSidCheckUpdate) status_line_ = "check update: [ENTER] asks GitHub for the newest release now (needs Python 3 and a network connection)";
    if (id == kSidBookSpeed)
        status_line_ =
            "playback speed: " + speed_label(settings_.book_speed) + " -- the voice keeps its pitch; CTRL+LEFT / CTRL+RIGHT change it while you listen";
    if (id == kSidAudioDevice) status_line_ = "choose audio device: " + audio_device_label() + " -- [ENTER] lists the devices (also % on the main screen)";
    if (id == kSidUseTermSettings)
        status_line_ = settings_.use_terminal_settings
            ? "use terminal settings: true -- Mousiki leaves the terminal as it is; Terminal Size and Full Screen are ignored (they keep their values)"
            : "use terminal settings: false -- the terminal gets the Terminal Size / Full Screen below";
    if (id == kSidFullScreen)
        status_line_ = settings_.full_screen
            ? "full screen: on -- the terminal is asked for full screen (now and at every start); Terminal Size is ignored meanwhile (the terminal may refuse)"
            : "full screen: off -- the terminal gets the Terminal Size";
    if (id == kSidScrobbleLastfm || id == kSidScrobbleLb)
        status_line_ = std::string(id == kSidScrobbleLastfm ? "Last.fm" : "ListenBrainz") +
            ": [ENTER] connects or disconnects the account (scrobbles what you heard of a track: half of it or 4 minutes). Changes apply at once";
    if (id == kSidRemoteApp) {
        const std::string err = remote::net::last_error();
        status_line_ = !settings_.remote_app ? "remote app: off"
            : !err.empty()
            ? "remote app: " + err
            : "remote app: " + remote::net::url() + "  PIN " + settings_.remote_pin + "  (Mousiki Remote app or the phone's browser, same network; s saves)";
    }
    if (id == kSidStartMode)
        status_line_ = settings_.start_mode == "radio" ? "Mousiki starts in the radio (SHIFT and + / SHIFT and - switch modes)"
            : settings_.start_mode == "audiobook"      ? "Mousiki starts with the audio books (SHIFT and + / SHIFT and - switch modes)"
                                                       : "Mousiki starts with the music player (SHIFT and + / SHIFT and - switch modes)";
    if (id >= kSidUseModePlayer && id <= kSidUseModeBook) {
        const int m = id - kSidUseModePlayer;
        status_line_ = std::string(mode_row_name(m)) + (settings_.use_mode[m] ? ": in the SHIFT and + cycle" : ": left out of the SHIFT and + cycle") +
            " (one mode always stays on)";
    }
    if (id >= kSidModeOrder1 && id <= kSidModeOrder3) {
        std::string o = "SHIFT and + cycle: ";
        for (int i = 0; i < 3; ++i) o += std::string(i ? " > " : "") + mode_row_name(settings_.mode_order[i]);
        status_line_ = o + "  (SHIFT and - goes back)";
    }
}


// ---- REFERENCE tab: reset to default + undo (the radio settings work the same way) ----
void App::ref_undo_push(int row) { sscreen_.push_key_undo(settings_.hotkeys, row); }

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
        sscreen_.key_undo.pop_back();
        status_line_ = row == 0 ? "all keys already have their default" : "this key already has its default";
        return;
    }
    status_line_ = row == 0 ? "ALL KEYS RESET TO DEFAULT (Ctrl+Shift+U undoes it)" : std::string("default key restored for ") + kRefRows[row - kRefStart].label;
}

void App::ref_undo_pop() {
    const std::optional<SettingsScreen::KeyUndo> undo = sscreen_.pop_key_undo();
    if (!undo) {
        status_line_ = "nothing to undo";
        return;
    }
    const SettingsScreen::KeyUndo& u = *undo;
    const int where = SettingsScreen::key_undo_row(u, settings_.hotkeys); // (before the keys come back: it compares them)
    settings_.hotkeys = u.hotkeys;
    sscreen_.go_to(SettingsScreen::kReferenceTab, where, 0);
    status_line_ = u.row == 0 ? "UNDONE: reset of all keys"
                              : std::string("UNDONE: ") + kRefRows[u.row - kRefStart].label + " is now \"" + settings_get_value(u.row, 0) + "\"";
    force_redraw_ = true;
}

void App::handle_settings_key(int key) {
    sscreen_.view.hifi = settings_.bars_style == 1; // (the Hi-Fi rows of SPECTRUM BARS are listed only with that style)
    if (sscreen_.search.active && mode_ == Mode::Settings) {
        settings_search_key(key);
        return;
    } // the search field has the keyboard (app_settings_search.cpp)
    if (mdb_open_ && mode_ == Mode::Settings) {
        handle_mdb_key(key);
        return;
    } // (the preset overlay of Default Preset / Preset Overlay)
    if (mode_ == Mode::Settings && sscreen_.tab == 2 && sscreen_.leave_prompt == 0 && settings_key_milkdrop_rows(key)) return;
    if (sscreen_.leave_prompt != 0 && mode_ != Mode::ColorEdit) {
        settings_key_leave_prompt(key);
        return;
    }
    if (theme_->ui != 0 && mode_ != Mode::ColorEdit) {
        handle_theme_key(key);
        return;
    }
    if (scrobble_ov_.open) { // the SCROBBLING overlay has the keys
        scrobble_overlay_key(key);
        force_redraw_ = true;
        return;
    }
    if (remote_ov_.open) { // the REMOTE APP overlay has the keys
        remote_overlay_key(key);
        return;
    }
    if (settings_key_action_rows(key)) return;
    if (mode_ == Mode::ColorEdit) {
        settings_key_edit_field(key);
        return;
    }
    if (settings_key_screen(key)) return; // search, page, undo, tabs, save, leave
    settings_key_move(key); // the rows: moving, ENTER, LEFT / RIGHT
}

// The REMOTE APP overlay has the keys: the switch, the port and the PIN go to the settings (and the server) as they change.
void App::remote_overlay_key(int key) {
    remote_ui::Values v{settings_.remote_app, settings_.remote_port, settings_.remote_pin};
    bool close = false;
    if (remote_ui::key(remote_ov_, v, key, last_key_was_arrow(), close)) {
        settings_.remote_app = v.enabled;
        settings_.remote_port = v.port;
        settings_.remote_pin = v.pin;
        remote_app_apply();
        settings_update_dirty();
    }
    if (close) {
        remote_ov_ = remote_ui::State{};
        status_line_ = settings_.remote_app ? "remote app on (s saves)" : "remote app off (s saves)";
    }
    force_redraw_ = true;
}

// The keys of the whole settings screen (not of a row): search, a page, undo a key change, a key's default, the tabs, save, leave.
bool App::settings_key_screen(int key) {
    // "/" (SHIFT+7 on a German keyboard): search the options of every tab
    if (mode_ == Mode::Settings && sscreen_.leave_prompt == 0 && !last_key_was_arrow() && key_is("HKeySearch", key)) {
        settings_search_open();
        return true;
    }
    // CTRL+up / down: the first / last row of the tab
    if ((key == 'A' || key == 'B') && last_key_was_arrow() && last_key_was_ctrl()) {
        sscreen_.jump(key == 'A' ? -1 : 1, settings_max_row());
        return true;
    }
    // SHIFT+up / down: a page, on every tab that scrolls
    if ((key == 'A' || key == 'B') && last_key_was_arrow() && last_key_was_shifted()) {
        const int visible = std::max(1, std::max(term_rows_ - 2, 11) - 3);
        sscreen_.page(key == 'A' ? -1 : 1, visible, settings_max_row());
        return true;
    }
    if (key == kKeyCtrlShiftU) {
        ref_undo_pop();
        return true;
    } // undo the last key change (up to 5, newest first)
    if (key == kKeyDelete && sscreen_.tab == 4 && sscreen_.row >= kRefStart && sscreen_.row < kRefEnd) {
        ref_reset_keys(sscreen_.row); // the default key of this row
        return true;
    }
    if (key == kKeyShiftLeft || key == kKeyShiftRight ||
        ((key == 'C' || key == 'D') && last_key_was_arrow() && last_key_was_shifted())) { // SHIFT+left / right: the previous / next tab
        sscreen_.switch_tab(key == kKeyShiftLeft || key == 'D' ? -1 : 1);
        return true;
    }
    if (key == 9) { // Tab
        sscreen_.switch_tab(1);
        return true;
    }
    // Explicit spec from the user, overriding the reference's own
    // key semantics for this exact case (reference's 's' saves without
    // closing; here 's' saves AND exits, Esc/q just exits without saving).
    if (key == 's' || key == 'S') {
        settings_close(true);
        return true;
    }
    if (key == 27 || key == 'q' || key == 'Q') {
        settings_update_dirty();
        if (sscreen_.dirty) {
            sscreen_.leave_prompt = 1;
            force_redraw_ = true;
            return true;
        } // unsaved changes: ask first
        settings_close(false);
        return true;
    }
    return false;
}

// The keys on the rows of the open tab: About scrolls; the theme keys of COLORS; ENTER; UP / DOWN; LEFT / RIGHT change the value
// (or the field of a row with two).
void App::settings_key_move(int key) {
    if (sscreen_.tab == SettingsScreen::kAboutTab) { // About App: no fields to edit, but UP / DOWN still scroll the text
        if (key == 'A' || key == 'B') sscreen_.scroll_text(key == 'A' ? -1 : 1, settings_max_row());
        return;
    }

    if (sscreen_.tab == 0 && !last_key_was_arrow()) { // [e] edit the theme in use, SHIFT+e / SHIFT+i: export / import a theme
        if (key == 'e') {
            theme_open_creator(true);
            return;
        }
        if (key == 'E') {
            theme_open_export();
            return;
        }
        if (key == 'I') {
            theme_open_import();
            return;
        }
    }
    if (key == '\r' || key == '\n') {
        settings_key_enter();
        return;
    }
    if (key == 'A' || key == 'B') {
        sscreen_.step_row(key == 'A' ? -1 : 1, settings_max_row());
        return;
    }
    if (key == 'C' || key == 'D') { // a row with fields of its own: LEFT / RIGHT go from field to field (SettingsScreen::step_field)
        const int fid = (sscreen_.tab == 1 || sscreen_.tab == 2) ? settings_item_id(sscreen_.view, sscreen_.tab, sscreen_.row) : -1;
        if (sscreen_.step_field(fid, key == 'C' ? 1 : -1)) {
            if (fid == kSidVolIndicator) status_line_ = "[ENTER] changes the value that is lit; [<-] [->] switch between the look and the gradient";
            if (fid == kSidTermSize)
                status_line_ = "[ENTER] types the number that is lit (or sets the size back to the default); [<-] [->] switch between columns, rows and the "
                               "button; 0 = leave the terminal as it is";
            return;
        }
    }
    if (key == 'C') { // right
        if (sscreen_.tab == 0) {
            if (sscreen_.row == 2) settings_.border_smooth = !settings_.border_smooth;
            else if (color_field_ptr(sscreen_.row, 1) || sscreen_.row == 0) sscreen_.col = 1;
        } else settings_cycle(1);
        return;
    }
    if (key == 'D') { // left
        if (sscreen_.tab == 0) {
            if (sscreen_.row == 2) settings_.border_smooth = !settings_.border_smooth;
            else sscreen_.col = 0;
        } else settings_cycle(-1);
        return;
    }
}

// ANIMA/VIZ: the MilkDrop rows that act on a key (Default Preset / Preset Overlay open the preset list, Random Preset, DEL on the
// Default Preset). True when the key was theirs.
bool App::settings_key_milkdrop_rows(int key) {
    const int sid = settings_item_id(sscreen_.view, 2, sscreen_.row);
    if ((sid == kSidMdPreset || sid == kSidMdBrowse) &&
        (key == '\r' || key == '\n' || (last_key_was_arrow() && (key == 'C' || key == 'D') && sid == kSidMdPreset))) {
        mdb_open_default();
        if (!mdb_open_) force_redraw_ = true;
        return true;
    }
    if (sid == kSidMdRandom && (key == '\r' || key == '\n' || (last_key_was_arrow() && (key == 'C' || key == 'D')))) {
        std::string why;
        if (!Milkdrop::instance().available(&why)) status_line_ = "random preset: MilkDrop is not available here -- " + why;
        else if (!Milkdrop::instance().running()) status_line_ = "random preset: the visuals are not running now (they run while the MilkDrop view shows)";
        else {
            Milkdrop::instance().random_preset();
            status_line_ = "random preset: another one is shown";
        }
        return true;
    }
    if (sid == kSidMdPreset && !last_key_was_arrow() && (key == 'd' || key == 'D' || key == kKeyDelete || key == 127 || key == 8)) {
        settings_.milkdrop_default_preset.clear();
        settings_update_dirty();
        status_line_ = "default preset: none -- the visuals start with one from the list (s saves)";
        milkdrop_apply_settings();
        return true;
    }
    return false;
}

// The question "unsaved changes" / "overwrite / delete the theme?" has the key.
void App::settings_key_leave_prompt(int key) {
    // "unsaved changes" question: [s] / ENTER save, [d] discard, anything else (ESC) goes back to editing
    const int kind = sscreen_.leave_prompt;
    sscreen_.leave_prompt = 0;
    force_redraw_ = true;
    const bool save = key == 's' || key == 'S' || key == '\r' || key == '\n' || key == kKeyCtrlS;
    const bool discard = key == 'd' || key == 'D';
    if (kind == 3) {
        if (key == 'y' || key == 'Y') theme_save_new();
        return;
    }
    if (kind == 4) {
        if (key == 'y' || key == 'Y') theme_delete_selected();
        return;
    } // "delete the theme?": only y says yes   // "overwrite the theme?": only y says yes
    if (kind == 1) {
        if (save) settings_close(true);
        else if (discard) settings_close(false);
    } else if (save) theme_try_save(); // may ask once more (overwriting a theme of your own)
    else if (discard) {
        theme_->ui = 0;
        status_line_.clear();
    }
    return;
}

// GENERAL: the rows that open an overlay or act on ENTER (audio device, scrobbling, library report / duplicates, CLI scripts, check
// update, remote app). True when the key was theirs.
bool App::settings_key_action_rows(int key) {
    if (mode_ == Mode::Settings && sscreen_.tab == 1 && settings_item_id(sscreen_.view, 1, sscreen_.row) == kSidAudioDevice && (key == '\r' || key == '\n')) {
        audio_device_open(true); // drawn over this screen; ESC comes back here
        return true;
    }
    if (mode_ == Mode::Settings && sscreen_.tab == 1 &&
        (settings_item_id(sscreen_.view, 1, sscreen_.row) == kSidLibReport || settings_item_id(sscreen_.view, 1, sscreen_.row) == kSidLibDups) &&
        (key == '\r' || key == '\n')) {
        libcheck_open(settings_item_id(sscreen_.view, 1, sscreen_.row) == kSidLibDups ? 1 : 0); // drawn over this screen; ESC comes back here
        return true;
    }
    if (mode_ == Mode::Settings && sscreen_.tab == 1 && settings_item_id(sscreen_.view, 1, sscreen_.row) == kSidCliScripts && (key == '\r' || key == '\n')) {
        cliov_->from_settings = true; // ESC in the overlay comes back to the settings
        cliov_open("", "");
        return true;
    }
    if (mode_ == Mode::Settings && sscreen_.tab == 1 && settings_item_id(sscreen_.view, 1, sscreen_.row) == kSidYtReset && (key == '\r' || key == '\n')) {
        settings_.ytdlp_android = settings_.ytdlp_ipv4 = settings_.ytdlp_format = settings_.ytdlp_retry = true;
        settings_.ytdlp_cookies = 0;
        settings_.ytdlp_nightly = false;
        ytdlp_opts::set(true, true, true, true, 0);
        status_line_ = "yt-dlp: all switches are back to their defaults (android client, IPv4, forced audio format and retry on; no cookies; stable updates)";
        force_redraw_ = true;
        return true;
    }
    if (mode_ == Mode::Settings && sscreen_.tab == 1 && settings_item_id(sscreen_.view, 1, sscreen_.row) == kSidYtUpdate && (key == '\r' || key == '\n')) {
        ytdlp_update::set_nightly(settings_.ytdlp_nightly);
        status_line_ =
            ytdlp_update::update_now() ? "updating yt-dlp ... (the answer comes here and in the console log)" : "an update or a check is still running";
        force_redraw_ = true;
        return true;
    }
    if (mode_ == Mode::Settings && sscreen_.tab == 1 && settings_item_id(sscreen_.view, 1, sscreen_.row) == kSidCheckUpdate && (key == '\r' || key == '\n')) {
        status_line_ = update_check::check_now(locate_script("check_update.py")) ? "checking for a newer release ..." : "a check is already running";
        force_redraw_ = true;
        return true;
    }
    if (mode_ == Mode::Settings && sscreen_.tab == 1 &&
        (settings_item_id(sscreen_.view, 1, sscreen_.row) == kSidScrobbleLastfm || settings_item_id(sscreen_.view, 1, sscreen_.row) == kSidScrobbleLb) &&
        (key == '\r' || key == '\n' || ((key == 'C' || key == 'D') && last_key_was_arrow()))) {
        scrobble_ov_ = scrobble_ui::State{};
        scrobble_ov_.open = true;
        scrobble_ov_.row = settings_item_id(sscreen_.view, 1, sscreen_.row) == kSidScrobbleLastfm ? scrobble_ui::kRowLastfm : scrobble_ui::kRowLb;
        force_redraw_ = true;
        return true;
    }
    if (mode_ == Mode::Settings && sscreen_.tab == 1 && settings_item_id(sscreen_.view, 1, sscreen_.row) == kSidRemoteApp &&
        (key == '\r' || key == '\n' || ((key == 'C' || key == 'D') && last_key_was_arrow()))) {
        remote_ov_ = remote_ui::State{};
        remote_ov_.open = true;
        force_redraw_ = true;
        return true;
    }
    return false;
}

// A field is being typed in (a colour, a hotkey, a path, a number, a theme name): the key goes to it.
void App::settings_key_edit_field(int key) {
    // The caret can be stale by one keypress after the buffer was
    // replaced wholesale (an option cycle, a rejected hotkey) -- clamp
    // before anything reads it, exactly like the meta editor does.
    le_clamp(color_edit_buffer_, edit_caret_, edit_anchor_);
    if (key == 27) {
        mode_ = Mode::Settings;
        return;
    } // cancel, discard buffer
    // A modifier combination (ALT+L, CTRL+L, CTRL+SHIFT+U / Z) cannot be typed as a character: pressing it in a
    // key field of the REFERENCE tab writes its name into the field.
    if (sscreen_.tab == 4 && sscreen_.row >= kRefStart && sscreen_.row < kRefEnd) {
        const std::string cn = combo_key_name(key);
        if (!cn.empty()) {
            color_edit_buffer_ = cn;
            edit_caret_ = edit_anchor_ = cn.size();
            return;
        }
    }
    if (key == '\r' || key == '\n') {
        settings_key_edit_commit();
        return;
    }
    settings_key_edit_text(key);
}

// ENTER in the field: a key of the REFERENCE tab is checked first (a real key, not reserved, not taken by another action); then the
// value is committed and the status line says so (the rows that write their own status keep it).
void App::settings_key_edit_commit() {
    std::string key_name = (sscreen_.tab == 4 && sscreen_.row >= kRefStart && sscreen_.row < kRefEnd) ? kRefRows[sscreen_.row - kRefStart].action : "";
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
        const std::string reject = (!color_edit_buffer_.empty() && hotkey_string_to_key(color_edit_buffer_) == 0)
            ? std::string("NOT A KEY -- one character, or ENTER TAB SPACE BACKSPACE ARROW_KEY_UP/DOWN/LEFT/RIGHT; "
                          "press the combination itself for ") +
                pretty_key("ALT+L") + " / CTRL+l / CTRL+SHIFT+u / z"
            : color_edit_buffer_ == "ESC" ? std::string("\"ESC\" IS RESERVED (back to the home view) -- try another key")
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
            std::string who = conflict; // shown by its label on this tab ("Read and Translate Overlay"), the action name otherwise
            for (int i = 0; i < kRefRowCount; ++i)
                if (conflict == kRefRows[i].action) who = kRefRows[i].label;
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
    bool wrote_own_status = (sscreen_.tab == 3 && path_row_is_text(sscreen_.row)) ||
        (sscreen_.tab == 1 &&
         (settings_item_id(sscreen_.view, 1, sscreen_.row) == kSidTermSize ||
          settings_item_id(sscreen_.view, 1, sscreen_.row) == kSidTrackBuffer)); // (the track buffer names its range)
    if (!key_name.empty()) ref_undo_push(sscreen_.row);
    const auto hk_before = settings_.hotkeys;
    settings_commit_edit();
    if (!key_name.empty() && settings_.hotkeys == hk_before && !sscreen_.key_undo.empty()) sscreen_.key_undo.pop_back(); // nothing changed
    if (!wrote_own_status) {
        std::string what = key_name; // the row's label, not the action name
        for (int i = 0; i < kRefRowCount; ++i)
            if (key_name == kRefRows[i].action) what = kRefRows[i].label;
        status_line_ = key_name.empty() ? "UPDATED" : ("UPDATED " + what);
    }
    mode_ = Mode::Settings;
}

// How long the text in the field may get: a theme name, a path, the track buffer's number, or a colour / key.
int App::settings_edit_limit() const {
    // A path needs far more room than a color/hotkey field does.
    return ((theme_->ui == 2 && theme_->row < 0) || (theme_->ui == 4 && theme_->io_row == 0))        ? themes::kMaxNameLen
        : (theme_->ui == 4 || theme_->ui == 5)                                                       ? 240
        : (sscreen_.tab == 3 && path_row_is_text(sscreen_.row))                                      ? 240
        : (sscreen_.tab == 1 && settings_item_id(sscreen_.view, 1, sscreen_.row) == kSidTrackBuffer) ? 5
                                                                                                     : 18; // Track Buffer (MB): 5 digits at most (16384)
}

// The other keys in the field: the caret, the selection, the clipboard, undo, and typing.
void App::settings_key_edit_text(int key) {
    // --- caret, selection, clipboard ---------------------------------
    // Shift+arrows mark, Ctrl+C/X/V copy/cut/paste, Home/End jump. These
    // are modifier combinations that arrive as their own sentinel values
    // (terminal_ui.h) precisely because the bare ones are already taken:
    // an arrow press collapses to the letter it would otherwise type, and
    // a typed 'c' has to stay a typed 'c'.
    if (le_undo_key(&color_edit_buffer_, color_edit_buffer_, edit_caret_, edit_anchor_, key, &status_line_)) return; // CTRL+z / CTRL+y
    LeUndoScope undo_scope(&color_edit_buffer_, color_edit_buffer_, edit_caret_, key);
    if (key == kKeyHome) {
        edit_caret_ = edit_anchor_ = 0;
        return;
    }
    if (key == kKeyEnd) {
        edit_caret_ = edit_anchor_ = color_edit_buffer_.size();
        return;
    }
    if (key == kKeyShiftLeft) {
        le_move(color_edit_buffer_, edit_caret_, edit_anchor_, -1, true);
        return;
    }
    if (key == kKeyShiftRight) {
        le_move(color_edit_buffer_, edit_caret_, edit_anchor_, +1, true);
        return;
    }
    if (key == kKeyDelete) {
        le_delete_forward(color_edit_buffer_, edit_caret_, edit_anchor_);
        return;
    }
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
        const int limit = settings_edit_limit();
        le_paste(color_edit_buffer_, edit_caret_, edit_anchor_, clipboard_get(), static_cast<size_t>(limit));
        status_line_ = "PASTED";
        return;
    }
    if (key == 127 || key == 8) {
        le_backspace(color_edit_buffer_, edit_caret_, edit_anchor_);
        return;
    }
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
    const int edit_limit = settings_edit_limit();
    if (is_text_key(key)) { le_insert(color_edit_buffer_, edit_caret_, edit_anchor_, static_cast<char>(key), static_cast<size_t>(edit_limit)); }
}

// ENTER on a row: a switch or pick changes, a text / number / path row opens its field, the action rows act.
void App::settings_key_enter() {
    // Reference tab: the hotkeys (kRefStart..kRefEnd-1) are editable;
    // the note above them and the font-map rows after them are
    // read-only display and never enter ColorEdit at all.
    if (sscreen_.tab == 4 && sscreen_.row == 0) {
        ref_reset_keys(0);
        return;
    }
    if (sscreen_.tab == 4 && sscreen_.row >= kRefEnd) { return; }
    // PATHS tab: every path row edits in place; "+ new path" adds a
    // line first.
    if (sscreen_.tab == 3) {
        PathRow r = path_row(sscreen_.row);
        if (r.kind == PathRow::Kind::AddPath && r.sel >= 0) {
            // "+ new path": append an empty line to the list this row
            // belongs to and go straight into editing it. No row
            // bookkeeping needed -- build_path_rows() gives the new
            // entry exactly the selectable index this AddPath row just
            // vacated (every row after it shifts down by one), so
            // sscreen_.row already points at the new empty field.
            std::vector<std::string>& paths = r.milkdrop_path ? settings_.milkdrop_extra_paths
                : r.playlist_path                             ? settings_.playlists_paths
                                                              : settings_.local_music_paths;
            paths.push_back("");
            color_edit_buffer_.clear();
            edit_caret_ = edit_anchor_ = 0;
            edit_owner_ = "settings"; // claim the shared caret -- see edit_focus()
            mode_ = Mode::ColorEdit;
            status_line_ = r.milkdrop_path ? "new preset path -- type it, ENTER to confirm"
                : r.playlist_path          ? "new playlist path -- type it, ENTER to confirm"
                                           : "new local music path -- type it, ENTER to confirm";
            force_redraw_ = true;
            return;
        }
    }
    if (sscreen_.tab == 1 && settings_item_id(sscreen_.view, 1, sscreen_.row) == kSidTermSize && sscreen_.col == 2) { // "Set back to default"
        settings_.terminal_cols = Settings::kTermColsDefault;
        settings_.terminal_rows = Settings::kTermRowsDefault;
        sscreen_.col = 0;
        status_line_ = "terminal size: back to the default, " + std::to_string(Settings::kTermColsDefault) + " x " + std::to_string(Settings::kTermRowsDefault);
        if (!settings_.full_screen && !settings_.use_terminal_settings) {
            terminal_apply_size(settings_.terminal_cols, settings_.terminal_rows, false);
            status_line_ += " -- asked the terminal for it (it may refuse)";
        }
        return;
    }
    if (sscreen_.tab == 1 && settings_item_id(sscreen_.view, 1, sscreen_.row) == kSidTrackBuffer && sscreen_.col == 1) { // "Set back to default"
        settings_.track_buffer_mb = Settings::kTrackBufferDefaultMB;
        sscreen_.col = 0;
        status_line_ =
            "track buffer: back to the default, " + std::to_string(Settings::kTrackBufferDefaultMB) + " MB -- applies to the next track that is loaded";
        return;
    }
    if ((sscreen_.tab == 1 || sscreen_.tab == 2) &&
        settings_item_id(sscreen_.view, sscreen_.tab, sscreen_.row) == kSidVolIndicator) { // ENTER changes the value that is lit
        if (sscreen_.col == 1) {
            settings_.volume_gradient = !settings_.volume_gradient;
            status_line_ = settings_.volume_gradient ? "volume bar: gradient (the VIZ colours from left to right)" : "volume bar: no gradient (one colour)";
        } else {
            settings_cycle(1);
        }
        return;
    }
    if (sscreen_.tab == 0 && sscreen_.row == 2) {
        settings_.border_smooth = !settings_.border_smooth;
        return;
    } // SMOOTHNESS
    if (sscreen_.tab == 0 && sscreen_.row == 0) { // THEME | CREATE THEME
        if (sscreen_.col == 0) theme_open_picker();
        else theme_open_creator();
        return;
    }
    if ((sscreen_.tab == 1 || sscreen_.tab == 2) && settings_item_id(sscreen_.view, sscreen_.tab, sscreen_.row) == kSidVideoFx) {
        fxpick_open(0);
        return;
    } // the list of all effects (two columns and a preview)
    // A switch or a pick from a list (true / false, a look, a mode ...): ENTER changes it, as RIGHT does -- typing "true" into a field
    // helps nobody. Rows that take a number (percentages, seconds, sizes, ...) and the text rows keep the input field.
    if ((sscreen_.tab == 1 || sscreen_.tab == 2) && settings_row_is_pick(sscreen_.tab, sscreen_.row)) {
        settings_cycle(1);
        return;
    }
    color_edit_buffer_ = settings_get_value(sscreen_.row, sscreen_.col);
    edit_caret_ = edit_anchor_ = color_edit_buffer_.size(); // caret starts at the end, as usual
    edit_owner_ = "settings"; // claim the shared caret -- see edit_focus()
    mode_ = Mode::ColorEdit;
    return;
}

} // namespace mousiki
