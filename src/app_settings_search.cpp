// The search of the Settings screen ("/", SHIFT+7 on a German keyboard): options of every tab by name, value, description and category.
// While the search is open the highlighted result is the place the screen's tab and row cursor stand on, so the preview / description box
// of GENERAL and ANIMA/VIZ follows it; ENTER keeps that place (the option is hovered on its own tab), ESC puts the cursor back.
#include "app.h"
#include "app_settings_shared.h"
#include "app_settings_tables.h"
#include "app_settings_ref.h"
#include "help_search.h"
#include "text_edit.h"
#include "utf8_util.h"
#include <algorithm>
#include <functional>
#include <sstream>

namespace mousiki {

namespace {
const char* const kSearchTabNames[] = {"COLORS", "GENERAL", "ANIMA/VIZ", "PATHS", "REFERENCE", "ABOUT APP"};
std::string pad_to(const std::string& s, int w) {
    const int d = display_width(s);
    return d >= w ? s : s + std::string(static_cast<size_t>(w - d), ' ');
}
}  // namespace

std::vector<App::SetHit> App::settings_search_build_index() {
    sscreen_.view.hifi = settings_.bars_style == 1;
    std::vector<SetHit> out;
    const int keep_tab = sscreen_.tab;
    auto add = [&](int tab, int row, const std::string& label, const std::string& category, const std::string& desc) {
        sscreen_.tab = tab;   // (settings_get_value() reads the tab it is on)
        SetHit h;
        h.tab = tab;
        h.row = row;
        h.label = label;
        h.category = category;
        h.value = settings_get_value(row, 0);
        if (h.value == "0" && tab == 1 && settings_item_id(sscreen_.view, 1, row) == kSidTermSize) h.value = "off";
        h.desc = desc;
        // (the columns are 26 and 14 wide: what is wider is cut with "..." there, and the highlighted result scrolls its whole text)
        h.cut = display_width(label) > 25 || display_width(h.value) > 13;
        const std::string where = std::string(kSearchTabNames[tab]) + " / " + category;
        h.line = pad_to(display_width(label) > 25 ? truncate_str(label, 25) : label, 26) +
            pad_to(display_width(h.value) > 13 ? truncate_str(h.value, 13) : h.value, 14) + where;
        h.full = label + "   " + (h.value.empty() ? std::string() : h.value + "   ") + where;
        out.push_back(std::move(h));
    };
    // COLORS: THEME, SMOOTHNESS and the colour rows
    {
        static const char* grp[22] = {"BORDER_COLOR", "DISK",   "METADATA",  "VIZ",    "PROGRESS_BAR", "SEARCH", "SEARCH INACTIVE", "LIST",
                                      "LIST",         "LIST",   "QUEUE",     "QUEUE",  "QUEUE",        "LYRICS", "LYRICS",          "LYRICS",
                                      "HEADER",       "LEGEND", "TAB_NAMES", "CHANGE", "FOCUS",        "INFO"};
        static const char* l1n[22] = {"top",     "top",    "key",         "left",    "played", "foreground",    "foreground",  "inactive",
                                      "playing", "cursor", "inactive",    "playing", "cursor", "inactive line", "active line", "active word",
                                      "text",    "keys",   "current tab", "text",    "colour", "colour"};
        add(0, 0, "THEME", "COLORS", "Pick a ready-made colour scheme or create your own theme");
        add(0, 2, "SMOOTHNESS", "COLORS", "How the colour of the frame runs from top to bottom: smooth or rough");
        for (int i = 0; i < 22; ++i)
            add(0, tab_row_of_color(i), std::string(grp[i]) + " " + l1n[i], "COLORS", "Colour (foreground and background) of this element");
    }
    // GENERAL / ANIMA/VIZ
    for (int tab = 1; tab <= 2; ++tab) {
        std::string cat;
        int row = 0;
        for (const SetLine& L : settings_layout(sscreen_.view, tab)) {
            if (L.header) {
                cat = L.text;
                continue;
            }
            add(tab, row, L.text, cat, settings_row_description(L.id, settings_));
            ++row;
        }
    }
    // PATHS: one entry per kind of folder
    {
        sscreen_.tab = 3;
        std::string head;
        std::string last;
        for (const PathRow& r : build_path_rows()) {
            if (r.kind == PathRow::Kind::Header) {
                head = r.label;
                continue;
            }
            if (r.kind != PathRow::Kind::Path || r.sel < 0) continue;
            std::string name = r.label && *r.label ? std::string(r.label) : head;
            if (name.empty() || name == last) continue;
            last = name;
            add(3, r.sel, name, "PATHS", "A folder: " + name);
        }
    }
    // REFERENCE: the keys
    {
        std::string cat;
        for (int i = 0; i < kRefRowCount; ++i) {
            if (kRefRows[i].header) cat = kRefRows[i].header;
            add(4, kRefStart + i, kRefRows[i].label, "REFERENCE / " + cat, std::string("Key of the command ") + kRefRows[i].action);
        }
    }
    sscreen_.tab = keep_tab;
    return out;
}

void App::settings_search_open() {
    sscreen_.search_open();
    sscreen_.search.index = settings_search_build_index();
    edit_owner_.clear();
    force_redraw_ = true;
}

void App::settings_search_close(bool keep) {
    sscreen_.search_close(keep);
    edit_owner_.clear();
    force_redraw_ = true;
}

void App::settings_search_follow() {
    // the hits of the query are made by the renderer; the key handler asks for them the same way
    std::ostringstream none;
    settings_search_paint(none, 0, 0, [](int) { return std::string(); });
    if (sscreen_.search.hits.empty()) {
        sscreen_.go_to(sscreen_.search.orig_tab, sscreen_.search.orig_row, sscreen_.search.orig_col);
        return;
    }
    const int n = static_cast<int>(sscreen_.search.hits.size());
    const SetHit& h = sscreen_.search.index[static_cast<size_t>(sscreen_.search.hits[static_cast<size_t>(std::clamp(sscreen_.search.sel, 0, n - 1))])];
    sscreen_.go_to(h.tab, h.row, 0);
}

void App::settings_search_key(int key) {
    const bool arrow = last_key_was_arrow();
    const int n = static_cast<int>(sscreen_.search.hits.size());
    if (!arrow && key == 27) {   // ESC clears the query first, then leaves the search
        if (!sscreen_.search.query.empty()) {
            sscreen_.search.query.clear();
            sscreen_.search.sel = sscreen_.search.first = 0;
            edit_owner_.clear();
            settings_search_follow();
        } else settings_search_close(false);
        return;
    }
    if (!arrow && (key == '\r' || key == '\n')) {
        if (n > 0) {
            settings_search_follow();
            settings_search_close(true);
            status_line_ = "found it: " + std::string(kSearchTabNames[std::clamp(sscreen_.tab, 0, 5)]) + " tab";
        }
        return;
    }
    if (arrow && (key == 'A' || key == 'B')) {
        const int step = nav_jump(5);
        sscreen_.search.sel = std::clamp(sscreen_.search.sel + (key == 'B' ? step : -step), 0, std::max(0, n - 1));
        settings_search_follow();
        return;
    }
    edit_focus("settings-search", sscreen_.search.query);
    if (edit_text_key(sscreen_.search.query, edit_caret_, edit_anchor_, key, 60, nullptr)) {
        sscreen_.search.sel = sscreen_.search.first = 0;
        settings_search_follow();
    }
}

void App::settings_search_paint(std::ostringstream& frame, int W, int MAX_Y, const std::function<std::string(int)>& B) const {
    SettingsSearch& S = const_cast<SettingsSearch&>(sscreen_.search);
    // ----- the hits of the query -----
    if (S.cache_query != S.query) {
        S.cache_query = S.query;
        S.hits.clear();
        S.marks.clear();
        const std::vector<std::string> words = helpsearch::split_words(S.query);
        struct Res {
            int idx;
            helpsearch::Hit hit;
        };
        std::vector<Res> res;
        if (!words.empty()) {
            for (size_t i = 0; i < S.index.size(); ++i) {
                const SetHit& h = S.index[i];
                const std::string doc = h.line + (h.cut ? "  " + h.full : std::string()) + "  " +
                    h.desc;   // (the description is searched, only the line is shown; a cut label is searched whole)
                helpsearch::Hit m = helpsearch::match(words, doc);
                if (helpsearch::worth_showing(m)) res.push_back({static_cast<int>(i), std::move(m)});
            }
            std::stable_sort(res.begin(), res.end(), [](const Res& a, const Res& b) { return helpsearch::better(a.hit, b.hit); });
            if (res.size() > 200) res.resize(200);
        }
        for (const Res& r : res) {
            S.hits.push_back(r.idx);
            std::vector<std::pair<size_t, size_t>> mk;
            for (const auto& g : r.hit.ranges) mk.emplace_back(g.from, g.to);
            S.marks.push_back(std::move(mk));
        }
        S.sel = std::clamp(S.sel, 0, std::max(0, static_cast<int>(S.hits.size()) - 1));
    }
    if (W <= 0) return;   // (the key handler only wanted the hits)

    const std::string R = "\x1b[0m";
    const int listw = W >= 107 ? 66 : std::max(10, W - 4);   // (the preview box starts at column 71)
    const int visible = std::max(1, MAX_Y - 3);
    int y = 3;
    auto bars = [&](int row) { frame << "\x1b[" << row << ";1H" << B(row) << "│" << R << "\x1b[" << row << ";" << W << "H" << B(row) << "│" << R; };
    auto put = [&](int row, int x, const std::string& text) { frame << "\x1b[" << row << ";" << x << "H" << text; };
    // the query
    bars(y);
    {
        const std::string label = "Search: ";
        const bool mine = edit_owner_ == "settings-search";
        const size_t cc = mine ? std::min(edit_caret_, S.query.size()) : S.query.size();
        const size_t aa = mine ? std::min(edit_anchor_, S.query.size()) : S.query.size();
        const EditPaint p = paint_edit_field(S.query, cc, aa, std::max(4, listw - display_width(label) - 1), "", true);
        put(y, 3, header_sgr(settings_) + label + R + p.s);
    }
    ++y;
    // how many
    bars(y);
    {
        int full = 0;
        const std::vector<std::string> words = helpsearch::split_words(S.query);
        std::string info;
        if (words.empty()) info = "Type what you look for: an option, a word of its description, a key ...";
        else if (S.hits.empty()) info = "Nothing found. Try fewer or other words.";
        else info = std::to_string(S.hits.size()) + (S.hits.size() == 1 ? " option" : " options") + " -- ENTER goes to the highlighted one";
        (void)full;
        put(y, 3, legend_sgr(settings_) + truncate_str(info, listw) + R);
    }
    ++y;
    bars(y);
    ++y;
    // the results
    const int room = std::max(1, 3 + visible - y);
    const int n = static_cast<int>(S.hits.size());
    S.first = std::clamp(S.first, 0, std::max(0, n - 1));
    if (S.sel < S.first) S.first = S.sel;
    if (S.sel >= S.first + room) S.first = S.sel - room + 1;
    const std::string mark_sgr = header_sgr(settings_) + "\x1b[4m";
    const std::string cursor_sgr = ansi_for(settings_.list_cursor_color, false) + bg_ansi_for(settings_.list_cursor_bg_color);
    for (int i = S.first; i < n && y < 3 + visible; ++i, ++y) {
        bars(y);
        const SetHit& h = S.index[static_cast<size_t>(S.hits[static_cast<size_t>(i)])];
        const int avail = listw - 2;
        const bool over = h.cut || display_width(h.line) > avail;
        const bool sel = i == S.sel;
        // too wide: the highlighted result scrolls its whole text, the others end in "..."
        const bool scrolls = sel && over;
        const std::string shown = scrolls ? marquee_or_truncate(h.full, avail, S.hits[static_cast<size_t>(i)], S.marq_idx, S.marq_since)
                                          : (display_width(h.line) > avail ? truncate_str(h.line, avail) : h.line);
        const size_t shown_limit = scrolls
            ? 0
            : (display_width(h.line) > avail ? (shown.size() >= 3 ? shown.size() - 3 : 0) : shown.size());   // (no marks on a scrolling text or on the dots)
        std::string painted;
        size_t pos = 0;
        for (const auto& g : S.marks[static_cast<size_t>(i)]) {
            if (g.first >= shown_limit) continue;
            const size_t a = g.first, b = std::min(g.second, shown_limit);
            if (a < pos) continue;
            painted += shown.substr(pos, a - pos) + mark_sgr + shown.substr(a, b - a) + R;
            pos = b;
        }
        painted += shown.substr(pos);
        put(y, 3, (sel ? cursor_sgr + "▶ " + R : std::string("  ")) + painted);
    }
    for (; y < MAX_Y; ++y) bars(y);
    // the live preview / description of the highlighted option (GENERAL and ANIMA/VIZ rows)
    if (n > 0 && (sscreen_.tab == 1 || sscreen_.tab == 2)) settings_preview_draw(frame, W, MAX_Y, sscreen_.tab, B);
    else settings_preview_end();
}

}  // namespace mousiki
