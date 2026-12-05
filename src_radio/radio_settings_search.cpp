// The search of the RADIO SETTINGS ("/", SHIFT+7 on a German keyboard): the options of every tab by name, value, category and description.
// The index is made when the search opens (the values are the ones of that moment); the hits of a query are made by settings_search_refilter().
// The player's version is src/app_settings_search.cpp; the key handling is RadioApp::key_settings_search (radio_app_keys_settings.cpp), the
// list is drawn by build_settings_impl (radio_ui_b.cpp).
#include "radio_ui_internal.h"
#include "help_search.h"
#include "utf8_util.h"
#include <algorithm>

namespace mousiki::radio::detail {

namespace {
std::string pad_to(const std::string& s, int w) {
    const int d = display_width(s);
    return d >= w ? s : s + std::string(static_cast<size_t>(w - d), ' ');
}
std::string squeeze(const std::string& s) {   // "INACTIVE  FG" -> "INACTIVE FG"
    std::string o;
    for (char ch : s) {
        if (ch == ' ' && !o.empty() && o.back() == ' ') continue;
        o += ch;
    }
    while (!o.empty() && o.back() == ' ') o.pop_back();
    return o;
}
// "INACTIVE  FG" + "BG" -> "INACTIVE BG" (so the two cells of a row have names that differ); "TOP" + "BOTTOM" -> "BOTTOM"
std::string bg_label(const std::string& first, const std::string& second) {
    std::string f = squeeze(first);
    if (f.size() > 3 && f.compare(f.size() - 3, 3, " FG") == 0) return f.substr(0, f.size() - 2) + second;
    return squeeze(second);
}
}  // namespace

std::vector<SetHit> settings_search_index(const RadioSettings& c, const ModeKeys& mk) {
    std::vector<SetHit> out;
    auto add = [&](int tab, int row, int col, const std::string& label, const std::string& value, const std::string& category, const std::string& desc) {
        SetHit h;
        h.tab = tab;
        h.row = row;
        h.col = col;
        h.cut = display_width(label) > 25 || display_width(value) > 13;
        const std::string where = std::string(kSettingsTabs[tab]) + (category.empty() ? std::string() : " / " + category);
        h.line = pad_to(display_width(label) > 25 ? truncate_str(label, 25) : label, 26) +
            pad_to(display_width(value) > 13 ? truncate_str(value, 13) : value, 14) + where;
        h.full = label + "   " + (value.empty() ? std::string() : value + "   ") + where;
        h.desc = desc;
        out.push_back(std::move(h));
    };
    // COLORS: THEME, SMOOTHNESS and the colour cells
    add(0, 0, 0, "THEME", "", "", "Pick a ready-made colour scheme or create your own theme");
    add(0, 2, 0, "SMOOTHNESS", c.border_smooth ? "smooth" : "rough", "", "How the colour of the frame runs from top to bottom: smooth or rough");
    {
        std::string group;
        for (int r = 0; r < kColorRowCount; ++r) {
            const ColorRowSpec& sp = kColorRows[r];
            if (sp.group && *sp.group) group = sp.group;
            for (int col = 0; col < 2; ++col) {
                const char* lab = col == 0 ? sp.label1 : sp.label2;
                if (!lab) continue;
                const std::string* v = color_field(c, r, col);
                add(0, tab_row_of_color(r), col, squeeze(group + " " + (col == 1 ? bg_label(sp.label1, lab) : std::string(lab))),
                    v && !v->empty() ? *v : std::string("-"), "", "Colour of this element (a palette number 0-255; empty or 0 = the terminal's own colour)");
            }
        }
    }
    // GENERAL and ANIMA/VIZ
    rs_set_hifi_rows(c.bars_style == 1);
    for (int tab = 1; tab <= 2; ++tab) {
        std::string cat;
        int row = 0;
        for (const SettingsLine& L : rs_layout(tab)) {
            if (L.header) {
                if (L.text[0]) cat = L.text;
                continue;
            }
            add(tab, row, 0, L.text, rs_row_value(c, tab, row), cat, settings_row_description(L.id));
            ++row;
        }
    }
    // PATHS
    for (int r = 0; r < kPathRowCount; ++r) {
        std::string v;
        if (path_row_is_bool(r)) v = c.download_same_as_player ? "ON" : "OFF";
        else {
            const std::string* t = path_row_text(c, r);
            v = t && !t->empty() ? *t : std::string("(default)");
        }
        add(3, r, 0, kPathRows[r], v, "", "A folder of the radio");
    }
    // REFERENCE: the keys (row 0 is "Reset All Keys To Default")
    add(4, 0, 0, "Reset All Keys To Default", "", "REFERENCE", "Puts every key back to its default (CTRL+SHIFT+u takes it back)");
    {
        std::string cat;
        for (int i = 0; i < kKeyActionCount; ++i) {
            if (kKeyActions[i].header) cat = kKeyActions[i].header;
            add(4, i + 1, 0, kKeyActions[i].label, pretty_key(key_binding(c, i), mk), cat, std::string("Key of the command ") + kKeyActions[i].id);
        }
    }
    return out;
}

void settings_search_refilter(SettingsSearch& S) {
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
            helpsearch::Hit m = helpsearch::match(
                words, h.line + (h.cut ? "  " + h.full : std::string()) + "  " + h.desc);   // (the description is searched, only the line is shown)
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
    S.first = 0;
}

}  // namespace mousiki::radio::detail
