// The GENERAL and ANIMA/VIZ tabs of the Settings screen, row by row: what each row shows, which values it offers, what typing or
// cycling a value does to the settings (and the status line), and the whole screen drawn with the row highlighted.
//
// Two uses:
//   * always: the rules every row has to keep (a pick row offers what it shows, cycling all the way round comes back to the start,
//     every row has a label) -- these catch a row that was added to one place and forgotten in another;
//   * with MOUSIKI_SETTINGS_DUMP=<file>: the complete record is written to that file. Written before and after a change of the
//     settings code and compared (diff), it shows every row whose behaviour changed -- the way the settings table was introduced
//     without changing what the screen does.
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "app.h"
#include "app_settings_rows.h"
#include "app_settings_tables.h"
#include "cli_commands.h"
#include "lyrics_fetcher.h"
#include "settings.h"
#include "terminal_ui.h"
#include "test_framework.h"
#include "translit.h"

namespace mousiki {

// The test's App is never destroyed (see the comment where it is made), but the background threads it started are joined when the test
// ends: a thread that finished and was never joined is a "thread leak" to ThreadSanitizer (the TSan job of the CI).
struct JoinTasksAtEnd {
    App& app;
    ~JoinTasksAtEnd() { (void)app.wait_background(10000); }
};

// (a friend of App: reads and drives the private settings screen)
struct SettingsProbe {
    App& a;
    Settings base;

    explicit SettingsProbe(App& app) : a(app), base(app.settings_) {}

