// The info row at the bottom of the main screen: its text, its priority, the marquee and the timing of the track's information and
// of the legend (src/info_row.*).
#include "test_framework.h"
#include "info_row.h"
#include "terminal_ui.h"

#include <string>
#include <vector>

using namespace muisc;

static const char* kDot = " \xc2\xb7 ";

static InfoRowInput track_in() {
    InfoRowInput in;
    in.title = "Weightless";
    in.artist = "Marconi Union";
    in.year = "2011";
    in.genre = "Ambient";
    in.format = "FLAC";
    in.duration_sec = 462;
    in.is_track = true;
    in.lock_key = "!";
    in.legend = "[<] Menu Index";
    return in;
}

static std::string full_text() {
    return std::string("Weightless") + kDot + "Marconi Union" + kDot + "2011" + kDot + "Ambient" + kDot + "FLAC" + kDot + "07:42";
}

TEST(info_row_shows_title_artist_year_genre_format_and_time) {
    CHECK_EQ(info_row_text(track_in(), 120), full_text());
}

TEST(info_row_leaves_out_what_is_not_known) {
    InfoRowInput in = track_in();
    in.year = ""; in.genre = "-"; in.format = "";
    in.duration_sec = -1;
    CHECK_EQ(info_row_text(in, 120), std::string("Weightless") + kDot + "Marconi Union" + kDot + "--:--");
    in.artist = "";
    CHECK_EQ(info_row_text(in, 120), std::string("Weightless") + kDot + "--:--");
}

TEST(info_row_is_never_wider_than_the_terminal) {
    InfoRowInput in = track_in();
    std::string wide;
    for (int i = 0; i < 200; ++i) wide += "\xe3\x81\x82";   // double width
    in.title = wide;
    for (int64_t ms : {0, 500, 1500, 4000, 9000, 30000})
        for (int w : {1, 2, 3, 10, 40}) { in.ms_since_change = ms; CHECK(display_width(info_row_text(in, w)) <= w); }
    CHECK_EQ(info_row_text(in, 0), std::string());
    in.scroll = false;
    in.ms_since_change = 1000;
    CHECK(display_width(info_row_text(in, 40)) <= 40);
}

TEST(info_row_track_information_gives_way_to_the_legend_and_then_to_nothing) {
    InfoRowInput in = track_in();
    in.ms_since_change = 2499;
    CHECK_EQ(info_row_text(in, 120), full_text());
    in.ms_since_change = 2500;
    CHECK_EQ(info_row_text(in, 120), std::string("[<] Menu Index"));
    in.ms_since_change = 2500 + 4999;
    CHECK_EQ(info_row_text(in, 120), std::string("[<] Menu Index"));
    in.ms_since_change = 2500 + 5000;
    CHECK_EQ(info_row_text(in, 120), std::string());
    in.enabled = false;
    in.ms_since_change = 0;
    CHECK_EQ(info_row_text(in, 120), std::string());
}

TEST(info_row_a_folder_or_playlist_row_shows_only_the_legend) {
    InfoRowInput in = track_in();
    in.is_track = false;
    in.ms_since_change = 0;
    CHECK_EQ(info_row_text(in, 120), std::string("[<] Menu Index"));
    in.ms_since_change = 5000;
    CHECK_EQ(info_row_text(in, 120), std::string());
}

