// The Settings screen's state and the rules of moving around it (see settings_screen.h).
#include "settings_screen.h"

#include "app_settings_ref.h"

#include <algorithm>

namespace mousiki {

void SettingsScreen::open() {
    go_to(0, 0, 0);
    dirty = false;
    leave_prompt = 0;
}

void SettingsScreen::switch_tab(int dir) {
    tab = (tab + (dir < 0 ? kTabCount - 1 : 1)) % kTabCount;
    row = 0;
    col = 0;
}

void SettingsScreen::step_row(int dir, int max_row) {
    if (dir < 0) {
        if (row > 0) --row;
    } else if (row < max_row) ++row;
    if (tab != kColorsTab) col = 0;
}

void SettingsScreen::page(int dir, int rows_shown, int max_row) {
    const int step = std::max(1, rows_shown - 1);
    row = std::clamp(row + (dir < 0 ? -step : step), 0, max_row);
    if (tab != kColorsTab) col = 0;
}

void SettingsScreen::jump(int dir, int max_row) {
    row = dir < 0 ? 0 : std::max(0, max_row);
    if (tab != kColorsTab) col = 0;
}

void SettingsScreen::scroll_text(int dir, int max_row) {
    if (dir < 0) {
        if (row > 0) --row;
    } else if (row < max_row) ++row;
}

bool SettingsScreen::step_field(int id, int dir) {
    if (id == kSidVolIndicator && (tab == 1 || tab == 2)) col = dir > 0 ? 1 : 0;
    else if (id == kSidTermSize && tab == 1) col = std::clamp(col + (dir > 0 ? 1 : -1), 0, 2);
    else if (id == kSidTrackBuffer && tab == 1) col = dir > 0 ? 1 : 0;
    else return false;
    return true;
}

void SettingsScreen::go_to(int tab_, int row_, int col_) {
    tab = tab_;
    row = row_;
    col = col_;
}

void SettingsScreen::search_open() {
    search = Search{};
    search.active = true;
    search.orig_tab = tab;
    search.orig_row = row;
    search.orig_col = col;
}

void SettingsScreen::search_close(bool keep) {
    if (!keep) go_to(search.orig_tab, search.orig_row, search.orig_col);
    search.active = false;
    search.index.clear();
    search.hits.clear();
    search.marks.clear();
    search.cache_query = "\x01";
}

void SettingsScreen::push_key_undo(const Hotkeys& before, int row_) {
    key_undo.push_back({before, row_});
    if (key_undo.size() > kKeyUndoDepth) key_undo.erase(key_undo.begin());
}

std::optional<SettingsScreen::KeyUndo> SettingsScreen::pop_key_undo() {
    if (key_undo.empty()) return std::nullopt;
    KeyUndo u = key_undo.back();
    key_undo.pop_back();
    return u;
}

int SettingsScreen::key_undo_row(const KeyUndo& u, const Hotkeys& now) {
    int where = u.row;
    if (where == 0) { // a full reset: go to the first key that comes back
        for (int i = 0; i < kRefRowCount; ++i) {
            auto a = u.hotkeys.find(kRefRows[i].action);
            auto b = now.find(kRefRows[i].action);
            const std::string va = a == u.hotkeys.end() ? "" : a->second, vb = b == now.end() ? "" : b->second;
            if (va != vb) {
                where = kRefStart + i;
                break;
            }
        }
    }
    return std::clamp(where, 0, kRefEnd - 1);
}

} // namespace mousiki
