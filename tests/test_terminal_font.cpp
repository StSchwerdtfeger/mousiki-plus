// Mousiki's own terminal font (src/terminal_font.h): the profile fragment, the iTerm2 profile.
#include "test_framework.h"
#include "terminal_font.h"
#include "settings.h"
#include "terminal_ui.h"
#include "tiny_json.h"

using namespace mousiki;

TEST(terminal_font_fc_list_is_parsed_and_deduplicated) {
    const auto v = terminal_font::parse_fc_list("DejaVu Sans Mono,DejaVu Sans Mono Book\nCascadia Mono\n\nDejaVu Sans Mono\nNoto Mono\n");
    CHECK_EQ(v.size(), static_cast<size_t>(3));
    CHECK_EQ(v[0], std::string("Cascadia Mono"));
    CHECK_EQ(v[1], std::string("DejaVu Sans Mono"));
}

TEST(terminal_font_windows_terminal_profile_is_valid_json) {
    const std::string j = terminal_font::wt_fragment_json("Cascadia Mono", "\"C:\\Program Files\\Mousiki\\mousiki.cmd\"", "C:\\x\\mousiki.ico");
    tinyjson::Value v;
    CHECK(tinyjson::parse(j, v));
    CHECK(j.find("\"name\": \"Mousiki\"") != std::string::npos);
    CHECK(j.find("\"face\": \"Cascadia Mono\"") != std::string::npos);
    // Terminal Default: the profile has no font of its own
    const std::string none = terminal_font::wt_fragment_json(terminal_font::kTerminalDefault, "mousiki", "");
    CHECK(tinyjson::parse(none, v));
    CHECK(none.find("\"font\"") == std::string::npos);
}

TEST(terminal_font_fragment_carries_the_retrowave_scheme) {
    const std::string with = terminal_font::wt_fragment_json("Cascadia Mono", "\"C:\\m.exe\"", "");
    tinyjson::Value v;
    CHECK(tinyjson::parse(with, v));
    CHECK(with.find("\"colorScheme\": \"Mousiki Retrowave\"") != std::string::npos);
    CHECK(with.find("\"green\": \"#929292\"") != std::string::npos);
    CHECK(with.find("\"background\": \"#000000\"") != std::string::npos);
    CHECK(terminal_font::wt_fragment_json("x", "x", "", false).find("colorScheme") == std::string::npos);
}

TEST(terminal_font_iterm_profile_inherits_the_users_profile) {
    const std::string j = terminal_font::iterm_profile_json("CascadiaMono-Regular", 13, "My Profile");
    tinyjson::Value v;
    CHECK(tinyjson::parse(j, v));
    CHECK(j.find("\"Dynamic Profile Parent Name\": \"My Profile\"") != std::string::npos);
    CHECK(j.find("\"Normal Font\": \"CascadiaMono-Regular 13\"") != std::string::npos);
    CHECK_EQ(terminal_font::guess_postscript_name("Cascadia Mono"), std::string("CascadiaMono-Regular"));
}

TEST(windows_terminal_fragment_profile_guid_matches_the_documented_example) {
    // the example of Microsoft's "JSON fragment extensions" page: fragment "Git", profile "Git Bash"
    CHECK_EQ(terminal_font::wt_fragment_profile_guid("Git", "Git Bash"), std::string("{2ece5bfe-50ed-5f3a-ab87-5cd4baafed2b}"));
}

TEST(terminal_font_settings_default_to_mousiki_mono_and_round_trip) {
    mt::TempHome home;
    Settings s = load_settings();
    CHECK(!s.terminal_default_font);
    CHECK_EQ(s.terminal_font, std::string("Mousiki Mono"));
    CHECK(set_config_value("TerminalDefaultFont", "true"));
    CHECK(set_config_value("TerminalFont", "Menlo"));
    s = load_settings();
    CHECK(s.terminal_default_font);
    CHECK_EQ(s.terminal_font, std::string("Menlo"));
    save_settings(s);
    CHECK_EQ(load_settings().terminal_font, std::string("Menlo"));
}

TEST(terminal_font_cascadia_mono_of_older_config_files_means_the_default) {
    // earlier versions wrote TerminalFont=Cascadia Mono into every config.txt; that is the default (Mousiki Mono, no gaps in the braille dots)
    mt::TempHome home;
    CHECK(set_config_value("TerminalFont", "Cascadia Mono"));
    CHECK_EQ(load_settings().terminal_font, std::string("Mousiki Mono"));
    CHECK_EQ(std::string(terminal_font::kDefaultFont), std::string("Mousiki Mono"));
}

