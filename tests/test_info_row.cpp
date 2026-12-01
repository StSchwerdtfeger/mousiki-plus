// The info row at the bottom of the main screen: its text, its priority and the fleeting entry-point tips (src/info_row.*).
#include "test_framework.h"
#include "info_row.h"
#include "terminal_ui.h"

#include <string>
#include <vector>

using namespace muisc;

static InfoRowInput track_in() {
    InfoRowInput in;
    in.title = "Weightless";
    in.artist = "Marconi Union";
    in.duration_sec = 462;
    in.is_track = true;
    in.lock_key = "!";
    return in;
}

TEST(info_row_shows_title_artist_and_length) {
    CHECK_EQ(info_row_text(track_in(), 80), std::string("Weightless \xc2\xb7 Marconi Union \xc2\xb7 07:42"));
}

TEST(info_row_unknown_length_and_missing_artist) {
    InfoRowInput in = track_in();
    in.duration_sec = -1;
    const std::string with_artist = info_row_text(in, 80);
    CHECK(with_artist.size() >= 5 && with_artist.compare(with_artist.size() - 5, 5, "--:--") == 0);
    in.artist = "";
    CHECK_EQ(info_row_text(in, 80), std::string("Weightless \xc2\xb7 --:--"));
}

TEST(info_row_is_never_wider_than_the_terminal) {
    InfoRowInput in = track_in();
    std::string wide;
    for (int i = 0; i < 200; ++i) wide += "\xe3\x81\x82";   // あ, double width
    in.title = wide;
    in.artist = "A very long artist name that goes on and on";
    for (int w : {1, 2, 3, 10, 40}) CHECK(display_width(info_row_text(in, w)) <= w);
    CHECK_EQ(info_row_text(in, 0), std::string());
}

TEST(info_row_blank_when_not_a_track_and_when_disabled) {
    InfoRowInput in = track_in();
    in.is_track = false;
    CHECK_EQ(info_row_text(in, 80), std::string());
    in = track_in();
    in.enabled = false;
    CHECK_EQ(info_row_text(in, 80), std::string());
}

TEST(info_row_search_mode_lists_the_prefixes) {
    InfoRowInput in = track_in();
    in.search_mode = true;
    in.queue_focused = true;
    in.tip = "Tip: something";
    const std::string t = info_row_text(in, 300);
    for (const char* p : {"/y:", "/sc:", "/b:", "/p:", "/f:", "/c:", "ESC"}) CHECK(t.find(p) != std::string::npos);
    CHECK(t.find("Tip:") == std::string::npos);
    CHECK(t.find("locked") == std::string::npos);
}

TEST(info_row_lock_hint_explains_locked_and_unlocked) {
    InfoRowInput in = track_in();
    in.queue_focused = true;
    in.queue_locked = true;
    std::string t = info_row_text(in, 300);
    CHECK(t.find("locked") != std::string::npos);
    CHECK(t.find("end of the queue") != std::string::npos);
    CHECK(t.find("[!]") != std::string::npos);
    in.queue_locked = false;
    t = info_row_text(in, 300);
    CHECK(t.find("unlocked") != std::string::npos);
    CHECK(t.find("leaves") != std::string::npos);
}

TEST(info_row_lock_hint_lasts_four_seconds_after_the_toggle) {
    InfoRowInput in = track_in();
    in.queue_focused = false;
    in.ms_since_lock_toggle = 3000;
    CHECK(info_row_text(in, 300).find("locked") != std::string::npos);
    in.ms_since_lock_toggle = 4001;
    CHECK(info_row_text(in, 300).find("locked") == std::string::npos);
    CHECK_EQ(info_row_text(in, 300), std::string("Weightless \xc2\xb7 Marconi Union \xc2\xb7 07:42"));   // back to the track info
}

TEST(info_row_priority_tip_over_info) {
    InfoRowInput in = track_in();
    in.tip = "Tip: [W] opens the help wizard";
    CHECK_EQ(info_row_text(in, 300), std::string("Tip: [W] opens the help wizard"));
}

TEST(fleeting_tips_schedule) {
    FleetingTips tips({"A", "B"});
    CHECK_EQ(tips.tip_at(0, false), std::string("A"));
    CHECK_EQ(tips.tip_at(4999, false), std::string("A"));
    CHECK_EQ(tips.tip_at(5000, false), std::string());
    CHECK_EQ(tips.tip_at(120000, false), std::string("B"));
    CHECK_EQ(tips.tip_at(240000, false), std::string("A"));
    CHECK_EQ(tips.tip_at(1000, true), std::string());
    CHECK_EQ(FleetingTips({}).tip_at(0, false), std::string());
}

TEST(fleeting_tips_use_the_real_entry_points) {
    // The fake key_of answers with the action name without its "HKey" prefix, so any action name left unresolved is visible.
    auto key_of = [](const std::string& action, const std::string&) { return "<" + action.substr(4) + ">"; };
    const std::vector<std::string> tips = default_tips(key_of);
    CHECK(tips.size() >= 5);
    bool wizard = false, menus = false, cheat = false, settings = false, queue = false;
    for (const std::string& t : tips) {
        CHECK(t.find("Tip:") == 0);
        CHECK(t.find("HKey") == std::string::npos);
        wizard |= t.find("<Wizard>") != std::string::npos;
        menus |= t.find("<Menus>") != std::string::npos;
        cheat |= t.find("<Cheatsheet>") != std::string::npos;
        settings |= t.find("<Setting>") != std::string::npos;
        queue |= t.find("<QueueOverlay>") != std::string::npos;
    }
    CHECK(wizard && menus && cheat && settings && queue);
}

TEST(space_toggles_play_only_when_unbound) {
    CHECK(space_toggles_play(' ', false, ""));
    CHECK(!space_toggles_play(' ', false, "HKeyFoo"));
    CHECK(!space_toggles_play('x', false, ""));
    CHECK(!space_toggles_play(' ', true, ""));
}
