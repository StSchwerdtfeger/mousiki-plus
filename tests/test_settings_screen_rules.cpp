// The rules of the Settings screen's own state (src/settings_screen.h): tabs, rows, pages, the search's place, the undo of key
// changes. No App: the class is handed what a rule needs. (tests/test_settings_screen.cpp drives every row through App.)
#include "app_settings_ref.h"
#include "settings_screen.h"
#include "test_framework.h"

namespace mousiki {

TEST(settings_screen_opens_on_the_first_row_with_nothing_changed) {
    SettingsScreen s;
    s.go_to(3, 7, 1);
    s.dirty = true;
    s.leave_prompt = 1;
    s.open();
    CHECK_EQ(s.tab, 0);
    CHECK_EQ(s.row, 0);
    CHECK_EQ(s.col, 0);
    CHECK(!s.dirty);
    CHECK_EQ(s.leave_prompt, 0);
}

TEST(settings_screen_tabs_go_round_and_start_at_the_top) {
    SettingsScreen s;
    s.go_to(2, 9, 1);
    s.switch_tab(1);
    CHECK_EQ(s.tab, 3);
    CHECK_EQ(s.row, 0);
    CHECK_EQ(s.col, 0);
    s.go_to(SettingsScreen::kAboutTab, 4, 0);
    s.switch_tab(1); // the last tab: the first comes next
    CHECK_EQ(s.tab, 0);
    s.switch_tab(-1); // and back round
    CHECK_EQ(s.tab, SettingsScreen::kAboutTab);
    for (int i = 0; i < SettingsScreen::kTabCount; ++i) s.switch_tab(-1);
    CHECK_EQ(s.tab, SettingsScreen::kAboutTab); // a whole round
}

TEST(settings_screen_rows_stop_at_the_ends) {
    SettingsScreen s;
    s.go_to(1, 0, 1);
    s.step_row(-1, 10); // already the first row
    CHECK_EQ(s.row, 0);
    CHECK_EQ(s.col, 0); // off the COLORS tab a move lights the row's first field
    s.go_to(1, 10, 0);
    s.step_row(1, 10); // already the last
    CHECK_EQ(s.row, 10);
    s.go_to(1, 12, 0); // past the end (the list shrank): DOWN does not pull it back, UP steps
    s.step_row(1, 10);
    CHECK_EQ(s.row, 12);
    s.step_row(-1, 10);
    CHECK_EQ(s.row, 11);
}

TEST(settings_screen_colors_keep_the_field_on_a_move) {
    SettingsScreen s;
    s.go_to(SettingsScreen::kColorsTab, 3, 1); // the background field of a colour row
    s.step_row(1, 20);
    CHECK_EQ(s.row, 4);
    CHECK_EQ(s.col, 1);
    s.page(1, 10, 20);
    CHECK_EQ(s.col, 1);
}

TEST(settings_screen_a_page_is_one_row_less_than_shown) {
    SettingsScreen s;
    s.go_to(2, 0, 1);
    s.page(1, 10, 100);
    CHECK_EQ(s.row, 9);
    CHECK_EQ(s.col, 0);
    s.page(1, 10, 12); // not past the last row
    CHECK_EQ(s.row, 12);
    s.page(-1, 10, 12);
    CHECK_EQ(s.row, 3);
    s.page(-1, 10, 12); // not before the first
    CHECK_EQ(s.row, 0);
    s.page(1, 1, 12); // a screen of one row still moves by one
    CHECK_EQ(s.row, 1);
}

TEST(settings_screen_about_scrolls_without_fields) {
    SettingsScreen s;
    s.go_to(SettingsScreen::kAboutTab, 0, 0);
    s.scroll_text(-1, 5);
    CHECK_EQ(s.row, 0);
    for (int i = 0; i < 9; ++i) s.scroll_text(1, 5);
    CHECK_EQ(s.row, 5);
}

TEST(settings_screen_left_right_go_through_a_rows_fields) {
    SettingsScreen s;
    s.go_to(1, 4, 0);
    CHECK(s.step_field(kSidTermSize, 1));
    CHECK_EQ(s.col, 1); // the rows
    CHECK(s.step_field(kSidTermSize, 1));
    CHECK_EQ(s.col, 2); // "Set back to default"
    CHECK(s.step_field(kSidTermSize, 1));
    CHECK_EQ(s.col, 2); // not past it
    s.step_field(kSidTermSize, -1);
    s.step_field(kSidTermSize, -1);
    s.step_field(kSidTermSize, -1);
    CHECK_EQ(s.col, 0);
    CHECK(s.step_field(kSidTrackBuffer, 1));
    CHECK_EQ(s.col, 1);
    CHECK(s.step_field(kSidTrackBuffer, 1));
    CHECK_EQ(s.col, 1); // two fields only
    s.go_to(2, 3, 0);
    CHECK(s.step_field(kSidVolIndicator, 1)); // on either tab
    CHECK_EQ(s.col, 1);
    CHECK(!s.step_field(kSidTermSize, 1)); // Terminal Size is a GENERAL row only
    CHECK(!s.step_field(kSidDisk, 1)); // a row of one field: LEFT / RIGHT change the value
    CHECK(!s.step_field(-1, 1));
}

TEST(settings_screen_search_comes_back_or_keeps_the_place) {
    SettingsScreen s;
    s.go_to(1, 6, 1);
    s.search_open();
    CHECK(s.search.active);
    s.search.hits = {1, 2};
    s.go_to(3, 2, 0); // a result the cursor follows
    s.search_close(false); // ESC: back where it was
    CHECK(!s.search.active);
    CHECK(s.search.hits.empty());
    CHECK_EQ(s.tab, 1);
    CHECK_EQ(s.row, 6);
    CHECK_EQ(s.col, 1);
    s.search_open();
    s.go_to(3, 2, 0);
    s.search_close(true); // ENTER: stays on the result
    CHECK_EQ(s.tab, 3);
    CHECK_EQ(s.row, 2);
    s.search_open(); // a new search starts empty
    CHECK(s.search.query.empty());
    CHECK_EQ(s.search.orig_tab, 3);
}

TEST(settings_screen_keeps_the_last_five_key_changes) {
    SettingsScreen s;
    for (int i = 1; i <= 7; ++i) s.push_key_undo({{"HKeyPlay", std::to_string(i)}}, kRefStart);
    CHECK_EQ(s.key_undo.size(), SettingsScreen::kKeyUndoDepth);
    auto u = s.pop_key_undo();
    CHECK(u.has_value());
    CHECK_EQ(u->hotkeys.at("HKeyPlay"), std::string("7")); // the newest first
    for (int i = 0; i < 4; ++i) CHECK(s.pop_key_undo().has_value());
    CHECK(!s.pop_key_undo().has_value()); // the two oldest were dropped
}

TEST(settings_screen_key_undo_goes_to_the_row_that_comes_back) {
    // one key: its own row
    SettingsScreen::KeyUndo one{{}, kRefStart + 3};
    CHECK_EQ(SettingsScreen::key_undo_row(one, {}), kRefStart + 3);
    // a full reset (row 0): the first key whose value comes back
    SettingsScreen::Hotkeys before, now;
    for (int i = 0; i < kRefRowCount; ++i) before[kRefRows[i].action] = now[kRefRows[i].action] = "x";
    before[kRefRows[2].action] = "changed";
    before[kRefRows[5].action] = "changed too";
    SettingsScreen::KeyUndo all{before, 0};
    CHECK_EQ(SettingsScreen::key_undo_row(all, now), kRefStart + 2);
    // a full reset that changed nothing: the reset row itself
    SettingsScreen::KeyUndo none{now, 0};
    CHECK_EQ(SettingsScreen::key_undo_row(none, now), 0);
    // a row past the keys (cannot happen from the screen) is kept on the last key
    SettingsScreen::KeyUndo far{{}, kRefEnd + 4};
    CHECK_EQ(SettingsScreen::key_undo_row(far, {}), kRefEnd - 1);
}

} // namespace mousiki