#if !defined(_WIN32)
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <unistd.h>
TEST(corner_font_that_cannot_be_installed_says_why) {
    // the user's font folder cannot be made (a file is in the way): the answer names the problem, corner_font_error() keeps it for the status line
    char tmpl[] = "/tmp/mousiki_cf_XXXXXX";
    const char* dir = mkdtemp(tmpl);
    CHECK(dir != nullptr);
    if (!dir) return;
    const std::filesystem::path blocker = std::filesystem::path(dir) / "blocker";
    { std::ofstream(blocker) << "a file, not a folder"; }
    setenv("XDG_DATA_HOME", blocker.string().c_str(), 1);
    setenv("HOME", blocker.string().c_str(), 1);
    CHECK(terminal_font::corner_font_error().empty());
    const std::string why = terminal_font::install_corner_font();
    CHECK(why.find("corner font:") == 0);
    CHECK(!terminal_font::corner_font_ready());
    CHECK_EQ(terminal_font::corner_font_error(), why);
    CHECK(terminal_font::last_note().find(why) != std::string::npos);   // the FONT overlay shows it too
    std::error_code ec;
    std::filesystem::remove_all(dir, ec);
}

TEST(corner_font_is_installed_for_the_user_and_the_frames_ask_for_it) {
    // the small font "Mousiki Corners" (thick round frame corners) lands in the user's own font folder, once, with a TrueType header
    char tmpl[] = "/tmp/mousiki_cf_XXXXXX";
    const char* dir = mkdtemp(tmpl);
    CHECK(dir != nullptr);
    if (!dir) return;
    setenv("XDG_DATA_HOME", dir, 1);
    setenv("HOME", dir, 1);
    CHECK_EQ(terminal_font::install_corner_font(), std::string());
    terminal_font::restore(); // waits for the font cache run in the background (else: a thread left at the end)
#if defined(__APPLE__)
    const std::filesystem::path f = std::filesystem::path(dir) / "Library" / "Fonts" / "MousikiCorners.ttf";
#else
    const std::filesystem::path f = std::filesystem::path(dir) / "fonts" / "MousikiCorners.ttf";
#endif
    std::error_code ec;
    CHECK(std::filesystem::exists(f, ec));
    std::ifstream in(f, std::ios::binary);
    char head[4] = {1, 1, 1, 1};
    in.read(head, 4);
    CHECK(head[0] == 0 && head[1] == 1 && head[2] == 0 && head[3] == 0);   // 00 01 00 00: a TrueType font
    CHECK(std::filesystem::file_size(f, ec) > 1000);
    std::filesystem::remove_all(dir, ec);
}

TEST(mono_font_is_installed_for_the_user_regular_and_bold) {
    // "Mousiki Mono" (Cascadia Mono as in the Nerd Fonts build, reduced) lands in the user's own font folder with a TrueType header, both styles
    char tmpl[] = "/tmp/mousiki_mf_XXXXXX";
    const char* dir = mkdtemp(tmpl);
    CHECK(dir != nullptr);
    if (!dir) return;
    setenv("XDG_DATA_HOME", dir, 1);
    setenv("HOME", dir, 1);
    CHECK_EQ(terminal_font::install_mono_font(), std::string());
    terminal_font::restore(); // waits for the font cache run in the background (else: a thread left at the end)
    for (const char* name : {"MousikiMono-Regular.ttf", "MousikiMono-Bold.ttf"}) {
#if defined(__APPLE__)
        const std::filesystem::path f = std::filesystem::path(dir) / "Library" / "Fonts" / name;
#else
        const std::filesystem::path f = std::filesystem::path(dir) / "fonts" / name;
#endif
        std::error_code ec;
        CHECK(std::filesystem::exists(f, ec));
        CHECK(std::filesystem::file_size(f, ec) > 50000);
        std::ifstream in(f, std::ios::binary);
        char head[4] = {1, 1, 1, 1};
        in.read(head, 4);
        CHECK(head[0] == 0 && head[1] == 1 && head[2] == 0 && head[3] == 0);
    }
    CHECK(terminal_font::corner_font_error().empty());
    std::error_code ec;
    std::filesystem::remove_all(dir, ec);
}
#endif
