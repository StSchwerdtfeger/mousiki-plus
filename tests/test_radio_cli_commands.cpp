// The commands of the radio's command line without the radio (radio_cli_commands.h), and that every command has its code.
#include <set>
#include <string>

#include "radio_app.h"
#include "radio_cli_commands.h"
#include "radio_settings.h"
#include "test_framework.h"

using namespace mousiki;
using namespace mousiki::radio;

TEST(radio_cli_table_is_consistent) {
    std::set<std::string> names;
    for (const RadioCommand& c : radio_commands()) {
        CHECK(names.insert(c.name).second);
        CHECK(find_radio_command(c.name) == &c);
    }
    for (const auto& [shortf, full] : radio_short_forms()) {
        CHECK(find_radio_command(shortf) == nullptr);
        CHECK(find_radio_command(full) != nullptr);
    }
    CHECK(find_radio_cli_setting("stereosound") != nullptr);
    CHECK(find_radio_cli_setting("bogus") == nullptr);
}

TEST(radio_cli_split_and_network) {
    std::string name, arg;
    radio_split_command("Play  Beta", name, arg);
    CHECK_EQ(name, std::string("tune"));   // play <words> plays a station
    CHECK_EQ(arg, std::string("Beta"));
    radio_split_command("play", name, arg);
    CHECK_EQ(name, std::string("play"));
    radio_split_command("/T 3", name, arg);
    CHECK_EQ(name, std::string("tune"));
    CHECK_EQ(arg, std::string("3"));
    CHECK(radio_network_refusal("stop").empty());
    CHECK(radio_network_refusal("bogus").empty());
    CHECK_EQ(radio_network_refusal("set"), std::string("set is not allowed over the network"));
    CHECK_EQ(radio_network_refusal("force"), std::string("force is not allowed over the network"));
    CHECK(radio_help_text().find("\n  tune <n | words>  --  ") != std::string::npos);
    CHECK_EQ(radio_command_list_lines().size(), radio_commands().size());
}

// Every command of the table has a handler in RadioApp or is a playback command; every handler belongs to a command.
TEST(radio_cli_every_command_has_its_code) {
    auto has_handler = [](const std::string& n) {
        for (const auto& e : RadioApp::cli_handlers())
            if (n == e.first) return true;
        return false;
    };
    for (const RadioCommand& c : radio_commands())
        if (!has_handler(c.name) && !is_radio_playback_command(c.name)) mt::fail(__FILE__, __LINE__, std::string("radio command without code: ") + c.name);
    for (const auto& e : RadioApp::cli_handlers()) CHECK(find_radio_command(e.first) != nullptr || std::string(e.first) == "windows");
}

// The ids of the five "Viz Order" rows of the settings are not next to each other ("Use Chladni" and others came in between): each must still
// find its own place in the list of five.
TEST(radio_viz_order_rows_map_to_their_places) {
    using namespace mousiki;
    const int ids[5] = {kRsOrder1, kRsOrder2, kRsOrder3, kRsOrder4, kRsOrder5};
    for (int i = 0; i < 5; ++i) CHECK_EQ(radio_viz_order_slot(ids[i]), i);
}
