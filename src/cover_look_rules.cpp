// The look of the cover and its values (cover_look_rules.h).
#include "cover_look_rules.h"

#include <algorithm>

#include "settings.h"

namespace mousiki {

CoverValues cover_values(const CoverStyle& own, const Settings& s) {
    auto pick = [](int v, int global) { return v >= 0 ? v : global; };
    CoverValues v;
    v.contrast = pick(own.contrast, s.cover_contrast);
    v.brightness = pick(own.brightness, s.cover_brightness);
    v.chroma = pick(own.chroma, s.cover_chroma);
    v.colors = pick(own.colors, s.cover_colors);
    v.vivid = pick(own.vivid, s.cover_vivid_eff());
    v.gsat = pick(own.gsat, s.cover_grad_sat);
    return v;
}

bool cover_look_shows_cover(int override, const Settings& s) { return override < 0 ? s.album_cover : override > 0; }
int cover_look_mode(int override, const Settings& s) { return override > 0 ? override - 1 : s.cover_mode; }

int cover_mode_look(int mode) {
    const int m = std::clamp(mode, 0, 6);
    return m >= 5 ? m - 5 : m;
}

int cover_look_of(const Settings& s) { return s.album_cover ? 1 + std::clamp(s.cover_mode, 0, 6) : 0; }

void cover_look_set(Settings& s, int look) {
    s.album_cover = look != 0;
    if (look != 0) s.cover_mode = look - 1;
}

int cover_look_step(int look, int dir) { return (look + dir + kCoverLookCount) % kCoverLookCount; }

const char* book_look_name(int look) {
    static const char* const kBook[kBookLookCount] = {"Default Picture", "Book Cover with Gradient Wave", "Book Cover"};
    return kBook[std::clamp(look, 0, kBookLookCount - 1)];
}

int book_look_of(const Settings& s) { return !s.book_cover ? 0 : s.book_cover_wave ? 1 : 2; }

void book_look_set(Settings& s, int look) {
    s.book_cover = look != 0;
    if (look != 0) s.book_cover_wave = look == 1;
}

}  // namespace mousiki
