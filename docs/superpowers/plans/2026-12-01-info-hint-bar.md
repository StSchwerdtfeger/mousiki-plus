# Info Row and Hints Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** One row at the bottom of the main screen that shows the full title/artist/length of the highlighted track, plus search-box prefix hints, a queue "locked" explanation and fleeting hints about the big entry points; plus `SPACE` toggling play/pause.

**Architecture:** All wording and priority logic lives in a new pure module (`src/info_row.h/.cpp`, no `App` dependency) so it is unit-testable (no test constructs an `App`). `App::build_frame` (src/app_render.cpp) gathers the inputs, calls the module and prints one extra width-clipped row, reserved in the existing `fixed_h` budget. `SPACE` is handled in `App::handle_browse_key` as an alias.

**Tech Stack:** C++17, CMake, the in-repo test framework (`tests/test_framework.h`: `TEST`, `CHECK`, `CHECK_EQ`).

**Spec:** `docs/superpowers/specs/2026-12-01-info-hint-bar-design.md`

## Global Constraints

- The frame must stay exactly `term_rows_ - 1` lines; the bar row is reserved in `fixed_h` (src/app_render.cpp ~line 830) and never printed unclipped.
- Row priority, highest first: AcoustID prompt / loading row (existing) > search-box hints (while `mode_ == Mode::Search`) > lock hint (queue focused, or within 4 s of a lock toggle) > fleeting entry-point hint > info row.
- Fleeting hints: one at start-up for about 5 s, then one every 2 minutes for about 5 s, cycling through the entry points; never while `mode_ == Mode::Search`.
- `SPACE` types a space in every text box; in Browse it toggles play/pause only when `resolve_hotkey_action(' ')` is empty. `HKeyTogglePlayPause` (default `p`) is unchanged.
- Hint keys come from the active bindings (`hotkey_text(action, fallback)`, as in src/app_overlays.cpp:167), never hard-coded letters, except fixed prefixes (`/y:` ...).
- English only, no translations. Setting `InfoBar` (config key), default **on**, gives the row back to the panes when off.
- Search prefixes shown are the real ones: `/` `/y:` `/sc:` `/b:` `/p:` `/f:` `/c:`.
- New settings and keys must be named in `Mousiki_User_Manual/Mousiki_User_Guide.md` and `Mousiki_Help_Wizard.txt` (`tests/test_docs_keys.py`).

## Review Focus

- Very long or CJK/double-width title and artist: the row never exceeds the terminal width (measure with `display_width`, not `size()`).
- Empty title/artist, unknown length: shows what is known, `--:--` for the length, never `" · · "`.
- Terminal narrower than the longest hint: clipped with an ellipsis, no wrap.
- Highlighted item is a folder/playlist row, or the list is empty: row is blank but still reserved (no jitter).
- `SPACE` while typing in the search box, in `/c:` command line mode and in the big queue overlay's find bar: types a space, does not pause.
- Bar off: the panes get the row back; frame height unchanged.

---

### Task 1: The pure info-row module

**Files:**
- Create: `src/info_row.h`, `src/info_row.cpp`
- Test: `tests/test_info_row.cpp`

**Interfaces:**
- Consumes: `display_width(const std::string&)` and the clipping helper used by the panes (`truncate_str` in `src/utf8_util.h` / `string_util.h`; the builder confirms the exact name and uses it).
- Produces (namespace `muisc`):
  ```cpp
  struct InfoRowInput {
      bool enabled = true;
      bool search_mode = false;          // mode_ == Mode::Search
      bool queue_focused = false;        // qst_.focus
      bool queue_locked = true;          // qst_.locked
      int64_t ms_since_lock_toggle = -1; // -1 = never
      std::string tip;                   // "" = none now (from FleetingTips)
      std::string title, artist;         // highlighted track; "" if none
      double duration_sec = -1.0;        // <=0: unknown
      bool is_track = false;             // false: folder/playlist row or empty list
      std::string lock_key;              // hotkey_text("HKeyQueueLock","!")
  };
  std::string info_row_text(const InfoRowInput& in, int width); // plain text, already clipped to <= width columns, "" = blank row
  class FleetingTips {
  public:
      explicit FleetingTips(std::vector<std::string> tips);
      // now_ms: ms since app start. Returns the tip to show now, or "" (also "" while typing).
      std::string tip_at(int64_t now_ms, bool typing) const;
  };
  ```

