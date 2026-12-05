// The commands of the player's command line (cli_commands.h).
#include "cli_commands.h"

#include "cli_core.h"
#include "utf8_util.h"

namespace muisc::cli {

const std::vector<Command>& commands() {
    static const std::vector<Command> kCmds = {
        // name            usage                          help                                                       arg caution remote_cmd(= also a `mousiki --cmd` word) net(= also from the network)
        {"play-pause",    "",                            "toggle play / pause",                                     0, false, true, true},
        {"pause",         "",                            "pause (stop is the same here)",                           0, false, true, true},
        {"stop",          "",                            "pause",                                                   0, false, true, true},
        {"next",          "",                            "next title (with a queue: its next one)",                0, false, true, true},
        {"prev",          "",                            "previous title",                                          0, false, true, true},
        {"shuffle",       "",                            "shuffle next (a random title)",                           0, false, true, true},
        {"play",          "[words]",                     "play the first local title that matches; alone: resume",  3, false, true, true},
        {"volume",        "<0-100 | +n | -n>",           "set / change the volume",                                 2, false, true, true},
        {"volume-up",     "[n]",                         "louder (5)",                                              1, false, true, true},
        {"volume-down",   "[n]",                         "quieter (5)",                                             1, false, true, true},
        {"mute",          "",                            "mute",                                                    0, false, true, true},
        {"unmute",        "",                            "unmute",                                                  0, false, true, true},
        {"toggle-mute",   "",                            "mute / unmute",                                           0, false, true, true},
        {"seek",          "<seconds>",                   "jump forward / back (seek -30)",                          2, false, true, true},
        {"playback-mode", "",                            "next playback mode (list, repeat, shuffle ...)",          0, false, true, true},
        {"switch-mode",   "[-1]",                        "next mode: player, radio, audio book",                    1, false, true, false},
        {"wizard",        "",                            "open / close the help wizard",                            0, false, true, false},
        {"playlist",      "<n>",                         "queue saved playlist n (see playlists)",                  2, false, true, true},
        {"playlists",     "",                            "the saved playlists with their numbers",                  0, false, false, true},
        {"track",         "<n>",                         "play title n of the list",                                2, false, true, true},
        {"book-open",     "<n>",                         "audio book: open / play row n of the library tree",       2, false, true, true},
        {"queue",         "[words | next words | remove n | shuffle | clear]", "the queue: show; add the first match to its end / next; remove title n; shuffle; clear", 3, false, false, true},
        {"clear-queue",   "",                            "clear the queue",                                         0, true,  true, false},
        {"search",        "[words]",                     "filter the local list (alone: clear the filter)",         3, false, false, true},
        {"filter",        "[add <name> <query> | save <name> <query> | remove <name> | use <name> | off]", "library filters for SHIFT+t: add = this session only, save = permanent; alone: the list", 3, false, false, true},
        {"status",        "",                            "what plays now",                                          0, false, false, true},
        {"get",           "<what>",                      "a value: volume state title artist album position duration queue mode muted, or a setting", 3, false, false, true},
        {"set",           "<setting> <value>",           "change and save a flag / number setting (settings lists them)", 3, false, false, false},
        {"settings",      "[words]",                     "the settings that set can change",                        3, false, false, true},
        {"open",          "<where>",                     "open console, settings, cheatsheet, wizard, history, queue, folders, equalizer, playlist", 3, false, false, false},
        {"window",        "<scope|spectro|milkdrop|chladni|video|all> [on|off|toggle]", "the extra windows (oscilloscope, spectrogram, MilkDrop, Chladni, video): open / close / toggle one, or all at once", 3, false, true, false},
        {"edit",          "[script]",                    "open the script overlay (library and editor), on a script",   3, false, false, false},
        {"rescan",        "",                            "scan the music folders again",                            0, false, false, false},
        {"library-check", "",                            "open the Messy Library? report (the check runs in the background; status shows library_check)", 0, false, false, false},
        {"update",        "[check | yt-dlp]",            "compare yt-dlp with the newest release; update yt-dlp installs it (force in a script)", 3, false, false, false},
        {"echo",          "<text>",                      "write text (a script's message)",                         3, false, false, true},
        {"log",           "<text>",                      "write text into the log of the console",                  3, false, false, true},
        {"wait",          "<time>",                      "a script waits: 5, 5s, 2m, 1h30m",                        3, false, false, true},
        {"in",            "<time> <command>",            "run a command later: in 30m pause",                       3, false, false, true},
        {"timers",        "",                            "the commands waiting for their time",                     0, false, false, true},
        {"hooks",         "",                            "the event hooks of hooks.cli (on track-change = ...)",    0, false, false, true},
        {"cancel",        "[n | all]",                   "cancel a timer (or all)",                                 3, false, false, true},
        {"if",            "<condition> <command>",       "playing paused stopped muted queue-empty volume>50 (! negates)", 3, false, false, true},
        {"run",           "<script>",                    "run a script of the cli folder",                          3, false, false, true},
        {"scripts",       "",                            "the scripts",                                             0, false, false, true},
        {"alias",         "[name = commands]",           "a short name for commands (alone: the list)",             3, false, false, false},
        {"unalias",       "<name>",                      "remove an alias",                                         3, false, false, false},
        {"force",         "<command>",                   "run a command that asks for confirmation, without asking", 3, false, false, false},
        {"yes",           "",                            "confirm what was asked",                                  0, false, false, false},
        {"clear",         "",                            "clear the reply rows",                                    0, false, false, true},
        {"quit",          "",                            "quit Mousiki",                                            0, true,  true, false},
        {"help",          "[command]",                   "this list; help <command> for one", 3, false, false, true},
    };
    return kCmds;
}

const Command* find_command(const std::string& name) {
    for (const Command& c : commands()) if (name == c.name) return &c;
    return nullptr;
}

const std::vector<std::pair<const char*, const char*>>& short_forms() {
    static const std::vector<std::pair<const char*, const char*>> kShort = {
        {"toggle", "play-pause"}, {"pp", "play-pause"}, {"vol", "volume"}, {"vol-up", "volume-up"}, {"vol-down", "volume-down"},
        {"m", "playback-mode"}, {"mode", "playback-mode"}, {"previous", "prev"}, {"skip", "next"}, {"clearqueue", "clear-queue"},
        {"q", "queue"}, {"windows", "window"}, {"s", "search"}, {"find", "search"}, {"?", "help"}, {"now", "status"}, {"exit", "quit"}, {"sleep", "wait"},
    };
    return kShort;
}

void split_command(const std::string& line, std::string& name, std::string& arg) {
    name = line;
    arg.clear();
    if (const size_t sp = line.find_first_of(" \t"); sp != std::string::npos) { name = line.substr(0, sp); arg = trim(line.substr(sp + 1)); }
    name = ascii_lower_str(name);
    if (!name.empty() && name[0] == '/') name.erase(0, 1);
    for (const auto& a : short_forms()) if (name == a.first) { name = a.second; break; }
}

bool numeric_arg(const std::string& a) {
    if (a.empty() || a.size() > 12) return false;
    bool digit = false;
    for (char c : a) {
        if (c >= '0' && c <= '9') digit = true;
        else if (c != '+' && c != '-' && c != '.') return false;
    }
    return digit;
}

std::string arg_error(const Command& c, const std::string& arg) {
    const std::string name = c.name;
    if (c.arg == 0 && !arg.empty()) return name + " takes no argument";
    if (c.arg == 2 && arg.empty()) return name + " needs a number, e.g. " + name + " 60";
    if ((c.arg == 1 || c.arg == 2) && !arg.empty() && !numeric_arg(arg)) return name + " needs a number, e.g. " + name + (c.arg == 2 ? " 60" : " 10");
    return "";
}

std::string network_refusal(const std::string& name, const std::string& arg) {
    // the harmless set: nothing that quits, changes settings or scripts, opens screens or empties the queue, and no `force` (so also
    // `run` of a script cannot do more than the endpoint itself)
    if (const Command* c = find_command(name); c && !c->net) return name + " is not allowed over the network (use it at the keyboard, or `mousiki --cli` on this computer)";
    if (name == "queue" && ascii_lower_str(trim(arg)).compare(0, 5, "clear") == 0) return "queue clear is not allowed over the network";
    if (name == "filter") {
        const std::string w = ascii_lower_str(trim(arg));
        if (w.compare(0, 4, "save") == 0 || w.compare(0, 6, "remove") == 0) return "filter save / remove (they change a file) are not allowed over the network";
    }
    return "";
}

std::string help_line(const Command& c) {
    return std::string(c.name) + (c.usage[0] ? " " : "") + c.usage + "  --  " + c.help + (c.caution ? "  (asks for yes; force in scripts)" : "");
}

std::string help_text(bool typed) {
    std::string r = "commands (a line may hold several, separated by ;  ESC leaves  ↑↓ history  CTRL+→ completes):";
    for (const Command& c : commands()) r += std::string("\n  ") + c.name + (c.usage[0] ? " " : "") + c.usage + "  --  " + c.help + (c.caution ? (typed ? "  [asks for yes]" : "  [needs force]") : "");
    r += "\nshort forms: vol m toggle q s now skip; scripts: <config>/cli/*.cli, startup.cli runs at the start; there is no command that deletes anything; help <command> for one";
    return r;
}

std::vector<std::string> command_list() {
    std::vector<std::string> v;
    for (const Command& c : commands()) v.push_back(std::string(c.name) + (c.usage[0] ? " " : "") + c.usage + "\t" + c.help + (c.caution ? "  (force in scripts)" : ""));
    return v;
}

}  // namespace muisc::cli
