#include "radio_app.h"
#include "radio_ui_internal.h"
#include "path_utf8.h"
#include "milkdrop.h"
#if defined(_WIN32)
#include "win_compat.h"
#endif

bool RadioApp::key_settings_theme(KeyCtx& kc) {
    [[maybe_unused]] int& k = kc.k;
    [[maybe_unused]] const bool arrow = kc.arrow;
    [[maybe_unused]] const int nvis = kc.nvis;
    [[maybe_unused]] int& menus_inject = kc.menus_inject;
    SettingsModel& sm = ui.model.settings;
    if (sm.theme_ui != 0) {                                        // the THEME picker / CREATE THEME overlay
        const int nt = static_cast<int>(sm.theme_list.size());
        if (sm.editing) {
            if (k == 3 || k == kKeyCtrlC) {
                sm.editing = false;
                set_text_entry(false);
                running = false;
                return true;
            }
            if (k == 27) {
                sm.editing = false;
                sm.status.clear();
                set_text_entry(false);
                return true;
            }
            if ((k == 13 || k == 10) && (sm.theme_ui == 4 || sm.theme_ui == 5)) {
                if (sm.theme_ui == 4 && sm.theme_io_row == 0) sm.theme_io_name = themes::sanitize_name(sm.buffer);
                else {
                    sm.theme_io_dir = sm.buffer;
                    if (sm.theme_ui == 5) {
                        theme_io_rescan();
                        sm.theme_io_sel = 0;
                        sm.theme_io_row = sm.theme_io_files.empty() ? 0 : 1;
                    }
                }
                sm.editing = false;
                set_text_entry(false);
                return true;
            }
            if (k == 13 || k == 10) {
                if (sm.theme_row < 0) sm.theme_name = themes::sanitize_name(sm.buffer);
                else {
                    std::string* f = color_field(sm.theme_draft, sm.theme_row, sm.theme_col);
                    if (f && valid_color_value(sm.buffer)) {
                        *f = sm.buffer == "0" ? std::string() : sm.buffer;
                        sm.status.clear();
                    } else sm.status = "Not a colour: use a palette number 0-255 (empty or 0 = terminal colour)";
                }
                sm.editing = false;
                set_text_entry(false);
                return true;
            }
            if (sm.theme_ui == 4 || sm.theme_ui == 5) {
                edit_text_key(sm.buffer, sm.edit, k, (sm.theme_ui == 4 && sm.theme_io_row == 0) ? static_cast<size_t>(themes::kMaxNameLen) : 240, &sm.status);
                return true;
            }
            if (sm.theme_row >= 0 && textedit_detail::is_text_key(k) && !arrow && !(k >= '0' && k <= '9')) return true;
            edit_text_key(sm.buffer, sm.edit, k, sm.theme_row < 0 ? static_cast<size_t>(themes::kMaxNameLen) : 3, &sm.status);
            return true;
        }
        if (k == 3 || k == kKeyCtrlC) {
            settings_close(false);
            running = false;
            return true;
        }
        if (sm.theme_ui == 4) {                                    // export the current colours as a theme file
            if (k == 27 || (!arrow && (k == 'q' || k == 'Q'))) {
                sm.theme_ui = 0;
                sm.status.clear();
                return true;
            }
            if (arrow && k == 'A') {
                sm.theme_io_row = 0;
                return true;
            }
            if (arrow && k == 'B') {
                sm.theme_io_row = 1;
                return true;
            }
            if (k == 13 || k == 10) {
                sm.buffer = sm.theme_io_row == 0 ? sm.theme_io_name : sm.theme_io_dir;
                sm.edit.to_end(sm.buffer);
                sm.editing = true;
                sm.status.clear();
                set_text_entry(true);
                return true;
            }
            if (!arrow && (k == 's' || k == 'S')) {
                const std::string name = themes::sanitize_name(sm.theme_io_name);
                if (name.empty()) {
                    sm.status = "give the theme a name first";
                    return true;
                }
                const int cur = theme_index(cfg, sm.theme_list);
                themes::Theme t = theme_capture(cfg, sm.theme_list[static_cast<size_t>(cur >= 0 ? cur : 0)]);
                t.name = name;
                const std::filesystem::path file = theme_dir_path(sm.theme_io_dir) / themes::file_name_for(name);
                std::string err;
                if (!themes::write_theme_file(file, t, err)) {
                    sm.status = err;
                    return true;
                }
                sm.theme_ui = 0;
                sm.status = "EXPORTED " + mousiki::path_utf8(file);
            }
            return true;
        }
        if (sm.theme_ui == 5) {                                    // import theme files from a folder
            const int nf = static_cast<int>(sm.theme_io_files.size());
            auto import_files = [&](const std::vector<std::filesystem::path>& files) {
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
                sm.theme_list = themes::load_all();
                sm.theme_ui = 0;
                sm.status = n == 0 ? (err.empty() ? std::string("no theme found in that file") : err)
                                   : "IMPORTED " + std::to_string(n) + " THEME" + (n == 1 ? "" : "S") + (n == 1 ? ": " + last : std::string()) +
                        " -- pick it in the THEME row";
            };
            if (k == 27 || (!arrow && (k == 'q' || k == 'Q'))) {
                sm.theme_ui = 0;
                sm.status.clear();
                return true;
            }
            if (arrow && k == 'A') {
                if (sm.theme_io_row == 1 && sm.theme_io_sel > 0) --sm.theme_io_sel;
                else sm.theme_io_row = 0;
                return true;
            }
            if (arrow && k == 'B') {
                if (sm.theme_io_row == 0) {
                    if (nf > 0) sm.theme_io_row = 1;
                } else if (sm.theme_io_sel < nf - 1) ++sm.theme_io_sel;
                return true;
            }
            if (k == 13 || k == 10) {
                if (sm.theme_io_row == 0) {
                    sm.buffer = sm.theme_io_dir;
                    sm.edit.to_end(sm.buffer);
                    sm.editing = true;
                    sm.status.clear();
                    set_text_entry(true);
                } else if (sm.theme_io_sel >= 0 && sm.theme_io_sel < nf) import_files({sm.theme_io_files[static_cast<size_t>(sm.theme_io_sel)]});
                return true;
            }
            if (!arrow && k == 'a') {
                if (nf > 0) import_files(sm.theme_io_files);
                return true;
            }
            return true;
        }
        if (sm.theme_ui == 1 || sm.theme_ui == 3) {
            if (sm.theme_peek && arrow && (k == 'A' || k == 'B')) {       // UP / DOWN in the open preview: the previous / next theme, shown at once
                if (k == 'A') {
                    if (sm.theme_sel > 0) --sm.theme_sel;
                } else if (sm.theme_sel < nt - 1) ++sm.theme_sel;
                return true;
            }
            if (sm.theme_peek) {
                sm.theme_peek = false;
                return true;
            }   // any other key closes the preview
            if (!arrow && k == 'P') {
                sm.theme_peek = true;
                return true;
            }
            if (k == 27 || (!arrow && (k == 'q' || k == 'Q'))) {
                sm.theme_ui = sm.theme_ui == 3 ? 2 : 0;
                return true;
            }
            if (arrow && (k == 'A' || k == 'B') &&
                (last_key_was_shifted() || last_key_was_ctrl())) {   // SHIFT+up / down: a page; CTRL+up / down: the first / last theme
                sm.theme_sel = std::clamp(sm.theme_sel + (k == 'A' ? -nav_jump(10) : nav_jump(10)), 0, std::max(0, nt - 1));
                return true;
            }
            if ((arrow && k == 'A') || (!arrow && k == 'k')) {
                sm.theme_sel = std::max(0, sm.theme_sel - 1);
                return true;
            }
            if ((arrow && k == 'B') || (!arrow && k == 'j')) {
                sm.theme_sel = std::min(std::max(0, nt - 1), sm.theme_sel + 1);
                return true;
            }
            if (k == kKeyHome) {
                sm.theme_sel = 0;
                return true;
            }
            if (k == kKeyEnd) {
                sm.theme_sel = std::max(0, nt - 1);
                return true;
            }
            if (sm.theme_ui == 1 && !arrow && k == 'D' && sm.theme_sel >= 0 && sm.theme_sel < nt) {   // SHIFT+d: delete a theme of your own
                const themes::Theme& t = sm.theme_list[static_cast<size_t>(sm.theme_sel)];
                if (t.builtin) sm.status = "\"" + t.name + "\" is a built-in theme and cannot be deleted";
                else sm.leave_prompt = 4;   // "Do you want to delete theme?"
                return true;
            }
            if ((k == 13 || k == 10) && sm.theme_sel >= 0 && sm.theme_sel < nt) {
                const themes::Theme& t = sm.theme_list[static_cast<size_t>(sm.theme_sel)];
                if (sm.theme_ui == 1) {
                    theme_apply(cfg, t);
                    sm.dirty = true;
                    sm.theme_ui = 0;
                    sm.status = "THEME: " + t.name + " (s saves the settings)";
                } else {
                    theme_apply(sm.theme_draft, t);
                    sm.theme_base = t;
                    sm.theme_ui = 2;
                    sm.status = "template: " + t.name;
                }
            }
            return true;
        }
        // --- CREATE THEME
        if (k == 27 || (!arrow && (k == 'q' || k == 'Q'))) {
            if (theme_changed()) {
                sm.leave_prompt = 2;
                return true;
            }   // anything made here is lost on ESC: ask first
            sm.theme_ui = 0;
            sm.status.clear();
            return true;
        }
        if (!arrow && (k == 's' || k == 'S')) {
            theme_try_save();
            return true;
        }
        const bool up = (arrow && k == 'A') || (!arrow && k == 'k');
        const bool down = (arrow && k == 'B') || (!arrow && k == 'j');
        const bool left = (arrow && k == 'D') || (!arrow && k == 'h');
        const bool right = (arrow && k == 'C') || (!arrow && k == 'l');
        if (up) {
            if (sm.theme_row >= 0) {
                --sm.theme_row;
                if (sm.theme_row < 0) sm.theme_col = 0;
            }
            return true;
        }
        if (down) {
            if (sm.theme_row < kColorRowCount - 1) {
                ++sm.theme_row;
                if (sm.theme_col == 1 && !color_field(sm.theme_draft, sm.theme_row, 1)) sm.theme_col = 0;
            }
            return true;
        }
        if (left) {
            sm.theme_col = 0;
            return true;
        }
        if (right) {
            if (sm.theme_row < 0 || color_field(sm.theme_draft, sm.theme_row, 1)) sm.theme_col = 1;
            return true;
        }
        if (k == 13 || k == 10) {
            if (sm.theme_row < 0 && sm.theme_col == 1) {
                sm.theme_ui = 3;
                sm.theme_sel = 0;
                for (int i = 0; i < nt; ++i)
                    if (sm.theme_list[static_cast<size_t>(i)].name == sm.theme_base.name) sm.theme_sel = i;
                return true;
            }
            if (sm.theme_row < 0) sm.buffer = sm.theme_name;
            else {
                const std::string* f = color_field(sm.theme_draft, sm.theme_row, sm.theme_col);
                sm.buffer = f ? *f : std::string();
            }
            sm.edit.to_end(sm.buffer);
            sm.editing = true;
            sm.status.clear();
            set_text_entry(true);
        }
        return true;
    }
    return false;
}

