// The commands of the radio's command line, without the radio: the table (usage, help, whether it may come from the network), the short
// forms, how a line becomes a command name and its argument, the network's allow-list and the on / off settings `set` / `get` reach.
// What a command does is RadioApp's (radio_cli.cpp: one handler per command, found by name). (tests: tests/test_radio_cli_commands.cpp)
#pragma once
#include <string>
#include <utility>
#include <vector>

#include "radio_settings.h"

namespace mousiki::radio {

struct RadioCommand {
    const char* name;
    const char* usage;
    const char* help;
    bool net;   // may come from the network (the web server /api/cli) -- a new command is CLOSED to it until its row says true
};
const std::vector<RadioCommand>& radio_commands();               // in the order of `help`
const RadioCommand* find_radio_command(const std::string& name);
const std::vector<std::pair<const char*, const char*>>& radio_short_forms();   // {"pp", "play-pause"}, {"t", "tune"} ...
bool is_radio_short_form(const std::string& name);

// "Play  Beta" -> name "tune", arg "Beta": the first word, lower case, without a leading '/', a short form replaced by its command,
// and `play <words>` turned into `tune <words>` (it plays the first station that matches, as in the player).
void radio_split_command(const std::string& line, std::string& name, std::string& arg);
// Why a command may not come from the network ("" = it may): one whose row says so, and `force` (no command of the radio at all).
std::string radio_network_refusal(const std::string& name);

// The playback commands: remote_apply() runs them (the words of `mousiki --cmd` and the phone), RadioApp::cli_playback_command() answers.
bool is_radio_playback_command(const std::string& name);

std::string radio_help_line(const RadioCommand& c);
std::string radio_help_text();
std::vector<std::string> radio_command_list_lines();   // "usage<TAB>description" of every command

// The settings `set` / `get` can reach: the on / off rows of the radio (no texts, colours, paths, keys, remote app address / port / PIN).
struct RadioCliSetting {
    const char* key;
    bool RadioSettings::*field;
};
const std::vector<RadioCliSetting>& radio_cli_settings();
const RadioCliSetting* find_radio_cli_setting(const std::string& key);   // the key in any case

}  // namespace mousiki::radio