    void restore() {
        a.settings_ = base;
        a.status_line_.clear();
        a.sscreen_.note.clear();
        a.color_edit_buffer_.clear();
        a.sscreen_.order_swap_from = -1;
        a.sscreen_.col = 0;
        a.sscreen_.view.hifi = base.bars_style == 1;
        set_emoji_mode(base.emoji_mode);
        translit_set_style(base.latin_macrons, base.latin_wo);
        translit_set_default_hanzi(base.latin_hanzi);
        set_lyrics_name_variants(base.lyrics_name_variants);
        a.player_.set_stereo(base.stereo);
        a.player_.set_pause_fade(base.pause_fade);
        a.player_.set_normalization(base.normalize, static_cast<float>(base.normalize_target_lufs), static_cast<float>(base.normalize_max_boost_db));
    }
    void set_book_layout(bool book) { a.sscreen_.view.book = book; }
    const SettingsView& view() const { return a.sscreen_.view; }
    void select(int tab, int row) {
        a.sscreen_.tab = tab;
        a.sscreen_.row = row;
        a.sscreen_.col = 0;
    }
    std::string value(int row, int col = 0) const { return a.settings_get_value(row, col); }
    std::vector<std::string> options(int tab, int row) const { return a.settings_options_for(tab, row); }
    bool is_pick(int tab, int row) const { return a.settings_row_is_pick(tab, row); }
    void commit(const std::string& typed) {
        a.color_edit_buffer_ = typed;
        a.settings_commit_edit();
    }
    void cycle(int dir) { a.settings_cycle(dir); }
    std::string status() const { return a.status_line_; }
    std::string note() const { return a.sscreen_.note; }
    static bool cli_has_handler(const std::string& n) {
        for (const auto& [name, h] : App::cli_handlers())
            if (n == name) return true;
        return false;
    }
    static std::vector<std::string> cli_handler_names() {
        std::vector<std::string> v;
        for (const auto& e : App::cli_handlers()) v.push_back(e.first);
        return v;
    }
    static std::vector<std::string> cli_answer_names() {
        std::vector<std::string> v;
        for (const auto& e : App::cli_answers()) v.push_back(e.first);
        return v;
    }
    // one line of the command line, as typed / from a script / from outside (the screen is set back to the main one first)
    std::string cli(const std::string& l, cli::Origin o) {
        a.mode_ = Mode::Browse;
        a.cli_confirm_.line.clear();
        return a.cli_run(l, o);
    }
    // What changed against `base`: the lines of config.txt that differ, plus what the player was told.
    std::string changes() const {
        const std::string was = settings_to_text(base), now = settings_to_text(a.settings_);
        std::istringstream w(was), n(now);
        std::string lw, ln, out;
        std::vector<std::string> wl, nl;
        while (std::getline(w, lw)) wl.push_back(lw);
        while (std::getline(n, ln)) nl.push_back(ln);
        std::multiset<std::string> ws(wl.begin(), wl.end()), ns(nl.begin(), nl.end());
        for (const auto& l : nl)
            if (!ws.count(l) && l.rfind("##", 0) != 0) out += "  + " + l + "\n";
        for (const auto& l : wl)
            if (!ns.count(l) && l.rfind("##", 0) != 0) out += "  - " + l + "\n";
        out += "  player: stereo=" + std::to_string(a.player_.stereo_enabled()) + " norm=" + std::to_string(a.player_.normalization_enabled()) + "\n";
        out += "  hifi_rows=" + std::to_string(a.sscreen_.view.hifi) + " swap_from=" + std::to_string(a.sscreen_.order_swap_from) +
            " redraw=" + std::to_string(a.force_redraw_) + "\n";
        return out;
    }
    std::string screen(int W, int H) const {
        std::ostringstream f;
        a.build_settings_screen(f, W, H);
        return f.str();
    }
    bool& force_redraw() { return a.force_redraw_; }
    static const char* row_key(int id) {
        const App::SettingsRowDef* d = App::settings_row_def(id);
        return d ? d->key : nullptr;
    }
};

// The command line, line by line: every reply (and whether it failed) of a fixed list of lines, typed, from a script and from the
// network. Written before and after a change of the command code (MOUSIKI_CLI_DUMP=<file>) and compared, it shows every answer
// that changed -- the way the dispatch table of cli_exec() was introduced without changing what the commands do.
TEST(cli_dump_when_asked) {
    const char* out = std::getenv("MOUSIKI_CLI_DUMP");
    if (!out || !*out) return;   // (only when a record is wanted)
    mt::TempHome home;
    App& app = *new App;   // (never destroyed: ~App() waits for background threads that end only with the program)
    const JoinTasksAtEnd join_tasks{app};   // (its finished background threads are joined: ThreadSanitizer reports unjoined ones)
    SettingsProbe p(app);
    const std::vector<std::string> lines = {
        "",
        "bogus",
        "help",
        "help volume",
        "help vol",
        "help bogus",
        "?",
        "clear",
        "echo hi there",
        "echo",
        "log something",
        "status",
        "now",
        "STATUS",
        "/status",
        "get",
        "get volume",
        "get state",
        "get title",
        "get mode",
        "get muted",
        "get Stereo",
        "get bogus",
        "settings",
        "settings ster",
        "settings zzz",
        "set",
        "set Stereo",
        "set Stereo off",
        "set Stereo on",
        "set bogus 1",
        "get Stereo",
        "timers",
        "in",
        "in x",
        "in 10m",
        "in 10m pause",
        "in 2h volume 30",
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
        "alias play = x",
        "alias",
        "unalias zz",
        "unalias zz",
        "if",
        "if playing pause",
        "if !playing echo not playing",
        "if not playing echo neg",
        "if bogus x",
        "if muted",
        "open",
        "open bogus",
        "open console",
        "open settings",
        "open cheatsheet",
        "open history",
        "open queue",
        "open folders",
        "open equalizer",
        "open playlist",
        "open scripts",
        "edit",
        "edit bad/name",
        "edit myscript",
        "library-check",
        "update foo",
        "window",
        "window bogus",
        "window scope maybe",
        "search abc",
        "search",
        "s abc",
        "find",
        "queue",
        "queue list",
        "q",
        "queue next abc",
        "queue next",
        "queue remove 5",
        "queue remove",
        "queue shuffle",
        "queue clear",
        "force queue clear",
        "queue abc",
        "filter",
        "filter bogus",
        "filter add x y",
        "filter use x",
        "filter off",
        "playlists",
        "playlist",
        "playlist 1",
        "playlist x",
        "track",
        "track 1",
        "track x",
        "book-open 1",
        "play",
        "play abc",
        "play 5",
        "pause",
        "pause extra",
        "stop",
        "play-pause",
        "pp",
        "toggle",
        "next",
        "skip",
        "prev",
        "previous",
        "shuffle",
        "seek",
        "seek 10",
        "seek x",
        "volume",
        "volume 50",
        "volume +5",
        "volume abc",
        "vol 30",
        "volume-up",
        "volume-down 3",
        "vol-up",
        "mute",
        "unmute",
        "toggle-mute",
        "playback-mode",
        "m",
        "mode",
        "clear-queue",
        "clearqueue",
        "force clear-queue",
        "yes",
        "force",
        "force echo forced",
        "wizard",
        "switch-mode",
        "switch-mode -1",
        "remote-view x",
        "quit",
        "exit",
        "yes",
        "force quit",
        "sleep 1s",
        "windows bogus",
        "echo a; echo b",
        "echo a; bogus; echo c",
        "-bogus",
        "rescan",
    };
    std::ostringstream all;
    const std::pair<cli::Origin, const char*> origins[] = {
        {cli::Origin::Typed, "typed"}, {cli::Origin::Script, "script"}, {cli::Origin::Remote, "remote"}, {cli::Origin::Network, "network"}};
    for (const auto& [origin, oname] : origins) {
        for (const std::string& l : lines) {
            if (origin == cli::Origin::Typed && l.find("update") != std::string::npos && l != "update foo") continue;
            all << oname << " | " << l << " => " << p.cli(l, origin) << "\n";
        }
        all << oname << " | (the extra windows, filters and update are left alone)\n";
        p.cli("cancel all", cli::Origin::Typed);
        p.cli("unalias zz", cli::Origin::Typed);
    }
    std::ofstream f(out, std::ios::binary);
    f << all.str();
}

// `in <time> <command>` from the network: a command the network may not run is refused when the timer is set (it used to be accepted
// and then refused, silently, when the timer fired); an allowed one is still scheduled.
TEST(cli_network_timer_is_checked_when_it_is_set) {
    mt::TempHome home;
    App& app = *new App;   // (never destroyed, as above)
    const JoinTasksAtEnd join_tasks{app};
    SettingsProbe p(app);
    const std::string refused = p.cli("in 1s quit", cli::Origin::Network);
    CHECK(refused.find("not allowed over the network") != std::string::npos);
    CHECK(p.cli("timers", cli::Origin::Typed).find("no timers") != std::string::npos);
    CHECK(p.cli("in 1h volume 20; quit", cli::Origin::Network).find("not allowed") != std::string::npos);   // (every part of a chain)
    CHECK(p.cli("in 1h volume 20", cli::Origin::Network).find("timer") != std::string::npos);
    CHECK(p.cli("in 1h quit", cli::Origin::Typed).find("timer") != std::string::npos);   // (typed: as before)
    p.cli("cancel all", cli::Origin::Typed);
}

// Every command of the table has a handler in App, or is a command of the player that remote_apply() runs (`mousiki --cmd`
// words); every handler belongs to a command. (A new command added to the table without its code fails here.)
TEST(cli_every_command_has_its_code) {
    for (const cli::Command& c : cli::commands())
        if (!SettingsProbe::cli_has_handler(c.name) && !c.remote_cmd) mt::fail(__FILE__, __LINE__, std::string("command without a handler: ") + c.name);
    for (const std::string& name : SettingsProbe::cli_handler_names()) CHECK(cli::find_command(name) != nullptr);
    for (const std::string& name : SettingsProbe::cli_answer_names()) CHECK(cli::find_command(name) != nullptr && !SettingsProbe::cli_has_handler(name));
}

} // namespace mousiki

