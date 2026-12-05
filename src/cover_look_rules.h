// The look of the cover on the disk and its values, without the rest of the player: what a track's own values (the STYLE overlay) and
// its album's look give together with Settings, and how Cover Look Forward / Back (CTRL+z / CTRL+t) step through the looks. App keeps
// the glue (which track plays, the cover store, the status line, saving). (tests: tests/test_cover_look_rules.cpp)
#pragma once
#include "cover_store.h"

namespace mousiki {

struct Settings;

// The values the cover is drawn with: the track's own (>= 0), else those of Settings.
struct CoverValues {
    int contrast = 0, brightness = 0, chroma = 0, colors = 0, vivid = 0, gsat = 0;
};
CoverValues cover_values(const CoverStyle& own, const Settings& s);

// The looks: 0 "Disk (no cover)", 1..7 the Cover Modes (cover_look_name()). `override`: the look of the track or its album (-1 = none).
bool cover_look_shows_cover(int override, const Settings& s);   // Album Cover in force
int cover_look_mode(int override, const Settings& s);           // the Cover Mode in force (0..6)
int cover_mode_look(int mode);                                   // the ASCII modes (5, 6) look like Just Cover / Cover with Gradient (0, 1)
int cover_look_of(const Settings& s);                            // the look Settings give (0..7)
void cover_look_set(Settings& s, int look);                      // ... set it (0 turns Album Cover off; the Cover Mode stays)
int cover_look_step(int look, int dir);                          // one step on / back, round

// Audio books: 0 the default picture, 1 the book cover with the gradient wave, 2 the book cover.
inline constexpr int kBookLookCount = 3;
const char* book_look_name(int look);
int book_look_of(const Settings& s);
void book_look_set(Settings& s, int look);   // (0 turns the cover off; the wave stays as it was)

}  // namespace mousiki
