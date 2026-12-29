// Entry point: handles the command-line modes (the self-test, the remote client calls, the --cmd
// options) and then starts the music player or the radio.
#include <algorithm>
#include <memory>
#include <clocale>
#include <iostream>
#include <string>
#include <thread>
#include <chrono>
#include "app.h"
#include "console_log.h"
#include "bg_tasks.h"
#include "process_util.h"
#include <cstdlib>
#include "terminal_font.h"
#include "mode_switch.h"
#include "scope_window.h"
#include "remote_control.h"
#include "remote_server.h"
#include "update_check.h"
#include "ytdlp_update.h"
#include "radio_ui.h"
#include "media_session.h"
#include "app_internal.h"
#include "selftest.h"
#include "window_capture.h"
#include "terminal_ui.h"

#if defined(_WIN32)
#include "win_compat.h"
#endif

// A build with --coverage (the Coverage workflow) writes what ran when the program ends normally. The extra windows end with
// std::_Exit (see main()), which skips that, so their counts are written here first. In every other build the symbol is not there
// (a weak reference: the pointer is null) and this only ends the process. Linux only: the Coverage workflow runs there, and the
// linker of macOS refuses a weak reference to a symbol no library has (an "undefined symbol" error, not a null pointer).
#if defined(__linux__) && (defined(__GNUC__) || defined(__clang__))
extern "C" void __gcov_dump(void) __attribute__((weak)); // NOLINT(bugprone-reserved-identifier)
#endif
namespace {
[[noreturn]] void window_exit(int rc) {
#if defined(__linux__) && (defined(__GNUC__) || defined(__clang__))
    if (__gcov_dump != nullptr) __gcov_dump();
#endif
    std::_Exit(rc);
}
} // namespace