- [ ] **Step 1: Write failing tests** in `tests/test_info_row.cpp` (the CMake test glob picks it up):
  - `info_row_shows_title_artist_and_length`: `{title="Weightless", artist="Marconi Union", duration_sec=462, is_track=true}`, width 80 → `"Weightless · Marconi Union · 07:42"`.
  - `info_row_unknown_length_and_missing_artist`: `duration_sec=-1` → ends with `--:--`; empty artist → `"Weightless · --:--"` (no doubled separators).
  - `info_row_is_never_wider_than_the_terminal`: for widths 1, 10, 40 and a title of 200 `あ` (double-width) plus a long artist, `display_width(result) <= width`; width 0 → `""`.
  - `info_row_blank_when_not_a_track_and_when_disabled`: `is_track=false` → `""`; `enabled=false` → `""` regardless of other fields.
  - `info_row_search_mode_lists_the_prefixes`: `search_mode=true` → contains `/y:`, `/sc:`, `/b:`, `/p:`, `/f:`, `/c:`, `ESC`; wins over `queue_focused` and `tip`.
  - `info_row_lock_hint_explains_locked_and_unlocked`: `queue_focused=true, queue_locked=true, lock_key="!"` → contains `locked`, `end of the queue`, `[!]`; unlocked → contains `leaves`; `queue_focused=false, ms_since_lock_toggle=3000` → shown; `4001` → not shown (falls to tip/info).
  - `fleeting_tips_schedule`: tips `{"A","B"}`: `tip_at(0..4999,false)=="A"`, `tip_at(5000,false)==""`, `tip_at(120000,false)=="B"`, `tip_at(240000,false)=="A"` (cycles), `tip_at(1000,true)==""`.
  - `info_row_priority_tip_over_info`: tip non-empty and no search/lock → tip text.
- [ ] **Step 2: Run** `cmake --build /tmp/mousiki-build-test --target mousiki_tests -j8 && /tmp/mousiki-build-test/mousiki_tests info_row`. Expected: FAIL to compile (`info_row.h` missing).
- [ ] **Step 3: Implement** the two files per the Interfaces block. Separator is ` · `. Length via the existing `fmt_mmss` (used in src/app_panels.cpp:1829); `--:--` when `duration_sec <= 0`. Lock text: locked → `"queue locked: a played track goes to the end of the queue  [<key>] unlock"`; unlocked → `"queue unlocked: a played track leaves the queue  [<key>] lock"`. Search text: `"/ local  /y: YouTube  /sc: SoundCloud  /b: Bandcamp  /p: playlists  /f: folders  /c: command  ESC cancel"`. Clip with the pane clipping helper plus an ellipsis; never split a UTF-8 sequence.
- [ ] **Step 4: Run** the same command. Expected: all `info_row*` and `fleeting_tips*` PASS.
- [ ] **Step 5: Commit** `git add src/info_row.* tests/test_info_row.cpp && git commit -m "feat: pure info-row text and fleeting-tip schedule"`.

---

### Task 2: The `InfoBar` setting

**Files:**
- Modify: `src/settings.h` (add `bool info_bar = true;` next to `element_queue`, line ~74), `src/settings.cpp` (add `SIMPLE_FLAG("InfoBar", nullptr, info_bar, "\n## true , false (default true) -- the row at the bottom of the main screen: the full title, artist and length of the highlighted track, and short hints\n"),` near line 1082), `src/app_settings_tables.h/.cpp` and `src/app_settings.cpp` (a `kSidInfoBar` row beside `kSidQueue`, read at ~825 and written at ~1495), `config.txt` (the example, if `tests/test_config_example.cpp` requires it), `Mousiki_User_Manual/Mousiki_User_Guide.md`, `Mousiki_Help_Wizard.txt`.
- Test: `tests/test_settings.cpp`

