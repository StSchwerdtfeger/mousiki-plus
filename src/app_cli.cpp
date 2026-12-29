// The command line of Mousiki: "/c:" in the search bar, the third pane of the console overlay ([t]), scripts (<config folder>/cli/*.cli),
// the startup file, timers, and `mousiki --cmd / --cli / --query` from outside. One interpreter for all of them.
//
// A line is a chain of commands separated by ';'. A chain or a script runs as a Job: its commands one after the other; `wait 5s` makes the job
// sleep, an error ends it (a script line that starts with '-' may fail). Where a line comes from (Origin) decides the safety:
//   Typed   a person at the keyboard: a command that cannot be undone (`quit`, `clear-queue` ...) asks for `yes` first
//   Script  a script or the startup file, Remote: `mousiki --cmd`, the phone, a hook: such a command is refused unless written `force <command>`
// There is no command that deletes files, playlists or settings. `set` only reaches flags and numbers (settings.h: cli_setting_set).
#include "app.h"
#include "sys_info.h"
#include "scope_window.h"
#include "remote_control.h"
#include "console_log.h"
#include "utf8_util.h"
#include "text_edit.h"
#include "app_internal.h"
#include "app_state_cheat.h"
#include "app_state_cliov.h"
#include "string_util.h"
#include "cli_commands.h"
#include "cli_core.h"
#include "playlist_state.h"
#include "lib_filter.h"
#include "settings.h"
#include "ytdlp_update.h"
#include <algorithm>
#include <cstdio>
#include <sstream>