using namespace mousiki;

namespace {

// Rows whose change reaches outside the settings (the terminal's size or font, a web server, the library scan, the clock of the
// update check): their values are recorded, but nothing is committed to them here.
bool commit_is_unsafe(int id) {
    return id == kSidRemoteApp || id == kSidTermSize || id == kSidFullScreen || id == kSidUseTermSettings || id == kSidTermDefaultFont || id == kSidUseVideo ||
        id == kSidCheckUpdate || id == kSidYtReset || id == kSidYtUpdate || id == kSidVideoAuto || id == kSidMdAuto || id == kSidAudioDevice ||
        id == kSidLibReport || id == kSidLibDups || id == kSidCliScripts || id == kSidMdPreset || id == kSidMdBrowse || id == kSidMdRandom || id == kSidMdGpu;
}

const char* const kTyped[] = {"",    "abc", "true", "false",   "TRUE",   "on",    "off",  "-5",  "0",    "1",    "3",  "7",  "50",
                              "55%", "999", "1.5",  "as disk", "lyrics", "video", "none", "cut", "auto", "full", "60", "25", "x"};

// The record of one tab under the current layout flags. `full`: also every typed value and the drawn screens.
std::string dump_tab(SettingsProbe& p, int tab, bool full) {
    std::ostringstream o;
    const int n = settings_item_count(p.view(), tab);
    for (int row = 0; row < n; ++row) {
        p.restore();
        p.select(tab, row);
        const int id = settings_item_id(p.view(), tab, row);
        std::string label;
        int seen = 0;
        for (const auto& l : settings_layout(p.view(), tab))
            if (!l.header && seen++ == row) label = l.text;
        o << "== tab " << tab << " row " << row << " id " << id << " \"" << label << "\" line " << settings_item_line(p.view(), tab, row) << "\n";
        o << "value: [" << p.value(row) << "] [" << p.value(row, 1) << "]\n";
        const std::vector<std::string> opts = p.options(tab, row);
        o << "options:";
        for (const auto& s : opts) o << " [" << s << "]";
        o << "\npick: " << p.is_pick(tab, row) << "\n";
        o << "description: " << settings_row_description(id, p.base) << "\n";
        if (commit_is_unsafe(id)) continue;
        // cycling: one step back, and forward all the way round (every value's status line once; the changes pile up)
        p.restore();
        p.select(tab, row);
        p.force_redraw() = false;
        p.cycle(-1);
        o << "cycle -1 -> [" << p.value(row) << "] status [" << p.status() << "] note [" << p.note() << "]\n" << p.changes();
        p.restore();
        p.select(tab, row);
        const size_t steps = std::max<size_t>(opts.size(), 2);
        for (size_t i = 0; i < steps; ++i) {
            p.force_redraw() = false;
            p.cycle(1);
            o << "cycle +" << (i + 1) << " -> [" << p.value(row) << "] status [" << p.status() << "] note [" << p.note() << "]\n" << p.changes();
        }
        std::vector<std::string> vals = opts;
        if (full)
            for (const char* t : kTyped) vals.push_back(t);
        for (const auto& v : vals) {
            p.restore();
            p.select(tab, row);
            p.force_redraw() = false;
            p.commit(v);
            o << "commit [" << v << "] -> [" << p.value(row) << "] status [" << p.status() << "] note [" << p.note() << "]\n" << p.changes();
        }
        if (full) {
            p.restore();
            p.select(tab, row);
            o << "screen (no preview: narrower than 107):\n" << p.screen(106, 44) << "\n";
        }
    }
    p.restore();
    return o.str();
}

// A second set of settings: the picks that depend on others (video, MilkDrop, Chladni switched on or off) offer other lists then.
void vary(Settings& s) {
    s.video_mode = true;
    s.use_milkdrop = false;
    s.use_chladni = false;
    s.viz_default = 5;
    s.nolyrics_viz = 4;
    s.mv_main = 4;
    s.mv_2 = 5;
    s.bars_style = 1;
    s.scope_vivid = 40;
    s.cover_vivid = -1;
    s.emoji_mode = 2;
    s.gapless = 1;
    s.fade_len_ms = 2500;
    s.use_mode[1] = false;
    s.start_mode = "audiobook";
    s.viz_order[0] = 3;
    s.viz_order[3] = 0;
    s.milkdrop_preset_secs = 0;
    s.milkdrop_transition = 0;
    s.top_pane_ratio = 0;
    s.lyrics_animation = 5;
    s.cover_mode = 6;
    s.hifi_scale = 3;
    s.video_cover = 3;
    s.album_cover = false;
}

} // namespace

