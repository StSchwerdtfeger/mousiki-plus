// Small helpers every frame goes through: where the cursor is parked, and the colour of a gradient step.
#include "test_framework.h"
#include "terminal_ui.h"
#include "radio_settings.h"
#include "string_util.h"
#include "cover_colour.h"
#include <climits>
#include <cstdlib>

using namespace mousiki;

// The first version: two rfind() calls over the whole frame.
static std::string park_cursor_rfind(const std::string& frame) {
    const size_t show = frame.rfind("\x1b[?25h"), hide = frame.rfind("\x1b[?25l");
    if (show != std::string::npos && (hide == std::string::npos || show > hide)) return frame;
    return frame + "\x1b[H";
}

TEST(park_cursor_decides_by_the_last_cursor_escape) {
    const std::string h = "\x1b[?25h", l = "\x1b[?25l";
    const std::vector<std::string> frames = {"",
                                             "x",
                                             "\x1b[?25",
                                             "\x1b[?25h",
                                             "\x1b[?25l",
                                             "text",
                                             "a" + h,
                                             h + "a",
                                             l + "a",
                                             "a" + l,
                                             "a" + h + "b" + l + "c",
                                             "a" + l + "b" + h + "c",
                                             h + l,
                                             l + h,
                                             h + h,
                                             l + l,
                                             "\x1b[1;1H\x1b[38;2;1;2;3mabc" + l + "\x1b[0m" + h + "\x1b[5;5H",
                                             "\x1b[?25x" + h,
                                             "\x1b[?26h",
                                             "\x1b[?25",
                                             std::string(50000, 'a') + h,
                                             h + std::string(50000, 'a'),
                                             std::string(100, '\x1b') + l};
    for (const std::string& f : frames) CHECK_EQ(park_cursor(f), park_cursor_rfind(f));
    CHECK_EQ(park_cursor("abc"), std::string("abc\x1b[H"));            // no caret escape: parked
    CHECK_EQ(park_cursor("abc\x1b[?25h"), std::string("abc\x1b[?25h"));  // the last one is "show": left as it is
}

TEST(a_gradient_step_is_the_same_whichever_pair_was_asked_before) {
    using namespace mousiki::radio;
    const std::string red = "196", blue = "21";   // palette numbers: 196 = red (255,0,0), 21 = blue (0,0,255)
    const std::string a1 = gradient_fg(red, blue, 0.5f);
    const std::string b1 = gradient_fg(blue, red, 0.25f);
    const std::string a2 = gradient_fg(red, blue, 0.5f);   // the pair asked for again (and again after another pair)
    CHECK_EQ(a1, a2);
    CHECK(a1 != b1);
    CHECK_EQ(a1, std::string("\x1b[38;2;127;0;127m"));
    CHECK_EQ(b1, std::string("\x1b[38;2;63;0;191m"));
    CHECK_EQ(gradient_fg(red, "", 0.7f), ansi_fg(red));              // no end colour: just the first colour
    CHECK_EQ(gradient_fg(red, blue, 0.0f), std::string("\x1b[38;2;255;0;0m"));
    CHECK_EQ(gradient_fg(red, blue, 1.0f), std::string("\x1b[38;2;0;0;255m"));
}

TEST(gradient_steps_are_written_like_to_string_would_write_them) {
    using namespace mousiki::radio;
    const std::vector<std::pair<std::string, std::string>> pairs = {{"196", "21"},  {"16", "231"}, {"46", "201"}, {"9", "255"},
                                                                    {"232", "255"}, {"1", "2"},    {"226", "17"}};
    int n = 0;
    for (const auto& pr : pairs) {
        for (int i = 0; i <= 200; ++i) {
            const float t = static_cast<float>(i) / 200.0f;
            const std::string got = gradient_fg(pr.first, pr.second, t);
            int r = 0, g = 0, b = 0, r2 = 0, g2 = 0, b2 = 0;
            CHECK(color_rgb(pr.first, r, g, b) && color_rgb(pr.second, r2, g2, b2));
            const std::string want = "\x1b[38;2;" + std::to_string(static_cast<int>(r + (r2 - r) * t)) + ";" +
                std::to_string(static_cast<int>(g + (g2 - g) * t)) + ";" + std::to_string(static_cast<int>(b + (b2 - b) * t)) + "m";
            if (got != want) CHECK_EQ(got, want);
            ++n;
        }
    }
    CHECK(n > 1000);
}