TEST(info_row_a_text_that_is_too_wide_scrolls_and_is_shown_whole_at_least_twice) {
    InfoRowInput in = track_in();
    const int w = 30;
    CHECK(display_width(full_text()) > w);
    CHECK(info_hover_ms(in, w) > 2500 + 2 * 1000);
    const int64_t hover = info_hover_ms(in, w);
    // the start is held, then the text moves
    const std::string a = info_row_text(in, w);
    in.ms_since_change = 900;
    CHECK_EQ(info_row_text(in, w), a);
    in.ms_since_change = 3000;
    CHECK(info_row_text(in, w) != a);
    CHECK_EQ(display_width(info_row_text(in, w)), w);
    // the whole text passes by: every word is seen in some frame
    bool saw_year = false, saw_time = false;
    for (int64_t ms = 0; ms < hover; ms += 100) {
        in.ms_since_change = ms;
        const std::string row = info_row_text(in, w);
        saw_year |= row.find("2011") != std::string::npos;
        saw_time |= row.find("07:42") != std::string::npos;
    }
    CHECK(saw_year && saw_time);
    in.ms_since_change = hover - 1;
    CHECK(info_row_text(in, w) != std::string("[<] Menu Index"));
    in.ms_since_change = hover;
    CHECK(info_row_text(in, w).find("Menu") != std::string::npos);
    // a text that fits stays 2.5 seconds
    CHECK_EQ(info_hover_ms(in, 200), 2500);
    // Marquee off: cut, and the usual time
    in.scroll = false;
    CHECK_EQ(info_hover_ms(in, w), 2500);
}

TEST(info_row_a_long_legend_stays_until_it_has_been_shown_once) {
    InfoRowInput in = track_in();
    in.legend = std::string(100, 'x');
    CHECK(info_legend_ms(in, 40) > 5000);
    CHECK_EQ(info_legend_ms(in, 200), 5000);
    in.legend = "";
    CHECK_EQ(info_legend_ms(in, 40), 0);
}

TEST(info_row_marquee_keeps_the_width_and_loops) {
    const std::string t = "abcdefghijklmnopqrstuvwxyz";
    CHECK_EQ(info_marquee(t, 40, 5000), t);               // fits: as it is
    CHECK_EQ(info_marquee(t, 10, 0), std::string("abcdefghij"));
    CHECK_EQ(info_marquee(t, 10, 1000), std::string("abcdefghij"));
    for (int64_t ms = 0; ms < 20000; ms += 137) CHECK_EQ(display_width(info_marquee(t, 10, ms)), 10);
    CHECK_EQ(info_marquee(t, 0, 0), std::string());
}

TEST(info_row_search_mode_lists_the_prefixes_with_capitals) {
    InfoRowInput in = track_in();
    in.search_mode = true;
    in.queue_focused = true;
    in.ms_since_change = 12345;
    const std::string t = info_row_text(in, 300);   // (wide enough: no scrolling)
    for (const char* p : {"/ Local", "/y: YouTube", "/sc: SoundCloud", "/b: Bandcamp", "/p: Playlists", "/f: Folders", "/c: Command", "[ESC] Cancel/Clear"})
        CHECK(t.find(p) != std::string::npos);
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
    CHECK_EQ(info_row_text(in, 300), full_text());   // back to the track info
}

TEST(info_row_legend_uses_the_real_entry_points) {
    // The fake key_of answers with the action name without its "HKey" prefix, so any action name left unresolved is visible.
    auto key_of = [](const std::string& action, const std::string&) { return "<" + action.substr(4) + ">"; };
    const std::string l = default_legend(key_of);
    CHECK(l.find("HKey") == std::string::npos);
    for (const char* w : {"<Menus>] Menu Index", "<Wizard>] Help Wizard", "<Cheatsheet>] Cheat Sheet", "<Setting>] Settings", "Big Lib./Queue/Folder Overlay"})
        CHECK(l.find(w) != std::string::npos);
    // the default keys: SHIFT+l/k/f
    auto def = [](const std::string& action, const std::string& fb) {
        if (action == "HKeyListOverlay") return std::string("SHIFT+l");
        if (action == "HKeyQueueOverlay") return std::string("SHIFT+k");
        if (action == "HKeyFolderOverlay") return std::string("SHIFT+f");
        return fb;
    };
    CHECK(default_legend(def).find("[SHIFT+l/k/f] Big Lib./Queue/Folder Overlay") != std::string::npos);
    CHECK(default_legend(def).find(std::string("] Menu Index") + kDot + "[") != std::string::npos);
}

TEST(space_toggles_play_only_when_unbound) {
    CHECK(space_toggles_play(' ', false, ""));
    CHECK(!space_toggles_play(' ', false, "HKeyFoo"));
    CHECK(!space_toggles_play('x', false, ""));
    CHECK(!space_toggles_play(' ', true, ""));
}
