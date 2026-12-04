// meta_state.h -- the meta data editor's state and the rules that only touch it (M, Mode::MetaEdit), kept apart from app.h so that a change
// here only rebuilds the files that include this header and not the whole program. App holds it behind a pointer (App::meta_) and keeps the
// glue: the keys, the drawing, the library, the autosave file (meta_persist()), the fetch thread and writing the files. The pending edits,
// the fetch list, the choice of a fetched candidate and how a fetch's answers join the session are this state's own methods
// (meta_state.cpp; tests: tests/test_meta_state.cpp). The file work itself is in meta_editor.h.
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

#include <array>
#include "meta_editor.h"
#include "cover_art.h"
#include "cover_store.h"   // CoverCandidate
#include "local_source.h"

namespace muisc {

namespace fs = std::filesystem;

struct MetaCovItem { int special = 0; CoverCandidate c; };   // special: 0 a picture, 1 "automatic" (the search decides), 2 "no cover", 3 "video thumbnail, else cover"

struct MetaSaveJob {
    bool active = false;
    std::vector<MetaEditEntry> todo;    // the session as it was when saving started
    size_t next = 0;                    // first entry not processed yet
    std::vector<MetaEditEntry> failed;  // processed, could not be written (stay pending)
    int ok = 0;
    std::vector<std::pair<std::string, std::string>> renamed;   // old -> new path of files the save renamed
    std::string first_error;
    bool cancel = false;
    std::chrono::steady_clock::time_point started;
    std::chrono::steady_clock::time_point last_persist;
};

// The folder view of the library pane ('f'): per folder (in the order they first appear in the pane) a header, then its files numbered from 1.
struct MetaFolderRow {
    bool header = false;
    int lib = 0;            // index into lib_view (a header: its first file)
    std::string folder;     // the folder (UTF-8)
    std::string name;       // a header: the folder's name
    int num = 0;            // a file: its number in the folder
    int count = 0;          // a header: its files in the pane
    bool closed = false;    // a header: its files are hidden
};

enum class MetaPrompt { None, Save, Discard, Fetch, ClearFetch };   // ClearFetch: SHIFT+d / SHIFT+DEL on the fetch list

struct MetaState {
    int media = -1;     // SHIFT+v in the meta editor's library pane
    int tab = 0;
    int focus = 0; // 0=search field, 1=library picker, 2=field editor -- cycled with Tab
    std::string query;
    std::vector<LocalTrack> lib_view;  // filter_and_rank_local(query)
    bool folder_view = false;
    std::string folder_hover;
    std::unordered_set<std::string> folder_closed;
    bool resort_edited = false;
    bool sort_added = false;     // 'n': the library pane newest-arrived first
    int lib_selected = 0;
    int field = 0; // hovered row of the field editor (0=FILE .. 4=YEAR, kMetaFieldCount = the "Cover Options" button)
    bool field_editing = false;
    std::vector<MetaEditEntry> session;          // the pending edits
    std::vector<std::string> fetch_list;         // paths queued for an AcoustID lookup
    unsigned fetch_opts = kMetaFetchDefault;   // the ticked boxes of the FETCH LIST tab (used by ENTER = fetch the full list)
    unsigned prompt_opts = kMetaFetchDefault;  // what the pending fetch confirmation will fetch (SHIFT+b missing / SHIFT+n all / the list's boxes)
    int opt_cursor = 0;                          // the box the option line's cursor is on
    int fetch_skipped = 0;                       // files of the running batch that had nothing missing
    std::string fetch_note;                      // first MusicBrainz hiccup of the running batch
    std::unordered_map<std::string, std::array<bool, kMetaFieldCount>> fetch_want;
    bool cov_open = false;
    bool cov_search = false;       // the file name search field has the keyboard
    bool cov_ask_delete = false;
    int cov_sel = 0;
    std::string cov_query;
    std::string cov_track;
    std::string cov_msg;
    std::vector<MetaCovItem> cov_items;
    int pane_col = 0;     // screen column of the FIELDS panel (where a full-resolution cover picture starts)
    bool sty_open = false;
    int sty_sel = 0;
    bool sty_pair = false;   // the track is a song paired with a video: the row "Use mp4 audio for this song" is listed (worked out when the overlay opens)
    std::string sty_track;
    std::string sty_msg;
    int sty_pic = 0;
    bool sty_from_main = false;   // opened by HKeyStyleOptions: ESC returns to the main UI
    bool choice_open = false;
    int choice_field = 0;
    int choice_sel = 0;
    int fetch_focus = 0;                         // FETCH LIST tab: 0 = the list, 1 = the option line in the header
    MetaSaveJob save;
    int fetch_selected = 0;
    bool session_loaded = false; // load_session() already ran (once per run, not once per open)
    std::string status; // bottom line of the overlay; cleared on (re)entry
    MetaPrompt prompt = MetaPrompt::None;
    std::vector<std::string> prompt_paths;
    fs::path script; // scripts/fetch_meta.py, next to the exe
    std::thread fetch_thread;
    std::atomic<bool> fetch_running{false};
    MetaFetchCancel fetch_cancel;          // SHIFT+c on the Fetch List tab
    std::mutex fetch_mutex;
    std::vector<MetaFetchResult> fetch_results;
    std::vector<std::string> fetch_ok_paths;
    bool fetch_done = false;
    MetaFetchOutcome fetch_outcome;
    std::string fetch_progress; // "3/7", shown while a batch runs
    std::array<std::string, kMetaFieldCount> hover_values{};
    bool hover_resolved = false; // tags for that path are final (vs. not read yet)
    int filter = 0;
    int page_rows = 10;  // rows of a list pane (set while drawing): SHIFT+up / down move this far

