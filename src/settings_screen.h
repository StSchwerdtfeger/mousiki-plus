// The Settings screen's own state and the rules of moving around it: which tab, row and field the cursor is on, the rows the
// tabs list, the unsaved-changes flag, the question shown before leaving, the search's place to come back to and the undo of
// key changes on the REFERENCE tab. It knows nothing of App: App keeps the glue (the values of the rows, config.txt, the
// drawing, the player) and hands it what a rule needs (the number of rows of a tab, the size of a page, the hotkeys).
// Tests: tests/test_settings_screen_rules.cpp (the class alone); tests/test_settings_screen.cpp drives every row through App.
#pragma once

#include "app_settings_tables.h"

#include <chrono>
#include <cstddef>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace mousiki {

class SettingsScreen {
public:
    static constexpr int kTabCount = 6; // Colors, On/Off (GENERAL), Animation (ANIMA/VIZ), Paths, Reference, About App
    static constexpr int kColorsTab = 0, kReferenceTab = 4, kAboutTab = 5;
    static constexpr size_t kKeyUndoDepth = 5; // the REFERENCE tab keeps the last 5 key changes

    // ---- where the cursor is --------------------------------------------------------------------------------------------
    int tab = 0;
    int row = 0; // the selectable row of the tab (0 on every tab switch)
    int col = 0; // the field of a row with more than one (COLORS: foreground / background; a few rows of the other tabs too)
    // which rows the GENERAL / ANIMA tabs list in this App (app_settings_tables.h): mutable, because drawing the screen syncs it
    // with the bars style
    mutable SettingsView view;

    // ---- leaving --------------------------------------------------------------------------------------------------------
    bool dirty = false; // the settings differ from the ones the screen opened with
    // the question on screen: 0 none, 1 "unsaved settings" (ESC), 2 "unsaved theme" (CREATE THEME), 3 "overwrite the theme?",
    // 4 "delete the theme?" (CHOOSE THEME)
    int leave_prompt = 0;
    std::string note; // what enforce_visual_switches() changed on its own after the last edit of a setting
    int order_swap_from = -1; // Viz Order rows: the place the chosen view came from (the row that changed with it)

    // ---- the search ("/", app_settings_search.cpp) ------------------------------------------------------------------------
    // It finds options on every tab by their name, value, description and category; while it is open the highlighted result is
    // the row the cursor stands on (so the live preview follows it); ENTER keeps that place, ESC puts the cursor back.
    struct SetHit {
        int tab = 0, row = 0;
        std::string label, category, value, desc, line; // line: what a result row shows (label, value, place), the text the search marks
        std::string full; // the same with nothing cut: what the highlighted row scrolls (marquee) when line is cut
        bool cut = false; // a label or value was too wide for its column
    };
    struct Search {
        bool active = false;
        std::string query;
        int sel = 0, first = 0;
        int orig_tab = 0, orig_row = 0, orig_col = 0;
        mutable std::vector<SetHit> index; // every option (built when the search opens)
        mutable std::vector<int> hits; // indexes into `index`, best first (for the query)
        mutable std::vector<std::vector<std::pair<size_t, size_t>>> marks; // the matched byte ranges of each shown result's line
        mutable std::string cache_query = "\x01";
        mutable int marq_idx = -1; // the marquee of the highlighted result (restarts when another one is highlighted)
        mutable std::chrono::steady_clock::time_point marq_since{};
    } search;

    // ---- undo of key changes (REFERENCE tab, CTRL+SHIFT+u) -----------------------------------------------------------------
    // An entry is the hotkey map from before the change and the selectable row it concerned (0 = every key was reset).
    using Hotkeys = std::unordered_map<std::string, std::string>;
    struct KeyUndo {
        Hotkeys hotkeys;
        int row = 0;
    };
    std::vector<KeyUndo> key_undo;

    // ---- the rules --------------------------------------------------------------------------------------------------------
    // The screen opens: on the first tab, its first row; nothing changed yet, no question.
    void open();
    // SHIFT+LEFT / RIGHT (dir -1 / +1) and TAB (+1): the previous / next tab, round; the cursor goes to its first row.
    void switch_tab(int dir);
    // UP / DOWN (dir -1 / +1): one row, not past the first or the last (max_row); off the COLORS tab the row's first field is lit.
    void step_row(int dir, int max_row);
    // SHIFT+UP / DOWN: a page (one row less than the rows shown, at least one), within 0 .. max_row; as step_row for the field.
    void page(int dir, int rows_shown, int max_row);
    void jump(int dir, int max_row); // the first / last row
    // UP / DOWN on About App: the text scrolls one row (no fields there).
    // LEFT / RIGHT (dir -1 / +1) on a row with fields of its own (id: the row's SetId, -1 off the GENERAL / ANIMA tabs): Volume
    // Indicator (the look | gradient), Terminal Size (columns | rows | "Set back to default") and Track Buffer (the number | "Set back
    // to default"; both on GENERAL). False for any other row: LEFT / RIGHT change its value then.
    bool step_field(int id, int dir);
    void scroll_text(int dir, int max_row);
    // The cursor to a place (a search result, the search's place before it opened).
    void go_to(int tab_, int row_, int col_);

    // The search opens: it remembers where the cursor was. It closes: ESC (keep false) puts the cursor back there.
    void search_open();
    void search_close(bool keep);

    // A key change is about to happen (the map before it, the row it concerns): kept for undo, the oldest dropped after 5.
    void push_key_undo(const Hotkeys& before, int row_);
    // CTRL+SHIFT+u: the newest entry (taken off), none when there is nothing to undo.
    std::optional<KeyUndo> pop_key_undo();
    // Where the cursor goes after undoing `u` (the hotkeys now are `now`): the row it concerned; for a full reset the first key
    // that comes back (app_settings_ref.h); always a row of the REFERENCE tab's keys or above.
    static int key_undo_row(const KeyUndo& u, const Hotkeys& now);
};

} // namespace mousiki
