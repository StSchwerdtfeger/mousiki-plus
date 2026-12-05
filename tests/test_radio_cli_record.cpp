// The radio's command line, line by line: every reply (and whether it failed) of a fixed list of lines, typed, from a script, from the
// phone and from the network. Written before and after a change of the command code (MOUSIKI_RADIO_CLI_DUMP=<file>) and compared, it
// shows every answer that changed -- the way the dispatch table of RadioApp::cli_exec() was introduced without changing the commands.
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "radio_app.h"
#include "test_framework.h"

using namespace mousiki;
using namespace mousiki::radio;

TEST(radio_cli_dump_when_asked) {
    const char* out = std::getenv("MOUSIKI_RADIO_CLI_DUMP");
    if (!out || !*out) return;   // (only when a record is wanted)
    mt::TempHome home;
    RadioApp& app = *new RadioApp;   // (never destroyed: its engine's threads end only with the program)
    const std::vector<std::string> lines = {
        "",
        "bogus",
        "help",
        "help tune",
        "help bogus",
        "?",
        "/STATUS",
        "status",
        "now",
        "echo hi there",
        "echo",
        "get",
        "get volume",
        "get state",
        "get station",
        "get title",
        "get artist",
        "get muted",
        "get behind",
        "get StereoSound",
        "get bogus",
        "settings",
        "settings sound",
        "settings zzz",
        "set",
        "set StereoSound",
        "set StereoSound off",
        "set StereoSound maybe",
        "set StereoSound toggle",
        "set bogus on",
        "get StereoSound",
        "timers",
        "in",
        "in x",
        "in 10m",
        "in 10m stop",
        "cancel 99",
        "cancel all",
        "timers",
        "wait",
        "wait x",
        "wait 1s",
        "hooks",
        "scripts",
        "run",
        "run nothing",
        "alias",
        "alias zz",
        "alias zz = echo z",
        "zz",
        "zz extra",
        "alias tune = x",
        "alias pp = x",
        "alias quit = x",
        "alias",
        "unalias zz",
        "unalias zz",
        "if",
        "if playing stop",
        "if !playing echo not playing",
        "if not playing echo neg",
        "if bogus x",
        "if muted",
        "open",
        "open bogus",
        "open console",
        "open settings",
        "edit",
        "edit bad/name",
        "window",
        "window bogus",
        "window video",
        "window scope maybe",
        "stations",
        "st",
        "stations zzzz",
        "tune",
        "tune 99999",
        "tune zzzz",
        "t zzzz",
        "pause",
        "seek 10",
        "seek",
        "live",
        "volume",
        "v",
        "volume 50",
        "volume +5",
        "vol -3",
        "volume-up",
        "volume-down 3",
        "mute",
        "m",
        "unmute",
        "toggle-mute",
        "playback-mode",
        "playback-mode",
        "stop",
        "update foo",
        "quit",
        "exit",
        "force pause",
        "echo a; echo b",
        "echo a; bogus; echo c",
        "-bogus",
    };
    std::ostringstream all;
    const std::pair<cli::Origin, const char*> origins[] = {
        {cli::Origin::Typed, "typed"}, {cli::Origin::Script, "script"}, {cli::Origin::Remote, "remote"}, {cli::Origin::Network, "network"}};
    for (const auto& [origin, oname] : origins) {
        for (const std::string& l : lines) {
            UiModel& um = app.ui.model;   // (back to the main screen before each line)
            um.cheat_open = um.wizard_open = um.hmenu.open = um.settings.open = um.menu.open = um.browse.open = um.lmenu.open = um.stov.open = false;
            um.overlay = 0;
            um.cliov.open = false;
            all << oname << " | " << l << " => " << app.cli_run(l, origin) << "\n";
        }
        app.cli_run("cancel all", cli::Origin::Typed);
        app.cli_run("unalias zz", cli::Origin::Typed);
    }
    std::ofstream f(out, std::ios::binary);
    f << all.str();
}