**Interfaces:**
- Produces: `Settings::info_bar` (bool, default true), config key `InfoBar`. Task 3 reads it.

- [ ] **Step 1: Write failing test** `info_bar_setting_round_trips_and_defaults_on` in `tests/test_settings.cpp`: default `Settings{}.info_bar == true`; save with `false` into a `mt::TempHome`, reload, `info_bar == false` (follow the neighbouring round-trip tests for the exact save/load calls).
- [ ] **Step 2: Run** `mousiki_tests info_bar_setting`. Expected: FAIL (compile).
- [ ] **Step 3: Implement** the members above. The Settings row is labelled `Show Info Row`, in the same group as `Display queue`.
- [ ] **Step 4: Document** `InfoBar` in the manual (settings chapter) and the wizard; mention the row and `SPACE` briefly (Task 4 adds the `SPACE` line).
- [ ] **Step 5: Run** `mousiki_tests` (all) and `python3 tests/test_docs_keys.py .`. Expected: all pass, 0 missing keys.
- [ ] **Step 6: Commit** `feat: InfoBar setting`.

---

### Task 3: Draw the row in the main frame

**Files:**
- Modify: `src/app_render.cpp` (the block around `fixed_h`, ~lines 817-900), `src/app.h` (new members: `FleetingTips tips_;` and `std::chrono::steady_clock::time_point lock_toggled_at_{}` in/near `qst_`), `src/app_keys_browse.cpp:209` (set `lock_toggled_at_ = now` in the `HKeyQueueLock` branch), `src/app_help.cpp` / wherever the tips' keys are resolved (nothing new).
- Test: `tests/test_info_row.cpp` (additions); manual run per Step 5.

**Interfaces:**
- Consumes: `InfoRowInput`, `info_row_text`, `FleetingTips` (Task 1); `settings_.info_bar` (Task 2).
- Produces: `std::string App::build_info_row(int width) const;` returns the SGR-coloured, exactly-`width`-column row (or `""` when `!settings_.info_bar`).

