// Colour values, NO_COLOR and the font map on text that carries escape sequences.
#include "settings.h"
#include "terminal_ui.h"
#include "test_framework.h"

using namespace mousiki;

TEST(colour_value_must_be_a_whole_palette_number) {
    CHECK_EQ(ansi_for("104"), std::string("\x1b[38;5;104m"));
    CHECK_EQ(bg_ansi_for(" 12 "), std::string("\x1b[48;5;12m"));
    for (const char* bad : {"", "0", "256", "99999999999", "-4", "12abc", "abc", "1.5"}) {
        CHECK_EQ(ansi_for(bad), std::string());
        CHECK_EQ(bg_ansi_for(bad), std::string());
        CHECK_EQ(sgr_params_for(bad), std::string());
    }
}

TEST(no_color_strips_colours_and_keeps_styles) {
    CHECK_EQ(strip_colours("\x1b[38;5;104mA\x1b[0m"), std::string("A\x1b[0m"));
    CHECK_EQ(strip_colours("\x1b[1;31mA"), std::string("\x1b[1mA"));
    CHECK_EQ(strip_colours("\x1b[38;2;1;2;3mA\x1b[39m"), std::string("A"));
    CHECK_EQ(strip_colours("\x1b[48;5;238mA\x1b[49mB"), std::string("\x1b[7mA\x1b[27mB"));
    CHECK_EQ(strip_colours("\x1b[2J\x1b[3;4H"), std::string("\x1b[2J\x1b[3;4H"));
}

TEST(no_color_leaves_cell_pictures_alone) {
    const std::string cell = "\x1b[38;2;1;2;3m\x1b[48;2;4;5;6m\xE2\x96\x80";
    CHECK_EQ(strip_colours(cell), cell);
}

TEST(font_map_leaves_escape_sequences_alone) {
    std::unordered_map<char, std::pair<std::string, std::string>> map;
    map['M'] = {"X", "x"};
    map['A'] = {"Y", "y"};
    CHECK_EQ(apply_font_map("\x1b[31mA\x1b[0m m", map), std::string("\x1b[31mY\x1b[0m x"));
    CHECK_EQ(apply_font_map("\x1b]8;;a\x07m", map), std::string("\x1b]8;;a\x07x"));
}