TEST(atoi_safe_reads_like_atoi_and_never_overflows) {
    // The same answer as std::atoi wherever std::atoi is defined (the number fits an int).
    const std::vector<std::string> same = {"",    "0",   "7",  "-7",         "+7",          "  42",        "\t\n12",   "12abc", "abc", "-",    "+", "- 5",
                                           "3.9", "007", "-0", "2147483647", "-2147483647", "-2147483648", "48000KHz", "1,5",   "--1", "0x10", "٣"};
    for (const std::string& v : same) CHECK_EQ(atoi_safe(v), std::atoi(v.c_str()));
    // Out of range: stops at the limits (std::atoi is undefined there).
    CHECK_EQ(atoi_safe("2147483648"), INT_MAX);
    CHECK_EQ(atoi_safe("99999999999999999999999999"), INT_MAX);
    CHECK_EQ(atoi_safe("-2147483649"), INT_MIN);
    CHECK_EQ(atoi_safe("-99999999999999999999999999"), INT_MIN);
    CHECK_EQ(atoi_safe(static_cast<const char*>(nullptr)), 0);
}

TEST(parse_int_and_parse_double_follow_stoi_and_stod_without_throwing) {
    const std::vector<std::string> texts = {"",
                                            "0",
                                            "12",
                                            "-12",
                                            "+3",
                                            " 7",
                                            "12abc",
                                            "abc",
                                            "-",
                                            "1.5",
                                            ".5",
                                            "1e3",
                                            "1,5",
                                            "0x10",
                                            "2147483647",
                                            "2147483648",
                                            "-2147483648",
                                            "-2147483649",
                                            "99999999999999999999",
                                            "1e999",
                                            "nan",
                                            "inf",
                                            "-0.25",
                                            "  3.5xyz"};
    for (const std::string& t : texts) {
        int want_i = 0;
        bool ok_i = true;
        try {
            want_i = std::stoi(t);
        } catch (...) { ok_i = false; }
        const auto got_i = parse_int(t);
        CHECK_EQ(got_i.has_value(), ok_i);
        if (ok_i && got_i) CHECK_EQ(*got_i, want_i);
        double want_d = 0;
        bool ok_d = true;
        try {
            want_d = std::stod(t);
        } catch (...) { ok_d = false; }
        const auto got_d = parse_double(t);
        CHECK_EQ(got_d.has_value(), ok_d);
        if (ok_d && got_d) CHECK(*got_d == want_d || (*got_d != *got_d && want_d != want_d));
    }
}

TEST(the_cover_gradient_keeps_its_colour_between_the_two_ends) {
    // the default disk colours: xterm 170 (215, 95, 215) to xterm 30 (0, 135, 135)
    const auto sat = [](const std::array<uint8_t, 3>& c) {
        const int mx = std::max({c[0], c[1], c[2]}), mn = std::min({c[0], c[1], c[2]});
        return mx ? double(mx - mn) / mx : 0.0;
    };
    const auto at = [](double u) { return gradient_step(215, 95, 215, 0, 135, 135, u); };
    CHECK(at(0.0) == (std::array<uint8_t, 3>{215, 95, 215}));   // the ends are exactly the chosen colours
    CHECK(at(1.0) == (std::array<uint8_t, 3>{0, 135, 135}));
    double worst_plain = 1.0, worst_now = 1.0;
    for (int i = 0; i <= 100; ++i) {
        const double u = i / 100.0;
        const std::array<uint8_t, 3> plain = {static_cast<uint8_t>(std::lround(215 + (0 - 215) * u)), static_cast<uint8_t>(std::lround(95 + (135 - 95) * u)),
                                              static_cast<uint8_t>(std::lround(215 + (135 - 215) * u))};
        const auto now = at(u);
        worst_plain = std::min(worst_plain, sat(plain));
        worst_now = std::min(worst_now, sat(now));
        const auto luma = [](const std::array<uint8_t, 3>& c) { return 0.299 * c[0] + 0.587 * c[1] + 0.114 * c[2]; };
        CHECK(luma(now) > 0.75 * luma(plain));   // as bright to the eye as the plain blend (never much darker)
    }
    CHECK(worst_plain < 0.45);        // the plain blend goes dull ...
    CHECK(worst_now > 0.5);           // ... this one keeps more of the colour (the ends' saturations are 0.56 and 1.0)
    // without a colour in it nothing changes: grey to grey, and a solid colour
    CHECK(gradient_step(200, 200, 200, 50, 50, 50, 0.5) == (std::array<uint8_t, 3>{125, 125, 125}));
    CHECK(gradient_step(10, 200, 30, 10, 200, 30, 0.37) == (std::array<uint8_t, 3>{10, 200, 30}));
}

