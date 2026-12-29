# Contributing to Mousiki Plus

This page is for people who want to read or change the code. For using the program see the
[user manual](Mousiki_User_Manual/Mousiki_User_Guide.md); for building it see [Quick start](README.md#quick-start) in the README.

## Build and test in five lines

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DMOUSIKI_BUILD_TESTS=ON      # add -DMOUSIKI_WERROR=ON to make warnings fail
cmake --build build --target mousiki mousiki_tests --parallel 4
./build/mousiki_tests                                                        # the unit tests (seconds)
python3 -m pip install pyte                                                  # a terminal emulator for the UI tests
python3 tests/ui_smoke.py build/mousiki --only settings_general_texts        # one UI scenario; no --only runs all (minutes)
```

`ctest --test-dir build --output-on-failure` runs everything the CI runs (Linux, macOS, Windows, and Linux with ASan/UBSan).
Never start a build while you edit a header: the precompiled header (`app.h`) goes stale and the build fails with
"redefinition" errors; just build again.

## The map

| Where | What lives there |
|:---|:---|
| `src/main.cpp` | Entry point. Handles the command-line modes (`--cmd`, `--status`, `--selftest-fetch`, the extra windows) and then runs the active mode. |
| `src/` | The music player **and** the shared plumbing (settings, terminal drawing, themes, MilkDrop, video, remote, CLI ...). Everything is compiled once into the library `mousiki_core`; `mousiki` (and the tests) link it. |
| `src_radio/` | The radio mode: its own App (`radio_app_*.cpp`), its own screens (`radio_ui*.cpp`), its own settings screen (`radio_settings*.cpp`). |
| `src_audio_book/` | Audio book additions (chapters, notes, `.cue` files). The audio book player is the **same class `App`** as the music player with `audiobook_ == true`. |
| `scripts/` | Python helpers the program starts (lyrics, covers, meta data, kanji reader, name lookup). They are optional and checked by pinned hashes (`pins.json`, `kanji_pins.json`). |
| `tests/` | `test_*.cpp` unit tests (picked up by a glob, `TEST(name) { CHECK(...); }`) and `ui_smoke.py` (the real program in a pseudo terminal, read through `pyte`). |
| `tests/performance_test/` | The performance scripts (`mousiki_perf.ps1` for Windows, `mousiki_perf.py` for Linux / macOS), their README and the results. |
| `tools/` | Developer scripts: `wizard_to_inc.py`, `make_manual_pdf.py`, `make_corner_font.py` (the tiny font "Mousiki Corners" for Thick Borders = thick round; writes `packaging/fonts/MousikiCorners.ttf` and `src/corner_font_data.inc`), generators for tables. |
| `site/` | The project website: page parts, style and script. `python3 tools/make_site.py --offline` (needs `markdown`) builds it into `_site/`; the workflow *Website* (`pages.yml`) publishes it with the results of the other workflows. The features on it are those of the README ("Features at a glance"). The disk is recorded from the program (`site/demo.json`): `python3 tools/record_site_demo.py --mousiki build/mousiki` records it again (Linux / macOS, needs ffmpeg and `pyte`). |
| `packaging/` | Installers, the release toolkit (`release.py`), signing, AUR. |
| `Mousiki_User_Manual/`, `Mousiki_Help_Wizard.txt`, `config.txt` | The manual, the in-program help text and the example config (all three are tested or generated, see below). |

### Three modes, one program

The music player (0), the radio (1) and the audio book player (2) are switched with `*` / `_`
(`src/mode_switch.h`). A mode ends by returning `kExitSwitchMode`, and `main()` starts the next one. The radio is destroyed
completely on every switch; the player is only *suspended* so coming back is instant.

### The music player in one paragraph

`class App` (`src/app.h`) is the whole player UI and is split by feature into `app_*.cpp`
(`app_playback`, `app_playlist`, `app_video`, `app_milkdrop`, `app_settings*`, `app_meta*` ...). `App::run()` loops:
read keys, `run_tick()` (poll background jobs: searches, loads, waveform, gapless), build one frame, write it. Each step of that loop is
a function of its own in `app.cpp` (`run_start`, `run_poll_terminal`, `run_frame_text`, `run_frame_pictures`, `run_write_frame`,
`run_wait_next_frame`, `run_finish`; what they share between frames is `RunLoop`). How long to wait for the next frame is decided by a
pure function, `frame_pace()` in `frame_pacer.h` (the frame rate per view, the calm and resting rates, the battery saver; tested
in `tests/test_frame_pacer.cpp`).
The screen is one big string per frame (`app_render.cpp`, `build_*_panel()` functions); `terminal_ui.cpp` diffs it against the
previous frame and writes only what changed, so the terminal output stays small. Pictures (Kitty / Sixel) are drawn on top
(`terminal_gfx.cpp`).

* **Which screen is open** is `enum class Mode` (`Browse`, `Search`, `Settings`, `Playlist`, `MetaEdit` ...). `handle_key()`
  in `app_keys.cpp` sends a key to the handler of the open mode (`handle_<mode>_key`); a few things (the help wizard, a
  pending confirmation) take the key first.
* **Hotkeys** are looked up by action name (`key_is("HKeyWizard", key)`), never by character, so users can rebind every key.
  The defaults are in `settings.cpp`; the cheat sheet reads the same table.
* **A feature's rules in a class of its own:** the state of an overlay used to be a struct inside `App` (`app_state_*.h`), its
  rules `App` methods. Where the rules can stand alone they move into a plain class that knows nothing of `App` and gets
  what it needs as arguments: `SleepTimer` (`sleep_timer.h`: `tick()` is told what the playback does and answers what to do)
  and `EqEditor` (`eq_editor.h`: works on the `Settings` it is handed); the playlist editor's and the meta editor's rules are methods of
  their state (`PlaylistState`, `playlist_state.cpp`; `MetaState`, `meta_state.cpp`). `App` keeps the glue (the player, `config.txt`, the
  drawing, the keys), and the class gets unit tests of its own (`tests/test_sleep_timer.cpp`, `tests/test_eq_editor.cpp`, `tests/test_playlist_state.cpp`, `tests/test_meta_state.cpp`); other rules are plain functions (see the map below), each with a test file of the same name.
  New features should follow that pattern; what stays in `App` is glue: keys, drawing, files, the player, the video decoding and the MilkDrop pictures.
* **Where the rules live** (each `src/<name>.h` has `tests/test_<name>.cpp`; start there when you change a behaviour):

  | Feature | Rules | Glue in `App` |
  |---|---|---|
  | Settings rows (GENERAL, ANIMA/VIZ) | `app_settings_rows.cpp`, one table entry per row (tests: `test_settings_screen.cpp`) | `app_settings*.cpp` |
  | Settings screen: tab, row, field, pages, search place, unsaved flag, key undo | `settings_screen.h` (`SettingsScreen`, `App::sscreen_`; tests: `test_settings_screen_rules.cpp`) | `app_settings*.cpp` |
  | Sleep timer, equaliser presets | `sleep_timer.h`, `eq_editor.h` | `app_menus.cpp`, `app_eq.cpp` |
  | Playlist editor | `playlist_state.h` | `app_playlist.cpp` |
  | Meta editor (edits, fetch list, choices) | `meta_state.h` | `app_meta*.cpp` |
  | COVER OPTIONS list | `cover_options_list.h` | `app_metacover.cpp` |
  | STYLE overlay (a track's cover look) | `cover_style_edit.h` | `app_metacover.cpp` |
  | Cover look and values, CTRL+t / CTRL+z | `cover_look_rules.h` | `app_cover.cpp` |
  | VIDEO SETTINGS / VIDEO OPTIONS | `video_menu_rules.h` | `app_videomenu.cpp` |
  | How a video is shown (size, look, width, big overlay layout) | `video_track_rules.h` | `app_video.cpp` |
  | Visuals menu (:) of MilkDrop | `milkdrop_menu_rules.h` | `app_milkdrop.cpp` |
  | Command line: table, short forms, checks, network allow-list | `cli_commands.h` | `app_cli.cpp` (one handler per command) |
  | The radio's command line | `radio_cli_commands.h` | `src_radio/radio_cli.cpp` (one handler per command) |

  A UI test in `tests/ui_smoke.py` drives each of these screens with real keys (`--only <scenario>` runs one); for a refactor, write
  it first and let it pass on the code before the change.
* **Colours and corners** come from the settings (`settings_.border_color`, `header_color` ...); draw with `ansi_for(...)`,
  never with fixed escape codes, so themes work.

### Audio

`player.cpp` decodes a track into a `StreamingPcm` buffer (the whole track when it fits the Track Buffer, 24 MB by default, else a
moving window of it) and a miniaudio callback
(`Player::data_callback_impl` -> `render()`) mixes it: volume, loudness normalisation, EQ, soft limiter, pause ramp,
sleep-timer fade, fades and crossfade (`audio_fade.h`), the audio book time stretch. The callback never allocates or locks for
long: parameters are `std::atomic`s the UI thread writes. Gapless playback preloads the next track into the same player
(`app_gapless.cpp`). For tests, `MOUSIKI_NULL_AUDIO=1` with `MOUSIKI_AUDIO_TAP=<file>` records what would reach the device.

### Other shared parts

* `remote_control.*` (`mousiki --cmd ...` through a folder), `remote_server.*` (the phone app), `cli_core.*` (the command line
  language, pure functions so they are unit tested).
* **A new command line command** of the player is a row in the table of `src/cli_commands.cpp` (name, usage, help, kind of
  argument, `caution`, `remote_cmd`, `net`) and a handler `std::string App::cli_cmd_<name>(CliCall& call)` in `src/app_cli.cpp`,
  listed in `cli_handlers()`; a command the phone also sends (`remote_cmd`) can instead be run by `remote_apply()` and answered by an
  entry of `cli_answers()`. `cli_every_command_has_its_code` fails when one of the two is missing. The radio's commands are rows of
  the table in `src_radio/radio_cli_commands.cpp` with a handler `RadioApp::cli_cmd_<name>` (or a playback command,
  `is_radio_playback_command()`); `radio_cli_every_command_has_its_code` checks it. The `net` field says whether a command may come from the network (`/api/cli`, Home
  Assistant): it is `false` for everything that quits, changes a setting or a file, opens a screen, or empties a list. When in
  doubt, leave it `false`.
* **Background work** runs on a `TaskOwner` (`task_owner.h`): the App's own `spawn_bg()`, `bg_async()` for helpers with a result,
  `background_tasks().spawn()` for the rest. The threads are joined at the end (within a deadline; a task that loops looks at its
  `StopToken`). Do not `detach()` a thread: `no_detached_threads_but_the_known_ones` lists the few that live as long as the process.
* **Scrobbling** (`scrobble.*`: the rules and texts, pure and unit tested; `scrobble_service.*`: the worker that sends, with an injectable
  transport so `tests/test_scrobble.cpp` runs the whole flow against a fake network; `scrobble_overlay.*`: the overlay). Secrets
  stay out of logs and argument lists: send with `curl_send()` (curl reads the request on stdin through `run_capture_input()`),
  never with `run_capture()`, which logs the command and the answer -- `scrobbling_keeps_its_secrets_out_of_logs_and_arguments`
  checks the source. A release build can put the Last.fm API key in: the environment variables `MOUSIKI_LASTFM_API_KEY` / `MOUSIKI_LASTFM_API_SECRET`
  before the first cmake run (the release workflow sets them from the repository secrets `LASTFM_API_KEY` / `LASTFM_API_SECRET`),
  or `-D` options of the same names. Never commit them.
* **Saving a file** the user would miss: write a temp file and `durable_rename()` it over the old one (`durable_file.h`), or use
  `write_text_atomic()` (`settings.h`), which does that. The data is on the disk before the rename, so a power cut leaves the old
  file or the new one, never an empty one.
* `bg_tasks.*` (helper tasks with a cap on heavy ones), `par_pool.*` (worker threads for the video looks), `tag_cache.*` (tags
  between runs), `console_log.*` (the console and `--perf-log`).
* `translit*.cpp` (Latin letters for Japanese, Korean and Chinese), `lyrics_*.cpp`, `video_*.cpp`, `milkdrop*.cpp`.

## Adding or changing a setting

This is the most common change, and it touches several places. The tests tell you if one is forgotten
(`example_config_lists_every_setting_the_program_writes`, the settings round-trip tests).

1. **The value:** a field in `struct Settings` (`src/settings.h`) with its default.
2. **Load and save** (`src/settings.cpp`): one entry per key, in one of two tables. `kSimpleSettings` describes the usual kinds
   (a flag `SIMPLE_FLAG`, a number `SIMPLE_NUM`, a flag with its own words `SIMPLE_FLAG_WORDS`, a colour, a text ...); a key with
   rules of its own (a choice of words, a list, a value with a side effect) is an entry of `kCustomSettings` with its own reader
   (`read_<Key>(ConfigRead&)`) and writer next to each other. The entry carries the `## ...` comment line (values and the
   default), shown in `config.txt`. Where the line goes in the file is one call in `write_settings_body()`
   (`write_simple_setting(out, s, "Key")` / `write_custom_setting(out, s, "Key")`; that order is the order of `config.txt`); an
   entry that no call names is still written, under "More settings", and `settings_table_keys_are_written_once` checks that
   every key is written exactly once. `MOUSIKI_SETTINGS_CONFIG_DUMP=<file>` writes down how every key reads and writes, to
   compare before and after a change of this code.
