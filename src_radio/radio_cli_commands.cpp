// The commands of the radio's command line (radio_cli_commands.h).
#include "radio_cli_commands.h"

#include <cctype>

#include "cli_core.h"

namespace mousiki::radio {

namespace {
std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
}  // namespace

const std::vector<RadioCommand>& radio_commands() {
    static const std::vector<RadioCommand> kRadioCmds = {
        {"help", "[command]", "this list, or one command", true},
        {"update", "[check | yt-dlp]", "compare the installed yt-dlp with the newest release, or update yt-dlp (typed commands only)", false},
        {"status", "", "what plays: station, song, volume, live / paused / behind", true},
        {"play", "[n | words]", "tune the station under the cursor (or station n, or the first one that matches the words), or resume a paused / muted one",
         true},
        {"pause", "", "pause the live stream (it keeps buffering; play continues where you were)", true},
        {"stop", "", "stop the station", true},
        {"play-pause", "", "pause / resume", true},
        {"next", "", "next station", true},
        {"prev", "", "previous station", true},
        {"shuffle", "", "a random station", true},
        {"tune", "<n | words>", "tune station n of the list, or the first one whose name has all the words", true},
        {"stations", "[words]", "the stations (with their numbers), or those matching the words", true},
        {"info", "", "version, system, programs and libraries with their versions (takes a few seconds)", false},
        {"live", "", "back to the live edge after a pause or a rewind", true},
        {"seek", "<seconds>", "jump back (-30) or forward in the buffered stream", true},
        {"volume", "[+n | -n | n]", "volume (alone: show it)", true},
        {"volume-up", "[n]", "louder (default 5)", true},
        {"volume-down", "[n]", "quieter (default 5)", true},
        {"mute", "", "mute", true},
        {"unmute", "", "sound on", true},
        {"toggle-mute", "", "mute / unmute", true},
        {"playback-mode", "", "station order of next / prev: list <-> shuffle", true},
        {"get", "<what>", "volume state station title artist muted behind", true},
        {"echo", "<text>", "print text (for scripts)", true},
        {"wait", "<time>", "a script waits: 5, 5s, 2m, 1h30m", true},
        {"in", "<time> <command>", "run a command later: in 30m stop", true},
        {"timers", "", "the commands waiting for their time", true},
        {"cancel", "[n | all]", "cancel a timer (or all)", true},
        {"if", "<condition> <command>", "playing paused stopped muted unmuted volume>50 ... (! negates)", true},
        {"run", "<script>", "run a script from the cli folder", true},
        {"scripts", "", "the scripts in the cli folder", true},
        {"open", "<where>", "open console, scripts, settings, history, cheatsheet", false},
        {"window", "<scope|spectro|milkdrop|chladni|all> [on|off|toggle]",
         "the extra windows (oscilloscope, spectrogram, MilkDrop, Chladni): open / close / toggle one, or all at once", false},
        {"edit", "[script]", "the script overlay (an editor for the scripts of the cli folder)", false},
        {"alias", "[name = commands]", "your own short name for commands (alias night = volume 25; stop); alone: list them", false},
        {"unalias", "<name>", "remove an alias", false},
        {"hooks", "", "the event hooks of hooks.cli (on station-change = ...)", true},
        {"settings", "[words]", "the settings `set` can change, with their values", true},
        {"set", "<setting> <on|off|toggle>", "change a setting and save it (not over the network)", false},
    };
    return kRadioCmds;
}

const RadioCommand* find_radio_command(const std::string& name) {
    for (const RadioCommand& c : radio_commands())
        if (name == c.name) return &c;
    return nullptr;
}

const std::vector<std::pair<const char*, const char*>>& radio_short_forms() {
    static const std::vector<std::pair<const char*, const char*>> kRadioAlias = {
        {"pp", "play-pause"}, {"toggle", "play-pause"}, {"previous", "prev"}, {"skip", "next"},   {"vol", "volume"}, {"v", "volume"},       {"m", "mute"},
        {"?", "help"},        {"now", "status"},        {"sleep", "wait"},    {"st", "stations"}, {"t", "tune"},     {"windows", "window"},
    };
    return kRadioAlias;
}

bool is_radio_short_form(const std::string& name) {
    for (const auto& a : radio_short_forms())
        if (name == a.first) return true;
    return false;
}

void radio_split_command(const std::string& line, std::string& name, std::string& arg) {
    name = line;
    arg.clear();
    if (const size_t sp = line.find_first_of(" \t"); sp != std::string::npos) {
        name = line.substr(0, sp);
        arg = cli::trim(line.substr(sp + 1));
    }
    name = lower(name);
    if (!name.empty() && name[0] == '/') name.erase(0, 1);
    for (const auto& a : radio_short_forms())
        if (name == a.first) {
            name = a.second;
            break;
        }
    if (name == "play" && !arg.empty()) name = "tune";   // (`play beta` plays the first station that matches, as in the player; it was ignored here)
}

std::string radio_network_refusal(const std::string& name) {
    const RadioCommand* c = find_radio_command(name);
    if (name == "force" || (c && !c->net))
        return name + " is not allowed over the network";   // (`force` is no command of the radio: never from the network either)
    return "";
}

bool is_radio_playback_command(const std::string& name) {
    return name == "play" || name == "pause" || name == "stop" || name == "play-pause" || name == "next" || name == "prev" || name == "shuffle" ||
        name == "live" || name == "seek" || name == "volume" || name == "volume-up" || name == "volume-down" || name == "mute" || name == "unmute" ||
        name == "toggle-mute" || name == "playback-mode";
}

std::string radio_help_line(const RadioCommand& c) { return std::string(c.name) + (*c.usage ? " " : "") + c.usage + "  --  " + c.help; }

std::string radio_help_text() {
    std::string r = "radio commands (`;` chains them, `wait 5s` pauses a script, `-cmd` goes on after an error):";
    for (const RadioCommand& c : radio_commands()) r += "\n  " + radio_help_line(c);
    return r;
}

std::vector<std::string> radio_command_list_lines() {
    std::vector<std::string> v;
    for (const RadioCommand& c : radio_commands()) v.push_back(std::string(c.name) + (*c.usage ? " " : "") + c.usage + "\t" + c.help);
    return v;
}

const std::vector<RadioCliSetting>& radio_cli_settings() {
    static const std::vector<RadioCliSetting> kRadioSettings = {
        {"OnAirAscii", &RadioSettings::on_air_ascii},    {"SignBorder", &RadioSettings::sign_border},        {"PulseWave", &RadioSettings::pulse_wave},
        {"DummyButtons", &RadioSettings::dummy_buttons}, {"Visualizer", &RadioSettings::element_visualizer}, {"StereoSound", &RadioSettings::stereo},
        {"NormalizeVolume", &RadioSettings::normalize},  {"TuneNoise", &RadioSettings::tune_noise},          {"MarqueeScrolling", &RadioSettings::marquee},
        {"UseOscilloscope", &RadioSettings::use_osci},   {"UseSpectrogram", &RadioSettings::use_spectro},    {"UseSphere", &RadioSettings::use_sphere},
    };
    return kRadioSettings;
}

const RadioCliSetting* find_radio_cli_setting(const std::string& key) {
    const std::string k = lower(key);
    for (const RadioCliSetting& e : radio_cli_settings())
        if (lower(e.key) == k) return &e;
    return nullptr;
}

}  // namespace mousiki::radio