TEST(the_cover_gradient_strength_runs_from_the_plain_blend_to_the_full_saturation) {
    const auto plain = [](double u) {
        return std::array<uint8_t, 3>{static_cast<uint8_t>(std::lround(215 + (0 - 215) * u)), static_cast<uint8_t>(std::lround(95 + (135 - 95) * u)),
                                      static_cast<uint8_t>(std::lround(215 + (135 - 215) * u))};
    };
    const auto sat = [](const std::array<uint8_t, 3>& c) {
        const int mx = std::max({c[0], c[1], c[2]}), mn = std::min({c[0], c[1], c[2]});
        return mx ? double(mx - mn) / mx : 0.0;
    };
    for (int i = 0; i <= 20;
         ++i) {   // strength 0: the old blend (to one step: a half-way value rounds either way when the compiler fuses multiply and add, as on Apple silicon)
        const auto g = gradient_step(215, 95, 215, 0, 135, 135, i / 20.0, 0.0), p = plain(i / 20.0);
        for (int k = 0; k < 3; ++k) CHECK(std::abs(int(g[k]) - int(p[k])) <= 1);
    }
    double last = 0;
    for (double k : {0.0, 0.2, 0.4, 0.6, 0.8, 1.0}) {   // more strength, more saturation halfway (never less)
        const double s = sat(gradient_step(215, 95, 215, 0, 135, 135, 0.5, k));
        CHECK(s + 0.01 >= last);   // (the colours are whole numbers: a rounding step may cost a hair)
        last = s;
    }
    CHECK(gradient_step(215, 95, 215, 0, 135, 135, 0.5) == gradient_step(215, 95, 215, 0, 135, 135, 0.5, 0.6));   // the default is 0.6
    CHECK(gradient_step(215, 95, 215, 0, 135, 135, 0.0, 1.0) == (std::array<uint8_t, 3>{215, 95, 215})); // the ends stay the chosen colours at every strength
    CHECK(gradient_step(215, 95, 215, 0, 135, 135, 1.0, 1.0) == (std::array<uint8_t, 3>{0, 135, 135}));
}