int main(int argc, char** argv) {
    // `mousiki --perf-log`: this session also writes the picture timing summary (every 5 s) to the console log
    for (int i = 1; i < argc; ++i)
        if (std::string(argv[i]) == "--perf-log") mousiki::ConsoleLog::instance().set_perf_log(true);
    if (const char* e = std::getenv("MOUSIKI_PERF_LOG")) {
        if (e[0] && e[0] != '0') mousiki::ConsoleLog::instance().set_perf_log(true);
    }
#ifdef __APPLE__
    // (started by Mousiki itself: reads another program's window for Listen, see window_capture.h)
    if (argc == 6 && std::string(argv[1]) == "--window-capture")
        return mousiki::mac_window_capture_run(std::strtoull(argv[2], nullptr, 10), std::atoi(argv[3]), std::atoi(argv[4]), std::atoi(argv[5]));
#endif
    // `mousiki --selftest-fetch`: the fetch health check (lyrics sources, cover archive, update check, tools, pinned downloads).
    if (argc > 1 && std::string(argv[1]) == "--selftest-fetch") {
#if defined(_WIN32)
        mousiki::win_bootstrap_env();
#endif
        return mousiki::selftest_fetch_main(argc, argv);
    }
    // `mousiki --cmd next`, `mousiki --status`: remote control of a running Mousiki (src/remote_control.h). No terminal, no audio.
    if (mousiki::remote::is_client_call(argc, argv)) {
#if defined(_WIN32)
        mousiki::win_bootstrap_env();
#endif
        return mousiki::remote::client_main(argc, argv);
    }
    // `mousiki --scope-window`: the oscilloscope window, started by the player / radio itself (src/scope_window.h).
    // It never touches the terminal.
    if (argc > 1 && std::string(argv[1]) == "--scope-window") {
#if defined(_WIN32)
        mousiki::win_bootstrap_env();   // HOME, for its position file
#endif
        // (_Exit: with its reader thread still inside fread() on stdin, a normal exit() waits for stdin's lock for ever -- the window would be gone but the process not)
        window_exit(mousiki::scope_window_main());
    }
    if (argc > 1 && std::string(argv[1]) == "--spectro-window") { // the spectrogram window, the same way
#if defined(_WIN32)
        mousiki::win_bootstrap_env();
#endif
        // (_Exit: with its reader thread still inside fread() on stdin, a normal exit() waits for stdin's lock for ever -- the window would be gone but the process not)
        window_exit(mousiki::spectro_window_main());
    }
    if (argc > 1 && std::string(argv[1]) == "--milkdrop-window") { // the MilkDrop window (finished pictures from the player's engine)
#if defined(_WIN32)
        mousiki::win_bootstrap_env();
#endif
        // (_Exit: with its reader thread still inside fread() on stdin, a normal exit() waits for stdin's lock for ever -- the window would be gone but the process not)
        window_exit(mousiki::milkdrop_window_main());
    }
    if (argc > 1 && std::string(argv[1]) == "--video-window") { // the video window (finished pictures from the player)
#if defined(_WIN32)
        mousiki::win_bootstrap_env();
#endif
        window_exit(mousiki::milkdrop_window_main(2));
    }
    if (argc > 1 && std::string(argv[1]) == "--chladni-window") { // the Chladni window (finished pictures from the player)
#if defined(_WIN32)
        mousiki::win_bootstrap_env();
#endif
        window_exit(mousiki::milkdrop_window_main(true));
    }
#if defined(_WIN32)
    // Order matters. Both of these have to happen before App's constructor
    // runs: it loads settings, which resolves $HOME, and it may log, which
    // writes UTF-8 through the console.
    //
    //  - win_bootstrap_env() points HOME at %USERPROFILE%, so the seven
    //    getenv("HOME") call sites across settings/cache/snapshot/log all
    //    land in C:\Users\you\ instead of silently falling back to "."
    //    and littering the launch directory with dot-folders.
    //  - win_console_init() switches the console to UTF-8 and turns on VT
    //    escape processing, without which the entire UI renders as literal
    //    escape-sequence text.
    mousiki::win_bootstrap_env();
    if (!mousiki::win_console_init()) {
        std::cerr << "mousiki: this console does not support ANSI escape sequences.\n"
                     "Run it in Windows Terminal (wt.exe) rather than the legacy\n"
                     "conhost window, or enable \"Use the new console host\" in\n"
                     "the properties of the window you are using.\n";
        return 1;
    }
#endif

    if (!std::setlocale(LC_ALL, "")) {
        std::setlocale(LC_ALL, "C.UTF-8");
    } else {
        const char* cur = std::setlocale(LC_CTYPE, nullptr);
        if (cur && std::string(cur) == "C") { std::setlocale(LC_ALL, "C.UTF-8"); }
    }
    // Every std::stod() call in this codebase -- settings parsing
    // (app.cpp's settings-panel input, settings.cpp's config.txt loader),
    // ffprobe/JSON duration parsing (metadata_probe.cpp, online_source.cpp),
    // and LRC lyric timestamps (lyrics_fetcher.cpp) -- assumes a period
    // decimal separator, because that's what writes it: save_settings()
    // uses a plain ostream `<<`, which is locale-INDEPENDENT and always
    // writes a period, and ffprobe/most CLI tools/APIs emit numbers in a
    // fixed, non-localized format regardless of OS region. std::stod()
    // itself, though, goes through the C library's LC_NUMERIC category --
    // which the setlocale(LC_ALL, "") call above just set to the OS's
    // regional format. On a machine set to German (or French, or any other
    // comma-decimal locale), "0.5" typed into a settings field, or
    // "215.34" read back from ffprobe, gets silently misparsed as "0" /
    // "215" at the first '.', with no exception thrown -- a partial parse
    // still "succeeds" as far as std::stod is concerned. Pinning
    // LC_NUMERIC back to "C" here keeps LC_CTYPE (and whatever else the
    // block above cares about) on the OS locale while making every number
    // this app touches parse the same way on every machine.
    std::setlocale(LC_NUMERIC, "C");

    // The mode switch (SHIFT and +, the '*' character) ends the running mode and starts the other one. The radio is
    // created inside its own scope, so everything it held (audio device, threads, caches) is released before the
    // player comes back; the player is only suspended (see `app` below and src/mode_switch.h).
    int rc = 0;
    // The music player and the audio book player are two App instances (they live while another mode runs, suspended, so
    // coming back is instant); the radio itself is destroyed on every switch. Each of the two has its own Settings object: they
    // differ in their look (colours, theme, elements, visualizations ...: audio book mode in audiobook_config.txt) and are
    // brought in line in everything else (paths, hotkeys, sound ...) whenever the other one starts to run (sync_shared).
    mousiki::Settings shared_settings = mousiki::load_settings();
    // The terminal is asked for the wanted size / full screen once, here (a mode switch does not repeat it); see terminal_ui.h.
    mousiki::terminal_probe_screen();
    if (!shared_settings.use_terminal_settings)
        mousiki::terminal_apply_size(shared_settings.terminal_cols, shared_settings.terminal_rows, shared_settings.full_screen);
    // Mousiki's own font (Settings -> GENERAL -> TEXT AND TRANSLITERATION -> Font): for this window only, where the terminal allows it
    mousiki::terminal_font::apply(shared_settings.terminal_default_font ? std::string(mousiki::terminal_font::kTerminalDefault)
                                                                        : shared_settings.terminal_font);
    bool book_default_theme = false;
    mousiki::Settings book_settings = mousiki::load_book_settings(shared_settings, &book_default_theme);
    if (book_default_theme) mousiki::apply_book_default_theme(book_settings); // no look of its own yet: Rose Pine
    mousiki::Settings* last_run = &shared_settings; // the one that was edited last (the radio talks through config.txt)
    std::unique_ptr<mousiki::App> app, book_app;
    try {
        mousiki::radio::radio_script_locator = &mousiki::locate_script; // (the radio's `update` command)
        mousiki::update_check::start(mousiki::locate_script("check_update.py")); // a quiet look for a newer release (once a day, in the background)
        mousiki::ytdlp_update::start(mousiki::locate_script("check_update.py")); // and for an old yt-dlp (the same switch; one log line, a recommendation once)
        int mode = std::max(0, mousiki::mode_index(mousiki::read_start_mode())); // 0 music player, 1 radio, 2 audio book player
        for (;;) {
            if (mode != 1) {
                mousiki::set_emoji_replacement(false); // the radio forces "?" for emoji; the player follows its setting
                std::unique_ptr<mousiki::App>& a = (mode == 2) ? book_app : app;
                mousiki::Settings* mine = (mode == 2) ? &book_settings : &shared_settings;
                mousiki::sync_shared(*last_run, *mine); // what the other mode changed meanwhile (paths, hotkeys ...)
                last_run = mine;
                if (!a) a = std::make_unique<mousiki::App>(mine, mode == 2);
                rc = a->run();
            } else {
                char arg0[] = "mousiki";
                char* argv[] = {arg0, nullptr};
                rc = radio_main(1, argv);
                // the radio writes its choices into config.txt; the sound output is one of them (CHOOSE AUDIO DEVICE)
                shared_settings.audio_device = book_settings.audio_device = mousiki::config_value("AudioDevice");
            }
            if (!is_mode_switch(rc)) break;
            mode = mousiki::next_mode_in(mousiki::read_mode_config(), mode, mode_switch_dir(rc)); // (the settings screens save before they switch)
            rc = 0;
        }
        // The program is on its way out and everything that matters is saved by now. Whatever may still block on the way (a helper program
        // of the system, a network call of a task that missed its deadline, a destructor) must not keep the process alive: a watchdog ends
        // it for good. (Detached on purpose, task_owner.h: it is the last resort of the end itself.)
        std::thread([rc_now = rc] {
            std::this_thread::sleep_for(std::chrono::seconds(15));
            std::cout.flush();
            std::cerr.flush();
            std::_Exit(rc_now);
        }).detach();
        // quit from another mode: now the players really end (each saves, so it first takes over what the last one changed)
        if (app && app->suspended()) {
            mousiki::sync_shared(*last_run, shared_settings);
            app->shutdown();
        }
        if (book_app && book_app->suspended()) {
            mousiki::sync_shared(*last_run, book_settings);
            book_app->shutdown();
        }
        // Background tasks of the players (tags, lyrics, waveforms ...) get a moment to finish. One that is still busy after that (a
        // hung ffprobe, a slow network) must not find its App destroyed: that App is then left alive until the process ends.
        for (std::unique_ptr<mousiki::App>* a : {&app, &book_app})
            if (*a && !(*a)->wait_background(3000)) (void)a->release(); // NOLINT(bugprone-unused-return-value): left on purpose (see above)
        mousiki::media::shutdown(); // the system media controls (MPRIS / Now Playing), if on
        mousiki::remote::net::shutdown(); // the remote app's web server (if on)
        mousiki::scope_window_close(); // the scope window (if open) closes with the program
        mousiki::spectro_window_close(); // and the spectrogram window
        mousiki::milkdrop_window_close(); // and the MilkDrop window
        mousiki::chladni_window_close(); // and the Chladni window
        mousiki::terminal_release_alt_screen(); // (only does something when a mode ended for a switch and the other one never started)
        mousiki::terminal_font::restore(); // the terminal's own font again (Terminal.app window, iTerm2 profile, console window)
    } catch (const std::exception& e) {
        // Belt-and-braces on top of settings.cpp's own try/catch around
        // config.txt parsing: this catches anything else startup could
        // throw (a bad path, a filesystem error, whatever else), so a
        // hand-edited config -- or any other environment-specific issue --
        // prints a reason and exits cleanly instead of disappearing with
        // no output, which is what a plain uncaught exception does on
        // Windows (it fails fast with no console message at all).
        std::cerr << "mousiki: " << e.what() << "\n";
        rc = 1;
    } catch (...) {
        std::cerr << "mousiki: startup failed for an unrecognized reason.\n";
        rc = 1;
    }

#if defined(_WIN32)
    // App's TerminalIO destructor already left the alternate screen; this
    // puts the code pages and console modes back the way we found them.
    mousiki::win_console_restore();
#endif
    // The helper tasks of the cover loading get a moment; one that is still busy (an ffmpeg on a slow drive) must not meet destroyed
    // objects while the program ends: then the process ends here, without running the destructors.
    if (!mousiki::bg_wait_all(700)) mousiki::kill_all_children();
    if (!mousiki::bg_wait_all(800)) {
        std::cout.flush();
        std::cerr.flush();
        std::_Exit(rc);
    }
    return rc;
}