    // ---- the pending edits ----
    const MetaEditEntry* entry(const std::string& path) const;   // nullptr: nothing pending for that file
    MetaEditEntry& touch_entry(const std::string& path);          // the file's entry, made when there is none
    // A typed value: the field counts as edited, and it is the user's own value now (no longer a fetched suggestion).
    void set_field(const std::string& path, int field, const std::string& value);
    // The file the panels show: the hovered row of the fetch list (tab 1) or of the library pane; "" when there is none.
    std::string hovering_path() const;
    std::vector<MetaFolderRow> folder_rows() const;
    // The row of the cursor: the hovered folder header, else the row of the selected file (a file in a closed folder: its header).
    int folder_cursor(const std::vector<MetaFolderRow>& rows) const;

    // ---- the choice among fetched candidates (ENTER on a field with several) ----
    void open_choice(const std::string& path);    // for the hovered field; nothing when it has no choice to make
    // ENTER: the highlighted candidate becomes the value (an album also sets the year while that is a fetched suggestion). False when
    // nothing could be picked (the overlay just closes); true: the session changed.
    bool pick_choice(const std::string& path);
    // DEL / d: the fetched value and its candidates go (the field shows what the file has). True: the session changed.
    bool discard_choice(const std::string& path);

    // ---- the fetch list ----   (each sets `status`; true when the list changed)
    bool queue_for_fetch(const std::string& path);          // a: the hovered title (once)
    bool queue_view_for_fetch();                            // SHIFT+f: every title the library pane shows, in its order
    bool queue_folder_for_fetch(const std::string& folder); // a on a folder header
    bool unqueue(const std::string& path);                  // DEL / d
    void toggle_fetch_opt(int i);                           // a box of the option line (the rules: meta_fetch_opt_toggle())
    // The answers of a running fetch join the session: only the tags each file was allowed to fetch (fetch_want), as fetched
    // suggestions (the first candidate is the value). Returns how many files got something.
    int take_fetch_results(const std::vector<MetaFetchResult>& results);
    // The fetch ended: the titles that got an answer leave the fetch list (what remains still needs a try). True: the list changed.
    bool drop_fetched_from_list();
    int fields_needing_a_choice() const;
    // The status line after a fetch; clears the batch's counters (skipped, note, the wanted tags).
    std::string fetch_done_message(const MetaFetchOutcome& outcome);
};

} // namespace muisc
