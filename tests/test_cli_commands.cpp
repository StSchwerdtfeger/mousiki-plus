// The commands of the player's command line without the player (cli_commands.h): the table, the short forms, splitting a line, the
// argument checks and the network's allow-list.
#include <set>
#include <string>

#include "cli_commands.h"
#include "test_framework.h"

using namespace mousiki;

TEST(cli_commands_table_is_consistent) {
    std::set<std::string> names;
    for (const cli::Command& c : cli::commands()) {
        CHECK(names.insert(c.name).second);   // each name once
        CHECK(c.arg >= 0 && c.arg <= 3);
        CHECK(cli::find_command(c.name) == &c);
        if (c.caution) CHECK(!c.net);          // nothing that cannot be undone from the network
    }
    for (const auto& [shortf, full] : cli::short_forms()) {
        CHECK(cli::find_command(shortf) == nullptr);   // a short form is not a command of its own
        CHECK(cli::find_command(full) != nullptr);     // ... and stands for one
    }
    CHECK(cli::find_command("bogus") == nullptr);
}

TEST(cli_commands_split_a_line) {
    std::string name, arg;
    cli::split_command("Volume  +5 ", name, arg);
    CHECK_EQ(name, std::string("volume"));
    CHECK_EQ(arg, std::string("+5"));
    cli::split_command("/STATUS", name, arg);
    CHECK_EQ(name, std::string("status"));
    CHECK(arg.empty());
    cli::split_command("vol\t30", name, arg);   // a short form
    CHECK_EQ(name, std::string("volume"));
    CHECK_EQ(arg, std::string("30"));
    cli::split_command("pp", name, arg);
    CHECK_EQ(name, std::string("play-pause"));
    cli::split_command("", name, arg);
    CHECK(name.empty() && arg.empty());
}

TEST(cli_commands_argument_checks) {
    CHECK(cli::numeric_arg("+5") && cli::numeric_arg("-30") && cli::numeric_arg("1.5"));
    CHECK(!cli::numeric_arg("") && !cli::numeric_arg("+") && !cli::numeric_arg("5s") && !cli::numeric_arg("1234567890123"));
    const cli::Command& pause = *cli::find_command("pause");
    const cli::Command& volume = *cli::find_command("volume");
    const cli::Command& up = *cli::find_command("volume-up");
    const cli::Command& play = *cli::find_command("play");
    CHECK_EQ(cli::arg_error(pause, "now"), std::string("pause takes no argument"));
    CHECK(cli::arg_error(pause, "").empty());
    CHECK_EQ(cli::arg_error(volume, ""), std::string("volume needs a number, e.g. volume 60"));
    CHECK_EQ(cli::arg_error(volume, "loud"), std::string("volume needs a number, e.g. volume 60"));
    CHECK(cli::arg_error(up, "").empty());
    CHECK_EQ(cli::arg_error(up, "x"), std::string("volume-up needs a number, e.g. volume-up 10"));
    CHECK(cli::arg_error(play, "any words").empty());
}

TEST(cli_commands_network_allow_list) {
    CHECK(cli::network_refusal("pause", "").empty());
    CHECK(cli::network_refusal("queue", "next abc").empty());
    CHECK(cli::network_refusal("bogus", "").empty());   // (unknown: fails as unknown, or runs an alias line by line)
    CHECK_EQ(cli::network_refusal("quit", ""),
             std::string("quit is not allowed over the network (use it at the keyboard, or `mousiki --cli` on this computer)"));
    CHECK(!cli::network_refusal("set", "Stereo off").empty());
    CHECK(!cli::network_refusal("force", "pause").empty());
    CHECK_EQ(cli::network_refusal("queue", " Clear"), std::string("queue clear is not allowed over the network"));
    CHECK(!cli::network_refusal("filter", "save x y").empty());
    CHECK(!cli::network_refusal("filter", "REMOVE x").empty());
    CHECK(cli::network_refusal("filter", "use x").empty());
}

TEST(cli_commands_help_texts) {
    const cli::Command& quit = *cli::find_command("quit");
    CHECK_EQ(cli::help_line(quit), std::string("quit  --  quit Mousiki  (asks for yes; force in scripts)"));
    CHECK(cli::help_text(true).find("clear-queue  --  clear the queue  [asks for yes]") != std::string::npos);
    CHECK(cli::help_text(false).find("clear-queue  --  clear the queue  [needs force]") != std::string::npos);
    CHECK_EQ(cli::command_list().size(), cli::commands().size());
}