- [ ] **Step 1: Write failing test** `fleeting_tips_use_the_real_entry_points` in `tests/test_info_row.cpp`: a helper `std::vector<std::string> default_tips(const std::function<std::string(const char*,const char*)>& key_of)` (declared in `info_row.h`, defined in Task 1's file) returns one tip each for `HKeyWizard` ("help wizard"), the menus index (`<`), `HKeyCheatsheet` (`?` cheat sheet), the settings key `s`, and the big queue overlay `SHIFT+k`; test with a fake `key_of` that returns `"<" + action + ">"` and assert each tip contains its key text and the strings contain no unresolved action names.
- [ ] **Step 2: Run** `mousiki_tests fleeting_tips_use`. Expected: FAIL.
- [ ] **Step 3: Implement `default_tips`** in `src/info_row.cpp`. Texts: `"Tip: [W] opens the help wizard"`, `"Tip: [<] opens the menus index: every menu and overlay"`, `"Tip: [?] lists all keys, [/] searches them"`, `"Tip: [s] opens the settings"`, `"Tip: [SHIFT+k] opens the big queue"` (use the real action names from `config.txt` for the keys; the menus-index and settings action names are looked up with grep `HKeyMenu`/`HKeySettings`).
- [ ] **Step 4: Wire into `build_frame`.** Build `InfoRowInput` from: `mode_ == Mode::Search`; `qst_`; the highlighted row (the local/online/folder/playlist view entry at the cursor, or the queue item when `qst_.focus`; title/artist/duration from the `QueueItem`, `OnlineResult` or `row_meta_cache_` as `build_list_panel` and `build_queue_panel` already do, app_panels.cpp:1873 and :1988); `is_track=false` for folder/playlist rows and empty views; the elapsed times from `steady_clock`. Add `1` to `fixed_h` when `settings_.info_bar` is on **and** no prompt/loading rows are drawn (prompt wins). Print the row after the list/queue panes and before `frame << "\x1b[0J"`. The row's colour: the existing dim/legend colour used by the other legends.
- [ ] **Step 5: Verify manually** (no `App` test harness exists): build `mousiki`, run it in a terminal at 80x24, 120x40 and 60x16; check (a) the frame is not taller than the terminal and nothing scrolls (resize while it runs), (b) cursor on a long CJK title never wraps, (c) typing `/` shows the prefix row, (d) `TAB` to the queue shows the lock sentence, `!` flips it and the sentence changes for 4 s, (e) a tip appears at start for about 5 s, (f) `InfoBar=false` returns the row to the list. If `pyte` is installed, run `ctest -R ui_smoke`.
- [ ] **Step 6: Commit** `feat: info row at the bottom of the main screen`.

---

### Task 4: `SPACE` toggles play/pause

**Files:**
- Modify: `src/app_keys.cpp` (`App::handle_browse_key`, right after `std::string action = resolve_hotkey_action(...)` and the case fallbacks, ~line 311), `Mousiki_User_Manual/Mousiki_User_Guide.md`, `Mousiki_Help_Wizard.txt`.
- Test: `tests/test_info_row.cpp` or `tests/test_cli.cpp` pattern as available (see Step 1).

**Interfaces:**
- Consumes: `act_play_pause()` (already used at src/app_keys_browse.cpp:226).
- Produces: a free function in `info_row.h`: `bool space_toggles_play(int key, bool arrow, const std::string& bound_action);` returning true iff `key == ' ' && !arrow && bound_action.empty()`, so the rule is unit-testable without an `App`.

- [ ] **Step 1: Write failing test** `space_toggles_play_only_when_unbound`: `space_toggles_play(' ', false, "")==true`; `(' ', false, "HKeyFoo")==false`; `('x', false, "")==false`; `(' ', true, "")==false`.
- [ ] **Step 2: Run** `mousiki_tests space_toggles`. Expected: FAIL.
- [ ] **Step 3: Implement** the function, and in `handle_browse_key` after the action resolution: `if (space_toggles_play(key, last_key_was_arrow(), action)) { act_play_pause(); return; }`. Text boxes are unaffected: Search mode, `/c:` and the queue find bar take the key before this point (`handle_browse_key` returns earlier for `qst_.find_edit` and overlay keys; the builder confirms no other text field reaches this line, e.g. the folder-overlay search).
- [ ] **Step 4: Run** `mousiki_tests` (all). Expected: all pass.
- [ ] **Step 5: Verify manually:** with a track playing, `SPACE` pauses and resumes from the list and from the queue pane; typing `/` then a space in the search box inserts a space and does not pause; `/c:` likewise; the big queue overlay's `/` find bar likewise.
- [ ] **Step 6: Document** `SPACE` (a row in the main keys table of the manual and in the wizard, with `p`), run `python3 tests/test_docs_keys.py .`.
- [ ] **Step 7: Commit** `feat: SPACE toggles play/pause`.

---

## Self-Review

- Spec coverage: info row (T1, T3), search hints (T1, T3), lock hint with 4 s window (T1, T3), SPACE (T4), fleeting tips (T1, T3), off setting (T2), docs (T2, T4), English-only (Global Constraints), small windows are handled by the existing `list_visible_rows_` budget and the Step 5 resize check.
- Types: `InfoRowInput`, `info_row_text`, `FleetingTips::tip_at`, `default_tips`, `space_toggles_play`, `build_info_row` are named identically wherever used.
- Known gap, stated openly: the frame-height guarantee cannot be unit-tested because no test builds an `App`; it rests on the `fixed_h` budget plus the manual resize check in Task 3 Step 5 (and `ui_smoke` where `pyte` is installed).