TEST(settings_screen_rows_keep_their_rules) {
    mt::TempHome home;
    App& app = *new App;   // (never destroyed: ~App() waits for background threads that end only with the program)
    const JoinTasksAtEnd join_tasks{app};   // (its finished background threads are joined: ThreadSanitizer reports unjoined ones)
    SettingsProbe p(app);
    for (int tab : {1, 2}) {
        const int n = settings_item_count(p.view(), tab);
        CHECK(n > 10);
        for (int row = 0; row < n; ++row) {
            p.restore();
            p.select(tab, row);
            const int id = settings_item_id(p.view(), tab, row);
            CHECK(id >= 0);
            const std::vector<std::string> opts = p.options(tab, row);
            if (opts.empty() || commit_is_unsafe(id)) continue;
            // a row that offers a list shows one of its entries (or a value the list leaves out on purpose, such as an
            // old number between the steps: then cycling starts at the first entry)
            const std::string start = p.value(row);
            const bool listed = std::find(opts.begin(), opts.end(), start) != opts.end();
            if (!listed) continue;
            // forward all the way round comes back to where it started
            for (size_t i = 0; i < opts.size(); ++i) p.cycle(1);
            if (p.value(row) != start)
                mt::fail(__FILE__, __LINE__,
                         "tab " + std::to_string(tab) + " row " + std::to_string(row) + " (id " + std::to_string(id) + "): cycling round ends at [" +
                             p.value(row) + "], not [" + start + "]");
        }
    }
    p.restore();
}