namespace mousiki {

using cli::Origin;

namespace {

using cli::numeric_arg;
using Cmd = cli::Command;
const Cmd* find_cmd(const std::string& n) { return cli::find_command(n); }
std::string with_artist(const std::string& a) { return a.empty() || a == "-" ? std::string() : " - " + a; }

std::string join_lines(const std::vector<std::string>& v) {
    std::string r;
    for (size_t i = 0; i < v.size(); ++i) r += (i ? "\n" : "") + v[i];
    return r;
}

}  // namespace

// Every command with its usage and a very short description, "usage<TAB>description" (the list of the script overlay, [h]).
std::vector<std::string> cli_command_list() { return cli::command_list(); }

cli::State App::cli_state() const {
    cli::State st;
    st.has_track = has_track_;
    st.paused = has_track_ && player_.is_paused();
    st.muted = muted_;
    st.volume = player_.volume();
    st.queue = queue_.size();
    st.position = has_track_ ? player_.poll_elapsed() : 0.0;
    st.duration = has_track_ ? static_cast<double>(total_sec_) : 0.0;
    return st;
}

bool App::cli_in_search() const {
    if (mode_ != Mode::Search) return false;
    const std::string& b = search_.buffer;
    size_t i = 0;
    while (i < b.size() && b[i] == ' ') ++i;
    return b.size() >= i + 2 && (b[i] == 'c' || b[i] == 'C') && b[i + 1] == ':';
}

// A line from outside the job machinery (typed, a script, `mousiki --cmd`): runs at once as far as it goes without waiting.
std::string App::cli_run(const std::string& raw, Origin origin, const std::string& reply_id) {
    const std::string line = cli::trim(raw);
    if (line.empty()) return "";
    if (origin == Origin::Typed) {
        cli_up_ = 0;
        console_cli_up_ = 0;
        cli_out_.push_back("> " + line);
        if (cli_hist_.empty() || cli_hist_.back() != line) cli_hist_.push_back(line);
        if (cli_hist_.size() > 100) cli_hist_.pop_front();
        cli_hist_pos_ = -1;
    }
    log_event(std::string("CLI") +
              (origin == Origin::Typed         ? ""
                   : origin == Origin::Script  ? " (script)"
                   : origin == Origin::Network ? " (network)"
                                               : " (remote)") +
              ": " + line);
    cli::Job job;
    job.origin = origin;
    job.reply_id = reply_id;
    job.label = line;
    job.lines.push_back(line);
    cli_step(job);
    std::string reply = job.out.empty() ? std::string() : job.out.back();
    if (job.lines.empty() && !job.waiting) cli_finish(job);
    else cli_jobs_.push_back(std::move(job));
    force_redraw_ = true;
    return reply;
}

void App::cli_finish(cli::Job& job) {
    if (!job.reply_id.empty()) remote::reply(job.reply_id, !job.failed, join_lines(job.out));
}

void App::cli_step(cli::Job& job) {
    job.waiting = false;
    while (!job.lines.empty()) {
        if (++job.executed > 1000) {
            job.failed = true;
            job.lines.clear();
            job.out.push_back("error: more than 1000 lines in one run (a script that calls itself?)");
            break;
        }
        bool soft = false;
        const std::string line = cli::script_line(job.lines.front(), soft);
        job.lines.pop_front();
        if (line.empty()) continue;
        // `alias name = a; b` defines an alias of the whole chain: the line is not split here
        const bool is_alias_def = cli::is_alias_definition(line);
        const std::vector<std::string> parts = is_alias_def ? std::vector<std::string>{line} : cli::split_chain(line);
        if (parts.size() > 1) {   // a chain: its commands go to the front, in order
            for (size_t i = parts.size(); i-- > 0;) job.lines.push_front((soft ? "-" : "") + parts[i]);
            continue;
        }
        bool ok = true;
        const std::string reply = cli_exec(parts.empty() ? line : parts[0], job, ok, false);
        if (job.retry) {   // a title is still loading and the command could not start: the same line again in a moment (not shown, not counted)
            job.retry = false;
            --job.executed;
            job.lines.push_front((soft ? "-" : "") + (parts.empty() ? line : parts[0]));
            job.waiting = true;
            job.wait_until = std::chrono::steady_clock::now() + std::chrono::milliseconds(100);
            break;
        }
        if (job.silent) {   // a title was started: its answer comes with the settle line, which is next in the job
            job.silent = false;
            if (job.waiting) break;
            continue;
        }
        const std::string shown = ok ? reply : "error: " + reply;
        job.out.push_back(shown);
        if (job.origin == Origin::Typed) {
            std::istringstream in(shown);
            for (std::string l; std::getline(in, l);) cli_out_.push_back("  " + l);
            while (cli_out_.size() > 200) cli_out_.pop_front();
            cli_reply_ = shown.substr(0, shown.find('\n'));
            ++cli_reply_serial_;
        } else if (!ok) log_event("CLI error: " + reply + "  [" + job.label + "]");
        if (job.to_overlay && cliov_) {   // the script overlay shows the answers at the bottom of its editor
            std::istringstream in(shown);
            for (std::string l; std::getline(in, l);) cliov_->out.push_back("  " + l);
            while (cliov_->out.size() > 100) cliov_->out.erase(cliov_->out.begin());
        }
        if (!ok && !soft) {
            job.failed = true;
            job.lines.clear();
            break;
        }
        if (job.waiting) break;
    }
}

// Once per frame: timers that are due start their commands, jobs whose wait is over go on, the startup script runs once.
void App::cli_tick() {
    const auto now = std::chrono::steady_clock::now();
    if (cli_started_at_ == std::chrono::steady_clock::time_point{}) cli_started_at_ = now;
    if (!cli_startup_done_ && now - cli_started_at_ > std::chrono::milliseconds(2500)) {   // (the library has been read by then)
        cli_startup_done_ = true;
        std::vector<std::string> lines;
        std::string err;
        if (cli::read_script("startup", lines, err)) {
            cli::Job job;
            job.origin = Origin::Script;
            job.label = "startup";
            for (const std::string& l : lines) job.lines.push_back(l);
            log_event("CLI: running startup.cli (" + std::to_string(lines.size()) + " lines)");
            cli_step(job);
            if (job.lines.empty() && !job.waiting) cli_finish(job);
            else cli_jobs_.push_back(std::move(job));
        }
    }
    for (size_t i = 0; i < cli_timers_.size();) {
        if (cli_timers_[i].at > now) {
            ++i;
            continue;
        }
        const cli::Timer t = cli_timers_[i];
        cli_timers_.erase(cli_timers_.begin() + static_cast<long>(i));
        cli_run(t.line, t.origin == Origin::Typed ? Origin::Script : t.origin);   // (a timer was set by a person, but nobody is there to confirm)
    }
    for (size_t i = 0; i < cli_jobs_.size();) {
        cli::Job& j = cli_jobs_[i];
        if (j.waiting && j.wait_until > now) {
            ++i;
            continue;
        }
        cli_step(j);
        if (j.lines.empty() && !j.waiting) {
            cli_finish(j);
            cli_jobs_.erase(cli_jobs_.begin() + static_cast<long>(i));
        } else ++i;
    }
    cli_hooks_tick();
}

// Looks at what the player does (a new title, pause / resume, the queue running empty, playback ended) and runs the matching lines of
// hooks.cli as a script (Origin::Script: nothing that asks for `yes` runs without `force`). Cheap: one compare per frame; the file is
// read only when an event happened. A hook that causes its own event (on pause = play) is cut off by the limiter (8 runs in 10 s).
void App::cli_hooks_tick() {
    if (!cli_startup_done_) return;   // (the first look is after the startup script)
    CliHookSnap now;
    now.valid = true;
    now.has = has_track_;
    now.paused = has_track_ && player_.is_paused();
    now.queue = queue_.size();
    if (has_track_) now.key = path_utf8(current_.path);
    if (cli_hook_snap_.valid) {
        const CliHookSnap& o = cli_hook_snap_;
        std::vector<std::string> ev;
        const auto t = std::chrono::steady_clock::now();
        if (now.has && (!o.has || o.key != now.key)) {
            cli_hook_track_pending_ = true;
            cli_hook_track_at_ = t;
        } else if (now.has && o.has && now.paused != o.paused) {
            if (t - cli_hook_track_at_ > std::chrono::milliseconds(800)) ev.push_back(now.paused ? "pause" : "resume");
        }
        if (o.has && !now.has) ev.push_back("idle");
        if (o.queue > 0 && now.queue == 0) ev.push_back("queue-empty");
        cli_hook_snap_ = now;
        // the new title counts once it has been there for half a second (the load is done: a `volume` in the hook sticks)
        if (cli_hook_track_pending_ && (!now.has || t - cli_hook_track_at_ >= std::chrono::milliseconds(500))) {
            cli_hook_track_pending_ = false;
            if (now.has) ev.insert(ev.begin(), "track-change");
        }
        for (const std::string& e : ev) cli_fire_hook(e);
    } else cli_hook_snap_ = now;
}

void App::cli_fire_hook(const std::string& event) {
    std::vector<std::string> lines;
    std::string err;
    if (!cli::read_script("hooks", lines, err)) return;
    const std::vector<cli::Hook> hooks = cli::parse_hooks(lines);
    std::vector<std::string> run;
    for (const cli::Hook& h : hooks)
        if (h.event == event) run.push_back(h.chain);
    if (run.empty()) return;
    if (!cli_hook_limit_.allow(std::chrono::steady_clock::now())) {
        if (!cli_hook_warned_) {
            cli_hook_warned_ = true;
            log_event("CLI: hooks paused: more than 8 runs in 10 s (does a hook cause its own event?)");
        }
        return;
    }
    cli_hook_warned_ = false;
    const TrackMetadata md = has_track_ ? display_metadata() : TrackMetadata{};
    const std::map<std::string, std::string> vals = {{"title", has_track_ ? md.name : std::string()},
                                                     {"artist", has_track_ && md.artist != "-" ? md.artist : std::string()},
                                                     {"album", has_track_ && md.album != "-" ? md.album : std::string()},
                                                     {"state",
                                                      !has_track_               ? "stopped"
                                                          : player_.is_paused() ? "paused"
                                                                                : "playing"},
                                                     {"volume", std::to_string(player_.volume())},
                                                     {"queue", std::to_string(queue_.size())},
                                                     {"position", std::to_string(static_cast<int>(has_track_ ? player_.poll_elapsed() : 0.0))}};
    for (const std::string& chain : run) {
        cli::Job job;
        job.origin = Origin::Script;
        job.label = "on " + event;
        job.lines.push_back(cli::expand_hook(chain, vals));
        log_event("CLI hook " + event + ": " + job.lines.front());
        cli_step(job);
        if (job.lines.empty() && !job.waiting) cli_finish(job);
        else cli_jobs_.push_back(std::move(job));
    }
}

std::string App::cli_exec(const std::string& line_in, cli::Job& job, bool& ok, bool forced) {
    std::string line = cli::trim(line_in);
    auto fail = [&](const std::string& m) {
        ok = false;
        return m;
    };
    // "Title - Artist  01:23/03:45  vol 60%": what the playback commands answer with (the user sees what happened, not just "ok")
    auto track_line = [this]() { return cli_track_line(); };

    // The answer of a command that started a title, once the title has loaded (see Job::settle_cmd): waits (silently) while it loads.
    if (line == cli::kSettleLine) {
        if (load_in_progress_.load() && job.load_waits < cli::kMaxLoadWaits) {
            ++job.load_waits;
            --job.executed;   // (a wait is not a new line)
            job.lines.push_front(cli::kSettleLine);
            job.waiting = true;
            job.wait_until = std::chrono::steady_clock::now() + std::chrono::milliseconds(100);
            job.silent = true;
            return std::string();
        }
        const bool late = load_in_progress_.load();   // (still loading after the longest wait: the answer says so)
        job.load_waits = 0;
        const std::string cmd = job.settle_cmd, text = job.settle_text, was = job.settle_was;
        job.settle_cmd.clear();
        job.settle_text.clear();
        job.settle_was.clear();
        if (late) return cmd + ": the title is still loading (it plays when it is there)";
        if (!text.empty()) return text;
        const std::string now = has_track_ ? display_metadata().name : std::string();
        const std::string was_note = was.empty() || was == now ? std::string() : "  (was: " + was + ")";
        if (cmd == "next") return "next: " + track_line() + was_note;
        if (cmd == "prev") return "previous: " + track_line() + was_note;
        if (cmd == "shuffle") return "shuffled to: " + track_line() + "  (queue " + std::to_string(queue_.size()) + ")";
        return "playing: " + track_line();   // track <n>
    }
    std::string name, arg;
    cli::split_command(line, name, arg);

    // from the web server (/api/cli: Home Assistant & co): the harmless set (cli_commands.cpp)
    if (job.origin == Origin::Network) {
        if (const std::string why = cli::network_refusal(name, arg); !why.empty()) return fail(why);
    }
    // the aliases of the user (aliases.cli): a name that is none of the commands
    if (!cli_aliases_loaded_) {
        cli_aliases_ = cli::load_aliases();
        cli_aliases_loaded_ = true;
    }
    if (!find_cmd(name)) {
        const auto it = cli_aliases_.find(name);
        if (it != cli_aliases_.end()) {
            const std::vector<std::string> body = cli::split_chain(it->second);
            if (body.empty()) return fail("empty alias " + name);
            for (size_t i = body.size(); i-- > 0;) job.lines.push_front(i + 1 == body.size() && !arg.empty() ? body[i] + " " + arg : body[i]);
            return "alias " + name;
        }
        return fail("unknown command \"" + name + "\" -- type help");
    }
    const Cmd& cmd = *find_cmd(name);

    // safety: a command that cannot be undone
    if (cmd.caution && !forced) {
        if (job.origin != Origin::Typed) return fail(name + " needs `force " + name + "` in a script or from outside");
        cli_confirm_.line = name;
        cli_confirm_.until = std::chrono::steady_clock::now() + std::chrono::seconds(20);
        return fail(name + " cannot be undone: type yes to run it (within 20 s), or force " + name);
    }
    if (const std::string e = cli::arg_error(cmd, arg); !e.empty()) return fail(e);

    // A command that starts a title waits while another title is still loading (the app would refuse it -- "still loading the previous track" --
    // and the answer would claim that it worked); `track n` says at once when the list has no title n.
    const bool starts_title =
        !audiobook_ && (name == "next" || name == "prev" || name == "shuffle" || name == "track" || (name == "play" && !arg.empty() && !numeric_arg(arg)));
    if (name == "track" && !audiobook_) {
        const int k = static_cast<int>(remote::number(arg, 0));
        if (k < 1 || k > static_cast<int>(local_view_.size()))
            return fail("track " + arg + ": no such title (the list has " + std::to_string(local_view_.size()) + ")");
    }
    if (starts_title) {
        if (load_in_progress_.load() && job.load_waits < cli::kMaxLoadWaits) {
            ++job.load_waits;
            job.retry = true;
            return std::string();
        }
        if (load_in_progress_.load()) return fail(name + ": the previous title is still loading (try again in a moment)");
        job.load_waits = 0;
    }


    // the command itself: its handler (the commands with an answer of their own), else a command of the player (cli_player_command)
    CliCall call{name, arg, job, ok, forced};
    for (const auto& [n, h] : cli_handlers())
        if (name == n) return (this->*h)(call);
    return cli_player_command(call);
}

// ---- the commands ------------------------------------------------------------------------------------------------------------
// One handler per command (cli_handlers() finds it by name); the commands of the player (`mousiki --cmd`, the phone) are run by
// remote_apply() in cli_player_command(), and their answer handler (cli_answers()) says what changed.

const std::vector<std::pair<const char*, App::CliHandler>>& App::cli_handlers() {
    static const std::vector<std::pair<const char*, CliHandler>> kHandlers = {
        {"help", &App::cli_cmd_help},
        {"clear", &App::cli_cmd_clear},
        {"yes", &App::cli_cmd_yes},
        {"force", &App::cli_cmd_force},
        {"echo", &App::cli_cmd_echo},
        {"log", &App::cli_cmd_log},
        {"wait", &App::cli_cmd_wait},
        {"in", &App::cli_cmd_in},
        {"hooks", &App::cli_cmd_hooks},
        {"timers", &App::cli_cmd_timers},
        {"cancel", &App::cli_cmd_cancel},
        {"if", &App::cli_cmd_if},
        {"run", &App::cli_cmd_run},
        {"scripts", &App::cli_cmd_scripts},
        {"alias", &App::cli_cmd_alias},
        {"unalias", &App::cli_cmd_alias},
        {"settings", &App::cli_cmd_settings},
        {"get", &App::cli_cmd_get},
        {"set", &App::cli_cmd_set},
        {"open", &App::cli_cmd_open},
        {"window", &App::cli_cmd_window},
        {"edit", &App::cli_cmd_edit},
        {"info", &App::cli_cmd_info},
        {"rescan", &App::cli_cmd_rescan},
        {"library-check", &App::cli_cmd_library_check},
        {"update", &App::cli_cmd_update},
        {"status", &App::cli_cmd_status},
        {"play", &App::cli_cmd_play},
        {"queue", &App::cli_cmd_queue},
        {"filter", &App::cli_cmd_filter},
        {"search", &App::cli_cmd_search},
        {"playlists", &App::cli_cmd_playlists},
        {"load", &App::cli_cmd_load},
    };
    return kHandlers;
}

const std::vector<std::pair<const char*, App::CliAnswer>>& App::cli_answers() {
    static const std::vector<std::pair<const char*, CliAnswer>> kAnswers = {
        {"pause", &App::cli_ans_pause},
        {"stop", &App::cli_ans_pause},
        {"play-pause", &App::cli_ans_play_pause},
        {"next", &App::cli_ans_next},
        {"prev", &App::cli_ans_next},
        {"shuffle", &App::cli_ans_shuffle},
        {"seek", &App::cli_ans_seek},
        {"volume", &App::cli_ans_volume},
        {"volume-up", &App::cli_ans_volume},
        {"volume-down", &App::cli_ans_volume},
        {"mute", &App::cli_ans_mute},
        {"unmute", &App::cli_ans_mute},
        {"toggle-mute", &App::cli_ans_mute},
        {"playback-mode", &App::cli_ans_playback_mode},
        {"clear-queue", &App::cli_ans_clear_queue},
        {"wizard", &App::cli_ans_wizard},
        {"switch-mode", &App::cli_ans_switch_mode},
        {"track", &App::cli_ans_track},
        {"book-open", &App::cli_ans_track},
        {"playlist", &App::cli_ans_playlist},
    };
    return kAnswers;
}

// "Title - Artist  01:23/03:45  vol 60%": what the playback commands answer with (the user sees what happened, not just "ok")
std::string App::cli_track_line() const {
    if (!has_track_) return std::string();
    const TrackMetadata md = display_metadata();
    return md.name + (md.artist != "-" && !md.artist.empty() ? " - " + md.artist : std::string()) + "  " + clock_text(player_.poll_elapsed()) + "/" +
        clock_text(static_cast<double>(total_sec_)) + "  vol " + std::to_string(player_.volume()) + "%" + (muted_ ? " (muted)" : "");
}

std::string App::cli_state_word() const { return !has_track_ ? "stopped" : player_.is_paused() ? "paused" : "playing"; }

// The command has started a title (it loads in the background): the answer waits for it (see Job::settle_cmd). false: nothing is loading.
bool App::cli_settle(cli::Job& job, const std::string& cmd, const std::string& text, const std::string& was) {
    if (!load_in_progress_.load()) return false;
    job.settle_cmd = cmd;
    job.settle_text = text;
    job.settle_was = was;
    job.load_waits = 0;
    job.lines.push_front(cli::kSettleLine);
    job.silent = true;
    return true;
}

// The commands of `mousiki --cmd` (the phone's): remote_apply() runs them; each answers with what happened (state, title, position, volume).
std::string App::cli_player_command(CliCall& call) {
    const std::string& name = call.name;
    const std::string& arg = call.arg;
    if (name == "shuffle" && audiobook_) return call.fail("no shuffle in the audio book mode");
    CliWas was;
    was.had = has_track_;
    was.paused = was.had && player_.is_paused();
    was.title = was.had ? display_metadata().name : std::string();
    was.volume = player_.volume();
    was.muted = muted_;
    was.queue = queue_.size();
    was.mode = settings_.play_mode;
    remote_apply({name, arg, "", false});
    if (name == "quit") return "bye";
    if ((name == "next" || name == "prev" || name == "shuffle" || name == "track") && !audiobook_ && cli_settle(call.job, name, "", was.title))
        return std::string();
    const std::string tl = cli_track_line();
    for (const auto& [n, h] : cli_answers())
        if (name == n) return (this->*h)(call, was, tl);
    return "ok: " + name + (arg.empty() ? std::string() : " " + arg);
}

std::string App::cli_cmd_help(CliCall& call) {
    const std::string& arg = call.arg;
    if (!arg.empty()) {
        const cli::Command* c = cli::find_command(ascii_lower_str(arg));
        if (!c) return call.fail("no command \"" + arg + "\"");
        return cli::help_line(*c);
    }
    return cli::help_text(call.job.origin == Origin::Typed);   // (the answer itself: the output pane shows the list, no need to look into the log)
}

std::string App::cli_cmd_clear(CliCall& /*call*/) {
    cli_out_.clear();
    cli_reply_.clear();
    return "";
}

std::string App::cli_cmd_yes(CliCall& call) {
    cli::Job& job = call.job;
    bool& ok = call.ok;
    auto fail = [&call](const std::string& m) { return call.fail(m); };
    if (job.origin != Origin::Typed) return fail("yes is for the keyboard; use force <command> in a script");
    if (cli_confirm_.line.empty() || std::chrono::steady_clock::now() > cli_confirm_.until) return fail("nothing waits for yes");
    const std::string l = cli_confirm_.line;
    cli_confirm_.line.clear();
    return cli_exec(l, job, ok, true);
}

std::string App::cli_cmd_force(CliCall& call) {
    const std::string& arg = call.arg;
    cli::Job& job = call.job;
    bool& ok = call.ok;
    auto fail = [&call](const std::string& m) { return call.fail(m); };
    if (arg.empty()) return fail("force <command>");
    return cli_exec(arg, job, ok, true);
}

std::string App::cli_cmd_echo(CliCall& call) {
    const std::string& arg = call.arg;
    return arg;
}

std::string App::cli_cmd_log(CliCall& call) {
    const std::string& arg = call.arg;
    log_event("CLI: " + arg);
    return "logged";
}

std::string App::cli_cmd_wait(CliCall& call) {
    const std::string& arg = call.arg;
    cli::Job& job = call.job;
    auto fail = [&call](const std::string& m) { return call.fail(m); };
    double sec = 0;
    if (!cli::parse_duration(arg, sec, 3600.0)) return fail("wait <time>: 5, 5s, 2m (at most 1h)");
    job.waiting = true;
    job.wait_until = std::chrono::steady_clock::now() + std::chrono::milliseconds(static_cast<long long>(sec * 1000));
    return "waiting " + cli::duration_text(sec);
}

std::string App::cli_cmd_in(CliCall& call) {
    const std::string& arg = call.arg;
    cli::Job& job = call.job;
    auto fail = [&call](const std::string& m) { return call.fail(m); };
    const size_t sp = arg.find_first_of(" \t");
    double sec = 0;
    if (sp == std::string::npos || !cli::parse_duration(arg.substr(0, sp), sec)) return fail("in <time> <command>, e.g. in 30m pause (at most 24h)");
    const std::string what = cli::trim(arg.substr(sp + 1));
    if (what.empty()) return fail("in <time> <command>");
    if (job.origin == Origin::Network) {   // what the network may not run is refused now, not silently when the timer fires
        for (const std::string& part : cli::split_chain(what)) {
            std::string n, a;
            cli::split_command(part, n, a);
            if (const std::string why = cli::network_refusal(n, a); !why.empty()) return fail(why);
        }
    }
    if (cli_timers_.size() >= 50) return fail("50 timers are waiting: cancel some");
    cli::Timer t;
    t.at = std::chrono::steady_clock::now() + std::chrono::milliseconds(static_cast<long long>(sec * 1000));
    t.line = what;
    t.origin = job.origin;
    t.id = ++cli_timer_serial_;
    cli_timers_.push_back(t);
    return "timer " + std::to_string(t.id) + ": in " + cli::duration_text(sec) + " -- " + what;
}

std::string App::cli_cmd_hooks(CliCall& /*call*/) {
    std::vector<std::string> hl;
    std::string err;
    std::string evs;
    for (const std::string& e : cli::hook_events()) evs += (evs.empty() ? "" : " ") + e;
    if (!cli::read_script("hooks", hl, err))
        return "no hooks yet. Write them with `edit hooks`, one per line:  on <event> = <commands>   (events: " + evs +
            ";  {title} {artist} {album} {state} {volume} {queue} {position} are filled in)";
    const std::vector<cli::Hook> hs = cli::parse_hooks(hl);
    if (hs.empty()) return "hooks.cli has no usable line. Format:  on <event> = <commands>   (events: " + evs + ")";
    std::string r = std::to_string(hs.size()) + (hs.size() == 1 ? " hook:" : " hooks:");
    for (const cli::Hook& h : hs) r += "\n  on " + h.event + " = " + h.chain;
    return r;
}

std::string App::cli_cmd_timers(CliCall& /*call*/) {
    if (cli_timers_.empty()) return "no timers";
    std::string r;
    const auto now = std::chrono::steady_clock::now();
    for (const cli::Timer& t : cli_timers_)
        r += (r.empty() ? "" : "\n") + std::string("timer ") + std::to_string(t.id) + ": in " +
            cli::duration_text(std::max(0.0, std::chrono::duration<double>(t.at - now).count())) + " -- " + t.line;
    return r;
}

std::string App::cli_cmd_cancel(CliCall& call) {
    const std::string& arg = call.arg;
    auto fail = [&call](const std::string& m) { return call.fail(m); };
    if (arg.empty() || ascii_lower_str(arg) == "all") {
        const size_t n = cli_timers_.size();
        cli_timers_.clear();
        return "cancelled " + std::to_string(n) + (n == 1 ? " timer" : " timers");
    }
    const int id = mousiki::atoi_safe(arg.c_str());
    for (size_t i = 0; i < cli_timers_.size(); ++i)
        if (cli_timers_[i].id == id) {
            cli_timers_.erase(cli_timers_.begin() + static_cast<long>(i));
            return "cancelled timer " + std::to_string(id);
        }
    return fail("no timer " + arg);
}

std::string App::cli_cmd_if(CliCall& call) {
    const std::string& arg = call.arg;
    cli::Job& job = call.job;
    auto fail = [&call](const std::string& m) { return call.fail(m); };
    // if <condition> <command>: the condition is the words up to the first one that is a command
    std::vector<std::string> w = cli::split_words(arg);
    std::string cond;
    size_t k = 0;
    for (; k < w.size(); ++k) {
        std::string lw = ascii_lower_str(w[k]);
        std::string probe = cond.empty() ? w[k] : cond + " " + w[k];
        bool cok = false;
        cli::eval_condition(probe, cli_state(), cok);
        if (cok) {
            cond = probe;
            ++k;
            break;
        }
        if (lw == "not" || lw == "!") {
            cond = cond.empty() ? "!" : cond + " !";
            continue;
        }
        return fail("if: not a condition: " + probe + " (playing paused stopped muted unmuted queue-empty queue-nonempty volume>50 ...)");
    }
    if (k >= w.size()) return fail("if <condition> <command>");
    bool cok = true;
    const bool yes = cli::eval_condition(cond, cli_state(), cok);
    const size_t pos = cli::word_start(arg, k);   // (not arg.find(w[k]): the command word may also be part of the condition)
    const std::string rest = pos == std::string::npos ? w[k] : arg.substr(pos);
    if (!yes) return "(not " + cond + ")";
    job.lines.push_front(rest);
    return "(" + cond + ")";
}

std::string App::cli_cmd_run(CliCall& call) {
    const std::string& arg = call.arg;
    cli::Job& job = call.job;
    auto fail = [&call](const std::string& m) { return call.fail(m); };
    std::vector<std::string> lines;
    std::string err;
    const std::string n = cli::unquote(arg);
    if (!cli::read_script(n, lines, err)) return fail(err);
    for (size_t i = lines.size(); i-- > 0;) job.lines.push_front(lines[i]);
    return "running " + n + " (" + std::to_string(lines.size()) + " lines)";
}

std::string App::cli_cmd_scripts(CliCall& /*call*/) {
    const std::vector<std::string> n = cli::script_names();
    if (n.empty()) return "no scripts (" + path_utf8(cli::dir()) + ")";
    std::string r;
    for (const std::string& s : n) r += (r.empty() ? "" : "  ") + s;
    return r;
}

std::string App::cli_cmd_alias(CliCall& call) {
    const std::string& name = call.name;
    const std::string& arg = call.arg;
    auto fail = [&call](const std::string& m) { return call.fail(m); };
    cli_aliases_ = cli::load_aliases();
    if (name == "unalias") {
        if (!cli_aliases_.erase(arg)) return fail("no alias " + arg);
        cli::save_aliases(cli_aliases_);
        return "removed alias " + arg;
    }
    if (arg.empty()) {
        if (cli_aliases_.empty()) return "no aliases (alias night = volume 25; wait 1s; pause)";
        std::string r;
        for (const auto& [k, v] : cli_aliases_) r += (r.empty() ? "" : "\n") + k + " = " + v;
        return r;
    }
    const size_t eq = arg.find('=');
    if (eq == std::string::npos) return fail("alias <name> = <commands>");
    const std::string k = cli::trim(arg.substr(0, eq)), v = cli::trim(arg.substr(eq + 1));
    if (!cli::valid_name(k) || find_cmd(k)) return fail("\"" + k + "\" is a command or not a name (letters, digits, - _ .)");
    if (v.empty()) return fail("alias <name> = <commands>");
    cli_aliases_[k] = v;
    if (!cli::save_aliases(cli_aliases_)) return fail("could not save " + path_utf8(cli::dir() / "aliases.cli"));
    return "alias " + k + " = " + v;
}

std::string App::cli_cmd_settings(CliCall& call) {
    const std::string& arg = call.arg;
    std::string r;
    int n = 0;
    const std::string f = ascii_lower_str(arg);
    for (const std::string& k : cli_setting_names()) {
        if (!f.empty() && ascii_lower_str(k).find(f) == std::string::npos) continue;
        ++n;
        r += (r.empty() ? "" : "  ") + k + "=" + cli_setting_get(settings_, k);
    }
    return n ? std::to_string(n) + ": " + r : "no setting contains \"" + arg + "\"";
}

std::string App::cli_cmd_get(CliCall& call) {
    const std::string& arg = call.arg;
    auto fail = [&call](const std::string& m) { return call.fail(m); };
    const std::string k = ascii_lower_str(arg);
    if (k.empty()) return fail("get <what>: volume state title artist album position duration queue mode muted, or a setting (settings)");
    const TrackMetadata md = has_track_ ? display_metadata() : TrackMetadata{};
    if (k == "volume") return std::to_string(player_.volume());
    if (k == "state") return !has_track_ ? "stopped" : player_.is_paused() ? "paused" : "playing";
    if (k == "title") return has_track_ ? md.name : std::string();
    if (k == "artist") return has_track_ && md.artist != "-" ? md.artist : std::string();
    if (k == "album") return has_track_ && md.album != "-" ? md.album : std::string();
    if (k == "position") return std::to_string(static_cast<int>(has_track_ ? player_.poll_elapsed() : 0.0));
    if (k == "duration") return std::to_string(has_track_ ? total_sec_ : static_cast<size_t>(0));
    if (k == "queue") return std::to_string(queue_.size());
    if (k == "mode") return play_mode_name(settings_.play_mode);
    if (k == "muted") return muted_ ? "true" : "false";
    bool found = false;
    const std::string v = cli_setting_get(settings_, arg, &found);
    if (!found) return fail("unknown value \"" + arg + "\"");
    return v;
}

std::string App::cli_cmd_set(CliCall& call) {
    const std::string& arg = call.arg;
    auto fail = [&call](const std::string& m) { return call.fail(m); };
    const std::vector<std::string> w = cli::split_words(arg);
    if (w.size() < 2) return fail("set <setting> <value>  (settings lists them)");
    std::string canon;
    const std::string err = cli_setting_set(settings_, w[0], w[1], &canon);
    if (!err.empty()) return fail(err);
    save_settings(settings_);
    cover_pic_key_.clear();
    force_redraw_ = true;
    return canon + "=" + cli_setting_get(settings_, canon) + " (saved)";
}

std::string App::cli_cmd_open(CliCall& call) {
    const std::string& arg = call.arg;
    auto fail = [&call](const std::string& m) { return call.fail(m); };
    const std::string w = ascii_lower_str(arg);
    if (mode_ != Mode::Browse && mode_ != Mode::Search && mode_ != Mode::Console) return fail("close the open screen first (ESC)");
    if (w == "console") mode_ = Mode::Console;
    else if (w == "settings") {
        settings_open(); // (on the first tab, its first row)
        mode_ = Mode::Settings;
    } else if (w == "cheatsheet" || w == "keys") {
        mode_ = Mode::Cheatsheet;
        cheat_->searching = false;
    } else if (w == "wizard") wizard_open();
    else if (w == "history") history_open();
    else if (w == "queue") queue_overlay_open();
    else if (w == "folders") folder_overlay_open();
    else if (w == "scripts" || w == "script") cliov_open("", "");
    else if (w == "equalizer") eq_open();
    else if (w == "playlist" || w == "playlists") playlist_open_editor();
    else return fail("open console | settings | cheatsheet | wizard | history | queue | folders | equalizer | playlist | scripts");
    return "opened " + w;
}

std::string App::cli_cmd_window(CliCall& call) {
    const std::string& arg = call.arg;
    auto fail = [&call](const std::string& m) { return call.fail(m); };
    // the extra visualisation windows (a separate process each; SDL2 is needed)
    const std::vector<std::string> w = cli::split_words(ascii_lower_str(arg));
    if (w.empty() || w.size() > 2) return fail("window <scope|spectro|milkdrop|chladni|video|all> [on|off|toggle]");
    const std::string& which = w[0];
    const std::string how = w.size() > 1 ? w[1] : "toggle";
    if (how != "on" && how != "off" && how != "toggle" && how != "open" && how != "close") return fail("window " + which + " on | off | toggle");
    struct W {
        const char* name;
        const char* alt;
        bool (*running)();
        void (App::*toggle)();
    };
    static const W kWins[] = {
        {"scope", "oscilloscope", &scope_window_running, &App::scope_window_toggle},
        {"spectro", "spectrogram", &spectro_window_running, &App::spectro_window_toggle},
        {"milkdrop", "milk", &milkdrop_window_running, &App::milkdrop_window_toggle},
        {"chladni", "figures", &chladni_window_running, &App::chladni_window_toggle},
        {"video", "", &video_window_running, &App::video_window_toggle},
    };
    const bool all = which == "all";
    const W* one = nullptr;
    for (const W& x : kWins)
        if (which == x.name || (x.alt[0] && which == x.alt)) one = &x;
    if (!all && !one) return fail("window: scope | spectro | milkdrop | chladni | video | all");
    bool want_on;
    if (how == "on" || how == "open") want_on = true;
    else if (how == "off" || how == "close") want_on = false;
    else if (all) {
        bool any = false;
        for (const W& x : kWins) any = any || x.running();
        want_on = !any;
    }   // (toggle all: all closed -> open them; any open -> close them)
    else
        want_on = !one->running();
    std::string done;
    for (const W& x : kWins) {
        if (!all && &x != one) continue;
        if (x.running() == want_on) continue;
        (this->*x.toggle)();
        done += (done.empty() ? "" : ", ") + std::string(x.name) + (x.running() == want_on ? (want_on ? " opened" : " closed") : " (" + status_line_ + ")");
    }
    return done.empty() ? std::string(all ? "the windows are already " : "that window is already ") + (want_on ? "open" : "closed") : done;
}

std::string App::cli_cmd_edit(CliCall& call) {
    const std::string& arg = call.arg;
    auto fail = [&call](const std::string& m) { return call.fail(m); };
    if (mode_ != Mode::Browse && mode_ != Mode::Search && mode_ != Mode::Console) return fail("close the open screen first (ESC)");
    const std::string n = cli::unquote(arg);
    if (!n.empty() && !cli::valid_name(n)) return fail("not a script name: " + n);
    cliov_open(n, "");
    return n.empty() ? "script overlay" : "editing " + n;
}

std::string App::cli_cmd_rescan(CliCall& /*call*/) {
    rescan_library();
    return "scanning the music folders";
}

std::string App::cli_cmd_library_check(CliCall& /*call*/) {
    libcheck_open(0);
    return "checking the library (Messy Library?)";
}

std::string App::cli_cmd_info(CliCall& /*call*/) {
    const std::string dev = player_.active_device();
    const char* pictures = gfxs_.proto == GfxProto::Kitty ? "Kitty graphics" : gfxs_.proto == GfxProto::Sixel ? "Sixel" : "none (braille)";
    std::string text = system_info_text({
        {"sound device", dev.empty() ? std::string("none open yet") : dev},
        {"pictures", pictures},
        {"mode", audiobook_ ? "audio book" : "music player"},
        {"remote app", settings_.remote_app ? "on, port " + std::to_string(settings_.remote_port) : std::string("off")},
        {"local titles", std::to_string(local_view_.size())},
    });
    while (!text.empty() && text.back() == '\n') text.pop_back();
    return text;
}

std::string App::cli_cmd_update(CliCall& call) {
    const std::string& arg = call.arg;
    cli::Job& job = call.job;
    const bool forced = call.forced;
    auto fail = [&call](const std::string& m) { return call.fail(m); };
    // yt-dlp: the comparison, or the update itself (it changes a program: typed, or `force` in a script)
    bool started = false;
    const std::string answer = ytdlp_update::run_command(arg, locate_script("check_update.py"), forced || job.origin == Origin::Typed, started);
    return started ? answer : fail(answer);
}

std::string App::cli_cmd_status(CliCall& /*call*/) {
    auto track_line = [this]() { return cli_track_line(); };
    auto state_word = [this]() { return cli_state_word(); };
    if (!has_track_) return std::string("nothing playing  vol ") + std::to_string(player_.volume()) + "%  queue " + std::to_string(queue_.size());
    return state_word() + ": " + track_line() + "  mode " + play_mode_name(settings_.play_mode) + "  queue " + std::to_string(queue_.size());
}

std::string App::cli_cmd_play(CliCall& call) {
    const std::string& arg = call.arg;
    auto fail = [&call](const std::string& m) { return call.fail(m); };
    auto track_line = [this]() { return cli_track_line(); };
    auto settle = [this, &call](const std::string& cmd, const std::string& text, const std::string& was) { return cli_settle(call.job, cmd, text, was); };
    if (!arg.empty() && !numeric_arg(arg)) {   // play <words>: the first local title that matches
        if (audiobook_) return fail("in the audio book player use: book-open <n>, track <n>");
        const std::vector<LocalTrack> hits = filter_and_rank_local_view(cli::unquote(arg));
        if (hits.empty()) return fail("no local title matches \"" + arg + "\"");
        const std::string was = has_track_ ? display_metadata().name : std::string();
        start_local_track(hits.front());
        const std::string text = "playing " + hits.front().title + with_artist(hits.front().folder_artist) +
            (hits.size() > 1 ? "  (+" + std::to_string(hits.size() - 1) + " more matches)" : std::string());
        if (settle("play", text, was)) return std::string();   // (the answer comes when the title has loaded: `play x; seek 30` seeks in x)
        return text;
    }
    // play alone (or a number): resume
    if (!has_track_) return fail("nothing is loaded: play <words> plays a title, track <n> plays title n of the list");
    if (!player_.is_paused()) return "already playing: " + track_line();
    remote_apply({"play", "", "", false});
    return "resumed: " + track_line();
}

std::string App::cli_cmd_queue(CliCall& call) {
    const std::string& arg = call.arg;
    cli::Job& job = call.job;
    const bool forced = call.forced;
    auto fail = [&call](const std::string& m) { return call.fail(m); };
    std::string sub = arg, rest;
    if (const size_t sp = arg.find_first_of(" \t"); sp != std::string::npos) {
        sub = arg.substr(0, sp);
        rest = cli::unquote(cli::trim(arg.substr(sp + 1)));
    }
    const std::string ls = ascii_lower_str(sub);
    if (arg.empty() || ls == "list") {
        std::string r = "queue: " + std::to_string(queue_.size()) + (queue_.size() == 1 ? " title" : " titles") +
            " (file names are shown for local files; SHIFT+↑↓ scrolls the output)";
        for (size_t i = 0; i < queue_.size() && i < 100; ++i) {
            const QueueItem& q = queue_[i];
            const std::string name = q.is_local && !q.local_path.empty() ? path_utf8(q.local_path.filename()) : q.title;
            r += "\n  " + std::to_string(i + 1) + ". " + name;
        }
        if (queue_.size() > 100) r += "\n  ... (" + std::to_string(queue_.size() - 100) + " more)";
        // the saved playlists the queue's entries came from, in the order they first appear
        std::vector<std::pair<std::string, size_t>> from;
        for (const QueueItem& q : queue_) {
            if (q.playlist.empty()) continue;
            auto it = std::find_if(from.begin(), from.end(), [&q](const auto& p) { return p.first == q.playlist; });
            if (it == from.end()) from.emplace_back(q.playlist, 1);
            else ++it->second;
        }
        if (!from.empty()) r += "\nplaylists added to the queue:";
        for (const auto& [name, n] : from) r += "\n  " + name + " (" + std::to_string(n) + (n == 1 ? " title)" : " titles)");
        return r;
    }
    if (ls == "clear") {
        if (!forced && job.origin != Origin::Typed) return fail("queue clear needs `force queue clear` in a script or from outside");
        if (!forced) {
            cli_confirm_.line = "queue clear";
            cli_confirm_.until = std::chrono::steady_clock::now() + std::chrono::seconds(20);
            return fail("queue clear cannot be undone here: type yes (within 20 s), or force queue clear");
        }
        const size_t n = queue_.size();
        remote_apply({"clear-queue", "1", "", false});
        return "queue cleared (" + std::to_string(n) + ")";
    }
    if (ls == "shuffle") {
        if (queue_.size() < 2) return fail("nothing to shuffle");
        queue_shuffle_order();
        return "queue shuffled";
    }
    if (ls == "remove") {
        const int n = mousiki::atoi_safe(rest.c_str());
        if (n < 1 || n > static_cast<int>(queue_.size())) return fail("queue remove <1.." + std::to_string(queue_.size()) + ">");
        const std::string t = queue_[static_cast<size_t>(n - 1)].title;
        queue_.erase(queue_.begin() + (n - 1));
        clamp_queue_selected();
        return "removed " + t;
    }
    if (audiobook_) return fail("the audio book player has no queue");
    const bool next = ls == "next";
    const std::string q = next ? rest : cli::unquote(arg);
    if (q.empty()) return fail("queue next <words>");
    const std::vector<LocalTrack> hits = filter_and_rank_local_view(q);
    if (hits.empty()) return fail("no local title matches \"" + q + "\"");
    const LocalTrack& t = hits.front();
    QueueItem item{true, t.title, t.folder_artist, t.path, "", false, ""};
    {
        std::string note;
        if (!queue_pair_filter(item, &note)) return fail(note);
    }
    const std::string item_title_for_reply = item.title, item_artist_for_reply = item.artist;
    if (next) {
        const int pos = std::clamp(qst_.next_run, 0, static_cast<int>(queue_.size()));
        queue_.insert(queue_.begin() + pos, std::move(item));
        ++qst_.next_run;
    } else queue_.push_back(std::move(item));
    clamp_queue_selected();
    return std::string(next ? "queued next: " : "queued ") + item_title_for_reply + with_artist(item_artist_for_reply) + "  (queue " +
        std::to_string(queue_.size()) + ")";
}

std::string App::cli_cmd_filter(CliCall& call) {
    const std::string& arg = call.arg;
    cli::Job& job = call.job;
    bool& ok = call.ok;
    return cli_filter(arg, job.origin, ok);
}

std::string App::cli_cmd_search(CliCall& call) {
    const std::string& arg = call.arg;
    auto fail = [&call](const std::string& m) { return call.fail(m); };
    if (audiobook_) return fail("search the books with / (plain words)");
    const std::string q = cli::unquote(arg);
    last_local_query_ = q;
    pre_search_local_query_ = q;   // (ESC of the search bar then keeps the filter)
    list_source_ = ListSource::Local;
    refresh_local_view();
    return q.empty() ? "filter cleared: " + std::to_string(local_view_.size()) + " titles" : std::to_string(local_view_.size()) + " matches for \"" + q + "\"";
}

std::string App::cli_cmd_playlists(CliCall& /*call*/) {
    const std::vector<PlaylistSummary> pls = playlist_summaries();
    if (pls.empty()) return "no saved playlists";
    std::string r;
    for (size_t i = 0; i < pls.size() && i < 12; ++i) r += (i ? "\n" : "") + std::to_string(i + 1) + ". " + pls[i].name;
    if (pls.size() > 12) r += "\n... (" + std::to_string(pls.size()) + " in all)";
    return r;
}

std::string App::cli_cmd_load(CliCall& call) {
    auto fail = [&call](const std::string& m) { return call.fail(m); };
    if (audiobook_) return fail("the audio book player has no queue");
    std::string arg = cli::unquote(cli::trim(call.arg));
    if (arg.empty()) return fail("load <playlist file>, with its full path");
    if (arg.compare(0, 2, "~/") == 0) {
        const char* home = std::getenv("HOME");
        if (home) arg = std::string(home) + arg.substr(1);
    }
    const std::filesystem::path file = path_from_utf8(arg);
    // (a relative path would be looked up where Mousiki was started, not where the command was typed)
    if (!file.is_absolute()) return fail("load needs the full path of the file");
    const bool idle = !has_track_;
    bool loaded = false;
    std::string msg = queue_playlist_file(file, &loaded);
    if (!loaded) return fail(msg);
    status_line_ = msg;
    if (idle) {
        play_next_from_queue();
        msg += " -- playing";
    }
    return msg + "  (queue " + std::to_string(queue_.size()) + ")";
}

std::string App::cli_ans_pause(CliCall& call, const CliWas& was, const std::string& track) {
    const std::string& name = call.name;
    const auto& had = was.had;
    const auto& was_paused = was.paused;
    const std::string& tl = track;
    if (!had) return "nothing is playing";
    const std::string what = name == "stop" ? "paused (stop pauses: the position is kept, `play` resumes): " : "paused: ";
    return (was_paused ? "already " + what : what) + tl;
}

std::string App::cli_ans_play_pause(CliCall& call, const CliWas& was, const std::string& track) {
    auto fail = [&call](const std::string& m) { return call.fail(m); };
    const auto& had = was.had;
    const std::string& tl = track;
    return !had ? fail("nothing is loaded: play <words> plays a title") : (player_.is_paused() ? "paused: " : "playing: ") + tl;
}

std::string App::cli_ans_next(CliCall& call, const CliWas& was, const std::string& track) {
    const std::string& name = call.name;
    const auto& was_title = was.title;
    const auto& was_queue = was.queue;
    const std::string& tl = track;
    if (!has_track_) return std::string(name == "next" ? "no next title" : "no previous title") + (was_queue ? "" : " (queue empty)");
    // (a title that was started is answered by the settle line above; getting here with the same title means nothing was started)
    if (!was_title.empty() && was_title == display_metadata().name)
        return std::string("no ") + (name == "next" ? "next" : "previous") + " title: " + (name == "next" ? "the list ends here" : "this is the first title") +
            " (playback mode " + play_mode_name(settings_.play_mode) + ")  " + tl;
    return std::string(name == "next" ? "next: " : "previous: ") + tl + (was_title.empty() ? "" : "  (was: " + was_title + ")");
}

std::string App::cli_ans_shuffle(CliCall& call, const CliWas& /*was*/, const std::string& track) {
    auto fail = [&call](const std::string& m) { return call.fail(m); };
    const std::string& tl = track;
    return has_track_ ? "shuffled to: " + tl + "  (queue " + std::to_string(queue_.size()) + ")" : fail("nothing to shuffle (empty list)");
}

std::string App::cli_ans_seek(CliCall& call, const CliWas& was, const std::string& track) {
    const std::string& arg = call.arg;
    auto fail = [&call](const std::string& m) { return call.fail(m); };
    const auto& had = was.had;
    const std::string& tl = track;
    if (!had) return fail("nothing is playing: seek needs a loaded title");
    const double d = remote::number(arg, 0.0);
    return std::string("seek ") + (d >= 0 ? "+" : "") + std::to_string(static_cast<int>(d)) + " s -> " + tl;
}

std::string App::cli_ans_volume(CliCall& /*call*/, const CliWas& was, const std::string& /*track*/) {
    const auto& had = was.had;
    const auto& was_vol = was.volume;
    if (!had) return "volume unchanged: nothing is playing (the volume applies to the next title)";
    return "volume " + std::to_string(was_vol) + "% -> " + std::to_string(player_.volume()) + "%" + (muted_ ? " (muted)" : "");
}

std::string App::cli_ans_mute(CliCall& /*call*/, const CliWas& was, const std::string& /*track*/) {
    const auto& was_muted = was.muted;

    return std::string(muted_ ? "muted" : "sound on") + (was_muted == muted_ ? " (was already)" : "") + "  volume " + std::to_string(player_.volume()) + "%";
}

std::string App::cli_ans_playback_mode(CliCall& /*call*/, const CliWas& was, const std::string& /*track*/) {
    const auto& was_mode = was.mode;

    return std::string("playback mode: ") + play_mode_name(was_mode) + " -> " + play_mode_name(settings_.play_mode);
}

std::string App::cli_ans_clear_queue(CliCall& /*call*/, const CliWas& was, const std::string& /*track*/) {
    const auto& was_queue = was.queue;
    return was_queue ? "queue cleared (" + std::to_string(was_queue) + (was_queue == 1 ? " title)" : " titles)") : std::string("the queue is empty");
}

std::string App::cli_ans_wizard(CliCall& /*call*/, const CliWas& /*was*/, const std::string& /*track*/) {
    return mode_ == Mode::Wizard ? "wizard opened (ESC closes it)" : "wizard closed";
}

std::string App::cli_ans_switch_mode(CliCall& call, const CliWas& /*was*/, const std::string& /*track*/) {
    const std::string& arg = call.arg;
    return std::string("switching to the ") + (remote::number(arg, 1) < 0 ? "previous" : "next") + " mode of the program";
}

std::string App::cli_ans_track(CliCall& call, const CliWas& /*was*/, const std::string& track) {
    const std::string& name = call.name;
    const std::string& arg = call.arg;
    auto fail = [&call](const std::string& m) { return call.fail(m); };
    const std::string& tl = track;
    if (!has_track_) return fail(std::string(name) + " " + arg + ": no such row in the list");
    return "playing: " + tl;
}

std::string App::cli_ans_playlist(CliCall& call, const CliWas& /*was*/, const std::string& track) {
    const std::string& arg = call.arg;
    const std::string& tl = track;
    const size_t n = queue_.size();
    return "playlist " + arg + " queued: " + std::to_string(n) + (n == 1 ? " title" : " titles") + (has_track_ ? "  now: " + tl : std::string());
}

// CTRL+RIGHT in a command line (not TAB: that moves between the console's panes). The first word is completed to a command or an alias
// (several candidates: up to their common start, the candidates in the reply); after `play` / `queue` / `search` the text is completed to
// the title of the best local match; after `help` to a command; after `run` to a script; after `set` / `get` to a setting.
std::string App::cli_complete(const std::string& line_in) {
    cli_reply_.clear();
    size_t lead = 0;
    while (lead < line_in.size() && line_in[lead] == ' ') ++lead;
    const std::string line = line_in.substr(lead);
    if (!cli_aliases_loaded_) {
        cli_aliases_ = cli::load_aliases();
        cli_aliases_loaded_ = true;
    }
    auto complete_from = [&](const std::string& w, const std::vector<std::string>& pool, std::string& out) {
        const std::string lw = ascii_lower_str(w);
        std::vector<std::string> hit;
        for (const std::string& k : pool)
            if (ascii_lower_str(k).rfind(lw, 0) == 0) hit.push_back(k);
        if (hit.empty()) {
            cli_reply_ = "nothing starts with \"" + w + "\"";
            return false;
        }
        std::string common = hit.front();
        for (const std::string& h : hit) {
            size_t n = 0;
            while (n < common.size() && n < h.size() && ascii_lower_str(common.substr(n, 1)) == ascii_lower_str(h.substr(n, 1))) ++n;
            common.resize(n);
        }
        out = common + (hit.size() == 1 ? " " : "");
        if (hit.size() > 1) {
            for (size_t i = 0; i < hit.size() && i < 8; ++i) cli_reply_ += (i ? "  " : "") + hit[i];
            if (hit.size() > 8) cli_reply_ += " ...";
        }
        return true;
    };
    std::vector<std::string> words;
    for (const Cmd& c : cli::commands()) words.push_back(c.name);
    for (const auto& [k, v] : cli_aliases_) {
        (void)v;
        words.push_back(k);
    }
    const size_t sp = line.find(' ');
    std::string out;
    if (sp == std::string::npos) {
        if (line.empty() || !complete_from(line, words, out)) return "";
        if (out == line) {
            for (const std::string& k : words)
                if (ascii_lower_str(line) == ascii_lower_str(k)) return line + " ";
            return "";
        }   // (already the whole word: the space after it)
        return out;
    }
    const std::string cmd = ascii_lower_str(line.substr(0, sp));
    const std::string arg = cli::trim(line.substr(sp + 1));
    if (cmd == "help") {
        std::vector<std::string> p;
        for (const Cmd& c : cli::commands()) p.push_back(c.name);
        if (arg.empty() || !complete_from(arg, p, out)) return "";
        return "help " + out;
    }
    if (cmd == "run" || cmd == "edit") {
        if (arg.empty() || !complete_from(arg, cli::script_names(), out)) return "";
        return cmd + " " + out;
    }
    if (cmd == "set" || cmd == "get") {
        if (arg.find(' ') != std::string::npos || arg.empty()) return "";
        if (!complete_from(arg, cli_setting_names(), out)) return "";
        return cmd + " " + out;
    }
    if ((cmd == "play" || cmd == "queue" || cmd == "q" || cmd == "search" || cmd == "s") && !arg.empty() && !audiobook_) {
        const std::vector<LocalTrack> hits = filter_and_rank_local_view(arg);
        if (hits.empty()) {
            cli_reply_ = "no local title matches \"" + arg + "\"";
            return "";
        }
        cli_reply_ = hits.size() > 1 ? std::to_string(hits.size()) + " matches" : std::string();
        return cmd + " " + hits.front().title;
    }
    return "";
}

// `filter`: the library filters that SHIFT+t cycles through after the sorts (library pane and playlist editor).
//   filter                        the list          filter add <name> <query>     for this session only
//   filter save <name> <query>    permanent         filter remove <name>          (either kind)
//   filter use <name>             the library pane shows it now          filter off      back to the folder order
std::string App::cli_filter(const std::string& arg_in, cli::Origin, bool& ok) {
    auto fail = [&ok](const std::string& m) {
        ok = false;
        return m;
    };
    lib_filters_sync();
    std::string rest = cli::trim(arg_in), sub;
    if (const size_t sp = rest.find_first_of(" \t"); sp != std::string::npos) {
        sub = rest.substr(0, sp);
        rest = cli::trim(rest.substr(sp + 1));
    } else {
        sub = rest;
        rest.clear();
    }
    sub = ascii_lower_str(sub);
    const char* const kHow = "words, \"a phrase\", -excluded, artist: title: album: year:1990-1999 folder: file: type:flac path:";
    if (sub.empty() || sub == "list") {
        if (lib_filters_.empty())
            return std::string("no filters.  filter add <name> <query>  (this session)  or  filter save <name> <query>  (permanent); query: ") + kHow;
        std::string r;
        for (const auto& e : lib_filters_)
            r += (r.empty() ? "" : "\n") +
                std::string(ascii_lower_str(e.name) == ascii_lower_str(lib_filter_active_) && local_sort_mode_ == kSortFilter ? "* " : "  ") + e.name + " = " +
                e.query + "   (" + (e.permanent ? "permanent" : "this session") + ")";
        return r;
    }
    if (sub == "add" || sub == "save" || sub == "temp" || sub == "temporary" || sub == "permanent") {
        const bool permanent = sub == "save" || sub == "permanent";
        std::string nm, q;
        if (const size_t eq = rest.find('='); eq != std::string::npos) {
            nm = cli::trim(rest.substr(0, eq));
            q = cli::trim(rest.substr(eq + 1));
        } else if (const size_t sp = rest.find_first_of(" \t"); sp != std::string::npos) {
            nm = rest.substr(0, sp);
            q = cli::trim(rest.substr(sp + 1));
        } else nm = rest;
        if (!valid_lib_filter_name(nm)) return fail("filter " + sub + " <name> <query>: a name has 1..32 letters, digits, - _ . (or <name> = <query>)");
        std::vector<LibFilterTerm> terms;
        std::string err;
        if (!parse_lib_filter(q, terms, &err)) return fail(err + "  (query: " + kHow + ")");
        const LibFilterEntry* old = lib_filter_find(nm);
        if (old && old->permanent && !permanent)
            return fail("\"" + old->name + "\" is a permanent filter already (filter remove " + old->name + " first, or filter save to change it)");
        LibFilterEntry e;
        e.name = old ? old->name : nm;
        e.query = q;
        e.permanent = permanent;
        e.needs_genre = lib_filter_needs_genre(terms);
        e.terms = std::move(terms);
        const std::string key = ascii_lower_str(e.name);
        lib_filters_.erase(std::remove_if(lib_filters_.begin(), lib_filters_.end(), [&](const LibFilterEntry& x) { return ascii_lower_str(x.name) == key; }),
                           lib_filters_.end());
        lib_filters_.push_back(e);
        if (permanent) {
            std::vector<LibFilterDef> defs;
            for (const auto& x : lib_filters_)
                if (x.permanent) defs.push_back({x.name, x.query});
            if (!save_lib_filters(defs)) return fail("could not save " + path_utf8(cli::dir() / "filters.txt"));
        }
        if (local_sort_mode_ == kSortFilter && ascii_lower_str(lib_filter_active_) == key) refresh_local_view();
        return "filter " + e.name + " = " + e.query + (permanent ? "  saved (permanent)" : "  added for this session") +
            "  -- SHIFT+t in the library pane and in the playlist editor, or  filter use " + e.name;
    }
    if (sub == "remove" || sub == "delete" || sub == "rm") {
        const LibFilterEntry* f = lib_filter_find(rest);
        if (!f) return fail("no filter \"" + rest + "\"");
        const std::string key = ascii_lower_str(f->name), nm = f->name;
        const bool was_permanent = f->permanent;
        lib_filters_.erase(std::remove_if(lib_filters_.begin(), lib_filters_.end(), [&](const LibFilterEntry& x) { return ascii_lower_str(x.name) == key; }),
                           lib_filters_.end());
        if (was_permanent) {
            std::vector<LibFilterDef> defs;
            for (const auto& x : lib_filters_)
                if (x.permanent) defs.push_back({x.name, x.query});
            if (!save_lib_filters(defs)) return fail("could not save " + path_utf8(cli::dir() / "filters.txt"));
        }
        if (local_sort_mode_ == kSortFilter && ascii_lower_str(lib_filter_active_) == key) {
            local_sort_mode_ = 0;
            lib_filter_active_.clear();
            refresh_local_view();
        }
        if (playlist_->edit_sort == 6 && ascii_lower_str(playlist_->edit_filter) == key) {
            playlist_->edit_sort = 0;
            playlist_->edit_filter.clear();
            if (mode_ == Mode::Playlist) playlist_refresh_lib_view();
        }
        return "removed filter " + nm + (was_permanent ? " (permanent)" : "");
    }
    if (sub == "use" || sub == "on") {
        if (audiobook_) return fail("the audio book mode has no library filters");
        const LibFilterEntry* f = lib_filter_find(rest);
        if (!f) return fail("no filter \"" + rest + "\" (filter lists them)");
        local_sort_mode_ = kSortFilter;
        lib_filter_active_ = f->name;
        list_source_ = ListSource::Local;
        refresh_local_view();
        return "filter " + f->name + ": " + std::to_string(local_view_.size()) + " titles";
    }
    if (sub == "off" || sub == "clear" || sub == "none") {
        if (audiobook_) return fail("the audio book mode has no library filters");
        local_sort_mode_ = 0;
        lib_filter_active_.clear();
        refresh_local_view();
        return "filter off: " + std::to_string(local_view_.size()) + " titles (folder order)";
    }
    return fail("filter [list | add <name> <query> | save <name> <query> | remove <name> | use <name> | off]");
}

}  // namespace mousiki