3. **Part of the look?** (colours, corners, layouts that the audio book mode keeps for itself): add it to `copy_look()` and the
   prefixes of `is_look_key()`.
4. **The example config:** add the key, with its `##` line, to `config.txt` in the project root (the test fails until you do).
5. **A row in Settings:** an id in `src/app_settings_tables.h` (`kSid...`) and a line in the layout of the tab
   (`app_settings_tables.cpp`; the music player and the audio book layouts are separate). A **switch, a pick from a list of
   words or a percentage** then needs only one entry in the table of `src/app_settings_rows.cpp` (`flag_row`, `choice_row`,
   `percent_row`, `vivid_row`): its `config.txt` key, where the value lives, the words, what a change sets in motion (`after`)
   and the status line after cycling (`status`). A row with rules of its own goes into `src/app_settings.cpp` instead: the
   value text (`settings_get_value`; the views', video and MilkDrop rows in `settings_value_<area>`), the choices
   (`settings_options_for` / `settings_options_<area>`), what a change does (`settings_commit_edit` / `settings_cycle`) and the
   status line after a step (`settings_cycle_status_<area>`). Use an `apply_...()` function if the change must reach the player or a worker.
   Add a description or a preview in `src/settings_preview.cpp` (`pv_desc` for a text, or a preview kind: `kind_of()` picks it,
   one `pv_draw_<kind>()` function draws it into the box). The settings screen's keys and commits are split the same way: a
   key goes through `handle_settings_key()` (the overlays first: theme, scrobbling, remote app) to `settings_key_screen()` (search,
   tabs, save, leave) or `settings_key_move()` and from there to `settings_key_<part>()`; a typed field has `settings_key_edit_*()`; an edited value through `settings_commit_edit()` to
   `settings_commit_<group>()` (`typed`, `visual_words`, `video_words`, `views`, `words`, `switch`, `path`).
   `tests/test_settings_screen.cpp` drives every row (and checks that a table row changes its own `config.txt` line); with
   `MOUSIKI_SETTINGS_DUMP=<file>` it writes down what every row does, to compare before and after a change of this code
   (`MOUSIKI_SETTINGS_CONFIG_DUMP=<file>` does the same for reading every `config.txt` key).
6. **The radio** has its own Settings rows (`src_radio/radio_settings*.cpp`). The Latin / transliteration previews are shared
   (`src/translit_preview.cpp`), so change them once.
7. **Docs:** a row in the settings tables of the manual, the wizard text (`Mousiki_Help_Wizard.txt`, then
   `python3 tools/wizard_to_inc.py`; never edit `src/wizard_text.inc` by hand), and one line in the current release notes.
8. **Tests:** a round trip in `tests/test_settings.cpp`; a smoke check in `tests/ui_smoke.py` when it is visible on screen.

## Tests

* Unit tests are plain functions: `TEST(my_thing) { CHECK_EQ(a, b); }` in any `tests/test_*.cpp`. `mt::TempHome home;` gives an
  empty config folder. Test pure logic (parsers, curves, settings) there; a function that needs a terminal belongs in the smoke test.
* `tests/ui_smoke.py` runs the real program in a pseudo terminal. A scenario is a function (`def my_scenario(binary, root, scripts)`)
  listed in `SCENARIOS` (`run_scenario()` calls it by its name); `check(condition, "what is true")` records a result. Use `sess.send(keys, wait)`,
  `sess.text()`, `sess.screen.display`, `sess.wait_for(lambda t: ...)`. A flaky wait is a bug in the test: wait for the real row.
  A scenario never needs a sound card or the network: `MOUSIKI_NULL_AUDIO=1` for anything that plays (GitHub's runners have no
  sound card), `UseLyrics=false` in its config when tracks play (else the lyrics are looked up online), and nothing that fetches.
  A part that needs ffmpeg checks `shutil.which("ffmpeg")` and prints `skipped:` without it (the Tests workflow has none).
  Keys whose default differs on a Mac (ALT+L, ALT+C, ALT+V: SHIFT+j / q / d there) are set in the scenario's config. To see what
  reached the player on another system, `MOUSIKI_KEY_LOG=<file>` appends every key it gets (code and screen) to that file.
* Audio tests record the output (`MOUSIKI_AUDIO_TAP`) and measure it in samples (see `gapless_playback`, `audio_fades`).
* **CI:** warnings fail the build on Linux (GCC), macOS (Clang) and Windows (MSVC `/WX`); build with `-DMOUSIKI_WERROR=ON` to see
  them before you push. A pull request also runs cppcheck and clang-tidy on itself and on its base commit: a finding the change
  adds fails it (`tools/static_findings.py`; a false positive: `// cppcheck-suppress <id>` or `// NOLINT(<check>)` at the line).
* **Coverage:** the workflow *Coverage* (weekly, or by hand) builds with `--coverage`, runs the unit tests and the UI smoke test and
  reports which lines they reach (a report only, nothing fails on a number): the run summary lists the files with the most lines
  not reached, the artifact holds the HTML report. Locally: configure with `-DCMAKE_CXX_FLAGS="--coverage -O0"`, run the tests
  (`MOUSIKI_SMOKE_SOFT_KILL=1` makes the smoke test end the player with SIGTERM, so it writes its coverage files), then `gcovr`.
* **Fuzzing:** the parsers of outside input, the remote app's requests (with the network command path), the ID3 writer and the answers and files of scrobbling have
  libFuzzer targets (`fuzz/README.md`); the same cases run briefly with the unit tests (`tests/test_parser_robustness.cpp`).

## Conventions that keep the code readable

* **Format with clang-format 18** (the `.clang-format` at the top; CI uses version 18, and other versions lay some lines out differently): `clang-format -i src/the_file.cpp` before a
  pull request, only on the files you changed. It keeps comments and the order of `#include`s as they are; a table written in
  columns goes between `// clang-format off` and `// clang-format on`. Objective-C++ (`media_session_mac.mm`) has its own block in the same file.
* **Names:** the namespace is `mousiki` (the radio's files too), macros and environment variables start with `MOUSIKI_`.
* **Comments say why**, in plain English, next to the thing they explain; long ones are fine. Keep user-visible texts short.
* **Behaviour first:** a refactor must not change what the user sees; the smoke test is the proof.
* **Costs:** nothing that allocates or takes a lock in the audio callback; nothing that scans the library on a key press (use the
  tag cache and the background sweep); large strings built once per frame, not per row.
* **Untrusted text** (tags, file names, lyrics, network replies) goes through `TextSanitizer` before it is drawn.
* **No mutable global in a header** (`no_mutable_globals_in_headers`): state that several parts read and write belongs to the object
  that owns it (the `App`, the `RadioApp`, a model) and is passed on -- the music player's and the audio book's `App` are alive at
  the same time. Examples: `App::settings_view_` (which rows the Settings tabs list), the mode switch's direction in the exit
  code (`kExitSwitchMode` / `kExitSwitchModeBack`), its keys in the radio's settings model. A module's own state stays in its `.cpp`
  file behind functions (the console log, the transliteration style, the key decoder).
* **No new dependency** without a reason in the pull request; the vendored ones are listed in `THIRD_PARTY_LICENSES.txt` and
  watched by `tools/check_vendored.py`.
* **Version and docs:** the version number is changed only for a release; user-facing changes get a line in
  `RELEASE_NOTES_<version>.md` and the manual.

## Reporting problems

Open an issue with the console log (`t` opens the console by default, or the log file in the config folder) and, for slow screens, a run with
`mousiki --perf-log`. For security problems see [SECURITY.md](SECURITY.md).