TEST(settings_screen_dump_when_asked) {
    const char* out = std::getenv("MOUSIKI_SETTINGS_DUMP");
    if (!out || !*out) return;   // (only when a record is wanted)
    mt::TempHome home;
    App& app = *new App;   // (never destroyed: ~App() waits for background threads that end only with the program)
    const JoinTasksAtEnd join_tasks{app};   // (its finished background threads are joined: ThreadSanitizer reports unjoined ones)
    std::ostringstream all;
    for (int variant = 0; variant < 2; ++variant) {
        for (int book = 0; book < 2; ++book) {
            Settings s = load_settings();
            if (variant == 1) vary(s);
            {
                SettingsProbe pre(app);
                pre.base = s;
                pre.restore();
                pre.set_book_layout(book == 1);
            }
            SettingsProbe p(app);
            for (int tab : {1, 2}) {
                all << "######## variant " << variant << " book " << book << " tab " << tab << "\n";
                all << dump_tab(p, tab, variant == 0 && book == 0);
            }
        }
    }
    SettingsProbe(app).set_book_layout(false);
    std::ofstream f(out, std::ios::binary);
    f << all.str();
}

// Every row of the table names the config.txt key its value is saved under; changing the row changes exactly that line.
TEST(settings_table_rows_change_their_own_config_line) {
    mt::TempHome home;
    App& app = *new App;   // (never destroyed: ~App() waits for background threads that end only with the program)
    const JoinTasksAtEnd join_tasks{app};   // (its finished background threads are joined: ThreadSanitizer reports unjoined ones)
    SettingsProbe p(app);
    int checked = 0;
    for (int tab : {1, 2}) {
        for (int row = 0; row < settings_item_count(p.view(), tab); ++row) {
            p.restore();   // (first: a row before may have changed the layout, e.g. Bars Style hi-fi adds rows)
            p.select(tab, row);
            const int id = settings_item_id(p.view(), tab, row);
            const char* key = SettingsProbe::row_key(id);
            if (!key) continue;
            const std::string now = p.value(row);
            std::string other;
            for (const std::string& o : p.options(tab, row))
                if (o != now) {
                    other = o;
                    break;
                }
            CHECK(!other.empty());
            p.commit(other);
            const std::string ch = p.changes();
            if (ch.find("  + " + std::string(key) + "=") == std::string::npos)
                mt::fail(__FILE__, __LINE__,
                         std::string("row ") + key + " (id " + std::to_string(id) + "): [" + other + "] did not change the line " + key + "=\n" + ch);
            ++checked;
        }
    }
    CHECK(checked > 60);
    p.restore();
}