bool RadioApp::key_settings_edit(KeyCtx& kc) {
    [[maybe_unused]] int& k = kc.k;
    [[maybe_unused]] const bool arrow = kc.arrow;
    [[maybe_unused]] const int nvis = kc.nvis;
    [[maybe_unused]] int& menus_inject = kc.menus_inject;
    SettingsModel& sm = ui.model.settings;
    if (sm.editing && sm.tab == 3) {                              // a folder field: full line editor
        if (k == 3) {
            sm.editing = false;
            set_text_entry(false);
            running = false;
            return true;
        }
        if (k == 27 && !last_key_was_arrow()) {
            sm.editing = false;
            sm.status.clear();
            set_text_entry(false);
            return true;
        }
        if (k == 13 || k == 10) {
            std::string* f = path_row_text(cfg, sm.row);
            if (f) {
                std::string v = sm.buffer;
                while (!v.empty() && v.back() == ' ') v.pop_back();
                if (!v.empty() && v[0] == '~' && (v.size() == 1 || v[1] == '/' || v[1] == '\\')) {
                    const char* home = std::getenv("HOME");
                    if (!home || !*home) home = std::getenv("USERPROFILE");
                    if (home) v = std::string(home) + v.substr(1);
                }
                if (*f != v) {
                    *f = v;
                    sm.dirty = true;
                    storage_changed();
                }
            }
            sm.editing = false;
            set_text_entry(false);
            return true;
        }
        edit_text_key(sm.buffer, sm.edit, k, 400, &sm.status);
        return true;
    }
    if (sm.editing && sm.tab == 1) {                              // Terminal Size: a number (the player's row)
        if (k == 3) {
            sm.editing = false;
            set_text_entry(false);
            running = false;
            return true;
        }
        if (k == 27 && !last_key_was_arrow()) {
            sm.editing = false;
            sm.status.clear();
            set_text_entry(false);
            return true;
        }
        if (k == 13 || k == 10) {
            const bool is_cols = sm.col == 0;
            const mousiki::TerminalLimits L = mousiki::terminal_size_limits();
            try {
                std::string d = sm.buffer;
                d.erase(std::remove_if(d.begin(), d.end(), [](unsigned char ch) { return std::isspace(ch) != 0; }), d.end());
                const int typed = d.empty() ? 0 : std::stoi(d);
                const int lo = is_cols ? L.min_cols : L.min_rows, hi = is_cols ? L.max_cols : L.max_rows;
                const int use = typed <= 0 ? 0 : std::clamp(typed, lo, hi);
                (is_cols ? cfg.term_cols : cfg.term_rows) = use;
                sm.status =
                    std::string("terminal ") + (is_cols ? "columns" : "rows") + ": " + (use == 0 ? "0 -- the terminal is left as it is" : std::to_string(use));
                if (use != 0 && use != typed)
                    sm.status += " (allowed: " + std::to_string(lo) + " - " + std::to_string(hi) + (L.screen_known ? ", what fits on the screen)" : ")");
                sm.dirty = true;
                if (cfg.term_cols > 0 && cfg.term_rows > 0 && !cfg.full_screen && !cfg.use_terminal_settings) {
                    mousiki::terminal_apply_size(cfg.term_cols, cfg.term_rows, false);
                    sm.status += " -- asked the terminal for " + std::to_string(cfg.term_cols) + " x " + std::to_string(cfg.term_rows) + " (it may refuse)";
                    out_clear_next = true;
                }
            } catch (...) { sm.status = "terminal size: type a number (0 = leave the terminal as it is)"; }
            sm.editing = false;
            set_text_entry(false);
            return true;
        }
        edit_text_key(sm.buffer, sm.edit, k, 5, &sm.status);
        return true;
    }
    if (sm.editing && sm.tab == 4) {                              // a key: one character or a name
        if (k == 3) {
            sm.editing = false;
            set_text_entry(false);
            running = false;
            return true;
        }
        if (k == 27 && !last_key_was_arrow()) {
            sm.editing = false;
            sm.status.clear();
            set_text_entry(false);
            return true;
        }
        if (k == 13 || k == 10) {
            std::string v = sm.buffer;
            while (!v.empty() && v.back() == ' ') v.pop_back();
            if (v.empty() && sm.buffer.find(' ') != std::string::npos) v = "SPACE";
            std::string up = v;
            for (auto& ch : up) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
            if (up == "SPACE" || up == "TAB" || up == "BACKSPACE") v = up;
            if (key_code(v) == 0) {
                sm.status = "Not a key: type one character, or SPACE / TAB / BACKSPACE";
                sm.buffer.clear();
                sm.edit.reset();
                return true;
            }
            const std::string conflict = key_conflict(cfg, v, (sm.row - 1));
            if (!conflict.empty()) {
                sm.status = "KEY \"" + v + "\" ALREADY USED BY " + conflict + " -- try another key";
                sm.buffer.clear();
                sm.edit.reset();
                return true;                                           // stays in the field, like the player
            }
            key_change_begin((sm.row - 1));
            const auto before = cfg.keys;
            if (v == kKeyActions[(sm.row - 1)].def) cfg.keys.erase(kKeyActions[(sm.row - 1)].id);
            else cfg.keys[kKeyActions[(sm.row - 1)].id] = v;
            key_change_end(cfg.keys != before);
            sm.dirty = true;
            sm.status = std::string("UPDATED ") + kKeyActions[(sm.row - 1)].label;
            sm.editing = false;
            set_text_entry(false);
            return true;
        }
        edit_text_key(sm.buffer, sm.edit, k, 12, &sm.status);
        return true;
    }
    if (sm.editing) {
        if (k == 3 || k == kKeyCtrlC) {
            sm.editing = false;
            set_text_entry(false);
            running = false;
            return true;
        }
        if (k == 27) {
            sm.editing = false;
            sm.status.clear();
            set_text_entry(false);
            return true;
        }
        if (k == 13 || k == 10) {
            std::string* f = color_field(cfg, color_row_of_tab(sm.row), sm.col);
            if (f && valid_color_value(sm.buffer)) {
                *f = sm.buffer == "0" ? std::string() : sm.buffer;
                sm.dirty = true;
                sm.status.clear();
            } else sm.status = "Not a colour: use a palette number 0-255 (empty or 0 = terminal colour)";
            sm.editing = false;
            set_text_entry(false);
            return true;
        }
        // Same caret keys as every other field (LEFT/RIGHT move it, SHIFT+LEFT/RIGHT mark, HOME/END,
        // DEL / BACKSPACE, CTRL+C/X/V). TAB and the arrows never leave the field: only ENTER or ESC
        // do. Typing is digits only (a palette number); a pasted non-number is refused by ENTER.
        if (textedit_detail::is_text_key(k) && !arrow && !(k >= '0' && k <= '9')) return true;
        edit_text_key(sm.buffer, sm.edit, k, 3, &sm.status);
        return true;
    }
    return false;
}

