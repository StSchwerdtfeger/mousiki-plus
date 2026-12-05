// The look of the cover and its values (cover_look_rules.h).
#include "cover_look_rules.h"
#include "settings.h"
#include "test_framework.h"

using namespace mousiki;

TEST(cover_values_take_the_tracks_own_else_settings) {
    Settings s;
    s.cover_contrast = 10;
    s.cover_brightness = 20;
    s.cover_chroma = 1;
    s.cover_colors = 30;
    s.cover_grad_sat = 40;
    s.cover_vivid = 55;
    CoverStyle own;
    CoverValues v = cover_values(own, s);
    CHECK(v.contrast == 10 && v.brightness == 20 && v.chroma == 1 && v.colors == 30 && v.gsat == 40 && v.vivid == s.cover_vivid_eff());
    own.contrast = 0;
    own.vivid = 5;
    own.gsat = 70;
    v = cover_values(own, s);
    CHECK(v.contrast == 0 && v.brightness == 20 && v.vivid == 5 && v.gsat == 70);
}

TEST(cover_look_override_and_steps) {
    Settings s;
    s.album_cover = false;
    s.cover_mode = 4;
    CHECK(!cover_look_shows_cover(-1, s));
    CHECK_EQ(cover_look_mode(-1, s), 4);
    CHECK(cover_look_shows_cover(3, s));     // the track's / album's look: Cover behind Disk
    CHECK_EQ(cover_look_mode(3, s), 2);
    CHECK(!cover_look_shows_cover(0, s));    // its own look: the plain disk
    CHECK_EQ(cover_look_mode(0, s), 4);
    CHECK_EQ(cover_mode_look(5), 0);
    CHECK_EQ(cover_mode_look(6), 1);
    CHECK_EQ(cover_mode_look(3), 3);
    CHECK_EQ(cover_look_of(s), 0);
    CHECK_EQ(cover_look_step(0, 1), 1);
    CHECK_EQ(cover_look_step(0, -1), kCoverLookCount - 1);
    CHECK_EQ(cover_look_step(kCoverLookCount - 1, 1), 0);
    cover_look_set(s, 7);
    CHECK(s.album_cover && s.cover_mode == 6 && cover_look_of(s) == 7);
    cover_look_set(s, 0);
    CHECK(!s.album_cover && s.cover_mode == 6);   // (the Cover Mode stays for the next time)
}

TEST(book_cover_looks) {
    Settings s;
    s.book_cover = false;
    s.book_cover_wave = true;
    CHECK_EQ(book_look_of(s), 0);
    book_look_set(s, 2);
    CHECK(s.book_cover && !s.book_cover_wave && book_look_of(s) == 2);
    book_look_set(s, 0);
    CHECK(!s.book_cover && !s.book_cover_wave);
    book_look_set(s, 1);
    CHECK_EQ(book_look_of(s), 1);
    CHECK_EQ(std::string(book_look_name(1)), std::string("Book Cover with Gradient Wave"));
}
