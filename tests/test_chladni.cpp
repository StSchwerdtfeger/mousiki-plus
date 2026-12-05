// The Chladni figures (src/chladni.h): the pitch -> mode mapping, the plate's physics, the sand, the settings rows and the config round trip.
#include "test_framework.h"
#include "chladni.h"

#include <cmath>
#include <sstream>

using namespace mousiki;

namespace {
std::vector<float> sine(double hz, int n, int rate, double amp = 0.5) {
    std::vector<float> v(static_cast<size_t>(n));
    for (int i = 0; i < n; ++i) v[static_cast<size_t>(i)] = static_cast<float>(amp * std::sin(2.0 * 3.14159265358979 * hz * i / rate));
    return v;
}
}  // namespace

TEST(chladni_modes_follow_the_pitch) {
    const ChladniSettings s;
    const double a = chladni_mode_pos(110.0, s), b = chladni_mode_pos(440.0, s), c = chladni_mode_pos(1760.0, s);
    CHECK(a < b);
    CHECK(b < c);
    CHECK_NEAR(chladni_mode_pos(440.0, s), b, 1e-12);   // the figure of a note is always the same
    const auto& modes = chladni_modes();
    CHECK(!modes.empty());
    for (const ChladniMode& m : modes) CHECK(m.m >= 1 && m.m < m.n && m.n <= 24);
    for (size_t i = 1; i < modes.size(); ++i)
        CHECK(modes[i - 1].m * modes[i - 1].m + modes[i - 1].n * modes[i - 1].n <= modes[i].m * modes[i].m + modes[i].n * modes[i].n);
}

TEST(chladni_plate_is_zero_on_the_diagonals_and_symmetric) {
    ChladniEngine e;
    e.set_modes_for_test({{2, 5}}, {1.0f});
    for (const double x : {-0.8, -0.3, 0.2, 0.9}) {
        CHECK_NEAR(e.field_at(x, x), 0.0, 1e-9);                     // z(x, x) = 0 for every mode of this family
        CHECK_NEAR(e.field_at(0.3, 0.7), -e.field_at(0.7, 0.3), 1e-9);   // antisymmetric on swapping x and y
    }
    CHECK(std::fabs(e.field_at(0.1, 0.6)) > 1e-3);
}

TEST(chladni_sand_collects_on_the_nodal_lines) {
    ChladniEngine e;
    ChladniSettings s;
    s.grains = 60000;
    e.set_modes_for_test({{2, 5}}, {1.0f});
    std::vector<uint8_t> level, hue;
    for (int i = 0; i < 200; ++i) e.render_image(160, 120, s, 1.0 / 30.0, level, hue);
    CHECK_EQ(level.size(), static_cast<size_t>(160 * 120));
    CHECK_EQ(hue.size(), level.size());
    CHECK(e.sand_nodal_ratio() < 0.35);   // a uniform spread gives about 0.8
    int lit = 0;
    for (const uint8_t v : level)
        if (v > 40) ++lit;
    CHECK(lit > 200);
}

TEST(chladni_sound_drives_the_plate_and_silence_keeps_the_figure) {
    ChladniEngine e;
    ChladniSettings s;
    s.morph = 100;
    const int rate = 48000;
    const auto tone = sine(440.0, 8192, rate);
    for (int i = 0; i < 30; ++i) e.analyse(tone.data(), tone.size(), rate, s, 1.0 / 30.0);
    CHECK(e.active_modes() >= 1);
    CHECK(e.dominant_hz() > 380.0 && e.dominant_hz() < 500.0);
    const double before = e.field_at(0.31, -0.62);
    const std::vector<float> quiet(8192, 0.0f);
    for (int i = 0; i < 30; ++i) e.analyse(quiet.data(), quiet.size(), rate, s, 1.0 / 30.0);
    CHECK_NEAR(e.field_at(0.31, -0.62), before, std::fabs(before) * 0.25 + 1e-6);   // the figure of a silent moment stays
    const auto high = sine(1760.0, 8192, rate);
    ChladniEngine f;
    for (int i = 0; i < 30; ++i) f.analyse(high.data(), high.size(), rate, s, 1.0 / 30.0);
    CHECK(f.dominant_hz() > e.dominant_hz());
}

TEST(chladni_braille_cells_have_dots) {
    ChladniEngine e;
    ChladniSettings s;
    e.set_modes_for_test({{3, 4}}, {1.0f});
    std::vector<std::vector<ChladniEngine::Cell>> cells;
    for (int i = 0; i < 60; ++i) cells = e.render(40, 12, s, 1.0 / 30.0);
    CHECK_EQ(cells.size(), static_cast<size_t>(12));
    int dots = 0;
    for (const auto& row : cells) {
        CHECK_EQ(row.size(), static_cast<size_t>(40));
        for (const auto& c : row)
            if (c.braille) ++dots;
    }
    CHECK(dots > 10);
}

TEST(chladni_rows_take_every_option_they_list) {
    ChladniSettings s;
    for (int r = kChStyle; r < kChladniRowCount; ++r) {
        for (const std::string& o : chladni_row_options(r)) {
            ChladniSettings t = s;
            CHECK(chladni_row_set(t, r, o));
            CHECK_EQ(chladni_row_value(t, r), o);
        }
        CHECK(!std::string(chladni_row_label(r)).empty());
    }
    ChladniSettings t = s;
    CHECK(!chladni_row_set(t, kChShape, "nonsense"));
    for (int i = 0; i < 40; ++i) chladni_adjust(t, kChGrains, +1);
    CHECK_EQ(t.grains, 200000);   // stops at the end
    for (int i = 0; i < 60; ++i) chladni_adjust(t, kChGrains, -1);
    CHECK_EQ(t.grains, 5000);
    chladni_reset(t);
    CHECK_EQ(t.grains, ChladniSettings().grains);
    // the rows that only mean something for one figure
    ChladniSettings sand;
    sand.style = 1;
    CHECK(chladni_row_visible(sand, kChGrains));
    CHECK(chladni_row_visible(sand, kChLineWidth));   // (the sand lies tighter or looser on the lines)
    CHECK(!chladni_row_visible(sand, kChThreshold));   // braille only
    ChladniSettings old_cfg;   // a config of an older version names the figure: still read, nothing changes
    CHECK(chladni_config_key(old_cfg, "ChladniFigure", "sand + lines"));
    CHECK(chladni_config_key(old_cfg, "ChladniBrailleFigure", "sand + lines"));
    CHECK_EQ(old_cfg.grains, ChladniSettings().grains);
}