// ---- guard_frame: what a frame may hold ----------------------------------------------------------------------------------------
#include "frame_guard.h"
TEST(guard_frame_keeps_colours_moves_and_pictures_and_drops_hostile_escapes) {
    const std::string ok = "\x1b[?25l\x1b[1;1H\x1b[38;2;1;2;3mhello\x1b[0m\x1b[K\nline\x1b_Ga=T,f=100;AAAA\x1b\\\x1bP0;1;0q\"1;1;2;2~\x1b\\";
    CHECK_EQ(mousiki::guard_frame(ok), ok);
    // a file name with OSC 0 (window title) and OSC 52 (clipboard), a CSI that makes the terminal answer, a bell, a C1 CSI, a DCS
    const std::string evil = "File: a\x1b]0;PWNED\x07"
                             "b\x1b]52;c;ZXZpbA==\x1b\\"
                             "c\x1b[21t"
                             "d\x1b[6n"
                             "e\x07"
                             "f\xC2\x9B"
                             "g\x1bP$qm\x1b\\h";
    const std::string clean = mousiki::guard_frame(evil);
    CHECK(clean.find("\x1b]") == std::string::npos);
    CHECK(clean.find('\x07') == std::string::npos);
    CHECK(clean.find("21t") == std::string::npos);
    CHECK(clean.find("6n") == std::string::npos);
    CHECK(clean.find("\xC2\x9B") == std::string::npos);
    CHECK(clean.find("\x1bP") == std::string::npos);
    CHECK(clean.find("File: a") == 0);
    CHECK_EQ(mousiki::guard_frame("plain"), std::string("plain"));
    CHECK_EQ(mousiki::guard_frame("a\x1b[3"), std::string("a")); // a cut-off sequence
}

TEST(guard_frame_drops_kitty_file_reads_and_mode_switches) {
    // a name can hold a Kitty command that makes the terminal read a local file (t=f), a temporary file (t=t), shared memory (t=s), or answer (a=q)
    for (const char* k : {"a=T,t=f,f=100;L2V0Yy9wYXNzd2Q=", "a=T,f=100,t=t;AAAA", "a=T,t=s;AAAA", "a=q,i=1;AAAA"}) {
        const std::string in = std::string("x\x1b_G") + k + "\x1b\\y";
        CHECK(mousiki::guard_frame(in).find("\x1b_G") == std::string::npos);
    }
    CHECK(mousiki::guard_frame("\x1b_Ga=T,t=d,f=100,m=1;AAAA\x1b\\").find("\x1b_G") == 0); // our own pictures stay
    // mouse tracking, the alternate screen and bracketed paste are not a frame's business; the cursor and the synchronized update are
    const std::string modes = mousiki::guard_frame("a\x1b[?1003hb\x1b[?1049lc\x1b[?1000hd\x1b[?2004he\x1b[?25lf\x1b[?2026hg\x1b[?2026l");
    CHECK(modes.find("?1003") == std::string::npos && modes.find("?1049") == std::string::npos);
    CHECK(modes.find("?1000") == std::string::npos && modes.find("?2004") == std::string::npos);
    CHECK(modes.find("\x1b[?25l") != std::string::npos && modes.find("\x1b[?2026h") != std::string::npos);
}

#include "pane_style.h"
#include "app_internal.h"
#include "translit.h"
TEST(pane_style_t_pieces_join_the_walls_to_the_lines) {
    const panestyle::Glyphs light{"\xE2\x95\xAD", "\xE2\x95\xAE", "\xE2\x95\xB0", "\xE2\x95\xAF", "\xE2\x94\x80", "\xE2\x94\x82"}; // ╭ ╮ ╰ ╯ ─ │
    CHECK(panestyle::split(6));
    const std::string top = panestyle::row(light, 6, true, 12, {4, 8}, ""), bottom = panestyle::row(light, 6, false, 12, {4, 8}, "");
    CHECK_EQ(top,
             std::string("\x1b[0m").substr(0, 0) +
                 "\xE2\x95\xAD\xE2\x94\x80\xE2\x94\x80\xE2\x94\x80\xE2\x94\xAC\xE2\x94\x80\xE2\x94\x80\xE2\x94\x80\xE2\x94\xAC\xE2\x94\x80\xE2\x94\x80\xE2\x95"
                 "\xAE\x1b[0m"); // ╭───┬───┬──╮
    CHECK_EQ(bottom,
             std::string("\xE2\x95\xB0\xE2\x94\x80\xE2\x94\x80\xE2\x94\x80\xE2\x94\xB4\xE2\x94\x80\xE2\x94\x80\xE2\x94\x80\xE2\x94\xB4\xE2\x94\x80\xE2\x94\x80"
                         "\xE2\x95\xAF\x1b[0m")); // ╰───┴───┴──╯
    const panestyle::Glyphs heavy{"\xE2\x94\x8F", "\xE2\x94\x93", "\xE2\x94\x97", "\xE2\x94\x9B", "\xE2\x94\x81", "\xE2\x94\x83"}; // ┏ ┓ ┗ ┛ ━ ┃
    CHECK(panestyle::row(heavy, 6, true, 12, {4, 8}, "").find("\xE2\x94\xB3") != std::string::npos); // ┳
    CHECK(panestyle::row(heavy, 6, false, 12, {4, 8}, "").find("\xE2\x94\xBB") != std::string::npos); // ┻
}


