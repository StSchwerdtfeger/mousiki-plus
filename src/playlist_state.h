// playlist_state.h -- the playlist editor's state and its editing rules (P, Mode::Playlist), kept apart from app.h so that a change here only
// rebuilds the files that include this header and not the whole program. App holds it behind a pointer (App::playlist_) and keeps the glue:
// the keys (handle_playlist_key), the drawing, the library search, saving and loading the files. The rules that only touch this state are
// its own methods (playlist_state.cpp; tests: tests/test_playlist_state.cpp).
#pragma once
#include <atomic>
#include <chrono>
#include <filesystem>
#include <mutex>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <deque>
#include <memory>
#include <thread>
#include <future>
#include <functional>
#include <optional>
#include <unordered_map>
#include <unordered_set>

#include "playlist_manager.h"
#include "local_source.h"

namespace mousiki {

namespace fs = std::filesystem;

// "/f:" in the library search: the hits are shown as folders -- a header row per folder, its files indented below it while it is open.
struct PlaylistLibRow {
    bool header = false;
    int lib = 0;             // index into edit_lib_view (a header: its first file)
    std::string folder;      // the folder (UTF-8)
    std::string name;        // a header: "parent / folder"
    int count = 0;           // a header: the files of the folder among the hits
    bool open = false;       // a header: its files are shown
};

struct PlaylistState {
    std::vector<PlaylistSummary> view;
    int tab = 0;
    int edit_focus = 0; // 0=name field, 1=library picker, 2=playlist-tracks list -- cycled with Tab
    std::string edit_name;
    bool edit_imported = false;   // the playlist being edited is a given (imported) one: it is saved back into imported_lists
    int manage_filter = 0;        // SAVED PLAYLISTS: 0 all, 1 created here (c), 2 given / imported (g)
    std::string edit_orig_name;   // the saved name of the playlist being edited ("" = a new one): a changed name renames it instead of copying it
    std::vector<PlaylistTrack> edit_tracks;
    std::string edit_lib_query;
    std::vector<LocalTrack> edit_lib_view;   // filter_and_rank_local(edit_lib_query)
    int edit_lib_selected = 0;
    std::string edit_filter;   // the library filter shown while edit_sort == 6
    int edit_sort = 0;   // LIBRARY sort (Shift+T): 0 folder order, 1 file names, 2 titles, 3 artists, 4 albums A-Z, 5 recently added (newest first)
    int edit_track_selected = 0;
    bool edit_dirty = false;    // true once tab 0 has unsaved changes -- see ESC's confirm prompt below
    bool confirm_exit = false;  // "save before exiting?" Y/N prompt, shown in place of the hint line
    std::vector<PlaylistSummary> manage_view; // tab 1's list
    int manage_selected = 0;
    std::string manage_query; // filter behind manage_view
    int manage_focus = 0;     // 0=search box, 1=list -- cycled with Tab
    bool confirm_delete = false; // "really delete this playlist?" Y/N prompt (tab 1, DEL key)
    bool export_open = false;
    std::string export_name;     // the playlist being exported
    std::string export_dir;      // the folder field
    bool export_m3u = false;     // false = .m3u8 (UTF-8, the default), true = .m3u
    int export_field = 0;        // 0 = folder field, 1 = format row, 2 = scope row, 3 = files row, 4 = convert row
    int export_convert = 0;      // with the files: 0 = copy as they are, 1..3 = lossless files become MP3 320 / V0 / 192 (the converter presets 0..2)
    bool export_files = false;   // false = only the playlist file, true = a folder named like the playlist with the audio files copied in beside it
    bool export_all = false;     // scope: false = the hovered playlist, true = the whole folder (every playlist the list shows)
    std::string export_status;   // shown inside the overlay
    bool import_open = false;
    std::string import_dir;                 // the folder field
    int import_field = 0;                   // 0 = folder field, 1 = file list, 2 = scope row
    bool import_all = false;                // scope: false = the marked (else the hovered) files, true = the whole folder
    std::vector<std::string> import_files;  // .m3u / .m3u8 files found in the folder (full paths)
    std::vector<int> import_counts;         // entries per file
    std::vector<char> import_marked;
    int import_selected = 0;
    std::string import_status;              // shown inside the overlay
    std::string status; // shown at the bottom of the overlay; cleared on (re)entry
    std::unordered_set<std::string> folder_open;
    int edit_row_sel = 0;   // cursor row in the folder view
    std::vector<std::vector<fs::path>> add_undo;   // one entry per add (a file or a whole folder): SHIFT+u takes the last one back

    // ---- the editing rules (tab 0) ----
    // P: a fresh, blank playlist on tab 0 (name field focused, the list of saved playlists with the keys on tab 1). An existing playlist
    // comes back into the editor only explicitly (tab 1, ENTER), so reopening never throws away an unsaved one by accident.
    void reset_for_new();
    // The rows of the folder view of the library hits (edit_lib_view grouped by folder, in the order of the hits).
    std::vector<PlaylistLibRow> lib_rows() const;
    // Up / Down in the library: by files, or by the rows of the folder view (`folder_view`: the search is a "/f:" one).
    void lib_move(int delta, bool folder_view);
    // ENTER on a header row of the folder view opens / closes it; false when the cursor is on no header (then the file is added).
    bool toggle_folder_at_cursor();
    // ENTER: the hovered library file joins the playlist (once: a second time it is refused).
    void add_hovering();
    // SHIFT+a: every file of the hovered file's folder (from `all`, the whole library) that is not in the playlist yet joins it.
    void add_folder(const std::vector<LocalTrack>& all);
    // SHIFT+u: the last add (a file or a folder) is taken out again.
    void undo_add();
    // DEL / d: the hovered title of the playlist goes.
    void remove_hovering();
    // 4 / 5: the hovered title swaps places with the one above / below (dir -1 / +1).
    void move_hovering(int dir);
    // The name to save under: edit_name without spaces at the ends ("" = none given).
    std::string save_name() const;
    // A changed name of a loaded playlist renames it (instead of saving a copy).
    bool save_renames(const std::string& name) const;
};

} // namespace mousiki