// ------------------------------------------------------------------ the search of the settings ("/")
void RadioApp::settings_search_open() {
    SettingsModel& sm = ui.model.settings;
    sm.search = SettingsSearch{};
    sm.search.active = true;
    sm.search.orig_tab = sm.tab;
    sm.search.orig_row = sm.row;
    sm.search.orig_col = sm.col;
    sm.search.index = mousiki::radio::detail::settings_search_index(cfg, sm.mode_keys);
    sm.status.clear();
    set_text_entry(true);
}

void RadioApp::settings_search_close(bool keep) {
    SettingsModel& sm = ui.model.settings;
    if (!keep) {
        sm.tab = sm.search.orig_tab;
        sm.row = sm.search.orig_row;
        sm.col = sm.search.orig_col;
    }
    sm.search = SettingsSearch{};
    set_text_entry(false);
    radio_settings_preview_end();
}

void RadioApp::settings_search_follow() {
    SettingsModel& sm = ui.model.settings;
    SettingsSearch& S = sm.search;
    if (S.hits.empty()) {
        sm.tab = S.orig_tab;
        sm.row = S.orig_row;
        sm.col = S.orig_col;
        return;
    }
    const SetHit& h = S.index[static_cast<size_t>(S.hits[static_cast<size_t>(std::clamp(S.sel, 0, static_cast<int>(S.hits.size()) - 1))])];
    sm.tab = h.tab;
    sm.row = h.row;
    sm.col = h.col;
}

