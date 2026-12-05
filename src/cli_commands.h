// The commands of the player's command line, without the player: the table of what exists (usage, help, kind of argument, safety,
// whether it may come from the network), the short forms, how a line becomes a command name and its argument, and the checks that
// come before a command runs (its argument, the network's allow-list). What a command does is App's (app_cli.cpp: one handler per
// command, found by name). (tests: tests/test_cli_commands.cpp)
#pragma once
#include <string>
#include <utility>
#include <vector>

namespace mousiki::cli {

struct Command {
    const char* name;
    const char* usage;
    const char* help;
    int arg;           // 0 none, 1 an optional number, 2 a number is needed, 3 text (the command parses it itself)
    bool caution;      // cannot be undone: typed it asks for yes, from a script / outside it needs `force`
    bool remote_cmd;   // also a word of `mousiki --cmd` (the phone's commands)
    bool net;          // may come from the network (the web server /api/cli: Home Assistant & co) -- the harmless ones only. A new
                       // command is CLOSED to the network until its row says true (it was a list of the forbidden ones before,
                       // which a new command escaped)
};

const std::vector<Command>& commands();                  // in the order of `help`
const Command* find_command(const std::string& name);    // nullptr: no such command (a short form is not resolved here)
const std::vector<std::pair<const char*, const char*>>& short_forms();   // {"vol", "volume"}, {"pp", "play-pause"} ...

// "Volume  +5" -> name "volume", arg "+5": the first word, lower case, without a leading '/', a short form replaced by its
// command; the rest trimmed.
void split_command(const std::string& line, std::string& name, std::string& arg);
// A number argument: digits with + - . only, at most 12 characters.
bool numeric_arg(const std::string& a);
// What a command's argument lacks ("" = fine): no argument wanted, a number needed / expected.
std::string arg_error(const Command& c, const std::string& arg);
// Why a line from the network may not run ("" = it may): a command that is not open to the network, `queue clear`, `filter save` /
// `filter remove`. (An unknown name is no network matter: it fails as unknown, or runs a user's alias line by line.)
std::string network_refusal(const std::string& name, const std::string& arg);

// One command's line of `help <command>`, and the whole list of `help` (`typed`: a person reads it -- [asks for yes], else [needs force]).
std::string help_line(const Command& c);
std::string help_text(bool typed);
// "usage<TAB>description" of every command (the list of the script overlay, [h]).
std::vector<std::string> command_list();

}  // namespace mousiki::cli