TEST(chladni_config_round_trip) {
    ChladniSettings s;
    s.style = 0;
    s.shape = 0;
    s.grains = 35000;
    s.voices = 6;
    s.morph = 77;
    s.agitation = 12;
    s.line_width = 66;
    s.glow = 5;
    s.persist = 90;
    s.min_freq = 80;
    s.max_freq = 5000;
    s.complexity = 20;
    s.layout = 1;
    s.palette = 3;
    s.frame_rate = 90;
    s.threshold = 44;
    s.fx = 5;
    s.fx_on = false;
    s.dither = 2;
    std::ostringstream o;
    chladni_config_write(o, s, "#");
    ChladniSettings r;
    std::istringstream in(o.str());
    std::string line;
    int keys = 0;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        const size_t eq = line.find('=');
        CHECK(eq != std::string::npos);
        if (chladni_config_key(r, line.substr(0, eq), line.substr(eq + 1))) ++keys;
    }
    CHECK(keys >= 18);
    for (int row = kChStyle; row < kChladniRowCount; ++row) CHECK_EQ(chladni_row_value(r, row), chladni_row_value(s, row));
    CHECK_EQ(r.fx, s.fx);
    CHECK_EQ(r.fx_on, s.fx_on);
    CHECK_EQ(r.dither, s.dither);
    ChladniSettings d;
    CHECK(!chladni_config_key(d, "SomethingElse", "1"));
}

TEST(chladni_braille_and_image_keep_their_own_values) {
    ChladniSettings s;   // image
    CHECK_EQ(s.grains, 60000);
    chladni_set_style(s, 0);
    CHECK_EQ(s.style, 0);
    CHECK_EQ(s.grains, 25000);
    CHECK_EQ(s.glow, 10);
    s.grains = 30000;
    chladni_adjust(s, kChStyle, 1);   // the style row switches too
    CHECK_EQ(s.style, 1);
    CHECK_EQ(s.grains, 60000);
    chladni_set_style(s, 0);
    CHECK_EQ(s.grains, 30000);
    // the file: the plain keys are the image style's, the Braille keys the braille style's, whatever order they come in
    std::ostringstream o;
    chladni_config_write(o, s, "#");
    CHECK(o.str().find("ChladniBrailleGrains=30000") != std::string::npos);
    CHECK(o.str().find("\nChladniGrains=60000") != std::string::npos);
    ChladniSettings r;
    CHECK(chladni_config_key(r, "ChladniBrailleGrains", "40000"));
    CHECK(chladni_config_key(r, "ChladniStyle", "braille"));
    CHECK(chladni_config_key(r, "ChladniGrains", "70000"));
    CHECK_EQ(r.style, 0);
    CHECK_EQ(r.grains, 40000);
    chladni_set_style(r, 1);
    CHECK_EQ(r.grains, 70000);
    // a reset keeps the style and puts both sets back
    chladni_reset(s);
    CHECK_EQ(s.style, 0);
    CHECK_EQ(s.grains, 25000);
    chladni_set_style(s, 1);
    CHECK_EQ(s.grains, 60000);
}

TEST(chladni_shifting_shapes_change_the_figure_and_classic_does_not) {
    const int rate = 48000;
    const auto tone = sine(330.0, 8192, rate, 0.4);
    auto sample = [](const ChladniEngine& e) {
        std::vector<double> v;
        for (double x : {-0.7, -0.35, 0.15, 0.55})
            for (double y : {-0.6, -0.1, 0.3, 0.8}) v.push_back(e.field_at(x, y));
        return v;
    };
    auto diff = [](const std::vector<double>& a, const std::vector<double>& b) {
        double d = 0, n = 1e-9;
        for (size_t i = 0; i < a.size(); ++i) {
            d += std::fabs(a[i] - b[i]);
            n += std::fabs(a[i]) + std::fabs(b[i]);
        }
        return d / n;
    };
    ChladniSettings shifting, classic;
    shifting.shape = 1;
    classic.shape = 0;
    ChladniEngine a, b;
    for (int i = 0; i < 20; ++i) {
        a.analyse(tone.data(), tone.size(), rate, shifting, 1.0 / 30.0);
        b.analyse(tone.data(), tone.size(), rate, classic, 1.0 / 30.0);
    }
    const auto a0 = sample(a), b0 = sample(b);
    for (int i = 0; i < 600; ++i) {
        a.analyse(tone.data(), tone.size(), rate, shifting, 1.0 / 30.0);
        b.analyse(tone.data(), tone.size(), rate, classic, 1.0 / 30.0);
    }   // 20 s of the same note
    CHECK(diff(a0, sample(a)) > 0.3);    // the shifting figure has become another shape
    CHECK(diff(b0, sample(b)) < 0.05);   // the classic one is the same figure
    CHECK_EQ(chladni_row_value(shifting, kChShape), std::string("shifting"));
    CHECK_EQ(chladni_row_value(classic, kChShape), std::string("classic"));
}