bool RadioApp::key_settings_search(KeyCtx& kc) {
    const int k = kc.k;
    const bool arrow = kc.arrow;
    SettingsModel& sm = ui.model.settings;
    SettingsSearch& S = sm.search;
    const int n = static_cast<int>(S.hits.size());
    if (!arrow && k == 27) {   // ESC clears the query first, then leaves the search
        if (!S.query.empty()) {
            S.query.clear();
            S.edit.reset();
            S.sel = S.first = 0;
            mousiki::radio::detail::settings_search_refilter(S);
            settings_search_follow();
        } else settings_search_close(false);
        return true;
    }
    if (!arrow && (k == 13 || k == 10)) {
        if (n > 0) {
            settings_search_follow();
            const int tab = sm.tab;
            settings_search_close(true);
            sm.status = std::string("found it: ") + mousiki::radio::detail::kSettingsTabs[std::clamp(tab, 0, 5)] + " tab";
        }
        return true;
    }
    if (arrow && (k == 'A' || k == 'B')) {
        const int step = nav_jump(5);
        S.sel = std::clamp(S.sel + (k == 'B' ? step : -step), 0, std::max(0, n - 1));
        settings_search_follow();
        return true;
    }
    if (edit_text_key(S.query, S.edit, k, 60, nullptr)) {
        S.sel = S.first = 0;
        mousiki::radio::detail::settings_search_refilter(S);
        settings_search_follow();
    }
    return true;
}