// A Japanese lyric line has no blanks: it wraps into rows of about the same length, not a full row and a stub.
TEST(long_japanese_lyric_line_wraps_into_balanced_rows) {
    LyricLine l;
    l.full_text = "かたちのない夢をきっと見つけにゆこう"; // 18 characters = 36 columns
    Settings st;
    st.lyrics_alignment = 0;
    const auto rows = render_lyric_line_wrapped(l, 0.0, 33, false, st);
    CHECK_EQ(rows.size(), static_cast<size_t>(2));
    for (const auto& r : rows) {
        const std::string t = strip_csi(r);
        CHECK_EQ(display_width(t), 33);
        size_t a = t.find_first_not_of(' ');
        CHECK(a != std::string::npos);
        const int lead = display_width(t.substr(0, a));
        const int text = display_width(t) - lead - static_cast<int>(t.size() - t.find_last_not_of(' ') - 1);
        CHECK(text >= 16); // (the old split made 32 + 4)
    }
}

// A line with an odd number of spare columns sits a column to the right (the spare column goes to the left).
TEST(centred_lyric_line_puts_the_odd_column_on_the_left) {
    LyricLine l;
    l.full_text = "abc";
    Settings st;
    st.lyrics_alignment = 0;
    const auto rows = render_lyric_line_wrapped(l, 0.0, 10, false, st); // 7 spare columns
    CHECK_EQ(rows.size(), static_cast<size_t>(1));
    CHECK_EQ(strip_csi(rows[0]).find('a'), static_cast<size_t>(4));
}

TEST(translit_hold_switches_the_latin_letters_off_for_its_scope) {
    set_translit_enabled(true);
    CHECK(translit_enabled());
    {
        TranslitHold hold(true);
        CHECK(!translit_enabled());
        {
            TranslitHold none(false);
            CHECK(!translit_enabled());
        } // (an inner hold that holds nothing does not release the outer one)
    }
    CHECK(translit_enabled());
    set_translit_enabled(false);
}

TEST(text_from_files_never_carries_control_characters_into_a_row) {
    const std::string evil = std::string("Song \x1b"
                                         "Pq#0;2;0;0;0\x1b\\ \x1b[3;9r \x1b_Ga=d,d=A\x1b\\ \x1b[10;10Hxx \x1b]0;t\x07 \xc2\x9b"
                                         "2J end\x7f\t!\n");
    for (const std::string& r : {truncate_str(evil, 200), truncate_str(evil, 20), pad_right(evil, 200), utf8_take(evil, 30)}) {
        for (unsigned char c : r) CHECK(c >= 0x20 && c != 0x7F);
        CHECK(r.find("\xc2\x9b") == std::string::npos);
    }
    // the program's own colours and legend markers pass through these functions and stay
    CHECK_EQ(truncate_str(std::string("\x1b[38;5;246mhi\x1b[0m \x02key\x03"), 80), std::string("\x1b[38;5;246mhi\x1b[0m \x02key\x03"));
    CHECK_EQ(truncate_str(std::string("a\x1b[1;2Hb\x1b[2;3rc"), 80),
             std::string("a[1;2Hb[2;3rc")); // (only a colour is kept: a cursor jump or a scroll region is not)
    CHECK_EQ(truncate_str("plain title", 30), std::string("plain title"));
    for (const std::string& l : wrap_lines(evil, 20, 10))
        for (unsigned char c : l) CHECK(c >= 0x20 && c != 0x7F);
}
