# Info row and hints on the main screen — short design

Status: draft for approval. Date: 2026-12-01. Size: small change (replaces the earlier, larger draft).

## Intent and why

Shortcuts are hard to remember; finding one means `?`, `/`, typing. The user wants a little help that appears by itself, without a big new subsystem.

## What gets built (the user's scope)

1. **One info row at the bottom of the main screen.** With the cursor on a track (list or queue) it shows the full title, artist and length (`--:--` if unknown), clipped to the width, never wrapped.
2. **Hints in the search box.** While the search box has focus, the row shows the prefixes: `/` local, `/y:` YouTube, `/sc:` SoundCloud, `/b:` Bandcamp, `/c:` command, `ESC` cancel (exact set taken from the real prefixes).
3. **A hint at "locked" in the queue pane.** The queue title reads `QUEUE (locked)`. While the queue has focus (and for a few seconds after the lock is toggled) the row explains it: locked = a played track goes to the end of the queue; unlocked = a played track leaves it. Keys shown come from the bindings (`!` toggles).
4. **`SPACE` toggles play/pause** on the main screen.
5. **Fleeting hints about the big entry points** (`SHIFT+w` help wizard, `<` menus index, `?` cheat sheet, and a few others) shown in the same row for a few seconds, then the info row returns.

## Non-goals

- No prefix key, no secondary views, no multi-line bar, no per-context hint tables, no "plays in" time, no setting per context.
- No change to overlays, radio or audio-book modes.
- No translations: the interface is English only today, and new hints are English like everything else. Hint keys still follow the active (German or English) keyboard layout.

## Constraints

- The frame must stay exactly `term_rows_ - 1` lines. The row is reserved in the existing bottom-row budget (`status_rows` in `src/app_render.cpp`), and a prompt or loading row wins over it. Width-clip like every other row.
- `SPACE` must keep typing a space in the search box (and any other text box). It acts only when no text box is in use. `HKeyTogglePlayPause` (default `p`) stays; `SPACE` is an extra built-in key, not a rebinding. The key lookup refuses a key already in use, so check that nothing on the main screen uses `SPACE` today (the grep found it used only inside overlays/other modes: equalizer, normalize overlay, radio timeshift, checkboxes).
- Hint keys come from the current bindings, not hard-coded letters.
- New wording is documented in the manual and help wizard (SPACE, the bar).

## Approaches

Chosen by the user earlier: a hand-written table (their option A), now reduced to just these few messages, so no table is needed: a handful of strings in the one place that builds the row. If the hints grow later, move to a per-context table.

## Calls made by me (not agreed in conversation)

- **One row, priority order:** prompt/loading row (existing) > search-box hints (while the search box is focused) > lock hint (queue focused, and 4 s after a lock toggle) > fleeting entry-point hint > info row.
- **Fleeting hints:** one at start-up for about 5 seconds, then one every couple of minutes for about 5 seconds, cycling through the entry points; never while typing in the search box. Timings are tunable constants.
- **Setting:** an on/off switch `InfoBar` (default on) that gives the row back to the panes; documented.
- **Info row when not on a track** (folder row, playlist row, empty list): blank, row stays reserved.
- **SPACE as an alias,** not a new rebindable key.

## Testing

- Frame-height test: with the row on, the frame is never taller than `term_rows_ - 1`, small and large terminals; no row wider than the terminal, with a long title/artist.
- Key test: `SPACE` toggles pause with focus on list/queue, and types a space in the search box.
- Docs test (`tests/test_docs_keys.py`) stays green with the new setting documented.

## Left to the builder

Exact wording of the hints, the fleeting timings, where the setting sits in Settings.