bool RadioApp::key_settings(KeyCtx& kc) {
    [[maybe_unused]] int& k = kc.k;
    [[maybe_unused]] const bool arrow = kc.arrow;
    [[maybe_unused]] const int nvis = kc.nvis;
    [[maybe_unused]] int& menus_inject = kc.menus_inject;
    // ------------------------------------------------------------------ RADIO SETTINGS (s)
    if (ui.model.settings.open && ui.model.overlay == 12) return key_overlays_b(kc);   // the preset overlay opened from here has the keys
    if (ui.model.settings.open) {
        SettingsModel& sm = ui.model.settings;
        if (sm.remote_ov.open) {   // the REMOTE APP overlay has the keys
            if (k == 3 || k == kKeyCtrlC) {
                settings_close(false);
                running = false;
                return true;
            }
            mousiki::remote_ui::Values v{cfg.remote_app, cfg.remote_port, cfg.remote_pin};
            bool close = false;
            if (mousiki::remote_ui::key(sm.remote_ov, v, k, arrow, close)) {
                cfg.remote_app = v.enabled;
                cfg.remote_port = v.port;
                cfg.remote_pin = v.pin;
                mousiki::remote::net::configure({cfg.remote_app, cfg.remote_port, cfg.remote_pin, cfg.remote_hosts, cfg.remote_cli, cfg.remote_shared});
                sm.dirty = true;
            }
            if (close) {
                sm.remote_ov = mousiki::remote_ui::State{};
                sm.status = cfg.remote_app ? "remote app on (s saves)" : "remote app off (s saves)";
            }
            return true;
        }
        if (sm.leave_prompt != 0 && !sm.editing) {
            // the question on top: [s] / ENTER save, [d] discard, anything else (ESC) goes back to editing; "overwrite?" wants [y]
            const int kind = sm.leave_prompt;
            sm.leave_prompt = 0;
            if (k == 3 || k == kKeyCtrlC) {
                settings_close(false);
                running = false;
                return true;
            }
            const bool save = !arrow && (k == 's' || k == 'S' || k == 13 || k == 10);
            const bool discard = !arrow && (k == 'd' || k == 'D');
            if (kind == 3) {
                if (!arrow && (k == 'y' || k == 'Y')) theme_save_now();
                return true;
            }
            if (kind == 4) {   // "delete the theme?": only y says yes
                if (!arrow && (k == 'y' || k == 'Y') && sm.theme_sel >= 0 && sm.theme_sel < static_cast<int>(sm.theme_list.size())) {
                    const std::string name = sm.theme_list[static_cast<size_t>(sm.theme_sel)].name;
                    std::string err;
                    if (themes::delete_theme(name, err)) {
                        sm.theme_list = themes::load_all();
                        sm.theme_sel = std::clamp(sm.theme_sel, 0, std::max(0, static_cast<int>(sm.theme_list.size()) - 1));
                        sm.status = "THEME \"" + name + "\" DELETED";
                    } else sm.status = err;
                }
                return true;
            }
            if (kind == 1) {
                if (save) settings_close(true);
                else if (discard) settings_close(false);
            } else if (save) theme_try_save();     // may ask once more (overwriting a theme of your own)
            else if (discard) {
                sm.theme_ui = 0;
                sm.status.clear();
            }
            return true;
        }
        if (key_settings_theme(kc)) return true;   // (the THEME picker / CREATE THEME overlay)
        if (key_settings_edit(kc)) return true;    // (a field is being edited)
        if (k == 3 || k == kKeyCtrlC) {
            settings_close(false);
            running = false;
            return true;
        }
        if (sm.search.active) return key_settings_search(kc);          // the search of the settings has the keys
        if (!arrow && k == '/') {
            settings_search_open();
            return true;
        }   // "/" (SHIFT+7 on a German keyboard): search the options of every tab
        if (k == kKeyCtrlShiftU) {                                     // undo the last key change (up to 5, newest first)
            if (key_undo.empty()) {
                sm.status = "nothing to undo";
                return true;
            }
            const KeyUndo u = key_undo.back();
            key_undo.pop_back();
            int where = u.row;
            if (where < 0) {                                           // a full reset: go to the first key that comes back
                for (int i = 0; i < kKeyActionCount && where < 0; ++i) {
                    RadioSettings old_s;
                    old_s.keys = u.keys;                  // the binding as it was before the reset
                    if (key_binding(old_s, i) != key_binding(cfg, i)) where = i;
                }
            }
            cfg.keys = u.keys;
            sm.tab = 4;
            sm.col = 0;
            sm.row = std::clamp(where, 0, kKeyActionCount - 1) + 1;   // row 0 is the reset line
            sm.dirty = true;
            sm.status =
                u.row < 0 ? "UNDONE: reset of all keys" : std::string("UNDONE: ") + kKeyActions[u.row].label + " is now \"" + key_binding(cfg, u.row) + "\"";
            return true;
        }
        if (k == kKeyShiftLeft || k == kKeyShiftRight ||
            (arrow && (k == 'C' || k == 'D') &&
             last_key_was_shifted())) { // (Windows reports it as a shifted arrow)   // SHIFT+LEFT / SHIFT+RIGHT: the previous / next tab (like TAB, as in the player's settings)
            sm.tab = (sm.tab + (k == kKeyShiftRight || k == 'C' ? 1 : 5)) % 6;
            sm.row = 0;
            sm.col = 0;
            sm.status.clear();
            return true;
        }
        if (k == 9) { // TAB: COLORS <-> GENERAL
            sm.tab = (sm.tab + 1) % 6;
            sm.row = 0;
            sm.col = 0;
            sm.status.clear();
            return true;
        }
        const int nrows = sm.tab == 1 ? kOnOffRowCount
            : sm.tab == 2             ? (rs_set_hifi_rows(cfg.bars_style == 1), rs_row_count(2))
            : sm.tab == 3             ? kPathRowCount
            : sm.tab == 4             ? kKeyActionCount + 1
            : sm.tab == 5             ? static_cast<int>(about_app_text().size())
                                      : color_tab_row_count(); // + the THEME and SMOOTHNESS rows
        // the Volume indicator row has two values (the look | gradient or not): the only row of the other tabs that keeps its column
        // (and the Terminal Size row: columns | rows, typed)
        const bool size_row = sm.tab == 1 && std::string(rs_row_label(sm.tab, sm.row)) == "Terminal Size";
        const bool vol_row = (sm.tab == 1 || sm.tab == 2) && std::string(rs_row_label(sm.tab, sm.row)) == "Volume indicator";
        auto fix_col = [&]() {
            const bool vol_now = ((sm.tab == 1 || sm.tab == 2) && std::string(rs_row_label(sm.tab, sm.row)) == "Volume indicator") ||
                (sm.tab == 1 && std::string(rs_row_label(sm.tab, sm.row)) == "Terminal Size");
            if ((sm.tab >= 1 && !vol_now) || (sm.tab == 0 && sm.row != 0 && !color_field(cfg, color_row_of_tab(sm.row), sm.col))) sm.col = 0;
        };
        auto toggle = [&](int dir) { // GENERAL and ANIMA/VIZ rows: left / right / ENTER
            if (sm.tab == 1 && std::string(rs_row_label(sm.tab, sm.row)) == "Choose Audio Device") { // the CHOOSE AUDIO DEVICE overlay
                if (dir == 0) adev_open(true);
                else sm.status = "[ENTER] lists the audio devices";
                return;
            }
            if (sm.tab == 1 && std::string(rs_row_label(sm.tab, sm.row)) == "CLI Scripts") { // the script overlay (ESC comes back here)
                if (dir == 0) cliov_open("", "", true);
                else sm.status = "[ENTER] opens the script overlay: the scripts of the command line (CLI)";
                return;
            }
            if (sm.tab == 2) { // the MilkDrop rows that are not values: the preset overlay, a random preset
                const std::string lab = rs_row_label(sm.tab, sm.row);
                if (lab == "Default Preset" || lab == "Preset Overlay") {
                    if (dir == 0 || (lab == "Default Preset" && dir > 0)) {
                        std::string note;
                        if (md_browse_open_from_settings(cfg, ui.model, note, lab == "Default Preset")) out_clear_next = true;
                        if (!note.empty()) sm.status = note;
                    } else sm.status = "[ENTER] opens the preset overlay";
                    return;
                }
                if (lab == "Random Preset") {
                    std::string why;
                    if (dir != 0) sm.status = "[ENTER] plays a random preset";
                    else if (!radio_milkdrop_usable(cfg, &why)) sm.status = "milkdrop: cannot run here -- " + why;
                    else {
                        Milkdrop::instance().random_preset();
                        sm.status = "milkdrop: a random preset";
                    }
                    return;
                }
                if (lab == "Lock Preset") {
                    cfg.md_lock = !cfg.md_lock;
                    Milkdrop::instance().set_locked(cfg.md_lock);
                    sm.dirty = true;
                    sm.status = cfg.md_lock ? "milkdrop: the preset stays" : "milkdrop: the presets change again";
                    return;
                }
            }
            if (sm.tab == 1 && std::string(rs_row_label(sm.tab, sm.row)) == "Remote App") { // opens the REMOTE APP overlay
                sm.remote_ov = mousiki::remote_ui::State{};
                sm.remote_ov.open = true;
                return;
            }
            if (sm.tab == 3) { // PATHS: only the bool row toggles; the text rows are edited with ENTER
                if (!path_row_is_bool(sm.row)) {
                    if (dir == 0) {
                        std::string* f = path_row_text(cfg, sm.row);
                        sm.editing = true;
                        sm.buffer = f ? *f : std::string();
                        sm.edit.to_end(sm.buffer);
                        sm.status.clear();
                        set_text_entry(true);
                    }
                    return;
                }
                cfg.download_same_as_player = !cfg.download_same_as_player;
                sm.dirty = true;
                sm.status.clear();
                storage_changed();
                return;
            }
            if (size_row) { // LEFT / RIGHT switch between the columns and the rows, ENTER types the one that is lit (0 = leave the terminal as it is)
                if (dir != 0) {
                    sm.col = std::clamp(sm.col + dir, 0, 2);
                    sm.status = "[ENTER] types the number that is lit (or sets the size back to the default); [<-] [->] switch between columns, rows and the "
                                "button; 0 = leave the terminal as it is";
                    return;
                }
                if (sm.col == 2) { // [ Back to default ]
                    cfg.term_cols = mousiki::Settings::kTermColsDefault;
                    cfg.term_rows = mousiki::Settings::kTermRowsDefault;
                    sm.col = 0;
                    sm.dirty = true;
                    sm.status = "terminal size: back to the default, " + std::to_string(cfg.term_cols) + " x " + std::to_string(cfg.term_rows);
                    if (!cfg.full_screen && !cfg.use_terminal_settings) {
                        mousiki::terminal_apply_size(cfg.term_cols, cfg.term_rows, false);
                        sm.status += " -- asked the terminal for it (it may refuse)";
                        out_clear_next = true;
                    }
                    return;
                }
                sm.buffer = std::to_string(sm.col == 1 ? cfg.term_rows : cfg.term_cols);
                sm.edit.to_end(sm.buffer);
                sm.editing = true;
                sm.status.clear();
                set_text_entry(true);
                return;
            }
            if (vol_row) { // LEFT / RIGHT (and h / l) switch between the look and the gradient, ENTER changes the one that is lit
                if (dir != 0) {
                    sm.col = dir > 0 ? 1 : 0;
                    sm.status = "[ENTER] changes the value that is lit; [<-] [->] switch between the look and the gradient";
                    return;
                }
                if (sm.col == 1) cfg.volume_gradient = !cfg.volume_gradient;
                else rs_row_change(cfg, sm.tab, sm.row, 0);
                sm.dirty = true;
                return;
            }
            if (sm.tab == 1 && std::string(rs_row_label(sm.tab, sm.row)) == "Terminal default font") { // applied and saved at once, for all modes
                rs_row_change(cfg, sm.tab, sm.row, dir);
                mousiki::set_config_value("TerminalDefaultFont", cfg.terminal_default_font ? "true" : "false");
                sm.status =
                    mousiki::terminal_font::apply(cfg.terminal_default_font ? std::string(mousiki::terminal_font::kTerminalDefault) : cfg.terminal_font);
                return;
            }
            if (sm.tab == 1) { // the rows that are the player's too: what can be applied now is applied now
                const std::string lab = rs_row_label(sm.tab, sm.row);
                if (lab == "Latin Macrons" || lab == "Latin Wo" || lab == "Translit. Kanji") {
                    rs_row_change(cfg, sm.tab, sm.row, dir);
                    mousiki::translit_set_style(cfg.latin_macrons, cfg.latin_wo);
                    mousiki::translit_set_default_hanzi(cfg.latin_hanzi);
                    sm.dirty = true;
                    sm.status = "the station names and titles are shown with this spelling at once";
                    return;
                }
                if (lab == "Full Screen") {
                    rs_row_change(cfg, sm.tab, sm.row, dir);
                    if (!cfg.use_terminal_settings) mousiki::terminal_apply_size(cfg.term_cols, cfg.term_rows, cfg.full_screen);
                    sm.dirty = true;
                    sm.status = cfg.full_screen ? "full screen: on -- the terminal is asked for full screen (now and at every start)" : "full screen: off";
                    out_clear_next = true;
                    return;
                }
                if (lab == "Reduce Motion When Paused") {
                    rs_row_change(cfg, sm.tab, sm.row, dir);
                    reduce_motion = cfg.reduce_motion;
                    sm.dirty = true;
                    sm.status.clear();
                    return;
                }
                if (lab == "Use Terminal Settings" || lab == "Update Notice") {
                    rs_row_change(cfg, sm.tab, sm.row, dir);
                    sm.dirty = true;
                    sm.status = "read at the next start";
                    return;
                }
            }
            rs_row_change(cfg, sm.tab, sm.row, dir);
            ui.model.shuffle = cfg.playback_shuffle;
            sm.dirty = true;
            sm.status.clear();
            apply_audio();
        };
        if (!arrow && !text_entry_active() && (k == kKeyHome || k == kKeyEnd)) { // HOME / END: the first / last row
            sm.row = k == kKeyHome ? 0 : nrows - 1;
            fix_col();
            return true;
        }
        if (arrow) {
            const int step = nav_jump(10); // SHIFT+UP / DOWN (also PgUp / PgDn): ten rows at a time
            if (k == 'A') sm.row = std::max(0, sm.row - step);
            else if (k == 'B') sm.row = std::min(nrows - 1, sm.row + step);
            else if (sm.tab >= 1 && sm.tab <= 3) toggle(k == 'C' ? +1 : -1);
            else if (sm.row == 2) {
                cfg.border_smooth = !cfg.border_smooth;
                sm.dirty = true;
                sm.status.clear();
            } // SMOOTHNESS
            else if (k == 'C')
                sm.col = 1;
            else if (k == 'D') sm.col = 0;
            fix_col();
            return true;
        }
        if (k == 27 || k == 'q' || k == 'Q') {
            if (settings_changed()) {
                sm.leave_prompt = 1;
                return true;
            } // unsaved changes: ask first
            settings_close(false);
            return true;
        }
        if (k == 's' || k == 'S') {
            settings_close(true);
            return true;
        }
        if (sm.tab == 0 && !arrow && k == 'e') {
            theme_open_creator(true);
            return true;
        } // edit the theme in use
        if (k == 'j') {
            sm.row = std::min(nrows - 1, sm.row + 1);
            fix_col();
            return true;
        }
        if (k == 'k') {
            sm.row = std::max(0, sm.row - 1);
            fix_col();
            return true;
        }
        if (sm.tab == 0 && !arrow && (k == 'E' || k == 'I')) { // SHIFT+e / SHIFT+i: export / import a theme
            sm.theme_list = themes::load_all();
            if (sm.theme_io_dir.empty()) sm.theme_io_dir = mousiki::path_utf8(themes::exchange_dir());
            if (k == 'E') {
                const int cur = theme_index(cfg, sm.theme_list);
                sm.theme_io_name = cur >= 0 ? sm.theme_list[static_cast<size_t>(cur)].name : std::string("My Theme");
                sm.theme_io_row = 0;
                sm.theme_ui = 4;
            } else {
                sm.theme_io_sel = 0;
                theme_io_rescan();
                sm.theme_io_row = sm.theme_io_files.empty() ? 0 : 1;
                sm.theme_ui = 5;
            }
            sm.status.clear();
            return true;
        }
        if (sm.tab == 5) return true; // ABOUT APP: only scrolls
        if (sm.tab == 4) { // REFERENCE
            if (sm.row == 0) { // the RESET line (right under the note)
                if (k == 13 || k == 10) {
                    if (cfg.keys.empty()) sm.status = "all keys already have their default";
                    else {
                        key_change_begin(-1);
                        cfg.keys.clear();
                        sm.dirty = true;
                        sm.status = "ALL KEYS RESET TO DEFAULT (Ctrl+Shift+U undoes it)";
                    }
                }
                return true;
            }
            if (k == 13 || k == 10) {
                sm.editing = true;
                sm.buffer.clear();
                sm.edit.reset();
                sm.status.clear();
                set_text_entry(true);
            } else if (k == kKeyDelete || k == 127) {
                key_change_begin(sm.row - 1);
                const auto before = cfg.keys;
                cfg.keys.erase(kKeyActions[sm.row - 1].id);
                key_change_end(cfg.keys != before);
                sm.dirty = true;
                sm.status = std::string("default key restored for ") + kKeyActions[sm.row - 1].label;
            }
            return true;
        }
        if (sm.tab >= 1) {
            if (k == 'h') toggle(-1);
            else if (k == 'l') toggle(+1);
            else if (k == 13 || k == 10 || k == ' ') toggle(0);
            else if (sm.tab == 2 && (k == 'd' || k == 'D' || k == kKeyDelete || k == 127 || k == 8) &&
                     std::string(rs_row_label(sm.tab, sm.row)) == "Default Preset") {
                cfg.md_default_preset.clear();
                radio_milkdrop_apply(cfg);
                sm.dirty = true;
                sm.status = "milkdrop: no default preset (the visuals start with one from the list)";
            }
            return true;
        }
        if (sm.row == 2) { // SMOOTHNESS: rough <-> smooth
            if (k == 'h' || k == 'l' || k == 13 || k == 10 || k == ' ') {
                cfg.border_smooth = !cfg.border_smooth;
                sm.dirty = true;
                sm.status.clear();
            }
            return true;
        }
        if (k == 'h') {
            sm.col = 0;
            return true;
        }
        if (k == 'l') {
            if (sm.row == 0 || color_field(cfg, color_row_of_tab(sm.row), 1)) sm.col = 1;
            return true;
        }
        if ((k == 13 || k == 10) && sm.row == 0) { // THEME | CREATE THEME
            sm.theme_list = themes::load_all();
            const int cur = theme_index(cfg, sm.theme_list);
            if (sm.col == 0) {
                sm.theme_sel = std::max(0, cur);
                sm.theme_ui = 1;
                sm.status.clear();
            } else theme_open_creator(false);
            return true;
        }
        if (k == 13 || k == 10) {
            const std::string* f = color_field(cfg, color_row_of_tab(sm.row), sm.col);
            if (f) {
                sm.editing = true;
                sm.buffer = *f;
                sm.edit.to_end(sm.buffer);
                sm.status.clear();
                set_text_entry(true);
            }
            return true;
        }
        return true;
    }
    return false;
}
