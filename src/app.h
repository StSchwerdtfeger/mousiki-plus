#pragma once
#include "wizard.h"
#include "creator.h"
#include "mic_capture.h"
#include <future>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <condition_variable>
#include <filesystem>
#include <deque>
#include <functional>
#include <map>
#include <set>
#include "shuffle_bag.h"
#include <memory>
#include "video_pipe.h"
#include "video_player.h"
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "book_notes.h"
#include "book_types.h"
#include "book_cue.h"
#include "book_split.h"
#include "cover_art.h"
#include "cli_core.h"
#include "lib_filter.h"
#include "cover_store.h"
#include "cover_style_edit.h"   // CoverUndo (a member of App holds a list of them)
#include "video_menu_rules.h"   // VmSnap (likewise)
#include "video_track_rules.h"  // VideoFullLayout (likewise)
#include "task_owner.h"
#include "app_settings_tables.h"   // SettingsView
#include "settings_screen.h"       // SettingsScreen (a member)
#include "milkdrop_menu_rules.h"   // MdSnap, MdEff (likewise)
#include "disk_art.h"
#include "remote_server.h"
#include "remote_overlay.h"
#include "scrobble_overlay.h"
#include "fft_visualizer.h"
#include "history.h"
#include "info_row.h"
#include "local_source.h"
#include "lyrics_fetcher.h"
#include "lyrics_translate.h"
#include "name_lookup.h"
#include "meta_editor.h"
#include "metadata_probe.h"
#include "native_duration.h"
#include "online_source.h"
#include "oscilloscope_visualizer.h"
#include "terminal_gfx.h"
#include "player.h"
#include "console_log.h"
#include "audio_backend.h"
#include "playlist_manager.h"
#include "settings.h"
#include "snapshot.h"
#include "sphere_visualizer.h"
#include "streaming_pcm.h"
#include "terminal_ui.h"
#include "themes.h"
#include "waveform.h"
#include "youtube_source.h"
#include "cache_manager.h"
#include "converter.h"
#include "library_search.h"
#include "app_types.h"

namespace mousiki {

class SleepTimer;   // (sleep_timer.h)
struct PlaylistLibRow;   // (playlist_state.h)
struct MetaFolderRow;    // (meta_state.h)
class EqEditor;     // (eq_editor.h)
namespace org {
struct Theme;
}   // (organigram.h)

enum class Mode {
    Browse,
    Search,
    Settings,
    ColorEdit,
    Console,
    Cheatsheet,
    BulkAdd,
    RetryLyrics,
    Playlist,
    MetaEdit,
    CoverFetch,
    History,
    ClearQueue,
    QuitConfirm,
    OsciMenu,
    NormMenu,
    BarsMenu,
    Equalizer,
    SleepTimer,
    LyricsEdit,
    Karaoke,
    SpectroMenu,
    ChladniMenu,
    Wizard,
    ReadLyrics,
    Creator,
    MenuIndex,
    UpdateNotice,
    QueueToPlaylist,
    BookOverlay,
    AudioDevice,
    Listen, // LISTEN: the list of sound sources (src/app_listen.cpp)
    VideoMenu,
    VideoLink,
    VideoSearch,
    VideoFetch,
    CliScripts,
    MilkdropMenu,
    LibraryCheck
};
enum class ListSource { Local, Online, Playlist, Folder };

// One row of the main UI's "/f:" folder list: a folder that directly
// contains at least one scanned local track.
struct FolderSummary {
    std::string path;   // parent-directory path (same form as folder_filter_)
    std::string name;   // folder's own name
    std::string parent; // name of its parent folder (usually the artist)
    int track_count = 0;
    // The audio book mode's books pane is a tree you walk through: a folder that holds other books is a container (ENTER goes in,
    // `sub_count` books below it) and the first row of a deeper level is "..", the way back (see App::book_build_view).
    bool container = false;
    bool up = false;
    bool self = false;      // inside a container: the audio files of the container folder itself
    int sub_count = 0;
};

struct QueueItem {
    bool is_local = false;
    std::string title;
    std::string artist;
    fs::path local_path;   // valid if is_local
    std::string video_id;  // valid if !is_local
    // Queue-then-stop mode on a locked queue only: set once this item has been
    // played in the current pass through the queue (it then sits at the back).
    // The pass is over -- and playback stops -- when every item has it set.
    bool played = false;
    // Saved playlist this item was queued from ("" = hand-picked track): the history files the play under it (TOP PLAYLISTS).
    std::string playlist;
    // Added with BULK ADD (not kept in the saved session): "play only" = the downloaded file is deleted again after the track, and
    // "video" = the track's video is downloaded when it plays.
    bool play_only = false;
    bool want_video = false;
    // The entry came from a video that is paired with this song (queue_pair_filter): the song is not queued again for its video, nor the video for the song.
    bool from_video = false;
    // Length in seconds, -1 = unknown. Online items get it from their search result; local items are looked up in
    // the metadata cache when the queue is drawn (see build_queue_panel), so this stays -1 for them.
    double duration_sec = -1.0;
};

struct CoverImage; // cover_art.h

struct LyricsFileHit; // (readlyrics_state.h)
struct ReadLyricsState; // the READ LYRICS reader
struct PlaylistState;
struct MetaState;
struct ChladniWinWorker;
struct VideoWinWorker; // the thread that puts the video's look over the pictures of the video window (app_video.cpp)   // the thread that draws the Chladni window's pictures (app_video.cpp)
struct BookState;
struct CreatorState;
struct CoverFetchState;
struct CfAlbum; // (coverfetch_state.h)
struct CfFolder;
struct CfRow;
struct CfFetchItem;

class App {
public:
    // `shared`: the settings main() loaded, used by every App instance (the music player and the audio book player are two
    // instances; changes made in one are seen by the other at once). nullptr = this App loads its own copy.
    // `audiobook`: this instance is the audio book player (see is_audiobook()).
    explicit App(Settings* shared = nullptr, bool audiobook = false);
    ~App(); // (app.cpp: the parts kept behind a pointer, like the READ LYRICS state, are complete types only there)
    int run();
    void run_poll_terminal(TerminalIO& term, bool& gfx_shown); // (app.cpp) parts of one pass of the main loop of run()
    void run_probe_terminal(bool& gfx_shown); // (its parts: asking the terminal for pictures, whether a text field takes CTRL+c / x / v)
    bool text_entry_wanted() const;
    void run_tick();
    // What run()'s loop keeps from one frame to the next (made fresh by every run(): coming back from the radio starts over).
    struct RunLoop {
        std::string last_frame_str; // the frame as last sent
        int still_frames = 0; // frames in a row that were the same as the one before (Reduce Motion: looked at less often)
        std::vector<std::string> prev_lines; // the main screen's lines as last sent (diff_frame_lines)
        std::string last_floating; // the overlay part of the last frame
        std::string pic_places; // Sixel: the cells the pictures of the last frame stood on (run_frame_text)
        std::chrono::steady_clock::time_point last_frame_written_at, last_whole_lines_at;
        bool gfx_shown = false; // the main picture is on the screen
        unsigned long gfx_tick = 0;
        int false_wakes = 0; // wake-ups for input in a row that gave no key (see run_wait_next_frame())
        bool woke_for_input = false;
    };
    // What one frame can show besides its text (run_frame_context())
    struct RunFrameCtx {
        int sp_proto = 0; // the picture protocol of the spectrogram: 0 none, 1 Kitty, 2 Sixel
        bool sp_img = false, sp_creator = false, pv_img = false, sixel_on = false;
    };
    void run_start(bool resuming);
    bool run_freeze_main(std::string& frame_str, const TerminalIO& term);
    RunFrameCtx run_frame_context(const std::string& frame_str, bool gfx_shown);
    void run_frame_text(RunLoop& loop, std::string& frame_str, std::string& wire, bool& pic_urgent, bool sty_frozen, const RunFrameCtx& c,
                        std::chrono::steady_clock::time_point frame_now);
    void run_frame_pictures(RunLoop& loop, std::string& wire, bool pic_urgent);
    void run_frame_spectro(std::string& wire, const RunFrameCtx& c);
    void run_write_frame(std::string& wire, std::chrono::steady_clock::time_point frame_start, std::chrono::steady_clock::time_point t_after_tick,
                         std::chrono::steady_clock::time_point t_after_render);
    void run_wait_next_frame(RunLoop& loop, TerminalIO& term, std::chrono::steady_clock::time_point frame_start);
    int run_finish(TerminalIO& term, bool& gfx_shown);
    void shutdown(); // really end the session (also when it was suspended for the radio)
    bool suspended() const { return suspended_; }
    // The audio book player is the same engine as the music player with a different library (the AUDIO BOOK PATH, only its
    // folders are listed), a chapter pane instead of the queue, bookmarks and notes.
    bool is_audiobook() const { return audiobook_; }

private:
    friend struct SettingsProbe; // (tests/test_settings_screen.cpp: drives the settings screen row by row)
    const bool audiobook_ = false;
    std::vector<std::string> library_roots() const; // what the library scan walks (see app.cpp)
    Settings own_settings_; // used when no shared settings were handed in (declared before settings_, which refers to it)
    // --- infrastructure ---
    CacheManager cache_;
    YoutubeSource youtube_{cache_};
    OnlineSource online_;
    LocalSource local_source_;
    DiskArt disk_;
    mutable Player player_;
    // lyrics_: the `lyrics_*` data of this feature, grouped (they were 10 loose members of App)
    struct LyricsState {
        fs::path script;
        mutable std::chrono::steady_clock::time_point status_shown_at;
        // --- lyrics (background-fetched) ---
        mutable std::mutex mutex;
        mutable LyricsResult result;
        std::atomic<bool> ready{false};
        std::atomic<int> epoch{0};
        // Alt+L (kKeyAltL, fixed key): the lyrics timing overlay (Mode::LyricsEdit),
        // a small floating panel over the live playback UI for tracks whose lyrics
        // run early or late. The offset ("delay", seconds, + = lyrics later) lives in
        // result.delay and is applied live by render (lyrics time = elapsed -
        // delay), so the lyrics behind / inside the panel move while it is adjusted.
        // Left/Right = -/+ 0.1 s, Down/Up = -/+ 0.5 s, R = back to 0, ENTER / S =
        // save into the track's .lrc ("[offset:...]" tag, so it is remembered and
        // read back with the lyrics), ESC / Alt+L = cancel (the value from before the
        // overlay opened comes back). Opens only while synced lyrics are loaded.
        double edit_orig_delay = 0.0; // delay when the overlay opened (ESC restores it)
        bool edit_from_reader = false; // opened over READ LYRICS: drawn on it, closing returns to it
        bool edit_from_karaoke = false; // opened over the karaoke screen: it is drawn on it and closing returns to it
        fs::path path; // track path the current lyrics belong to (sidecar location)
        void lyrics_edit_adjust(double step);
    };
    LyricsState lyrics_;
    fs::path fast_search_script_; // empty if not found -- OnlineSource falls back to yt-dlp

    // --- lists / navigation ---
    Mode mode_ = Mode::Browse;
    ListSource list_source_ = ListSource::Local;
    std::vector<LocalTrack> all_local_tracks_;
    // Search index parallel to all_local_tracks_ (rebuilt when the scan changes): the strings a local search compares,
    // already lowercased / separator-folded, and the cache key, so a keystroke does no allocation and no path conversion
    // per track. The tag fields are filled in as the background sweep resolves them (tags_seen).
    using SearchIdx = app_types::SearchIdx;
    // search_: the `search_*` data of this feature, grouped (they were 7 loose members of App)
    struct SearchState {
        mutable std::vector<SearchIdx> idx;
        std::string buffer;
        bool nav_moved = false; // Up/Down used in the search box: ENTER then plays the highlighted entry
        bool preview_pending =
            false; // the box changed in this pass of the loop and the live list below it has not been made yet (see request_live_search_preview())
        // --- async online search ---
        std::thread thread;
        std::mutex mutex;
        std::atomic<bool> ready{false};
        std::atomic<bool> in_progress{false};
    };
    SearchState search_;
    // scan() runs from the constructor, before ConsoleLog::instance().init()
    // is called at the top of run() -- and init() wipes the in-memory log
    // buffer, so anything logged before it would just be discarded. This
    // holds scan()'s per-root diagnostics (found/missing, file counts) until
    // run() can actually flush them into the log.
    std::vector<std::string> local_scan_diagnostics_;
    LocalView local_view_{all_local_tracks_}; // filtered (positions in all_local_tracks_)
    std::vector<OnlineResult> online_view_;
    int selected_ = 0;
    int scroll_ = 0;
    std::string last_local_query_;
    ListSource pre_search_list_source_ = ListSource::Local;
    std::string pre_search_local_query_;
    std::string last_online_query_;
    int local_sort_mode_ =
        0; // 0=folder order, 1=title A-Z, 2=artist A-Z, 3=recently added (newest first), 4=only videos (Video mode on), kSortFilter = a library filter (lib_filter_active_)
    // Library filters (lib_filter.h): after the sorts, SHIFT+t steps through the permanent filters (cli/filters.txt) and the temporary ones
    // (this session), in the library pane and in the library pane of the playlist editor. Made with the `filter` command.
    static constexpr int kSortFilter = 100;
    struct LibFilterEntry {
        std::string name, query;
        bool permanent = false;
        bool needs_genre = false;
        std::vector<LibFilterTerm> terms;
    };
    std::vector<LibFilterEntry> lib_filters_;
    std::string lib_filter_active_; // the filter of the main list while local_sort_mode_ == kSortFilter
    // The genre of one file for the meta editor (not part of the lists): read once, cached; a filter's `genre:` uses RowMeta::genre instead, which
    // the tag sweep reads with the other tags and the tag cache keeps.
    std::unordered_map<std::string, std::string> genre_cache_;
    mutable std::mutex genre_mutex_;
    void lib_filters_sync(); // reads the permanent filters from their file again (the temporary ones stay)
    const LibFilterEntry* lib_filter_find(const std::string& name) const;
    bool lib_filter_keep(const LibFilterEntry& f, const LocalTrack& t, const RowMeta* rm) const;
    std::string cli_filter(const std::string& arg, cli::Origin origin, bool& ok);
    void cycle_local_sort(); // SHIFT+t of the library pane
    std::string local_sort_label() const; // "sort: folder order" / "filter: name"
    std::string playlist_sort_label(int mode) const; // the editor's: a sort name or the filter's name
    // Video mode (app_video.cpp)
    mutable VideoPlayer video_;
    std::string format_text() const; // the Format line: the file type; "MP3, MP4" for a track paired with a video, "MP4" for a video
    mutable std::string fmt_key_, fmt_val_;
    mutable std::vector<std::string>
        video_ov_ref_; // the lyric line fully revealed (same wrap): the size of the box over the picture comes from it, so it does not change with every word
    mutable std::string video_for_track_; // the track video_ was pointed at
    mutable std::string video_pic_key_;
    void video_auto_apply();
    mutable std::string snap_track_, snap_video_; // the video whose frame is the cover (Cover or Video Snapshot), found once per track
    mutable unsigned snap_rev_ = 0;
    unsigned video_rev_ = 1; // bumped when the pairing of tracks and videos changed (a link made / removed / mended)
    // --- VIDEO (HKeyVideo) and VIDEO OPTION / SEARCH YT (src/app_videomenu.cpp, src/app_videosearch.cpp) ---
    mutable bool trim_left_next_ = false; // (set around the drawing of a field picture that stands beside a wall: see video_draw_src)
    int vmenu_sel_ = 0;
    mutable int vmenu_top_ = 0, vopts_top_ = 0; // the first content line shown when the video settings / video options are taller than the terminal
    // The two questions of "Delete Current Video" (stage 1, then 2) and the one of "Refetch this Video" (stage 3), drawn over the VIDEO overlay.
    int vdel_stage_ = 0, vdel_sel_ = 0; // vdel_sel_: 0 No, 1 Yes (always starts on No)
    std::string vdel_video_; // the video file in question
    using VFEntry = app_types::VFEntry;
    struct VfState; // defined in app_state_vf.h (only the files that use it include that)
    std::unique_ptr<VfState> vfs_; // allocated in the constructor
    std::vector<std::string> build_video_delete_panel() const;
    void video_refetch_start();
    bool video_is_download(const std::string& file) const;
    void video_menu_open();
    void video_menu_close();
    void video_menu_change(int row, int dir);
    void video_menu_key(int key);
    std::vector<std::string> build_video_menu_panel() const;
    static constexpr int kVideoMenuPanelWidth = 60; // (narrow: most of the picture stays visible at the right while the options are changed)
    struct VLEntry {
        fs::path path;
        std::string label, folder, hay;
        bool video = false, has_video = false;
    }; // (has_video: a song with a connected / same-name video)
    struct VlState; // defined in app_state_vl.h (only the files that use it include that)
    std::unique_ptr<VlState> vl_; // allocated in the constructor
    void video_link_show_current(const fs::path& track);
    void video_link_open(const fs::path& target, Mode return_mode);
    void video_link_close();
    void video_link_do();
    void video_link_key(int key);
    int video_link_list_rows() const;
    std::vector<std::string> build_video_link_panel(int W) const;
    struct VsState; // defined in app_state_vs.h (only the files that use it include that)
    std::unique_ptr<VsState> vs_; // allocated in the constructor
    using VideoDownload = app_types::VideoDownload;
    VideoDownload vd_;
    fs::path video_down_dir() const; // <download folder>/video_down
    std::string video_search_default_query() const;
    void video_search_close();
    void video_download_start(const OnlineResult& r);
    void video_search_poll();
    std::vector<std::string> video_search_preview(const OnlineResult& r, int cols, int rows) const;
    void video_search_open();
    void video_search_open(const std::string& query); // /yv:query
    void video_search_key(int key);
    std::vector<std::string> build_video_search_panel(int W) const;
    // FETCH VIDEOS (ALT+v, src/app_videofetch.cpp): a full-screen overlay like the cover fetch menu: the songs on the left, the videos found
    // for the hovered song (to choose from) and the preview of the hovered video on the right.
    struct VFJob {
        fs::path track;
        std::string label, base, video_id, title;
    };
    using VideoFetchRun = app_types::VideoFetchRun;
    VideoFetchRun vf_;
    // The second tab of FETCH VIDEOS: the VIDEO FILES (src/app_videomanage.cpp): every video file of the library (and every video a song is connected to),
    // which songs use it, delete one for good. Filters: all / coupled with a song / video only (no song uses it).
    using VMEntry = app_types::VMEntry;
    struct VmState; // defined in app_state_vm.h (only the files that use it include that)
    std::unique_ptr<VmState> vm_; // allocated in the constructor
    void video_manage_make_mp3(); // CTRL+3 (or m) in the VIDEO FILES tab: the sound of a video-only file as an mp3 song
    void video_manage_rebuild();
    void video_manage_key(int key);
    std::vector<std::string> build_vm_list_panel(int w, int h) const;
    std::vector<std::string> build_vm_detail_panel(int w, int h) const;
    // Deletes a video file for good: its connections (VideoLinks) go first, the library is read again. Returns false (and says why in `msg`) when the file stays.
    bool video_delete_file(const std::string& video, std::string& msg, bool undoable = true);
    struct VDelUndo {
        std::string orig, held;
        std::vector<std::string> tracks;
    }; // a deleted video: where it was, where it waits, the songs that showed it
    std::vector<VDelUndo> vdel_undo_;
    fs::path video_trash_dir() const;
    bool video_undelete(std::string& msg); // brings the last deleted video (and its connections) back
    void video_trash_purge(); // the held files go for good (at exit)
    void video_fetch_open(const fs::path& focus = fs::path()); // (focus: the song the cursor starts on, default the playing one)
    void video_fetch_close();
    void video_fetch_key(int key);
    void video_fetch_start(bool only_current = false); // only_current: just the song under the cursor (its chosen video)
    void video_fetch_refilter_keep(); // refilter, the cursor stays on its song
    void video_fetch_poll();
    void video_fetch_rebuild_list();
    void video_fetch_cancel_and_join();
    void video_fetch_clear_searches();
    void build_vf_screen(std::ostringstream& frame, int W, int target_height) const;
    std::vector<std::string> build_vf_songs_panel(int w, int h) const;
    std::vector<std::string> build_vf_choice_panel(int w, int h) const;
    mutable std::chrono::steady_clock::time_point
        video_away_since_{}; // since when the field is not on the video view     // size / place of the picture last built
    std::string video_source_for(const fs::path& track) const;
    // For a video file: the song it is paired with (a link, else the song of the same file name in the library); "" for anything else. A linked song
    // that is gone is still returned: the cover choices made for it keep serving the video.
    std::string paired_song_for_video(const std::string& video) const;
    void video_toggle();
    // The video of a track as it is shown: video_source_for() unless the track's Style Option hides it; its size and effect (the track's own, else the VIDEO overlay's).
    std::string video_shown_for(const fs::path& track) const;
    int video_size_for(const fs::path& track) const;
    bool video_lyrics_for(const fs::path& track) const; // Use Lyrics on Video (the lyric line in the video view): the track's own, else the VIDEO overlay
    bool video_round_for(const fs::path& track) const; // Rounded Corners of the picture: the track's own, else Settings
    int video_fx_for(const fs::path& track) const;
    bool video_individual_off() const; // the individual video settings of the playing track are switched off
    void video_ind_action(
        int what); // 0 Use on / off, 1 Set to general values, 2 Reset (remove), 3 Set current values, 4 Reset to individual settings, 5 Undo change
    // The VIDEO SETTINGS overlay and VIDEO OPTIONS (SHIFT+s) are two doors to the same settings. While the playing track has individual video
    // settings, a change of a row the track can have its own value for only changes a temporary layer (vtmp_, a copy of the track's record that
    // is dropped when the track is loaded again); "Set current values as individual settings" stores it. Otherwise the general settings change.
    mutable bool vtmp_on_ = false;
    mutable std::string vtmp_track_;
    mutable VideoTrackOpts vtmp_, vtmp_base_; // (vtmp_base_: the stored record the layer was copied from; when that changes, the layer is dropped)
    using VmSnap = mousiki::VmSnap; // (video_menu_rules.h)
    std::vector<VmSnap> vm_undo_;
    VmSnap vm_snap() const;
    void vm_restore(const VmSnap& s);
    bool video_ind_active() const; // the playing track has individual video settings in force
    bool video_changed() const; // the temporary layer differs from the track's stored settings
    bool video_values_default() const; // every value of the playing track is the default one
    bool video_button_on(int what) const; // a button of the management has something to do (what: as video_ind_action)
    void video_temp_begin() const;
    void video_menu_temp(int vm_row, int dir, bool reset); // a row of the VIDEO SETTINGS overlay, changed in the temporary layer
    static bool vm_snap_same(const VmSnap& a, const VmSnap& b);
    void vm_push_undo(const VmSnap& before);
    void video_menu_fx(int fx);
    void video_menu_step(int vm_row, int dir, bool reset); // a row changed by either menu: the temporary layer or the general settings; with Undo change
    std::string video_vm_text(int vm_row) const; // the value of a row (the effective one) with "(this track)" when the track's individual value is in force
    // Reset Individual Settings (MilkDrop and video): done at once (the picture shows it), then "Keep changes?": Y keeps, N / ESC gives the old values back.
    using MdSnap = mousiki::MdSnap; // (milkdrop_menu_rules.h: everything a change in the visuals menu can touch, for Undo change)
    static bool md_snap_same(const MdSnap& a, const MdSnap& b);
    // (kind 0: the stored record was changed -- omd / ovo come back; 1: only the temporary layer was reset -- tsnap (MilkDrop) / tvo (video) come back)
    struct IndConfirm {
        bool active = false, md = false;
        int kind = 0;
        std::string track;
        MilkdropTrackOpts omd;
        VideoTrackOpts ovo;
        MdSnap tsnap;
        VideoTrackOpts tvo;
        bool tvo_on = false;
    };
    IndConfirm ind_confirm_;
    bool ind_confirm_key(int key);
    VideoTrackOpts video_own(const std::string& track) const;
    VideoTrackOpts video_own_for(const fs::path& track)
        const; // the same for a path ("" = none of its own)   // the track's own video options (none while Override Individual Settings is on)
    VideoLook
    video_look_for(const fs::path& track) const; // the effect, contrast, colours and chromatic aberration of the track's video (its own choices, else Settings)
    int video_pic_width() const;
    int sixel_auto_pct_ =
        100; // Sixel only: the share of the picture width in use (100, 75, 56, 42), lowered while the terminal cannot take the pictures in time (see app.cpp)
    int video_res_for()
        const; // the resolution of the playing track's video: its own (Style Option / big video panel), else the Setting   // the widest picture that is decoded (Settings -> Video Resolution; never wider than the video itself unless standard)
    void video_ensure_source() const;
    // The lyric block of the big video overlay: `mode` 1 lyrics, 2 lyrics + translation, 3 translation only; `tr_idx` picks the translation.
    std::vector<std::string> video_lyric_rows(int width, double elapsed, int mode, int tr_idx, bool all_shown = false) const;
    int video_lyr_mode_for(const fs::path& track)
        const; // Include Lyrics / Use Lyrics on Video: 0 none, 1 lyrics, 2 lyrics + translation, 3 translation only (the track's own, else the VIDEO overlay)
    // The saved translations of the lyrics that play, aligned to `cur` (one entry per lyric line, empty where a line has none). They come from the
    // lyrics file that was edited last (of those that have a translation); the one for Translate To comes first. Cached per track.
    struct VTr {
        std::string label;
        std::vector<std::string> lines;
    };
    const std::vector<VTr>& video_translations(const std::vector<LyricLine>& cur) const;
    mutable int vfull_tr_idx_ = 0; // the big video overlay: which translation TAB has reached
    mutable int video_need_rows_ = 2; // the rows the lyric block of the small field needs at most on this track (see video_field_rows)
    mutable std::string video_need_key_;
    mutable std::string vtr_key_;
    mutable std::vector<VTr> vtr_all_;
    mutable std::chrono::steady_clock::time_point
        vtr_at_{}; // when the lookup was made (an empty result is looked up again after a few seconds: a translation may have been saved meanwhile)
    void clap_loading_fill(std::vector<std::string>& rows, int W, int H, int abs_col, int abs_row, GfxFrame& g, std::string& key_ref,
                           int id) const; // the small clapperboard while a video loads (picture or braille)
    bool video_draw(std::vector<std::string>& rows, int W, int H, int abs_col, int abs_row, bool second_slot, double t, int mode,
                    const std::vector<std::string>& ov, int ov_w, bool flush_bottom = false, bool trim_right = false, VideoPlayer* vp = nullptr,
                    const fs::path* look_track = nullptr) const;
    // The MilkDrop visuals (milkdrop.h) drawn like the video: see app_video.cpp.
    bool milkdrop_draw(std::vector<std::string>& rows, int W, int H, int abs_col, int abs_row, bool second_slot, int mode, const std::vector<std::string>& ov,
                       int ov_w, bool flush_bottom = false, bool trim_right = false) const;
    template <class Src>
    bool video_draw_src(Src& V, bool playing_one, bool is_video, std::string& pic_key, std::vector<std::string>& rows, int W, int H, int abs_col, int abs_row,
                        bool second_slot, double t, int mode, const std::vector<std::string>& ov, int ov_w, bool flush_bottom, bool trim_right,
                        const fs::path* look_track) const;
    mutable std::string milkdrop_pic_key_;
    // Style Option: the MilkDrop visuals of the track playing (milkdrop_track_apply(), at every new track). What it changed for the
    // track before is given back at the next one: md_track_view_ (it switched the field to MilkDrop; md_prev_* the view before),
    // md_track_off_ (it switched MilkDrop off), md_track_locked_ (it locked the track's preset).
    bool md_track_view_ = false, md_track_off_ = false, md_track_locked_ = false;
    bool md_user_locked_ = false; // the lock as it was before a track's preset locked it (given back after that track)
    int md_track_fx_ = -1; // the effect of the track that plays (Style Option -> More Options), -1 = MilkDropEffect=
    // The visuals menu while the playing track has individual settings: what is changed there is only a temporary layer (md_trk_, a copy of the
    // track's record that is read again when the track is loaded); "Set current values as individual settings" stores it.
    mutable bool md_preset_changed_ = false; // the preset was changed by hand in the menu (next / previous / random / Preset Overlay): part of "changed"
    mutable bool md_browse_pending_ = false; // the Preset Overlay was opened from the menu: a preset chosen there counts as a change
    mutable std::string md_browse_from_;
    mutable std::vector<MdSnap> md_undo_;
    MdSnap md_snap() const;
    void md_restore(const MdSnap& s);
    void md_undo_push();
    bool md_ind_active() const; // the playing track has individual MilkDrop settings in force (the menu then shows them and changes only a temporary layer)
    bool md_changed() const; // the temporary layer differs from the track's stored settings
    bool md_values_default(const MilkdropTrackOpts& r) const; // every value of the record is the default one (as in Settings), no preset of its own
    bool md_edit_rec(MilkdropTrackOpts& mo, int row, int dir, bool reset); // one row of a track record (stored or temporary); false = not a row of the record
    MilkdropTrackOpts md_trk_; // everything the track that plays has of its own (More Options): the values laid over Settings, -1 = as in Settings
    // The values in force: Settings, with the playing track's own over them (the visuals overlay of the big video, and Style Option ->
    // More Options, change the track's; Settings and the visuals overlay of the main screen change Settings).
    using MdEff = mousiki::MdEff; // (milkdrop_menu_rules.h)
    MdEff milkdrop_eff(const MilkdropTrackOpts& t) const;
    MdEff milkdrop_eff() const {
        return milkdrop_eff(mode_ == Mode::Settings ? MilkdropTrackOpts{} : md_trk_);
    } // (Settings shows its own values: the playing track's overrides do not hide a change there)
    std::string milkdrop_row_value(int row, const MilkdropTrackOpts* rec) const; // the visuals overlay's value text (rec: of that track, else Settings')
    // The effect of the MilkDrop visuals from a key (g / h in the main UI and in the preset overlay, e in the overlay): the playing track's own effect
    // (as for a video), or Settings' (`global`, or no local track playing). Stepping also switches the effect on.
    void milkdrop_effect_step(int dir, bool global);
    void milkdrop_effect_toggle(bool global);
    bool milkdrop_shown_in_field() const;
    void milkdrop_track_live(const MilkdropTrackOpts& mo); // a track's value changed while it plays: in force now (no preset is loaded again)
    // The visuals overlay for ONE track: from Style Option -> More Options, and from the big video overlay (the track that plays).
    std::string md_scope_track_; // "" = the visuals overlay changes Settings; else the track whose values it changes
    std::string md_scope_title_;
    Mode md_return_mode_ = Mode::Browse; // where ESC leaves the visuals overlay to
    bool mdb_default_ = false; // the preset overlay chooses Settings' Default Preset (opened from Settings)
    void milkdrop_menu_open(const std::string& track, const std::string& title, Mode back);
    bool md_row_shown(int row) const;
    void milkdrop_menu_track_adjust(int row, int dir, bool reset);
    void milkdrop_menu_temp(int row, int dir,
                            bool reset); // a change of the visuals menu while the playing track has individual settings: only a temporary layer
    void mdb_open_default();
    bool md_prev_lyrics_ = false, md_prev_video_ = false;
    int md_prev_viz_ = 0;
    // The field's MilkDrop view (the "." cycle): the whole field, the preset's name in a small box for a few seconds after it changed.
    bool milkdrop_field_rows(std::vector<std::string>& rows, int W, int H, int area_col, bool second_slot, bool trim_right) const;
    std::vector<std::string> milkdrop_name_box(int width, bool always = false) const; // the rows of that box (none when it is not shown)
    std::string visuals_key_text() const;
    VideoLook milkdrop_look() const;
    // The Chladni figures (chladni.h): the engine, its audio feed (the oscilloscope's ring), the picture and the drawing in a place of the screen.
    mutable ChladniEngine chladni_;
    mutable std::vector<float> chladni_mono_;
    mutable VideoFrame chladni_frame_;
    mutable bool chladni_pass_ = false; // video_draw_src is drawing the Chladni picture (not a video, not MilkDrop)
    mutable bool chladni_drawn_ = false; // the frame just built shows the figures (they move: the screen runs at Chladni's frame rate)
    mutable bool chladni_win_on_ = false; // the picture is in its own window
    mutable std::string chladni_pic_key_;
    mutable std::chrono::steady_clock::time_point chladni_last_{};
    VideoLook chladni_look() const;
    void apply_processing_options() const; // Settings -> VIDEO: Processing Threads and Video Hardware Decoding reach the video code
    void chladni_window_post() const; // the newest settings / colours / effect to the thread that draws the window's pictures
    bool chladni_picture(VideoFrame& out, int w, int h, double dt) const; // a finished picture with the effect (the extra window)
    double chladni_feed() const; // feeds the engine, returns the seconds since the last frame
    void chladni_colour(int hue, int& r, int& g, int& b) const;
    bool chladni_draw(std::vector<std::string>& rows, int W, int H, int abs_col, int abs_row, bool second_slot, int mode, bool flush_bottom,
                      bool trim_right) const;
    mutable int
        md_pic_w_ = 0,
        md_pic_h_ =
            0; // the size of the last MilkDrop picture sent (the visuals overlay's numbers)        // the look of the MilkDrop pictures (their own effect, MilkDropEffect=)
    mutable std::array<std::array<uint8_t, 3>, 256>
        pic_pal_buf_{}; // (a picture's own palette, taken from the worker)   // the visuals overlay's key for legends / status lines ("no key: ..." when it has none)
    void milkdrop_apply_settings() const; // Settings -> the engine (cheap when nothing changed)
    void milkdrop_track_apply();
    bool milkdrop_usable() const; // the view can be shown (switched on and projectM installed)
    // The visuals overlay (":", HKeyVisualsMenu): the MilkDrop preset and options.
    int md_menu_row_ = 0;
    static constexpr int kMdMenuPanelWidth = 64;
    std::vector<std::string> build_milkdrop_menu_panel(bool fill = false) const; // (fill: as tall as the screen, for the full screen version)
    std::string build_milkdrop_menu_screen(
        int W, const char* clear_prefix) const; // the visuals overlay over the whole screen: the options left, the visuals right ("" = too narrow)
    std::string md_target_track() const; // the track the individual settings rows act on ("" = none)
    bool md_individual_off() const; // the individual MilkDrop settings of the playing track are switched off
    void milkdrop_ind_action(int row); // Set current values / Reset to individual / Reset individual values / Set to general values / Undo / Use
    void handle_milkdrop_menu_key(int key);
    void milkdrop_menu_adjust(int row, int dir);
    // The preset overlay (the visuals overlay's "Preset Overlay" row): the preset folder like the folder overlay, the live visuals on the
    // right as the preview (the highlighted preset is played at once), a "Favourites" folder on top. ENTER chooses, [a] adds to the
    // favourites, [d] takes one out of them, ESC goes back (the preset from before comes back unless one was chosen).
    // (kind 6: a folder made by the user)
    struct MdbItem {
        int kind = 0;
        std::string name, path, where;
    }; // where: the folder of a search result   // kind: 0 up, 1 the favourites, 2 a folder, 3 a preset, 4 a favourite whose file is gone
    bool mdb_open_ = false;
    std::string mdb_track_; // "" = the visuals overlay's preset overlay; a track: Style Option -> More Options of that track
    std::string mdb_track_title_;
    void mdb_open_track(const std::string& track, const std::string& title);
    void milkdrop_auto_set(bool on); // Auto MilkDrop on / off (Auto Video off meanwhile, back after)
    void milkdrop_auto_apply(); // at a track's start: the field to the visuals (Auto MilkDrop)
    bool mdb_in_recs_ = false; // the Recommended folder is shown (a list that ships with Mousiki, resolved by name in the installed presets)
    bool mdb_in_favs_ = false; // the favourites folder is shown
    std::string mdb_in_user_; // the folder of the user that is shown ("" = none)
    bool mdb_pick_open_ = false; // SHIFT+a: the small overlay that chooses the folder a preset is added to
    int mdb_pick_sel_ = 0;
    std::vector<std::string> mdb_pick_names_; // "Favourites", then the folders of the user, then "+ New folder"
    std::string mdb_pick_preset_, mdb_pick_title_;
    bool mdb_new_ = false; // the name of a new folder is typed
    std::string mdb_new_name_;
    bool mdb_new_add_ = false; // ... and the preset (mdb_pick_preset_) goes into it
    std::string mdb_del_ask_; // the folder that [d] asked to delete: a warning asks first ([ENTER] / [y] deletes, [ESC] / [n] keeps it)
    struct MdbUndo {
        int kind = 0;
        std::string folder, preset;
        std::vector<std::string> paths;
        size_t index = 0;
        bool was_shuffle = false;
    }; // kind 1: a folder, 2: a preset out of a folder, 3: a preset out of the favourites
    std::vector<MdbUndo> mdb_undo_; // SHIFT+u brings back what [d] deleted last (the newest at the end)
    void mdb_undo_push(MdbUndo u);
    bool mdb_undo_pop();
    fs::path md_config_dir() const;
    std::vector<std::string> md_shuffle_paths() const; // the presets of the folder that is shuffled (MilkDropShuffleFolder)
    std::string md_shuffle_label() const; // its name ("Favourites" when none is chosen)
    std::vector<std::string> md_folder_choices() const; // Favourites, Recommended, the folders of the user
    std::vector<std::string> mdb_pick_panel() const;
    void mdb_pick_open(const std::string& preset, const std::string& title);
    bool mdb_pick_key(int key);
    std::string mdb_floating(int W) const; // the small overlays of the preset overlay (SHIFT+a, the name of a new folder)
    std::string mdb_root_, mdb_dir_; // the preset folder, the folder shown (UTF-8)
    std::vector<MdbItem> mdb_items_;
    int mdb_sel_ = 0;
    mutable int mdb_top_ = 0;
    std::string mdb_prev_path_; // the preset shown when the overlay opened (back to it on ESC)
    bool mdb_prev_locked_ = false;
    bool mdb_moved_ = false; // another preset was played from the overlay
    mutable std::vector<std::string> md_favs_; // the favourite presets (milkdrop_favourites.txt, full paths)
    mutable bool md_favs_loaded_ = false;
    void md_favs_load() const;
    void md_favs_save() const;
    void mdb_open();
    void mdb_close(bool chosen);
    void mdb_build_index(); // every preset of the preset folder(s), once (the search, Recommended)
    std::vector<std::string> md_recommended_paths(); // the Recommended list, resolved to preset files that exist
    std::string md_rec_key_; // what the cached Recommended list was made from (the preset folders, the lists' time stamps)
    std::vector<std::string> md_rec_cache_;
    mutable std::string md_shuf_key_; // the same for the folder that is shuffled (the file's time stamp)
    mutable std::vector<std::string> md_shuf_cache_;
    bool mdb_inside(const std::string& file) const; // the file lies under the preset folder or one of the extra preset folders
    bool mdb_is_extra_root(const fs::path& d) const;
    void mdb_list(const std::string& dir, bool favs, const std::string& select_path);
    void mdb_preview();
    void handle_mdb_key(int key);
    std::string build_mdb_screen(int W, const char* clear_prefix) const;
    // Its search ("/"): every preset under the preset folder, matched like the library search (exact part first, then fuzzy, per word).
    struct MdbIdx {
        std::string name, path, where, name_n, where_n, all_n;
    };
    std::vector<MdbIdx> mdb_index_; // (built at the first search of the overlay's folder)
    std::string mdb_index_root_;
    bool mdb_typing_ = false; // the query takes the keys
    bool mdb_searching_ = false; // the list shows the results
    std::string mdb_query_;
    std::string mdb_before_dir_; // the folder to go back to when the search is cleared
    bool mdb_before_favs_ = false;
    void mdb_search_run();
    void mdb_search_clear();
    // The effect list's picture preview decodes the video itself, at the size and resolution the preview is shown in (the video behind it is decoded for
    // another size -- or, under the frozen Style Option overlay, not at all). It runs while the list is open (stopped 0.8 s after it was last drawn).
    mutable VideoPlayer fxpick_video_;
    mutable std::string fxpick_video_src_;
    mutable std::chrono::steady_clock::time_point fxpick_video_t0_{}, fxpick_video_seen_{};
    std::string build_video_full(int W, const char* clear_prefix) const;
    std::string build_video_opts_screen(int W,
                                        const char* clear_prefix) const; // VIDEO OPTIONS over the whole screen with the video beside it ("" = too narrow)
    std::vector<std::string> video_opts_rows(int inner) const;
    bool video_menu_has_video() const; // the playing track has a video (its own file, or one coupled / fetched)
    bool video_menu_restricted() const; // the Video mode is on and the playing track has no video: only the Videos for songs rows apply
    bool video_row_visible(int id, bool big) const;
    std::vector<int> video_menu_rows(bool big) const; // the row ids of VIDEO SETTINGS (big = false) / VIDEO OPTIONS (true) that are listed now
    void video_delete_ask(bool refetch);
    bool video_vdel_key(int key);
    bool video_full_key(int key);
    // "," / "." in a big view: the big view of the previous / next visual of the Viz Order (app_bigview.cpp)
    int big_view_current() const;
    bool big_view_usable(int v) const;
    void big_view_step(int dir);
    // The layout of the full screen video (SHIFT+UP / DOWN): video, video + oscilloscope, video + oscilloscope + spectrogram. The
    // oscilloscope / spectrogram options opened from there show (and change) the layout's own style / mode / view (Settings::vl_*);
    // layout_osci_view() / layout_spectro_view() are the shared settings with these laid over them (what the layout draws).
    bool video_layout_menu() const { return video_full_ && settings_.video_layout > 0; }
    // The big video overlay's layout as it is drawn (app_video.cpp): with the video or the MilkDrop visuals as its source (VideoFullSource=),
    // kind 0 = the main picture with a column on the right (oscilloscope and / or spectrogram), 1 = the quartet, 2 = video | MilkDrop.
    using VFullLayout = VideoFullLayout; // (video_track_rules.h)
    VFullLayout vfull_layout() const;
    bool vfull_wants_md() const; // the big overlay shows MilkDrop: the m choice / what it opened with, or "Milkdrop When No Video" for this track
    std::string vfull_user_path_; // the track the m key chose the overlay's source for (the rule above leaves that track alone)
    static bool vl_has_osci(int layout) { return video_layout_has_osci(layout); }
    static bool vl_has_spectro(int layout) { return video_layout_has_spectro(layout); }
    VizPrefs layout_osci_view() const;
    SpectroSettings layout_spectro_view() const;
    std::vector<int> osci_menu_rows() const;
    mutable SpectroSettings layout_spectro_; // the spectrogram this frame draws in the layout (while layout_spectro_on_)
    mutable bool layout_spectro_on_ = false;
    // The options panel inside the full screen video (SHIFT+s): the track's own effect, contrast, colours and chromatic aberration, the same
    // choices (and storage) as the video rows of the Style Option overlay.
    bool video_opts_open_ = false;
    // The VIDEO EFFECT picker (app_fxpick.cpp): ENTER on a Video Effect row opens it as one centred panel over the menu (2 columns + a large preview, arrow keys, ENTER, ESC).
    struct FxPick {
        bool open = false;
        int target = 0;
        int cursor = 0;
        int current = 0;
    }; // target: 0 Settings, 1 VIDEO overlay, 2 VIDEO OPTIONS panel
    FxPick fxpick_;
    std::vector<int> fxpick_entries() const;
    void fxpick_open(int target);
    void fxpick_apply(int fx);
    bool fxpick_key(int key, bool arrow);
    // The list as one panel, centred in the window: its lines (and its width). abs_col / abs_row (0-based, the panel's left / top border; -1 = not known, or
    // no picture wanted): with them, and a picture protocol, the preview column is a real picture (fxpick_picture()). layout_only: just the size.
    std::vector<std::string> build_fxpick_panel(int W, int& panel_w, int abs_col = -1, int abs_row = -1, bool layout_only = false) const;
    // The preview as a real picture in the second picture slot (the first one where the screen has no picture of its own): in VIDEO OPTIONS of the big
    // video, the VIDEO SETTINGS overlay and the Style Option overlay over the main screen, with a picture protocol.
    // Fills `out` (cols x rows cells: the picture's cells are placeholders) and returns true when the picture is on.
    bool fxpick_picture(int fx, int cols, int rows, int abs_col, int abs_row, std::vector<std::string>& out) const;
    bool fxpick_picture_possible() const;
    mutable int fxpick_pic_ =
        0; // 0 = no picture of the picker this frame, 1 = it is in gfx_, 2 = in gfx2_ (see app_render.cpp: such a picture lies inside its panel), 3 = in gfx3_ (both were taken)
    mutable std::string fxpick_pic_key_; // what the picture in the slot shows (made again 25 times a second at most)
    std::vector<std::string>
    fxpick_preview(int fx, int cols, int rows) const; // the preview column: the video (or a test picture) with the effect on it, as half blocks in true colour
    VideoLook fxpick_look(int fx) const; // the look the picker shows for `fx`: the target's own grade, the effect of the entry
    // The video of the preview at w x h (`t`: its time; `have`: a video, else nullptr / the caller's test picture): the playing track's video comes from the
    // decoder of the screen (video_: one decoder -- the picture behind the list stands still meanwhile, see fxpick_freeze_), another track's from
    // fxpick_video_, and where there is none the sample video of the Settings preview (the cat, scripts/preview_video.mp4).
    const VideoFrame* fxpick_source(int w, int h, double& t, double* aspect = nullptr) const; // w / h 0: no frame, only `aspect` (width / height)
    // While the list is open the video behind it stands still on the frame it had (no second picture is decoded for it), and it shows the
    // highlighted effect too, where that effect would apply to it: fxpick_freeze_ (taken when the list opens), fxpick_bg_look().
    mutable VideoFrame fxpick_freeze_;
    mutable bool fxpick_src_main_ = false; // (fxpick_source(): the frames came from video_, else from fxpick_video_)
    mutable VideoFrame fxpick_freeze_scaled_;
    VideoLook fxpick_bg_look(const fs::path& track, const VideoLook& own) const;
    mutable std::vector<std::string> fxpick_prev_; // (the preview rows of the last tick: made again 25 times a second at most)
    mutable std::string fxpick_prev_key_;
    void draw_fxpick(std::ostringstream& frame,
                     int W) const; // over what the frame has drawn so far (with a picture protocol it replaces the panel under it: see app_render.cpp)
    int video_opts_sel_ = 0;
    bool video_opts_pair_ = false; // the playing track is a song paired with a video: the row "Use mp4 audio for this song" is listed
    bool song_paired_with_video(const fs::path& track) const; // not a video itself, the Video mode is on and a video belongs to it
    static constexpr int kVideoOptsPanelWidth = 66;
    std::vector<std::string> build_video_opts_panel() const;
    void video_opts_change(int row, int dir, bool reset);
    void video_full_toggle();
    void milkdrop_overlay_open(); // the big video overlay, on the MilkDrop visuals ("<" -> MilkDrop -> Overlay: v, then m there)
    void video_set_size(int size);
    void video_set_fx(int fx);
    void video_effect_toggle_general();
    void video_track_fx_step(int dir); // the next / previous effect of this track (Style Option's "Video Effect")
    bool video_only_ = false; // [f] in the big video overlay: the picture alone over the whole window (no border, legend or info); not kept
    bool video_full_ = false; // HKeyVideoFull: the video over the whole screen
    bool video_field_rows(std::vector<std::string>& rows, int W, int H, int area_col, bool second_slot, double t, const std::vector<std::string>& line_rows,
                          bool trim_right = false) const;
    // The downloads that live in the library: file name stem (CacheManager::stem_for of the file's own stem) -> path of an audio file of the library.
    // Made after every scan; read by the loading threads (YoutubeSource's local finder) and the lists of online results.
    void rebuild_local_copy_index();
    void record_file_prints(); // size and length of the files that have data of their own (FilePrints): what finds them again after a move or a rename
    fs::path local_copy_of(const std::string& stem) const;
    fs::path local_copy_by_id(const std::string& id) const; // the library file whose tags carry this MOUSIKI_ID (empty: none, or its tags are not read yet)
    // What a result of an online search / bulk add is already: 0 not downloaded as far as is known, 1 a file of it is at hand (in the download folder
    // or the library: playing it downloads nothing), 2 in the download history but no file found (playing it fetches it again).
    int download_state(const OnlineResult& r) const;
    int download_state_now(const OnlineResult& r) const;
    mutable std::unordered_map<std::string, std::pair<int, long long>>
        dl_state_memo_; // (main thread) id -> state and when it was looked up: files are not looked at every frame
    mutable std::mutex local_copy_mu_;
    std::shared_ptr<const std::unordered_map<std::string, std::string>> local_copy_idx_;
    long long added_time_of(const fs::path& p) const; // file_added_time(), looked up once per file (cleared on rescan)
    mutable std::mutex added_time_mutex_;
    mutable std::unordered_map<std::string, long long> added_time_cache_; // mode 3: when each file arrived (looked up once per rescan / choice of the mode)
    static constexpr int kListVisibleRows =
        8; // initial list height before the first frame; from then on the list/queue panes take ALL the rows the terminal leaves (render_frame()), so a maximised window is filled instead of ending in blank lines

    // --- terminal-height awareness --------------------------------------
    // The frame is sized to the terminal, so it never scrolls. term_rows_ is the current terminal
    // row count, read on every frame in render_frame(). list_visible_rows_ is how many list and queue
    // rows fit in the room that is left after the fixed parts (metadata, progress bar, search bar,
    // status line). It can grow with a maximised window and has no upper cap. Anything that scrolls
    // or sizes a list uses it, so what is drawn and what the scroll math assumes stay the same.
    // render_frame() also clamps the line count (clamp_output_rows()), so even a very short terminal
    // cannot scroll the screen.
    int term_rows_ = 24;
    int list_visible_rows_ = kListVisibleRows;

    // --- list overlay (HKeyListOverlay, SHIFT+l) -------------------------
    // A large floating copy of the list pane (LOCAL AUDIO FILES when the
    // local library is showing), drawn over the main UI like the Retry
    // Lyrics form. It is NOT a Mode: it stays a plain flag on top of
    // Browse/Search so every list command (play, sort, folder filter,
    // search, queue add, ...) keeps working through the normal key
    // dispatch, and it shares selected_/scroll_ with the small pane so
    // both always show the same cursor. Only the number of rows differs,
    // which is what list_nav_rows() abstracts -- every scroll-follows-the-
    // cursor calculation asks it instead of using list_visible_rows_ directly.
    bool list_overlay_open_ = false;
    int overlay_list_rows_ = kListVisibleRows; // list rows the overlay fits; recomputed every frame
    static constexpr int kListOverlayChromeRows = 5; // search bar (3) + list box top/bottom border (2)
    // The key legend sits BELOW the frame as separate gray lines (like the
    // playlist / meta editor footers) and takes rows away from the list so
    // the overlay never grows past the terminal (term_rows_ - 2 rows, from
    // row 2): geometry and painter both ask this. Entries are never split
    // across two lines.
    std::vector<LegendRow> list_overlay_legend(int panel_w) const;
    bool list_overlay_active() const; // open AND in a mode that shows the main UI underneath it
    int list_nav_rows() const { return list_overlay_active() ? overlay_list_rows_ : list_visible_rows_; }
    void list_overlay_geometry(int W, int& panel_w, int& list_rows) const;
    void list_overlay_fit_scroll(int rows); // keep selected_ inside a `rows`-row window and the window inside the list
    void list_overlay_open();
    void list_overlay_close();
    void list_overlay_page(int dir); // dir=-1 page up, +1 page down
    void list_overlay_edge(int dir); // CTRL+Up / Down: the first / last entry
    std::vector<std::string> build_list_overlay_panel(int panel_w, int list_rows) const;
    std::string clamp_output_rows(const std::string& frame, int term_rows) const;

    // --- folder overlay (HKeyFolderOverlay, SHIFT+f) ---------------------
    // A big floating folder browser: a search bar and the LOCAL AUDIO FILES FOLDER pane, a tree of the library's
    // folders. ENTER opens / closes a folder (its subfolders and files appear slightly indented below it); `f` on a
    // folder or on a file does what `f` does in the list (show that folder's files in the LOCAL AUDIO FILES pane,
    // folder order) and closes the overlay. Like the list overlay it is a plain flag on top of Browse; it owns the
    // keys it needs and lets the playback keys fall through.
    using FoRow = app_types::FoRow;
    bool folder_overlay_open_ = false;
    struct FoState; // defined in app_state_fo.h (only the files that use it include that)
    std::unique_ptr<FoState> fo_; // allocated in the constructor

    // --- file conversion overlay (HKeyConvertOverlay, SHIFT+c) -----------
    // A big floating window to turn high resolution files into MP3 / AAC / Opus: a search bar, a pre-filter (type,
    // minimum bitrate, hi-res only), a list of the library's files with checkboxes, and the target preset. The marked
    // files (or just the hovered one) are converted by a background ffmpeg job into the CONVERSION EXPORT PATH; the
    // originals are never touched. Like the other big overlays it is a plain flag on top of Browse.
    using CvFile = app_types::CvFile;
    bool convert_overlay_open_ = false;
    struct CvState; // defined in app_state_cv.h (only the files that use it include that)
    std::unique_ptr<CvState> cv_; // allocated in the constructor
    Converter converter_;
    bool convert_overlay_active() const;
    void convert_overlay_open();
    void convert_overlay_close();
    void convert_overlay_load_files();
    void convert_overlay_rebuild_view();
    void convert_overlay_start();
    void convert_overlay_rebuild_picks(); // the folder / playlist list of the "/f:" / "/p:" modes
    void convert_overlay_pick(); // ENTER on a folder / playlist row: narrow the file list to it
    void convert_overlay_poll(); // once per frame: re-filter when probes arrived, report progress
    bool convert_overlay_key(int key); // true = consumed
    void convert_overlay_geometry(int W, int& panel_w, int& rows) const;
    std::vector<LegendRow> convert_overlay_legend(int panel_w) const;
    std::vector<std::string> build_convert_overlay_panel(int panel_w, int rows) const;
    std::string conversion_export_dir() const;
    bool folder_overlay_active() const;
    void folder_overlay_open();
    void folder_overlay_close();
    void folder_overlay_build_tree();
    bool folder_overlay_key(int key); // true = consumed
    void folder_overlay_ensure_meta(); // SHIFT+n: the tags of the files in view
    void folder_overlay_filter(); // `f`: show the hovered folder / the folder of the hovered file in the list
    // Big folder overlay: `e` / `a` queue the hovered folder (with its subfolders) at the END / as NEXT, SHIFT+e / SHIFT+a the album (the files of that folder with the
    // same album tag); SHIFT+u takes the last add back, step by step. A track that is queued already stays out.
    void folder_overlay_queue_add(bool album, bool at_end);
    void folder_overlay_queue_undo();
    void queue_add_tracks(const std::vector<const LocalTrack*>& found, const std::string& what, bool at_end);
    void list_overlay_queue_album(bool at_end);
    struct QueueAddUndo {
        std::vector<std::string> paths; // what that add put into the queue (UTF-8)
        bool at_end = true;
    };
    std::vector<QueueAddUndo> fo_queue_undo_;
    void folder_overlay_geometry(int W, int& panel_w, int& rows) const;
    std::vector<LegendRow> folder_overlay_legend(int panel_w) const;
    std::vector<LegendRow> folder_overlay_book_legend(int panel_w) const; // the tree-table legend of the audio book library overlay
    std::vector<std::string> build_folder_overlay_panel(int panel_w, int rows) const;

    // qst_: the `queue_*` data of this feature, grouped (they were 15 loose members of App)
    struct QueueState {
        // --- queue overlay (HKeyQueueOverlay, SHIFT+k) -----------------------
        // The same idea as the list overlay above, for the QUEUE pane: a large
        // floating copy drawn over the main UI. Also a plain flag (not a Mode),
        // so every queue command (move, remove, bulk add, clear, playback keys)
        // keeps working through the normal key dispatch; it shares
        // selected/scroll with the small pane and only the row
        // count differs (queue_nav_rows()). The queue gets focus while it is
        // open and gets its previous focus back on close. The two overlays are
        // mutually exclusive: opening one closes the other.
        bool overlay_open = false;
        // The search bar of the big queue overlay (at the bottom, under the queue box): the rows that match are marked and the
        // cursor jumps to them. The queue keeps its order (it is an order), so nothing is hidden.
        std::string find;
        bool find_edit = false; // the caret is in the bar
        mutable std::unordered_map<std::string, std::string> all_tags; // path -> all tag values (guarded by row_meta_mutex_)
        std::unordered_set<std::string> all_tags_asked; // paths already handed to the thread (UI thread only)
        std::atomic<bool> all_tags_busy{false};
        bool overlay_prev_focus = false; // focus before the overlay opened
        int selected = 0; // cursor/"hovering" row, only meaningful once focus has been used
        int scroll = 0;
        bool focus = false; // Tab toggles which panel Up/Down navigates
        // "!" (HKeyQueueLock): a LOCKED queue (the default) keeps its tracks when
        // they are played: the played track moves to the END of the queue (also
        // for "n"), so the queue loops instead of draining. UNLOCKED, a played
        // track leaves the queue. The head is always what plays next (or a random
        // item in Shuffle). "d" and Shift+X still remove tracks: locking only
        // stops tracks from disappearing by themselves.
        bool locked = true;
        // Number of tracks "a" (add as NEXT) has put in front of everything else
        // since the queue head last moved, so pressing "a" on A, B, C plays them
        // as A, B, C rather than C, B, A. Reset whenever the head moves / the
        // queue is reshuffled by hand.
        int next_run = 0;
        // What Shift+X cleared, so Ctrl+Shift+Z can bring it back (one level).
        std::vector<QueueItem> undo;
        std::vector<QueueItem> shuffle_undo; // the order before the last shuffle (one level)
        int shuffle_undo_sel = 0;
        void queue_after_move(int from, int to); // a manual move just ends the current "a" run
    };
    QueueState qst_;
    // The info row (info_row.h): when the queue lock was last toggled, and what the row is about (the clock of its texts starts again
    // when that changes: the search box, the queue lock, a track that started, another track highlighted).
    std::chrono::steady_clock::time_point lock_toggled_at_{};
    mutable bool info_init_ = false, info_search_ = false, info_qfocus_ = false;
    mutable long long info_toggles_ = 0;
    mutable std::string info_pk_, info_hk_;
    mutable InfoKind info_kind_ = InfoKind::Hover;
    mutable std::chrono::steady_clock::time_point info_since_ = std::chrono::steady_clock::now();
    mutable std::string info_plays_id_;
    mutable size_t info_plays_n_ = static_cast<size_t>(-1);
    mutable int info_plays_ = -1;
    // InfoBar=status: the last status message the row has seen (its text, and the number log_event() gives each one)
    mutable std::string info_status_seen_, info_status_text_;
    mutable unsigned info_serial_seen_ = 0;
    unsigned status_serial_ = 0;
    bool frame_fills_last_row_ = false; // InfoBar=off: this frame draws on the last terminal row
    int info_play_count() const; // plays of the track that plays now (-1: not countable)
    static constexpr int kQueueSearchRows = 3; // the bar's box
    bool queue_find_match(const std::string& query, size_t idx) const;
    // Every tag of the queue's local files (also the ones no screen shows), read by ffprobe in the background once the search
    // starts; queue_find_match() looks in it as soon as a file's tags are in.
    void queue_all_tags_resolve();
    void queue_find_jump(int dir); // dir 0: the first match from the cursor on, 1 next, -1 previous (wraps)
    int queue_find_count() const;
    void queue_find_key(int key);
    int overlay_queue_rows_ = kListVisibleRows; // queue rows the overlay fits; recomputed every frame
    static constexpr int kQueueOverlayChromeRows = 2; // queue box top/bottom border
    // The menus index (HKeyMenus, "<"): a floating panel listing every menu / overlay by category with its key; ENTER opens one.
    int menu_index_sel_ = 0; // the highlighted node of the organigram (organigram_trees.h)
    std::string build_menu_index_full(int window_w) const; // the organigram over the whole screen
    std::vector<std::string> build_menu_index_classic_panel(int window_w, int& panel_w) const; // the classic two-column view: a panel of its own size
    org::Theme menu_index_theme() const;
    void menu_index_key(int key);
    // The legend of a big overlay hangs below its frame. With more than one row the block is centred on the main screen's bottom
    // border line (3 rows: the second row lies on it), so it reaches this many rows further down than a one-row legend would.
    static constexpr int overlay_legend_shift(int rows) { return rows > 1 ? (rows - 1) - rows / 2 : 0; }
    std::vector<LegendRow> queue_overlay_legend(int panel_w) const; // see list_overlay_legend()
    bool queue_overlay_active() const; // open AND in a mode that shows the main UI underneath it
    int queue_nav_rows() const { return queue_overlay_active() ? overlay_queue_rows_ : list_visible_rows_; }
    void queue_overlay_geometry(int W, int& panel_w, int& queue_rows) const;
    void queue_overlay_open();
    void queue_overlay_close();
    void queue_overlay_page(int dir); // dir=-1 page up, +1 page down
    void queue_overlay_edge(int dir); // CTRL+Up / Down: the first / last entry
    std::vector<std::string> build_queue_overlay_panel(int panel_w, int queue_rows) const;

    mutable std::mutex row_meta_mutex_;
    // Videos of the library that are paired with a track show that track's artist / title / album / year in the lists while the
    // video has none of its own (guarded by row_meta_mutex_): what was copied into row_meta_cache_, so it can be taken out again.
    std::unordered_map<std::string, RowMeta> borrowed_tags_;
    uint64_t bv_ver_ = 0, bv_rev_ = 0;
    size_t bv_n_ = 0;
    bool bv_mode_ = false;

public:
    void borrow_video_tags();

private:
    std::unordered_map<std::string, RowMeta> row_meta_cache_;
    std::unordered_set<std::string> queue_meta_tried_; // queued files whose length the native parser could not read (tried once, see ensure_queue_row_meta)
    std::atomic<bool> row_meta_resolver_started_{false};
    void launch_row_meta_resolver();
    // Reads the tags of the playlist editor's tracks that are not cached yet
    // (files outside the library sweep, e.g. a download folder) in the background.
    void resolve_playlist_tracks_async();
    // Bumped by launch_row_meta_resolver()'s background thread every time it
    // resolves a new file's real tags (artist/title/album), so a search view
    // computed BEFORE that file's tags arrived can be told "something
    // changed, re-filter" instead of sitting stale until the user retypes
    // their query. See poll_pending_row_meta_tags() -- same
    // background-thread-finished-do-something-on-the-main-thread pattern as
    // poll_pending_waveform()/poll_pending_search() just below it.
    std::atomic<uint64_t> row_meta_tags_version_{0};
    uint64_t row_meta_tags_seen_ = 0; // main-thread only, no atomic needed
    std::chrono::steady_clock::time_point row_meta_refilter_at_{}; // throttle of poll_pending_row_meta_tags()
    // Seeking with the arrow keys lights the << / >> labels of the buttons in BORDER_COLOR BOTTOM (build_progress_panel) for a moment.
    std::chrono::steady_clock::time_point seek_flash_until_{};
    std::chrono::steady_clock::time_point queue_added_at_{}; // when a track was last added to the queue (the big list overlay says "track added" for a moment)
    int seek_flash_dir_ = 0; // -1: the << button, 1: the >> button
    void seek_flash(int dir); // called by the seek keys
    void poll_pending_row_meta_tags();

    // --- queue ---
    std::vector<QueueItem> queue_;

    void queue_toggle_lock();
    void queue_add_selected_end(); // "e": hovering track to the END of the queue
    bool queue_playing_is_last() const; // locked queue: the track that plays now sits at its end and stays there
    void queue_undo_shuffle(); // SHIFT+u in the big queue overlay: the order from before the shuffle
    void queue_shuffle_order(); // SHIFT+s in the big queue overlay: the queue gets a random order
    void queue_move_to_edge(int dir); // Shift+4 / Shift+5: dir=-1 top, +1 bottom
    void queue_reset_lap(); // clears every item's "played in this pass" flag (queue-then-stop)
    void queue_undo_clear(); // Ctrl+Shift+Z
    // Ctrl+Shift+U asks first: a NEW playlist (editor, name field) or an EXISTING one (search + list of the saved
    // playlists); the queue's tracks are added to it and the editor opens, where the change still has to be saved.
    std::vector<PlaylistTrack> queue_local_tracks(int& skipped) const;
    void queue_to_playlist_apply(const std::string& existing); // existing empty = a new playlist
    void qtp_refresh();
    struct QtpState; // defined in app_state_qtp.h (only the files that use it include that)
    std::unique_ptr<QtpState> qtp_; // allocated in the constructor
    static constexpr int kQtpPanelWidth = 56;
    static constexpr int kQtpListRows = 8;
    std::vector<std::string> build_queue_to_playlist_panel() const;
    void queue_to_playlist(); // Ctrl+Shift+U: queue -> playlist editor (name field)
    // SHIFT+a: the highlighted track of the library pane -> a playlist, with the same overlay (qtp_->track = true). A
    // new playlist asks for its name (stage 2); the playlist is saved at once, the playlist editor does not open. An
    // online track (YouTube / SoundCloud / Bandcamp) is downloaded into the download folder first, in the background,
    // and then added as the local file it has become.
    void track_to_playlist();
    void track_to_playlist_apply(const std::string& playlist); // the chosen / typed playlist name
    void atp_add_file(const std::string& playlist, const std::string& title, const std::string& artist, const fs::path& file);
    void poll_pending_atp();
    struct AtpTrack {
        std::string title, artist, video_id;
        fs::path path;
        bool is_local = true;
    };
    AtpTrack atp_track_; // the track chosen with SHIFT+a
    struct AtpJob {
        bool ok = false;
        std::string error, playlist, title, artist;
        fs::path file;
    };
    std::mutex atp_mutex_;
    AtpJob atp_done_;
    std::atomic<bool> atp_busy_{false}; // a download for a playlist is running
    std::atomic<bool> atp_ready_{false}; // ... and has finished (atp_done_ holds the result)
    std::string hotkey_text(const char* action, const char* fallback) const; // bound key, as shown in a legend

    // --- playlists (local-files-only; see playlist_manager.h) -----------
    // Main UI: results of a "/p:" search (list_source_==Playlist), i.e.
    // browsing saved playlists the same way "/y:" browses online results.
    // Selecting one and hitting Enter queues every (non-missing) track it
    // contains -- see playlist_add_selected_to_queue().
    std::unique_ptr<PlaylistState> playlist_; // the playlist editor's state (src/playlist_state.h) -- allocated in the constructor
    std::string last_playlist_query_;
    std::vector<PlaylistSummary> filter_playlists(const std::string& query) const;

    // Main UI: results of a "/f:" search (list_source_==Folder). Enter on a
    // row opens that folder in the LOCAL AUDIO FILES pane -- it sets
    // folder_filter_ (exactly what 'f' does) and switches back to the local
    // list, so every file of the folder is listed.
    std::vector<FolderSummary> folder_view_;
    std::string last_folder_query_;
    std::vector<FolderSummary> filter_folders(const std::string& query) const;
    void open_selected_folder();
    // First configured PlaylistsPath (settings_.playlists_paths[0]) if the
    // user set one (config.txt's PlaylistsPath=), else
    // local_music_paths[0]/playlists -- this is the folder NEW playlists
    // are written to and deleted from.
    fs::path playlists_dir() const;
    // Playlists saved in the cache folder while the real playlists folder was not there (see playlists_dir()) are COPIED to it
    // (only the ones missing there) as soon as it is set or found again (a drive that is plugged in again). Checked every 10 s on a helper thread
    // and once when the real folder changes; shows a status line when something was copied.
    void sync_fallback_playlists();
    struct PlaylistSyncResult {
        std::string key;
        int copied = 0;
    };
    std::shared_future<PlaylistSyncResult> playlist_sync_; // the check that runs on a helper thread
    std::string playlists_synced_to_;
    std::chrono::steady_clock::time_point playlists_sync_at_{};
    // Every configured PlaylistsPath (all of them are searched when
    // listing/loading playlists); just {playlists_dir()} when none is set,
    // so every caller has at least one folder to look in.
    std::vector<fs::path> playlist_dirs() const;
    // Playlists found across playlist_dirs(), merged and de-duplicated by
    // name (the first folder containing a name wins) -- what both the
    // main "/p:" list and the playlist editor's manage tab show.
    std::vector<PlaylistSummary> playlist_summaries() const;
    // Loads a playlist by name from whichever playlist_dirs() folder has
    // it; std::nullopt if none does.
    std::optional<Playlist> load_playlist(const std::string& name) const;
    void relocate_missing_tracks(Playlist& pl) const;
    void refresh_playlists_after_rescan();
    // Queue self-heal: a queued file that is not there any more (moved or renamed outside Mousiki) is found again by its file name -- in the library as it
    // is, else after one rescan -- without the person having to press SHIFT+r. `force`: all items now (the queue overlay opened), else a slice every 20 s.
    void queue_self_heal(bool force);
    std::chrono::steady_clock::time_point heal_next_{};
    size_t heal_cursor_ = 0;
    size_t heal_tried_ = 0; // the set of missing files a rescan was already made for (a deleted file does not rescan again and again)
    void playlist_add_selected_to_queue();

    // --- playlist editor overlay (Mode::Playlist, HKeyPlaylist) ----------
    // Two tabs: 0 = create/edit (name field + a local-library picker to
    // fuzzy-search/add from + the in-progress track list), 1 = browse
    // saved playlists (Enter loads one into tab 0 for re-editing).
    // HOME saves (deliberately not a plain letter -- "s" collided with
    // typing an "s" into the name/search fields). ESC exits; if tab 0 has
    // unsaved changes it asks first (playlist_->confirm_exit) rather than
    // silently discarding them.
    std::vector<LocalTrack> filter_local_or_folders(const std::string& query, int pane_media = -1) const; // search, or "/f:" folder search
    // What a list shows of the video files (the library always holds them, the Video mode only decides what is shown):
    // 0 audio = the audio files and the videos that have no audio file of their name beside them (their sound is the track),
    // 1 video + audio = everything, 2 video = the video files only. A "v:" / "x:" in front of a query sets it for that search.
    // `pane` is the SHIFT+v choice of a pane (-1 = not chosen: the Video mode decides, a search lists "audio").
    int media_view_for(std::string& query, int pane, bool search_default_audio = true) const;
    void apply_media_view(std::vector<LocalTrack>& v, int view) const;
    void apply_media_view(std::vector<uint32_t>& ids, int view) const;
    bool video_is_paired(const fs::path& video) const; // an audio file of the same name beside it, or a link made by hand
    static const char* media_view_name(int view) { return view == 2 ? "video" : view == 1 ? "video + audio" : "audio"; }
    mutable std::unordered_set<std::string> paired_videos_;
    mutable std::unordered_map<std::string, std::string> paired_song_; // paired video (path) -> its song (path); made with paired_videos_
    // The queue holds a song and its video as ONE thing: a video that is paired with a song is queued as that song (the video plays with it).
    // Returns false when the song of that pair is already in the queue (nothing is added; `note` says so).
    bool queue_pair_filter(QueueItem& item, std::string* note = nullptr) const;
    void queue_merge_pairs(); // a video paired with a song after it was queued becomes the song / goes (runs when the pairing changes)
    size_t qmp_n_ = static_cast<size_t>(-1);
    unsigned qmp_rev_ = 0;
    fs::path song_of_video(const fs::path& video) const; // "" when the video is not paired (or is no video)
    mutable size_t paired_n_ = 0;
    mutable unsigned paired_rev_ = 0;
    mutable bool paired_ok_ = false;
    int pl_media_ = -1; // SHIFT+v in the playlist editor's library pane (-1 = the Video mode decides)
    std::unique_ptr<MetaState> meta_; // the meta data editor's state (src/meta_state.h) -- allocated in the constructor
    static const char* playlist_sort_name(int mode); // (modes 0..5; 6 = a library filter, see playlist_sort_label())
    // Tab 1 got a search box of its own (the same caret/selection/clipboard
    // treatment as every other text field -- see edit_text_key()). Focus
    // decides who owns the keys: in the box, typing filters and Left/Right
    // are caret keys; in the list, Up/Down/Enter/DEL work and Left/Right
    // keep switching tabs.
    // Export overlay ('e' on the Saved Playlists tab): writes the hovered
    // playlist as an M3U8 (default) or M3U file into a folder that starts as
    // Settings -> PATHS -> PLAYLIST EXPORT PATH and can be changed in place.
    void playlist_export_begin(); // opens the overlay for the hovered saved playlist
    void playlist_export_run(); // ENTER in the overlay
    // Export with the audio files (app_exportjob.cpp): the playlist files are written at once, the audio files are copied by one background
    // worker; the open jobs are kept in <cache>/export_jobs/jobs.json and picked up again after a restart (files that are complete are skipped).
    struct ExportFile {
        std::string src, dst; // dst: the file name inside the job's folder
        int preset = -1; // >= 0: converted to MP3 with this converter preset instead of copied
    };
    struct ExportJob {
        std::string name, dir; // the playlist, the folder the copies go to
        std::vector<ExportFile> files;
    };
    void export_enqueue(std::vector<ExportJob> jobs);
    void export_worker(const StopToken& stop);
    void export_jobs_save() const; // (caller holds export_mutex_ or is the only user)
    void poll_export_job(); // every frame: the progress in the playlist menu's status line, the result when done, the resume at start
    std::string export_job_note() const; // "" or e.g. "12/40 files copied" for the quit question
    mutable std::mutex export_mutex_;
    std::vector<ExportJob> export_jobs_; // open jobs, the one being copied first
    bool export_worker_running_ = false;
    bool export_resume_checked_ = false;
    bool export_batch_active_ = false; // something was queued since the last "done" message
    int export_total_ = 0, export_done_ = 0, export_failed_ = 0, export_lists_ = 0;
    std::string export_current_, export_error_, export_first_dir_;
    std::vector<std::string> build_playlist_export_panel(int panel_w) const;

    // Import overlay ('i' on the Saved Playlists tab): reads the .m3u / .m3u8 files of a folder
    // (default: the same folder the export overlay starts in) and saves them as playlists of their own.
    void playlist_import_begin();
    void playlist_import_scan(); // refills the file list from the folder field
    void playlist_import_run(); // ENTER in the overlay
    std::vector<std::string> build_playlist_import_panel(int panel_w) const;
    std::vector<std::string> build_playlist_manage_search_panel(int width) const; // SEARCH PLAYLISTS

    void playlist_refresh_lib_view();
    void playlist_refresh_manage_view();
    void playlist_open_editor(); // HKeyPlaylist entry point -- resets to a blank new playlist on tab 0
    void playlist_load_into_editor(const std::string& name);
    void playlist_add_hovering_to_edit();
    // "/f:" in the library search: the hits are shown as folders (header rows, the files indented below an opened one)
    using PlLibRow = PlaylistLibRow; // (playlist_state.h)
    static bool is_folder_query(const std::string& raw);
    std::vector<PlLibRow> playlist_lib_rows() const;
    void playlist_lib_move(int delta);
    void playlist_add_folder_to_edit();
    void playlist_undo_add();
    void playlist_remove_hovering_track();
    void playlist_move_hovering_track(int dir); // dir=-1 up, +1 down -- keys 4/5, mirrors queue_move_hovering
    void playlist_delete_selected(); // tab 1's DEL, after playlist_->confirm_delete confirms
    void playlist_save_current(bool leave = false); // leave: also close the editor (only the "save before exiting?" prompt does)
    void handle_playlist_key(int key);
    void build_playlist_screen(std::ostringstream& frame, int W, int player_h) const;
    std::vector<std::string> build_playlist_search_panel(int width) const;
    std::vector<std::string> build_playlist_library_panel(int width, int height) const;
    std::vector<std::string> build_playlist_tracks_panel(int width, int height) const;
    std::vector<std::string> build_playlist_manage_panel(int width, int height) const;


    // --- cover fetch overlay (Mode::CoverFetch, HKeyCoverFetch = ALT+c) ---
    // An overlay of its own (and not a tab of the meta editor) because MusicBrainz often misjudges album titles: fetching covers
    // should be a deliberate step. Tab 0 = ALBUM LIBRARY (a search bar, the folders of the library with the albums in them, one row
    // per album name, missing covers highlighted) and the cover of the highlighted album with the pictures to choose from;
    // tab 1 = the FETCH LIST, fetched through scripts/fetch_cover.py (MusicBrainz + Cover Art Archive). A fetched cover is saved in
    // a "fetched_covers" folder inside every folder that holds the album. The album's default picture chosen here is overruled by
    // the choice for a single track in the meta editor (cover_store.h).
    std::unique_ptr<CoverFetchState> cf_; // the cover fetch overlay's state (src/coverfetch_state.h) -- allocated in the constructor
    bool cover_full_picture_img(const CoverImage* img, int pcols, int preview_rows, int scr_col, int scr_row, bool second = false) const;
    bool cover_full_picture(const std::string& pfile, bool pemb, int pcols, int preview_rows, int scr_col, int scr_row, bool second = false) const;
    // fetching
    // --- the Latin name lookup (Settings -> GENERAL -> TRANSLITERATION -> Latin Name Lookup): artists written in Chinese characters are asked
    // for on MusicBrainz in the background, one at a time (scripts/lookup_artist_name.py); the answers are kept in kanji_readings_learned.txt
    struct NameLookupJob {
        std::atomic<bool> done{false};
        std::string name;
        NameLookupResult result;
    };
    std::shared_ptr<NameLookupJob> name_job_;
    std::chrono::steady_clock::time_point name_lookup_next_{};
    int name_lookup_fails_ = 0;
    bool name_lookup_broken_ = false; // no Python / no script: not tried again in this session
    fs::path name_lookup_script_;
    void poll_name_lookup();
    // --- Japanese kanji read by pykakasi (optional package, scripts/kanji_reading.py), in batches, while the Latin letters are on
    struct KanjiJob {
        std::atomic<bool> done{false};
        std::vector<std::string> texts;
        KanjiReadResult result;
    };
    struct KanjiState; // defined in app_state_kanji.h (only the files that use it include that)
    std::unique_ptr<KanjiState> kanji_; // allocated in the constructor
    void poll_kanji_reader();
    // the cover of the highlighted album and the pictures to choose from, made again when the highlight or the store changes
    void cf_open();
    void cf_close();
    void cf_refresh(); // search again (starts the index worker)
    void cf_rebuild_rows();
    void cf_remember_selection(); // before cf_->folders is replaced: the rows index into it
    enum class CfPromptX { None }; // (placeholder, keeps the enum below readable)
    void cf_clear_album_title(); // SHIFT+d: the album tag of the highlighted album becomes a pending (empty) edit of the meta editor
    int cf_covers_of(const CfFolder& f, const CfAlbum& a) const;
    bool cf_album_shown(const CfFolder& f, const CfAlbum& a) const; // the filter keeps it (and a failed fetch hides it)   // -1 = not known yet
    void poll_cover_fetch();
    void handle_cf_key(int key);
    void cf_add_album(const CfFolder& f, const CfAlbum& a);
    void cf_add_selected();
    void cf_add_view();
    void cf_start_fetch();
    void cf_delete_candidate();
    void cf_update_current() const; // cf_->cur_src / cf_->cands for the highlighted album
    const CfAlbum* cf_selected_album(const CfFolder** folder = nullptr) const;
    int cf_nav(int selected, int total, bool up) const;
    void build_cf_screen(std::ostringstream& frame, int W, int target_height) const;
    std::vector<std::string> build_cf_library_panel(int width, int height) const;
    std::vector<std::string> build_cf_art_panel(int width, int height) const;
    std::vector<std::string> build_cf_list_panel(int width, int height) const;
    int cover_mode_look() const; // cover_mode with the ASCII modes (5, 6) folded onto 0, 1
    // The cover look of the playing track: its album's own look (COVER OPTIONS -> [l], cover_album_look()) or Settings -> Album
    // Cover / Cover Mode. album_look_override(): -1 none, 0 plain disk, 1..7 the Cover Modes (remembered per track and choice).
    int album_look_override() const;
    bool eff_album_cover() const;
    int eff_cover_mode() const;
    // The style of the playing track (Style Option in the meta editor): its own look / contrast / brightness / colours, else the album's
    // look, else Settings. Cached by path and cover store revision.
    int eff_cover_contrast() const;
    int eff_cover_brightness() const;
    int eff_cover_colors() const;
    bool cover_style_differs(const CoverStyle& st) const; // a cover value of the track is set and is not the default one
    int eff_cover_vivid() const; // Cover Gradient Vividness of the playing track (its Style Option, else Settings)
    int eff_cover_gsat() const; // Cover Gradient Saturation of the playing track (its Style Option, else Settings)
    int eff_cover_chroma() const;
    const CoverStyle& track_style() const;
    mutable std::string look_cache_path_;
    mutable unsigned look_cache_rev_ = 0;
    mutable int look_cache_val_ = -1;
    mutable CoverStyle style_cache_;
    // Sixel and Cover Colors > 0 in a Cover behind Disk look: the picture is drawn with a fixed colour palette (`direct`), see cover_fill()
    bool cover_sixel_colours(int mode) const { return gfxs_.proto == GfxProto::Sixel && eff_cover_colors() > 0 && mode >= 2 && mode <= 4; }
    void cycle_cover_look(int dir); // CTRL+t / CTRL+z: the plain disk and the cover looks (audio books: default picture, cover with wave, cover)
    std::vector<std::string> cover_preview_lines_img(const CoverImage& img, int cols, int rows) const; // a picture already in memory as braille dots
    std::vector<std::string> cover_preview_lines(const std::string& file, bool embedded, int cols, int rows, const std::string& msg = "") const;
    std::vector<std::string> album_cover_lines_for(const CoverImage& cover, int mode, int contrast, int brightness, int colors, double angle, int cols,
                                                   int rows, int chroma = 0, int gsat = -1,
                                                   int vivid = -1) const; // any cover, any style (previews); gsat -1 = the playing track's

    // --- meta/tag editor overlay (Mode::MetaEdit, HKeyMetaEditor = Shift+M) ---
    // Deliberately shaped like the playlist editor above: same tab strip,
    // same boxed side-by-side panels, same hint/status footer, same Y/N
    // confirmation prompts in place of the hint line. Tab 0 = edit (a search
    // field, a library picker, and the five editable fields -- FILE plus
    // ARTIST/TITLE/ALBUM/YEAR -- for the row the picker is on); tab 1 = the
    // fetch list, filled with 'a' and run through AcoustID with Enter.
    //
    // Everything typed or fetched here goes into meta_->session -- a pending
    // edit session that is autosaved to disk after every change (meta_editor.h)
    // but is NEVER written to the audio files on its own. Ctrl+Shift+S applies
    // it, Ctrl+Shift+X throws it away, and simply leaving (ESC or quitting)
    // keeps the autosave backup, so no amount of editing can lose work by
    // accident.
    // 'r' in the library pane: park every file that carries a pending edit
    // at the top of the pane. Off by default, so merely opening the editor
    // never reorders the list behind the user's back -- see
    // meta_refresh_lib_view(), which does the sorting on every refresh.
    // Folder view of the FILE LIBRARY ([f]): the files grouped by folder, every folder a header row ("v folder (5)") with its files numbered
    // from 1 below it. The cursor is on a file (meta_->lib_selected) or on a folder header (meta_->folder_hover = the folder); [a] on a header
    // queues the folder's titles, ENTER opens / closes it.
    using MetaFolderRow = mousiki::MetaFolderRow; // (meta_state.h)
    bool meta_take_linked_tags(const std::string& video); // a video paired with a track: its pending tags become the track's (false: nothing to take)
    std::vector<MetaFolderRow> meta_folder_rows() const;
    int meta_folder_cursor(const std::vector<MetaFolderRow>& rows) const;
    void meta_lib_move(bool up);
    void meta_add_folder_to_fetch(const std::string& folder);
    // Two-stage field editor (meta_->focus == 2): a hovered tag is only
    // highlighted until ENTER arms this, showing the caret in the CHANGE
    // colours (change_sgr()) -- the same split the PATHS tab uses between
    // a selected folder row and one actually being typed into. Reset
    // whenever focus leaves the field editor or moves to another tag.
    // The FETCH options (bit mask, see meta_editor.h): which tags a fetch fills in. Set on the FETCH LIST tab (its option
    // line in the header); one setting for the whole list and for SHIFT+b. Default: missing only.
    std::string meta_fetch_disclaimer() const;
    // Per path of the running batch: the tag fields the fetch was allowed to fill in (set when it starts).
    // --- the cover of a track in the meta editor: the picture under the fields and the "Cover Options" overlay ---
    // The choice made here is kept per track (cover_store.h) and goes before the album's default and before Settings -> Cover Search
    // (except "Within File Only").
    int auto_prev_view_ = 3; // Auto Video: the view before a track with a video took the field (0..2 a visual, 3 lyrics)
    bool auto_prev_set_ = false;
    // the main screen kept standing behind the Style Option / video search overlays (App::run); per App like everything else
    std::string frozen_body_, frozen_sig_;
    int frozen_cols_ = -1, frozen_rows_ = -1;
    // video_source_for(): the answer of the folder / library search per track (the meta panel asks for it every frame). Dropped when a
    // video connection or the library changes (video_rev_, track count) and after 2 seconds anyway (a file that just appeared).
    mutable std::mutex psong_mu_; // paired_song_for_video(): the answer per video, kept for 2 seconds like vsrc_
    mutable std::unordered_map<std::string, std::pair<std::string, std::chrono::steady_clock::time_point>> psong_;
    mutable std::mutex vsrc_mu_;
    mutable std::unordered_map<std::string, std::pair<std::string, std::chrono::steady_clock::time_point>> vsrc_;
    mutable uint64_t vsrc_rev_ = ~0ull;
    mutable size_t vsrc_n_ = 0;
    std::chrono::steady_clock::time_point last_input_ = std::chrono::steady_clock::now(); // the last key (App::run: Reduce Motion When Paused)
    bool auto_prev_known_ = false; // auto_prev_view_ was seen this run (a start on the video view has no earlier view)
    void meta_cov_open();
    void meta_cov_rebuild();
    bool handle_meta_cov_key(int key);
    std::vector<std::string> build_meta_cov_panel(int screen_w) const; // (screen_w: where the floating panel will stand, for the picture)
    void meta_toggle_cover_res();
    std::vector<std::string> meta_cover_pane(int inner, int rows) const; // the track's cover as braille lines, `rows` x `inner` columns
    static constexpr int kMetaCovPanelWidth = 86;
    void video_link_ask_delete(const std::string& video);
    mutable std::string sty2_key_; // what the preview in gfx2_ shows
    mutable std::chrono::steady_clock::time_point sty2_at_{};
    void meta_sty_open();
    void meta_open_style_playing(); // HKeyStyleOptions: the Style Option overlay of the playing track
    bool handle_meta_sty_key(int key);
    bool handle_meta_sty_key_inner(int key);
    using CoverUndo = mousiki::CoverUndo; // (cover_style_edit.h)
    CoverUndo cover_snap() const;
    static bool cover_snap_same(const CoverUndo& a, const CoverUndo& b);
    std::vector<CoverUndo> cov_undo_; // Undo change of the Cover style overlay
    bool cov_undoing_ = false;
    std::vector<std::string> build_meta_sty_panel(int screen_w) const;
    int meta_sty_panel_width(int screen_w) const;
    std::vector<std::string> meta_sty_preview(int prev_w, int rows, const CoverStyle& st, int album_look, int screen_w) const;
    bool meta_sty_gfx(const CoverImage& cover, int mode, int contrast, int brightness, int colors, int chroma, double angle, int col, int row, int cols,
                      int rows, int gsat = -1, int vivid = -1) const; // the Style preview as a picture (gfx_)
    // While the Style overlay builds its picture, these replace the playing track's own cover style (eff_cover_*)
    mutable struct CoverOvr {
        bool on = false;
        int contrast = 0, brightness = 0, colors = 0, chroma = 0, gsat = 30, vivid = 0;
    } cover_ovr_;
    static constexpr int kMetaStyPanelWidth = 64;
    // The choice overlay (ENTER on a field with several fetched candidates).
    void meta_toggle_fetch_opt(int i); // tick / untick one FETCH option (the exclusivity rules apply)
    std::array<bool, kMetaFieldCount> meta_want_for(const std::string& path, unsigned opts);
    void meta_choice_open();
    void meta_choice_pick(); // ENTER: the highlighted candidate becomes the value
    void meta_choice_discard(); // DEL / d: drop the fetched value and every candidate
    bool handle_meta_choice_key(int key);
    std::vector<std::string> build_meta_choice_panel() const;
    static constexpr int kMetaChoicePanelWidth = 66;
    static constexpr int kMetaSavePanelWidth = 56;
    // Writing the pending edits to the files (CTRL+s -> Y). Every file is a copy through ffmpeg, so hundreds of edits take a
    // while: the work is done in slices from the render loop (poll_meta_save(), ~0.12 s per frame) instead of in one go, the
    // screen stays alive, a "please wait" panel with a progress bar shows up when it takes longer than a moment, and ESC
    // stops after the current file (what is not saved yet stays pending).
    void poll_meta_save(); // render loop: one slice of the job
    void meta_save_finish(); // lists, status line, log
    std::vector<std::string> build_meta_save_panel() const; // the "please wait" panel
    // Y/N confirmation currently covering the footer (in the menu) or the
    // status line (in Browse, for Shift+B), plus the exact paths it will act
    // on once confirmed. Every key is swallowed while one is up.
    // AcoustID batch: runs on its own thread, publishes results under
    // meta_->fetch_mutex, applied to the session on the main thread by
    // poll_pending_meta_fetch() (called from the render loop).
    // Paths the current batch has already delivered successfully (filled in
    // by poll_pending_meta_fetch() on the main thread, so no lock needed).
    // On completion they leave the fetch list -- what stays queued is
    // exactly what still needs another try.
    // What the field editor panel draws for the currently hovered path.
    // Precomputed once per frame (meta_refresh_hover_values(), just before
    // rendering) because the current tag values need a mutable cache lookup,
    // while build_meta_screen() itself is const.

    void meta_open(); // HKeyMetaEditor entry point
    void meta_ensure_session_loaded(); // restores the autosaved session, once
    void meta_refresh_lib_view();
    void meta_toggle_resort(); // 'r', edited files to the top of the pane
    std::string meta_filter_note() const; // "  NOTE: [MISSING TITLE] filter active, ..." while a missing-tag filter is on
    void meta_toggle_sort_added(); // 'n', recently added files first
    // Missing-tag filters over the library pane: 0 = off, 1 = files with no
    // metadata at all ('x'), 2 = missing title (Shift+T), 3 = missing artist
    // (Shift+A), 4 = missing year (Shift+Y), 5 = missing album (Shift+L). Pressing the same key again
    // clears it -- see meta_toggle_filter().
    // Up / Down in a meta editor list: plain = one row, SHIFT = a page, CTRL = first / last. Returns the new row.
    int meta_nav(int selected, int total, bool up) const;
    void meta_toggle_filter(int filter);
    void meta_jump_to_current(); // SHIFT+c: hover the song that plays now, search and filters removed
    const char* meta_filter_label() const;
    void meta_persist(); // save (or delete) the autosave backup file
    const MetaEditEntry* meta_entry(const std::string& path) const;
    MetaEditEntry& meta_touch_entry(const std::string& path); // create on first edit
    void meta_set_field(const std::string& path, int field, const std::string& value);
    std::string meta_genre_of(const std::string& path); // the file's genre tag (read once, cached in meta_->genre_cache)
    std::string meta_display_value(const std::string& path, int field, const MetaEditEntry* e);
    RowMeta meta_row_meta(const fs::path& path); // current tags of a file, cached + native
    std::string meta_hovering_path() const; // path the picker/editor/fetch tab is on
    void meta_refresh_hover_values(); // fills meta_->hover_values for this frame
    void meta_add_hovering_to_fetch(); // 'a', mirrors the queue's add key
    void meta_cancel_fetch(); // SHIFT+c on the Fetch List tab: stop the running AcoustID batch
    void meta_add_view_to_fetch(); // SHIFT+f: every title of the (filtered) library pane
    void meta_remove_hovering(); // DEL/'d'
    void meta_play_hovering(); // SHIFT+p: start the hovered track (library pane / fetch list)
    void meta_prompt_single_fetch(const std::string& path, bool all = false); // Shift+B: missing tags only; Shift+N (meta editor): all tags
    void meta_prompt_list_fetch(); // Enter on tab 1
    void meta_start_fetch();
    bool meta_resume_checked_ = false;
    bool meta_fetch_interrupted_ = false; // set when Mousiki closes in the middle of a fetch
    void meta_resume_fetch(); // once after the start: a fetch that was running when Mousiki closed goes on with the titles that are left
    void poll_pending_meta_fetch();
    void meta_apply_session(); // Ctrl+Shift+S, after Y
    void meta_discard_session(); // Ctrl+Shift+X, after Y
    // True if a confirmation was up and the key was consumed by it (incl. the
    // swallow-everything-else case). Checked first thing in handle_key().
    bool handle_meta_prompt_key(int key);
    void handle_meta_key(int key);
    void build_meta_screen(std::ostringstream& frame, int W, int player_h) const;
    std::vector<std::string> build_meta_library_panel(int width, int height) const;
    std::vector<std::string> build_meta_fields_panel(int width, int height) const;
    std::vector<std::string> build_meta_fetch_panel(int width, int height) const;

    // --- listening history overlay (Mode::History, HKeyHistory = Shift+H) ---
    // Four tabs in the shape of the two overlays above: 1 HISTORY (the last
    // 100 plays, newest first), 2 TOP TRACKS (per title, sorted by play count
    // -- 'r' flips between most- and least-played first), 3 TOP PLAYLISTS (top 5
    // playlists per period, scrolls), 4 HABITS (session
    // and play-behaviour aggregates, each category under a header_sgr()
    // header). The data itself lives in HistoryStore history_ (appended to on
    // the main thread only, persisted to ~/.cache/mousiki/history/history.json
    // after every finished track and again at shutdown).
    // current_: the `current_*` data of this feature, grouped (they were 5 loose members of App)
    struct CurrentState {
        // Playlist context of the track being played / loaded (see QueueItem::playlist). pending_ is set by
        // play_next_from_queue() just before it starts the item and is consumed by start_*_track(); load_ follows the
        // load in flight; current_ is what history_begin_current_play() files the play under.
        std::string pending_queue_playlist, load_playlist_ctx, playlist;
        // BULK ADD flags of the item being started (pending_), and of the load in flight (load_); see QueueItem::play_only / want_video.
        bool pending_play_only = false, pending_video = false, load_play_only = false, load_video = false;
        fs::path path;
        bool is_local = true; // for snapshot identity -- path alone is ambiguous
            // (online tracks resolve to a cache path too)
        std::string video_id; // valid when !is_local
        std::shared_ptr<StreamingPcm> pcm;
    };
    CurrentState current_;
    // "Play only" tracks (BULK ADD without saving): the files this session made for them, deleted when the next track has started (and at
    // quit). A file that was in the download folder before is never listed. `video` = the video downloaded for it (if any, and `had_video`
    // = it was there before: then it stays).
    struct TempStream {
        fs::path audio;
        std::string video_id;
        bool had_video = false;
    };
    std::vector<TempStream> temp_streams_;
    // A video that BULK ADD wants for the playing track, started as soon as the download slot is free (one video download at a time).
    struct PendingBulkVideo {
        OnlineResult r;
        fs::path target;
        bool had_video = false;
        bool set = false;
    };
    PendingBulkVideo bulk_video_;
    void drop_temp_streams(const fs::path& keep, bool all = false);
    void bulk_video_pump();
    struct HistState; // the overlay's cursor / tab / scroll state, defined in app_state_hist.h (only the files that use it include that)
    std::unique_ptr<HistState> hist_; // allocated in the constructor
    HistoryStore history_; // the store itself (also used outside this overlay)

    void history_open(); // HKeyHistory entry point
    void history_refresh_top(); // rebuilds history_top_view_ from history_
    void handle_history_key(int key);
    // Both non-const: they clamp hist_->selected/scroll against the
    // content they actually ended up drawing (see the window code at the end
    // of build_history_panel()).
    void build_history_screen(std::ostringstream& frame, int W, int player_h);
    std::vector<std::string> build_history_panel(int width, int height);
    void history_playlists_lines(int inner, std::vector<std::pair<std::string, int>>& lines) const; // TOP PLAYLISTS tab content
    std::vector<std::string> build_history_add_panel(int width, int height) const; // Top Tracks tab, 2nd pane
    // Queues the n most-played titles (always most-played first, whatever
    // order the Top Tracks list is currently showing). Local files that no
    // longer exist are skipped and reported, like a playlist add.
    void history_add_top_to_queue(int n);
    // The smart grid: queues the list at (col, row) -- see history_pane_.
    void history_queue_smart(int col, int row);
    // Appends up to `take` rows to the queue (missing local files are skipped)
    // and reports it in the history status line under `label`.
    void history_queue_rows(const std::vector<HistoryTopRow>& rows, int take, const std::string& label, const std::string& empty_msg);
    // Play bookkeeping: called from poll_pending_load()/advance_track() when a
    // track starts or is handed over, and from the frame loop to accrue time.
    void history_end_current_play(); // closes the live record (no-op if none) + saves
    void history_begin_current_play(); // opens one for current_.path/metadata_

    // --- now playing ---
    bool has_track_ = false;
    // True from the moment advance_track() hands off to a load until
    // poll_pending_load() publishes its result (success or failure). While
    // it's set the finished track stays "current" (has_track_ remains true, so
    // the UI doesn't flash "no track loaded" between songs), and this flag is
    // what stops the main loop re-firing advance_track() every frame on the
    // still-set finished flag.
    bool advancing_ = false;
    TrackMetadata metadata_;
    // metadata_ with the playing file's pending meta-editor edits laid over it -- what the main screen shows.
    TrackMetadata display_metadata() const;
    // waveform_: the `waveform_*` data of this feature, grouped (they were 6 loose members of App)
    struct WaveformState {
        std::vector<float> envelope;
        std::chrono::steady_clock::time_point reveal_start;
        bool ready = false;
        // --- deferred mini-waveform pass ---
        std::mutex mutex;
        std::atomic<bool> pending_ready{false};
        std::atomic<int> epoch{0}; // incremented on each recompute; stale threads discard their result
    };
    WaveformState waveform_;
    const StreamingPcm* pcm_cut_noted_ = nullptr; // the track whose "longer than its buffer" note was shown (once per track)
    size_t total_sec_ = 0;
    double angle_ = 0.0;
    std::chrono::steady_clock::time_point last_frame_time_;
    static constexpr double kAngularVelocity = (2.0 * 3.14159265358979323846 / 48.0) / 0.035;
    mutable FftVisualizer fft_;
    mutable SphereVisualizer sphere_;
    // The frame just built showed a turning sphere (set by the lyrics panel, cleared at the start of each frame): Reduce Motion When
    // Paused leaves the frame rate alone for it (at 10 frames a second the turning sphere stuttered).
    mutable bool sphere_turning_ = false;
    mutable std::vector<int> last_bars_; // the spectrum bars of the last frame (the phone's sphere uses them)
    mutable std::chrono::steady_clock::time_point video_screen_ask_{}; // when the screen / the video window last took a video frame
    bool term_focus_prev_ = true; // (the run loop: the terminal had the focus at the last frame)
    mutable bool md_calm_ = false; // Reduce Motion When Paused calms the screen just now: MilkDrop is drawn at 10 pictures a second (milkdrop_apply_settings())
    mutable bool milkdrop_drawn_ = false; // the frame just built shows MilkDrop visuals (they move: no Reduce Motion for them)
    // Auto-Play off: the track the music player opens with is loaded paused (set at the start, used by the first load that arrives)
    bool autoplay_hold_ = false;
    bool device_start_paused_ = false; // the next device start opens paused (consumed by launch_device_play_async)
    // The scope alternative to sphere_ (Settings -> ANIMA/VIZ -> "Lyrics/Viz"):
    // fed live by the audio callback via player_.play(..., &scope_), drawn
    // by whoever renders the lyrics panel. mutable, like sphere_, because
    // that renderer is const and the panel's visuals are animation state.
    mutable OscilloscopeVisualizer scope_;
    mutable std::shared_ptr<ChladniWinWorker> chladni_wk_; // (declared after scope_: it reads the scope's ring, so it ends first)
    mutable std::string last_lyrics_status_;
    mutable double viz_dt_ = 0.08;
    double present_lead_s_ = 0.0; // how far ahead of the playing position the big overlay's picture and scope are drawn (about one terminal write), 0 = not
    void scope_ring_ahead(OscilloscopeVisualizer& dst, double lead_s)
        const; // dst takes the audio of the moment lead_s ahead of the playing position, when the track's samples are at hand (else the newest audio as it is)
    double last_build_ms_ = 15.0; // how long the last frame took to build
    // A picture the terminal could not take yet (the writer was still busy with the one before): made / sent with the first frame after.
    mutable bool video_owed_[2] = {false, false}; // video_draw(): a new frame of the film was not made into a picture yet
    bool gfx_owed_ = false, gfx2_owed_ = false, gfx3_owed_ = false; // a picture that was made was not sent yet
    mutable bool gfx_urgent_ = false; // the picture's place or size changed: it is sent at once
    bool picture_owed() const { return video_owed_[0] || video_owed_[1] || gfx_owed_ || gfx2_owed_ || gfx3_owed_; }
    // gfxs_: the `gfx_*` data of this feature, grouped (they were 7 loose members of App)
    struct GfxState {
        // The scope as a pixel image (Settings osci_style 1): filled while the lyrics column is built, emitted by run().
        GfxProto proto = GfxProto::None;
        std::string probed_pref; // the protocol preference proto was probed for ("" = not yet)
        mutable bool ok = false; // the picture belongs on screen in the frame just rendered
        mutable int last_crop = -1;
        mutable std::vector<uint8_t> full_level; // the audio book picture without a hole for a floating panel (see render_frame)
        mutable int last_cut[4] = {0, 0, 0, 0}; // the hole that is cut into it now (pixels x0, y0, x1, y1)
        bool due = true;
    };
    GfxState gfxs_;
    mutable GfxFrame gfx_;
    mutable GfxFrame gfx2_; // the big oscilloscope overlay's second picture (gfx_ is its YT picture there)
    mutable VideoPipe video_pipe_[2]; // the worker that makes the video's picture for gfx_ / gfx2_ when a look is heavy (video_pipe.h)
    mutable bool gfx2_shown_ = false;
    // A third picture, only for the preview of the effect list when both slots above are taken by the screen behind it (an album cover and the video
    // next to it, the video and the oscilloscope beside it): Kitty image 7203; off at the start of every frame, switched on by fxpick_picture().
    mutable GfxFrame gfx3_;
    bool gfx3_shown_ = false;
    mutable int gfx2_last_crop_ = -1;
    mutable std::vector<uint8_t> gfx2_full_level_; // the same for the second picture slot (the video next to the disk)
    mutable int gfx2_last_cut_[4] = {0, 0, 0, 0};
    mutable int scope_cut_last_[12] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}; // the panel cut-outs of the overlay's pictures of the last frame
    mutable int cell_w_ = 9, cell_h_ = 18;
    // The "fetching lyrics ..." box laid over the bottom row of the lyrics area's visual this frame (0-based row, col,
    // width; width 0 = none) and its text with colours: the image styles keep these cells free / write it again on top.
    mutable int caption_rect_[3] = {0, 0, 0};
    mutable std::string caption_text_;
    static std::string overlay_cells(const std::string& line, int x, const std::string& text, int text_w, int line_w);
    mutable int float_rect_[4] = {0, 0, 0, 0}; // x, y, w, h of the floating panel drawn this frame (0-based cells)

    // --- local list marquee (hovered row's title, when too long to fit) ---
    // Tracks which row the scroll animation is currently following and
    // when it started, so moving the cursor to a different row always
    // restarts the scroll from the beginning of that row's title instead
    // of resuming wherever the previous row's animation had reached.
    std::unique_ptr<BookState> book_; // the audio book player's state (src/book_state.h) -- allocated in the constructor
    // marquee_: the `marquee_*` data of this feature, grouped (they were 10 loose members of App)
    struct MarqueeState {
        mutable int ch_idx = -1; // the audio book's chapter pane: the row that scrolls (see build_chapter_panel)
        mutable std::chrono::steady_clock::time_point ch_since;
        mutable int row_idx = -1;
        mutable std::chrono::steady_clock::time_point since;
        // Same idea, kept separate because the playlist editor's LIBRARY and
        // TRACKS panels are two independent lists with their own selection
        // cursor, visible on screen at the same time -- sharing one row/clock
        // pair between them would make switching focus between the two panels
        // restart (or skip restarting) the wrong one's scroll.
        mutable int pl_lib_row_idx = -1;
        mutable std::chrono::steady_clock::time_point pl_lib_since;
        mutable int pl_track_row_idx = -1;
        // --- main UI metadata block: Name / Artist / Album each stay on ONE row and scroll when too long ---
        mutable int meta_idx[3] = {-1, -1, -1};
        mutable std::chrono::steady_clock::time_point meta_since[3];
        mutable std::chrono::steady_clock::time_point pl_track_since;
        // --- the queue pane (main screen) and the big queue overlay: the title and the artist of the row under the cursor scroll when too long ---
        mutable int q_idx[2][2] = {{-1, -1}, {-1, -1}}; // [0 pane / 1 overlay][0 title / 1 artist]
        mutable std::chrono::steady_clock::time_point q_since[2][2];
    };
    MarqueeState marquee_;

    void launch_lyrics_fetch(std::string title, std::string artist, fs::path path, bool force_network = false);

    std::string status_line_;
    bool quit_ = false;
    // Settings screen: the settings as they were when it opened. `s` saves and closes, ESC / q puts them back (discard).
    Settings settings_snapshot_;
    std::string settings_snapshot_text_;
    struct ThemeState; // defined in app_state_theme.h (only the files that use it include that)
    std::unique_ptr<ThemeState> theme_; // allocated in the constructor
    void settings_open();
    void settings_close(bool save);
    void settings_update_dirty();
    bool suspended_ = false; // run() returned kExitSwitchMode: the App is kept alive and run() is called again on return
    void rescan_now();
    bool switch_mode_ = false; // quit_ was set by the mode switch (SHIFT and +, the '*' key): run() returns kExitSwitchMode
    int switch_dir_ = 1; // ... which way (+1 next, -1 previous mode): kExitSwitchMode / kExitSwitchModeBack
    bool force_redraw_ = false;
    bool corner_font_error_shown_ = false; // the failed install of the corner font was told (status line, console log)
    int last_render_w_ = -1;
    int last_render_rows_ = -1; // terminal height of the previous frame: a height change needs a full repaint too
    Mode last_render_mode_ = Mode::Browse;
    bool last_big_overlay_ =
        false; // a big list / queue / convert / folder overlay was on the previous frame: closing it repaints everything (its legend can hang on the last terminal row, below the main frame)

    // --- mute (volume forced to 0 without touching pause state) --------
    bool muted_ = false;
    int pre_mute_volume_ = 70;

    // --- folder filter (HKeyFilterForFolder / HKeyClearFilter) ---------
    // Parent-directory path of the currently filtered folder, or empty
    // for "no folder filter". Applied on top of whatever the search/sort
    // already produced, in refresh_local_view().
    std::string folder_filter_;

    // --- floating panels (Bulk Add, Retry Lyrics) ------------------------
    // Unlike Console/Settings/Cheatsheet (full-screen overlays that
    // replace the whole view), these render *on top of* the still-live
    // Browse view behind them: render_frame() draws the normal
    // metadata/progress/search/list/status background exactly as always,
    // then this stamps a pre-built block of lines over it at an absolute
    // screen position via "\x1b[{row};{col}H" writes -- no clear, so
    // whatever was already drawn underneath stays visible around the
    // panel's edges. `lines` must already be exactly `panel_w` display
    // columns wide (pad_right them before calling) since this does no
    // width accounting of its own, just placement.
    //
    // Horizontally centered against the background's own width (W), not
    // the raw terminal width -- if the terminal's wider than W the
    // background content itself is left-anchored, and centering against
    // the full terminal would visually detach the panel from the
    // content it's supposed to be floating over. Vertically centered
    // against term_rows_, nudged up a few rows rather than dead-center.
    std::vector<std::string> panel_gradient(const std::vector<std::string>& lines) const; // BorderGradient=smooth for a stamped panel
    int meta_sty_start_row(int panel_h) const {
        return std::clamp(1 + std::max(0, (term_rows_ - panel_h) / 2 - kFloatingPanelUpShift + 2), 1, std::max(1, term_rows_ - panel_h));
    } // the Style Option panel stands two rows lower than the other panels
    void draw_floating_panel(std::ostringstream& frame, const std::vector<std::string>& lines, int panel_w, int W, int fixed_col = 0, bool exact_center = false,
                             int fixed_row = 0) const; // fixed_row > 0: the panel's first row (it only grows downwards)
    static constexpr int kFloatingPanelUpShift = 3; // rows nudged above true vertical center

    // --- console / log overlay (HKeyConsole) ----------------------------
    // Backed by the global ConsoleLog (console_log.h/.cpp), which owns
    // both the on-disk $HOME/.cache/mousiki/logs/console.log and the
    // in-memory buffer this overlay renders -- see log_event() and
    // build_console_screen().
    void log_event(const std::string& msg);
    void toggle_latin_letters();
    // SHIFT+2 / SHIFT+' (HKeyTranslit) on the main screen while the lyrics field shows synced lyrics that have a saved translation: four stops --
    // the lyrics -> in Latin letters -> the lyrics + the translation -> in Latin letters + the translation -> the lyrics. Anywhere else it is the
    // Latin letters switch.
    bool main_lyr_tr_ = false; // the lyrics field shows the translation after every line that has one (this session only)
    bool video_lyrics_translation_possible(std::string* label) const;
    bool main_lyrics_translation_possible(std::string* label = nullptr) const;
    void main_translit_key();
    // The status messages ("Latin letters: on", "added to queue", Settings notes ...) are not shown on the main screen: every new one is
    // kept here with its time and shown in the second pane of the console overlay. capture_status() looks at the message lines each tick.
    std::vector<std::string> status_history_; // "[HH:MM:SS] message", oldest first (the last kMaxStatusHistory)
    std::vector<std::string> status_seen_; // the last value of each message line that was looked at
    void capture_status();
    mutable int console_pane_ = 0; // 0 = logs, 1 = status messages: the pane the arrow keys scroll
    mutable int console_up_[2] = {0, 0}; // lines scrolled up from the newest, per pane (0 = following the newest)
    void build_console_screen(std::ostringstream& frame, int W, int target_height) const;
    // The command line (CLI): "/c:" in the search bar and the third pane of the console overlay. cli_run() runs one line and returns the
    // reply (also kept in cli_out_); the commands are those of `mousiki --cmd` plus status / search / play / queue / ... (app_cli.cpp).
    void remote_apply(const remote::Command& c); // one remote-control command (app_remote.cpp)
    std::string cli_buf_; // the console's command pane: the line being typed
    size_t cli_caret_ = 0, cli_anchor_ = 0;
    std::deque<std::string> cli_hist_; // lines run so far (UP / DOWN recall them), oldest first
    int cli_hist_pos_ = -1; // -1: not browsing the history
    std::deque<std::string> cli_out_; // "> line" and its reply, newest last (the last 200)
    mutable int cli_up_ = 0; // SHIFT+UP / DOWN: lines the output of /c: (library pane) is scrolled up from the newest (clamped while drawing)
    mutable int console_cli_up_ = 0; // the same for the command pane of the console [t]
    std::string cli_reply_; // the last reply: shown in the search bar's border while /c: is open
    std::vector<cli::Job> cli_jobs_; // running scripts / chains (one that waits stays here)
    std::vector<cli::Timer> cli_timers_; // `in 10m pause`
    int cli_timer_serial_ = 0;
    std::map<std::string, std::string> cli_aliases_;
    bool cli_aliases_loaded_ = false;
    struct {
        std::string line;
        std::chrono::steady_clock::time_point until{};
    } cli_confirm_; // a caution command waits for `yes`
    // hooks.cli (on <event> = <commands>): what was there at the last look, and the limit that stops a hook that triggers itself
    struct CliHookSnap {
        bool valid = false, has = false, paused = false;
        std::string key;
        size_t queue = 0;
    };
    CliHookSnap cli_hook_snap_;
    cli::HookLimiter cli_hook_limit_;
    bool cli_hook_warned_ = false;
    bool cli_hook_track_pending_ = false; // a track-change waits for the new title to be really playing (its load sets the volume anew)
    std::chrono::steady_clock::time_point cli_hook_track_at_{}; // (a title that starts paused / is paused and resumed while it loads is one event: track-change)
    void cli_hooks_tick();
    void cli_fire_hook(const std::string& event);
    bool cli_startup_done_ = false;
    std::chrono::steady_clock::time_point cli_started_at_{};
    int cli_reply_serial_ = 0; // a new reply restarts the marquee of the search bar's border
    mutable int cli_marq_idx_ = -1;
    mutable std::chrono::steady_clock::time_point cli_marq_since_{};
    void cli_tick(); // once per frame: timers, waits, the startup script
    std::string cli_exec(const std::string& line, cli::Job& job, bool& ok, bool forced); // one command
    // One command of cli_exec(): its name and argument, the job it runs in, the result (fail() sets it false). Each command has a
    // handler (cli_handlers(), app_cli.cpp); the player's commands (`mousiki --cmd`) go through cli_player_command() and their answer
    // handler (cli_answers()), which gets what the playback was before (CliWas) and the track line after.
    struct CliCall {
        CliCall(const std::string& name_, const std::string& arg_, cli::Job& job_, bool& ok_, bool forced_)
            : name(name_), arg(arg_), job(job_), ok(ok_), forced(forced_) {}
        const std::string& name;
        const std::string& arg;
        cli::Job& job;
        bool& ok;
        bool forced = false;
        std::string fail(const std::string& m) {
            ok = false;
            return m;
        }
    };
    struct CliWas {
        bool had = false, paused = false, muted = false;
        std::string title;
        int volume = 0;
        size_t queue = 0;
        int mode = 0;
    };
    using CliHandler = std::string (App::*)(CliCall&);
    using CliAnswer = std::string (App::*)(CliCall&, const CliWas&, const std::string&);
    static const std::vector<std::pair<const char*, CliHandler>>& cli_handlers();
    static const std::vector<std::pair<const char*, CliAnswer>>& cli_answers();
    std::string cli_player_command(CliCall& call);
    std::string cli_track_line() const;
    std::string cli_state_word() const;
    bool cli_settle(cli::Job& job, const std::string& cmd, const std::string& text, const std::string& was);
    std::string cli_cmd_help(CliCall& call);
    std::string cli_cmd_clear(CliCall& call);
    std::string cli_cmd_yes(CliCall& call);
    std::string cli_cmd_force(CliCall& call);
    std::string cli_cmd_echo(CliCall& call);
    std::string cli_cmd_log(CliCall& call);
    std::string cli_cmd_wait(CliCall& call);
    std::string cli_cmd_in(CliCall& call);
    std::string cli_cmd_hooks(CliCall& call);
    std::string cli_cmd_timers(CliCall& call);
    std::string cli_cmd_cancel(CliCall& call);
    std::string cli_cmd_if(CliCall& call);
    std::string cli_cmd_run(CliCall& call);
    std::string cli_cmd_scripts(CliCall& call);
    std::string cli_cmd_alias(CliCall& call);
    std::string cli_cmd_settings(CliCall& call);
    std::string cli_cmd_get(CliCall& call);
    std::string cli_cmd_set(CliCall& call);
    std::string cli_cmd_open(CliCall& call);
    std::string cli_cmd_window(CliCall& call);
    std::string cli_cmd_edit(CliCall& call);
    std::string cli_cmd_rescan(CliCall& call);
    std::string cli_cmd_library_check(CliCall& call);
    std::string cli_cmd_update(CliCall& call);
    std::string cli_cmd_info(CliCall& call);
    std::string cli_cmd_status(CliCall& call);
    std::string cli_cmd_play(CliCall& call);
    std::string cli_cmd_queue(CliCall& call);
    std::string cli_cmd_filter(CliCall& call);
    std::string cli_cmd_search(CliCall& call);
    std::string cli_cmd_playlists(CliCall& call);
    std::string cli_cmd_load(CliCall& call);
    std::string cli_ans_pause(CliCall& call, const CliWas& was, const std::string& track);
    std::string cli_ans_play_pause(CliCall& call, const CliWas& was, const std::string& track);
    std::string cli_ans_next(CliCall& call, const CliWas& was, const std::string& track);
    std::string cli_ans_shuffle(CliCall& call, const CliWas& was, const std::string& track);
    std::string cli_ans_seek(CliCall& call, const CliWas& was, const std::string& track);
    std::string cli_ans_volume(CliCall& call, const CliWas& was, const std::string& track);
    std::string cli_ans_mute(CliCall& call, const CliWas& was, const std::string& track);
    std::string cli_ans_playback_mode(CliCall& call, const CliWas& was, const std::string& track);
    std::string cli_ans_clear_queue(CliCall& call, const CliWas& was, const std::string& track);
    std::string cli_ans_wizard(CliCall& call, const CliWas& was, const std::string& track);
    std::string cli_ans_switch_mode(CliCall& call, const CliWas& was, const std::string& track);
    std::string cli_ans_track(CliCall& call, const CliWas& was, const std::string& track);
    std::string cli_ans_playlist(CliCall& call, const CliWas& was, const std::string& track);
    void cli_step(cli::Job& job); // runs the lines of a job until it ends or has to wait
    void cli_finish(cli::Job& job);
    std::string cli_run(const std::string& line, cli::Origin origin = cli::Origin::Typed,
                        const std::string& reply_id = std::string()); // a line (maybe several commands) from outside the typing
    cli::State cli_state() const;
    std::string cli_complete(const std::string& line);
    // The script overlay (Mode::CliScripts): `open scripts`, `edit [name]`, or ENTER on "/cs:words" in the search bar
    struct CliOvState;
    std::unique_ptr<CliOvState> cliov_;
    void cliov_open(const std::string& name, const std::string& filter);
    void cliov_refresh(); // reads the scripts again and applies the filter
    void cliov_load(const std::string& name); // puts a script into the editor
    bool cliov_save();
    void cliov_run(bool from_editor);
    void handle_cliov_key(int key);
    void build_cliov_screen(std::ostringstream& frame, int W, int target_height) const;
    bool cs_in_search()
        const; // the search bar holds "cs:" (searching the scripts)   // CTRL+RIGHT: the line with its command word or its title completed ("" = nothing to add; hints go to cli_reply_)
    bool cli_in_search() const;
    // The library pane while "/c:" or "/cs:" is typed: the command history with the replies / the matching scripts (app_panels.cpp)
    std::vector<std::string> build_cli_list_panel(int total_width, int height) const; // the search bar holds "c:" (CLI mode)
    mutable bool console_has_[3] = {true, true, true}; // which console panes are on screen (set while drawing)

    // --- cheatsheet overlay (HKeyCheatsheet) ----------------------------
    // Scroll position within the key table (the table is longer than a small terminal can show,
    // so the overlay scrolls instead of dropping rows). Mutable
    // because build_cheatsheet_screen() is const and clamps it against the
    // rows that actually fit as it draws.
    mutable int cheatsheet_scroll_ = 0;
    struct CheatState; // defined in app_state_cheat.h (only the files that use it include that)
    std::unique_ptr<CheatState> cheat_; // allocated in the constructor
    // Karaoke overlay (Mode::Karaoke, HKeyKaraoke = "k"): the lyrics of the
    // playing track filling the screen, the active line highlighted word by
    // word, with the karaoke braille art on the left (disk colours, a moving
    // colour wave like the radio's ON AIR sign). Playback keys keep working.
    void build_karaoke_screen(std::ostringstream& frame, int W, int H);
    bool karaoke_size_dirty_ = false; // lyrics size changed in the overlay: saved to config.txt when it closes
    std::chrono::steady_clock::time_point karaoke_flash_until_{}; // "[ lyrics size n / 5 ]" on the bottom border until then
    void build_cheatsheet_screen(std::ostringstream& frame, int W) const;

    // The Console and Settings overlays must always be exactly as tall as
    // the Browse-mode player view actually renders at right now -- not
    // just "whatever fits the terminal" (that's term_rows_, an upper
    // bound, not the target). Rebuilds the same panels Browse mode would
    // and sums their line counts, using the *current* list_visible_rows_
    // (itself already term_rows_-aware) for the list/queue panel's share,
    // so this always matches frame-for-frame regardless of which panels
    // are currently enabled/how tall lyrics or disk art are configured.
    int player_view_height(int w) const;

    // --- hotkey rebinding conflict check --------------------------------
    // Returns the action name already bound to key_str (excluding
    // except_action), or "" if key_str is free. Used by the Settings
    // Reference tab so rebinding a hotkey to a key another action already
    // owns is rejected instead of silently creating an overlap.
    std::string hotkey_conflict(const std::string& key_str, const std::string& except_action) const;
    // True when `key` (as read from the terminal) is the key currently bound to `action` -- for the places that have to
    // recognise a binding outside the Browse dispatch (a second press that closes an overlay, the meta editor).
    bool key_is(const char* action, int key) const;

    // --- autosave / session snapshot ------------------------------------
    // Consumed exactly once, right after a startup restore: the very
    // first launch_device_play_async() call for the restored track uses
    // this as its start position instead of 0.0, then zeroes it out so
    // every normal track change afterwards starts at 0 like always.
    double resume_start_sec_ = 0.0;
    // "Use mp4 audio for this song" changed while the song plays: the audio is loaded again and put in at the same time (reload_current_audio()).
    // No new play for the listening history, no new lyrics, the pause state stays.
    void reload_current_audio(bool windowed = false);
    // Shuffle plays every track of the list once before one comes twice (a "bag"), and Previous goes back through what was heard.
    ShuffleBag shuffle_bag_; // the tracks of this round that shuffle has chosen already
    std::vector<std::string> prev_trail_; // the tracks heard before this one, the last at the back
    bool prev_going_back_ = false; // the track that loads now is one Previous went back to: it does not go onto the trail
    std::string list_track_key(size_t i) const; // the key of entry i of the list that is shown (local: its path, online: its video id)
    int shuffle_pick_next(
        int len,
        int base); // an entry that was not chosen in this round; a new round when all were   // windowed: hold it a window at a time (a track longer than its file said)
    bool swap_pending_ = false, swap_paused_ = false, swap_repause_ = false;
    double swap_pos_ = 0.0;
    bool next_load_windowed_ = false; // the next load holds the track a window at a time and shows no length from the file (reload_current_audio())
    fs::path swap_path_;
    std::chrono::steady_clock::time_point last_autosave_at_;
    // Drives the indicator's brief "something just saved" animation --
    // ticks for kAutosavePulseSeconds after each save, then goes idle.
    std::chrono::steady_clock::time_point autosave_pulse_started_at_;
    bool autosave_pulse_active_ = false;
    static constexpr double kAutosavePulseSeconds = 1.2;
    SnapshotData build_snapshot() const;
    // Applies a loaded snapshot: queue, play_mode, mute/volume, and kicks
    // off loading the saved "now playing" track at resume_start_sec_.
    // Called once at startup, before the render loop starts.
    void restore_snapshot(const SnapshotData& snap);
    // Called every frame from run(); saves (and pulses the indicator)
    // once settings_.autosave_delay_sec has elapsed since the last save.
    void maybe_autosave();
    // Builds the little "•" (or configured glyph) indicator string for
    // the volume-bar row, honoring AutoSave/AutoSaveIndicator/
    // AutoSaveIndicatorType. Returns "" when there's no room or the
    // feature's fully off (see build_progress_panel()'s comment on why
    // that also collapses the gap rather than just hiding a char in it).
    std::string autosave_indicator_glyph() const;

    struct BulkState; // defined in app_state_bulk.h (only the files that use it include that)
    std::unique_ptr<BulkState> bulk_; // allocated in the constructor
    static constexpr int kBulkAddVisibleRows = 9; // preview list height cap -- this is what keeps the panel "tiny"
    using BulkAddResult = app_types::BulkAddResult;
    BulkAddResult pending_bulk_add_;
    void bulk_add_open(); // the bulk add panel (HKeyBulkAdd)
    void launch_bulk_add_async(const std::string& url);
    void poll_pending_bulk_add();
    void commit_bulk_add(bool all); // all=true -> every fetched track; all=false -> only starred ones
    static constexpr int kBulkAddPanelWidth = 62; // matches the reference design exactly
    std::vector<std::string> build_bulk_add_panel() const; // returns fixed-width, fixed-height lines for draw_floating_panel()

    // --- retry lyrics (HKeyRetryLyrics, 'l') ------------------------------
    // A manual override form: rather than instantly re-fetching with the
    // track's own metadata, this lets the person edit the title/artist
    // mousiki searches with and tack on edit-qualifier tags (slowed,
    // reverb, ...) -- for tracks whose auto-fetched lyrics are wrong or
    // missing because the real upload's title doesn't match what's
    // playing. Opens pre-filled from the current track's metadata_ (with
    // a best-effort "ft./feat." split out of the title into its own
    // field) rather than blank.
    enum class RLField {
        Source, // the list of lyrics versions at the top (embedded in the file / fetched / older fetches)
        Title,
        Artist,
        Ft,
        TypeReverb,
        TypeSlowed,
        TypeUltraSlowed,
        TypeSpedup,
        TypeRemix,
        TypeOther,
        RemixText,
        OtherText,
    };
    struct RlState; // defined in app_state_rl.h (only the files that use it include that)
    std::unique_ptr<RlState> rl_; // allocated in the constructor
    void rl_choose_version(); // SPACE on the list: that version is used from now on
    void rl_delete_version(); // after the y: removes the highlighted saved copy
    static constexpr int kRetryLyricsPanelWidth = 72; // wide enough for the legend on the bottom border
    // The fields actually navigable right now, in on-screen order --
    // RemixText/OtherText only appear in this list once their checkbox
    // is on, which is what makes them "dynamically available".
    void rl_open_from_current_track(); // pre-fill + reset state, called when 'l' opens the panel
    void rl_open_over_reader(); // ... over READ LYRICS (only for the track that plays)
    void rl_open_over_karaoke(); // ... over the karaoke screen
    void rl_close(); // back to the screen it was opened from
    void rl_submit(); // builds the override query and launches the fetch
    static std::string rl_owner(RLField f) {
        return "rl-" + std::to_string(static_cast<int>(f));
    } // edit_focus() owner of one field    // nullptr for checkbox fields
    std::vector<std::string> build_retry_lyrics_panel() const; // fixed-width, fixed-height lines for draw_floating_panel()

    // --- async track loading ---
    using PendingLoad = app_types::PendingLoad;
    using GapJob = app_types::GapJob;
    using LoadJob = app_types::LoadJob;
    std::thread load_thread_;
    std::mutex load_mutex_;
    std::atomic<bool> load_ready_{false};
    std::atomic<bool> load_in_progress_{false};
    std::atomic<int> load_stage_{0};
    std::chrono::steady_clock::time_point load_started_at_;

    // Every Player call (play/stop/seek/volume/...) funnels through one
    // persistent thread that lives for the whole app session, rather than a
    // fresh std::thread per track switch. On Windows this is load-bearing,
    // not just tidy: WASAPI's underlying COM objects are apartment-affine
    // to the thread that created them, and the old per-track-thread design
    // meant track 2's play() call -- which starts by tearing down track 1's
    // device -- ran on a *different* OS thread than the one that created
    // that device. That mismatch is exactly why playback worked once and
    // then silently stopped starting on every subsequent switch. Routing
    // every device operation through one fixed thread removes the mismatch
    // outright, on every platform (Linux/PulseAudio never had this
    // constraint, but there's no downside to the safer design there either).
    //
    // player_mutex_ guards every call into player_ from either this worker
    // thread or the main thread (seek/volume/pause hotkeys, the shutdown
    // path's player_.stop()) -- Player's public methods were never
    // documented as safe to call concurrently from two threads, and with a
    // long-lived worker thread now genuinely overlapping the main loop for
    // the whole session (instead of a short-lived ad-hoc thread that mostly
    // wasn't), that latent race needed closing rather than just getting
    // more likely to bite.
    std::mutex player_mutex_;
    using DevicePlayRequest = app_types::DevicePlayRequest;
    struct DeviceState; // defined in app_state_device.h (only the files that use it include that)
    std::unique_ptr<DeviceState> device_; // allocated in the constructor
    void device_worker_loop(); // body of device_->worker_thread, runs for the app's whole session
    void start_device_worker(); // called once, from the constructor
    void launch_device_play_async();
    void device_run(const std::function<void()>& fn);
    void device_stop();

    PendingLoad pending_load_;
    void launch_load_async(fs::path local_path, std::string title, std::string artist, std::string location_label, bool is_local, std::string video_id);
    void load_job(const LoadJob& j); // the load itself (its own thread): probe, then the decode threads
    void load_publish(const LoadJob& j, PendingLoad pl);
    bool load_published(const LoadJob& j);
    void publish_waveform(const std::shared_ptr<GapJob>& gap, const StreamingPcm* owner, std::vector<float> envelope);
    void drop_stale_pending_waveform(const StreamingPcm* now);
    void poll_pending_load();

    // Gapless playback (Settings -> GENERAL -> AUDIO -> Gapless Playback; app_gapless.cpp). In the last seconds of a track the one that
    // follows is predicted the way advance_track() will pick it, loaded ahead (decoded at the rate the device runs at) and handed to the
    // player, which goes on into it at the exact sample where the first one ends. advance_track() then runs as at any end of a track and
    // picks that very track; launch_load_async() takes the preloaded one instead of loading it again and poll_pending_load() starts no
    // device. Whatever changes the prediction meanwhile (the queue, the play mode, another track) takes the preload back.
    struct GapTarget {
        std::string path, title;
        bool loop = false;
    };
    struct GaplessState {
        int phase = 0; // 0 nothing yet, 1 loading the next track, 2 handed to the player, 3 not gapless (this track)
        std::string key; // the prediction it was made for (path, "|loop" for a repeat)
        std::string path; // the next track's file
        const StreamingPcm* for_pcm = nullptr; // the track that plays, that it was made for
        std::shared_ptr<GapJob> job;
        std::chrono::steady_clock::time_point next_check{};
        int shuffle_pick = -1; // shuffle: the random pick for the next track, made early and kept for play_relative_random()
        std::string shuffle_path;
        bool switched = false; // the player went on into it: launch_load_async() / advance_track() take it from here
        std::shared_ptr<GapJob> switched_job, taken_job;
        int switches = 0; // (count, for the console log and the tests)
        std::string last_why; // why the last one was not gapless (console log)
    };
    GaplessState gap_;
    bool gapless_predict(GapTarget& t);
    void gapless_tick();
    int gapless_mode() const; // Gapless Playback including what a crossfade needs
    void apply_fade_options(); // AUDIO FADE OPTIONS to the player (not in the audio book player)
    void gapless_cancel();
    void gapless_on_switch();
    std::string gapless_album_mismatch(const LoadJob& j, const TrackMetadata& next, const fs::path& next_path, int next_rate, const fs::path& decode_from);
    bool history_force_complete_ = false; // the play that ends now was heard to its last sample (a gapless change: finished() is already reset)
    static void write_load_timing_log(const std::string& title, bool is_local, double t_resolve, double t_probe, double t_total, const std::string& error);

    std::vector<float> pending_waveform_envelope_;
    const StreamingPcm* pending_waveform_for_ = nullptr; // the track pending_waveform_envelope_ was made for
    void poll_pending_waveform();

    std::vector<OnlineResult> pending_search_results_;
    void launch_search_async(const std::string& query, int source = 0); // 0 YouTube, 1 SoundCloud, 2 Bandcamp
    int last_online_source_ = 0; // the source of the last online search (the search box shows /y:, /sc: or /b:)
    void poll_pending_search();

    // --- settings panel (6 tabs: Colors, On/Off, Animation, Paths, Reference, About App) ---
    // Rendering uses absolute cursor positioning (\x1b[y;xH) rather than building padded strings
    // line by line: each field is placed where it belongs, so a wrong width on one row cannot shift
    // the escape sequences of the next one.
    Settings& settings_;
    // The Settings screen: where the cursor is, the rows the tabs list, the unsaved flag, the question before leaving, the search,
    // the undo of key changes -- and the rules of moving around it (settings_screen.h). App keeps the values, the drawing, the keys.
    SettingsScreen sscreen_;
    static constexpr int kSettingsTabCount = SettingsScreen::kTabCount;
    using SetHit = SettingsScreen::SetHit; // (the search of the Settings screen: app_settings_search.cpp)
    using SettingsSearch = SettingsScreen::Search;
    void settings_search_open();
    void settings_search_close(bool keep);
    void settings_search_key(int key);
    void settings_search_follow(); // the cursor of the screen goes to the selected result
    std::vector<SetHit> settings_search_build_index();
    void settings_search_paint(std::ostringstream& frame, int W, int MAX_Y, const std::function<std::string(int)>& B) const;
    // REFERENCE tab: the last 5 key changes can be undone with CTRL+SHIFT+u (sscreen_.key_undo).
    void ref_undo_push(int row);
    void ref_undo_pop();
    void ref_reset_keys(int row); // row 0: every key, else that one row (1-based like sscreen_.row)
    std::string color_edit_buffer_; // live text while mode_==ColorEdit

    // --- caret / selection for the single-line text fields ----------------
    // Two BYTE offsets into whichever field is being edited right now:
    // edit_caret_ is where the next typed byte lands, edit_anchor_ is the
    // other end of the selection (equal to the caret when there is none, so
    // `caret != anchor` IS the selection test). Byte offsets, but every
    // movement is quantised to UTF-8 codepoint boundaries (see le_*() in
    // app.cpp), so a multi-byte character is never split in half.
    //
    // The pair is shared by every editor in the app, one at a time:
    // Mode::ColorEdit's buffer, the meta editor's field editor, and the
    // search/filter boxes (the main UI's "/", the meta editor's Search line,
    // the playlist editor's name/library boxes and the playlist list's
    // search). edit_owner_ tags the string the offsets were last clamped
    // against, so switching to another field -- or another row, or the 'r'
    // resort reordering the list -- retargets the caret instead of leaving
    // it pointing into a different string. edit_focus() (app.cpp) is the one
    // place that does the retarget.
    size_t edit_caret_ = 0;
    size_t edit_anchor_ = 0;
    std::string edit_owner_;
    void edit_focus(const std::string& owner, const std::string& text);
    // "Is this text box in use?" -- the rule that lets plain Left/Right switch
    // the tabs of the playlist editor and the meta editor while still being
    // the caret keys of their text boxes. A box becomes engaged with the first
    // key typed / edited into it (text_engage(), with the same owner name
    // edit_focus() uses); from then on Left/Right move the caret. ESC, TAB,
    // ENTER or a tab switch disengage it, and Left/Right switch tabs again.
    std::string engaged_owner_;
    bool text_engaged(const std::string& owner) const { return !owner.empty() && engaged_owner_ == owner; }
    void text_engage(const std::string& owner) { engaged_owner_ = owner; }
    void text_disengage() { engaged_owner_.clear(); }
    // Returns the current value of (tab, row, col) as plain text, for
    // display and as the starting buffer when editing.
    // Returns a pointer to the color field for (row, col) on the Colors
    // tab (tab 0), or nullptr if that row/col isn't a real cell.
    std::string* color_field_ptr(int row, int col);
    std::string settings_get_value(int row, int col) const;
    // (its parts and those of settings_options_for(), one per area: nothing for a row of another area)
    std::optional<std::string> settings_value_views(int vid, int row) const;
    std::optional<std::string> settings_value_video(int vid) const;
    std::optional<std::string> settings_value_milkdrop(int vid) const;
    std::optional<std::vector<std::string>> settings_options_views(int oid) const;
    std::optional<std::vector<std::string>> settings_options_video(int oid) const;
    std::optional<std::vector<std::string>> settings_options_milkdrop(int oid) const;
    // Commits color_edit_buffer_ into (sscreen_.tab, sscreen_.row,
    // sscreen_.col). Colors are clamped/validated as a 0-255 code;
    // everything else is stored close to verbatim.
    void settings_commit_edit();
    void settings_commit_edit_impl();
    // (its parts: app_settings.cpp)
    bool settings_commit_typed(int id, const std::string& v, const std::string& buf);
    bool settings_commit_visual_words(int id, const std::string& v, const std::string& buf);
    bool settings_commit_video_words(int id, const std::string& v, const std::string& buf);
    bool settings_commit_views(int id, const std::string& v, const std::string& buf);
    bool settings_commit_words(int id, const std::string& v, const std::string& buf);
    void settings_commit_switch(int id, const std::string& v, bool is_true);
    void settings_commit_path(const std::string& buf);
    void lyrics_view_nudge(); // fetch the lyrics of the playing track (the lyrics view has just been switched on)

    std::string peek_frame_;
    int peek_sel_ = -1, peek_cols_ = 0, peek_rows_ = 0;
    bool theme_autosave_custom(); // colours that match no theme are saved as the theme "Last custom" (before another theme replaces them)
    int theme_current_index() const; // index of the theme settings_ matches exactly, or -1 (custom)
    void theme_open_picker();
    void theme_open_creator(bool edit_current = false);
    void theme_try_save();
    void theme_save_new();
    void theme_delete_selected();
    void theme_open_export();
    void theme_open_import();
    void theme_import_files(const std::vector<std::filesystem::path>& files);
    void handle_theme_key(int key);
    void theme_key_export(int key); // (its parts: EXPORT THEME, IMPORT THEMES, the THEME list and its templates, CREATE THEME)
    void theme_key_import(int key);
    void theme_key_list(int key);
    void theme_key_create(int key);
    void build_theme_screen(std::ostringstream& frame, int W, int player_h) const;
    // Left/Right quick-cycle for rows with a fixed set of options (bools,
    // enums). No-op for rows that don't have one (colors, hotkeys) --
    // those are Enter-to-type only.
    void settings_cycle(int dir);
    void settings_cycle_status_views(int id, const std::string& note);
    void settings_cycle_status_video(int id, const std::string& note);
    void settings_cycle_status_other(int id); // (the status line after the step, by area)
    std::vector<std::string> settings_options_for(int tab, int row) const;
    // The rows of the GENERAL and ANIMA/VIZ tabs that are described by the table of app_settings_rows.cpp (switches, picks from a
    // list of words, percentages): one entry there says what the row shows, which values it offers, what a change sets in motion
    // and what the status line says afterwards. Each function returns false for a row the table does not describe; the code of
    // app_settings.cpp handles those (rows with rules of their own).
    struct SettingsRowDef;
    static const SettingsRowDef* settings_row_def(int id);
    bool settings_row_value(int id, std::string& out) const;
    bool settings_row_options(int id, std::vector<std::string>& out) const;
    bool settings_row_commit(int id, const std::string& lower_value);
    bool settings_row_status(int id, const std::string& note);
    bool settings_row_is_pick(int tab, int row) const; // a switch / pick from words: ENTER changes it (no input field)
    int settings_max_row() const; // last valid row index for the current tab
    int settings_tab_first_line(int W, int visible) const; // first layout line shown on tab 1 / 2 (scrolling)
    // Every overlay sizes itself from term_rows_ directly.
    void build_settings_screen(std::ostringstream& frame, int W, int player_h) const;
    struct SettingsPaint; // (app_settings.cpp) what the tab functions of the settings screen share
    void settings_tab_colors(SettingsPaint& c) const;
    void settings_tab_general(SettingsPaint& c) const;
    void settings_tab_paths(SettingsPaint& c) const;
    void settings_tab_reference(SettingsPaint& c) const;
    void settings_tab_about(SettingsPaint& c) const;
    // The preview box right of the rows of GENERAL / ANIMA/VIZ: a live example of the highlighted option only (settings_preview.cpp)
    void settings_preview_draw(std::ostringstream& frame, int W, int MAX_Y, int tab, const std::function<std::string(int)>& border_at) const;
    // (its previews, one function each: settings_preview.cpp; PvDraw holds the locals of settings_preview_draw() they work with)
    struct PvDraw;
    void pv_draw_lyrics(PvDraw& d) const;
    void pv_draw_disk_cover(PvDraw& d) const;
    void pv_draw_volume(PvDraw& d) const;
    void pv_draw_bars(PvDraw& d) const;
    void pv_draw_wave(PvDraw& d) const;
    void pv_draw_scope(PvDraw& d) const;
    void pv_draw_spectro(PvDraw& d) const;
    void pv_draw_sphere(PvDraw& d) const;
    void pv_draw_translit(PvDraw& d) const;
    void pv_draw_emoji(PvDraw& d) const;
    void pv_draw_video(PvDraw& d) const;
    void pv_draw_desc(PvDraw& d) const;
    void pv_draw_playback(PvDraw& d) const;
    void pv_draw_marquee(PvDraw& d) const;
    void pv_draw_pane(PvDraw& d) const;
    void pv_draw_clap(PvDraw& d) const;
    // (and the parts around them: the MilkDrop preset that follows the row, the sound of the signal previews, the box, the live previews,
    // the sample video's picture; the kinds are settings_preview.cpp's PvKind)
    int pv_milkdrop_follow(int id, int kind, int shown) const;
    void pv_feed_signal(int kind, std::vector<float>& lr) const;
    void pv_draw_frame(PvDraw& d, int top, int bottom) const;
    void pv_fill_live(PvDraw& d, int inner_x, int top) const;
    void pv_place_video(PvDraw& d, int col, int row) const;
    mutable std::shared_ptr<struct SettingsPreviewState> pv_;
    void handle_settings_key(int key);
    void remote_overlay_key(int key); // (handle_settings_key's parts: the REMOTE APP overlay, the screen's keys, the rows' keys)
    bool settings_key_screen(int key);
    void settings_key_move(int key);
    // (its parts: app_settings.cpp)
    bool settings_key_milkdrop_rows(int key);
    void settings_key_leave_prompt(int key);
    bool settings_key_action_rows(int key);
    void settings_key_edit_field(int key);
    void settings_key_edit_commit(); // (its parts: ENTER, the length limit, the other keys)
    int settings_edit_limit() const;
    void settings_key_edit_text(int key);
    void settings_key_enter();

    // --- PATHS tab (tab 3) --------------------------------------------------
    // The LOCAL PATH, DOWNLOAD PATH and PLAYLIST PATH sections (they used
    // to live on the GENERAL tab, which is now a plain list of toggles). Two
    // of them are editable path lists, each introduced by a section header
    // and ending in a "+ new path" row.
    // Headers are painted but never selectable, so this struct maps the
    // flat selectable index the arrow keys walk (sscreen_.row) onto the
    // display row actually drawn on screen. Both the renderer and the
    // ColorEdit cursor placement go through it (via path_display_row()), so
    // they can never disagree on where a row landed. The selectable rows
    // are numbered 0 .. path_row_count()-1.
    using PathRow = app_types::PathRow;
    // Every display row of the path section, in paint order, with `sel`
    // assigned over the selectable ones. Always at least one path row per
    // list even while the underlying vector is empty (an unset path is
    // shown as an empty field rather than as no field at all).
    std::vector<PathRow> build_path_rows() const;
    // The row backing the given selectable row; its `sel` field is -1 when
    // the index is out of range.
    PathRow path_row(int selectable_row) const;
    // Number of selectable path rows (everything but the headers).
    int path_row_count() const;
    // Maps a selectable PATHS row to the display line it is drawn on,
    // headers and spacers included.
    int path_display_row(int selectable_row) const;
    int path_display_total() const;
    // True when the given selectable PATHS row edits free text -- a path
    // row rather than a "+ new path" button -- since those need far more
    // characters than a hotkey field does. Drives the edit-buffer length
    // limit.
    bool path_row_is_text(int selectable_row) const;
    // Maps a selectable REFERENCE row (hotkey or font-map row) to the
    // display line it is drawn on, headers and spacers included.
    int ref_display_row(int selectable_row) const;

    // Title shown for `path` in the (search-)lists. Honours
    // settings_.meta_only: metadata-only mode substitutes the embedded
    // title tag for the filename stem as soon as one has been resolved
    // for that file, and falls back to the filename when there is no tag
    // (or none resolved yet), so an untagged library still renders rows.
    std::string list_row_title(const fs::path& path, const std::string& filename_title) const;
    // Playlist LIBRARY/TRACKS panels have no separate Artist/Duration
    // columns and no "Show meta data only" toggle to pick one representation
    // over the other, so unlike list_row_title() above this always shows
    // both: the filename, plus the embedded title tag appended after it
    // once/if that tag has been resolved and actually differs from the
    // filename. Untagged or not-yet-resolved files just show the filename,
    // same as before.
    std::string playlist_row_label(const fs::path& path, const std::string& filename_title) const;
    // Shared marquee-scroll math used by the LOCAL AUDIO FILES pane and the
    // playlist LIBRARY/TRACKS panels: scrolls `text` within `width` columns
    // once it no longer fits, restarting from the beginning whenever
    // `row_idx` (the row currently being drawn) differs from whatever
    // `tracked_idx` last recorded -- so switching the hovered row always
    // resumes the animation from the start rather than mid-scroll. Returns
    // `text` truncated/padded to `width` unmodified when it already fits.
    std::string marquee_or_truncate(const std::string& text, int width, int row_idx, int& tracked_idx, std::chrono::steady_clock::time_point& since) const;

    // Scans the music folders again (LocalSource::scan()) and rebuilds local_view_. It runs when a
    // path is changed in the PATHS tab, so the change takes effect at once.
    void rescan_library();

    // Max row count per tab (set in build_settings_screen)


    // --- hotkey support ---
    // Resolves a key code from poll_key() to the hotkey action name.
    // Returns empty string if no match.
    std::string resolve_hotkey_action(int key) const;
    // Returns the key code that a hotkey string maps to for poll_key().
    static int hotkey_string_to_key(const std::string& s);

    // --- helpers ---
    void refresh_local_view();
    void update_live_search_preview();
    // The live list below the search box is made once per pass of the loop, not once per key: a paste, or keys that piled up while a frame took long, are one scan.
    void request_live_search_preview() { search_.preview_pending = true; }
    void flush_live_search_preview() {
        if (search_.preview_pending) {
            search_.preview_pending = false;
            update_live_search_preview();
        }
    }
    std::vector<LocalTrack> filter_and_rank_local(const std::string& query) const;
    std::vector<uint32_t> filter_and_rank_local_ids(const std::string& query) const;
    void apply_local_sort(std::vector<uint32_t>& ids) const;
    std::vector<LocalTrack> filter_and_rank_local_view(const std::string& query) const; // + folder filter
    std::vector<uint32_t> filter_and_rank_local_view_ids(const std::string& query) const; // the same, as positions in all_local_tracks_
    void resort_local_view_keep_selection(); // after Shift+N: re-sort, cursor stays on the same track
    static const char* sort_mode_name(int mode, bool meta_only);
    void submit_search();
    void start_local_track(const LocalTrack& track);
    void start_online_track(const OnlineResult& result);
    void play_selected();
    void play_relative(int delta);
    void play_relative_random();
    void advance_track();
    // Where the currently-playing track sits within *this list source's*
    // current view (local_view_ or online_view_, whichever list_source_
    // is showing), by identity match (path for local, video_id for
    // online) rather than by whatever row happens to be hovered. -1 if
    // nothing's playing, or what's playing came from a different source
    // than the one currently displayed (e.g. playing local while
    // browsing online results) -- there's no meaningful "relative to
    // current" position in that case. This is what play_relative() uses
    // instead of the hover cursor, so "next" always means "next after
    // what's actually playing", not "next after wherever you happen to
    // be looking".
    int current_track_list_index() const;
    // Takes the next item to play from queue_ -- it leaves the queue, or goes
    // to the back of it while the queue is locked -- honoring the current
    // play_mode: Shuffle picks a random queue item rather than strictly FIFO
    // order, Queue-then-stop (4) plays a locked queue through once (see
    // QueueItem::played). Shared by advance_track()
    // (auto-advance on finish) and the manual "n" key (explicit skip),
    // so both respect the queue exactly the same way. Caller must check
    // !queue_.empty() first.
    void play_next_from_queue(bool random = false); // random: any item of the queue (#), otherwise its order
    void play_queue_item(
        int idx,
        bool move_along = false); // start the queue item at idx (see play_next_from_queue); move_along: SHIFT+ENTER, the items in front of it go to the end
    // Single letter for the mode-indicator button after the search bar:
    // L=list, R=repeat, S=shuffle, Q=queue then stop, O=stop (play-and-stop
    // -- not "S", that's shuffle's letter already).
    char play_mode_letter() const;
    std::string play_mode_cell() const; // the cells in the play-mode box (" S ", " SQ ")
    int play_mode_box_w() const; // its width with the borders: 5, 6 with two letters
    bool queue_in_charge() const; // titles in the queue and a mode that follows the list: the box says LQ / SQ / Q
    void play_mode_poll(); // every frame: spell the mode out when it changed by itself
    std::string mode_seen_;
    bool queue_item_playing_ = false; // the track that plays came from the queue (list with an unlocked queue stops after it)
    std::string play_mode_label() const; // the mode spelled out
    std::string play_mode_flash_text() const; // ... while it is shown (2.5 s after a change), else empty
    std::chrono::steady_clock::time_point mode_flash_until_{};
    void queue_add_selected_impl(bool at_end);
    void queue_add_selected(); // "a": hovering track as NEXT (see qst_.next_run)
    void queue_remove_last();
    void queue_remove_hovering();
    // Shift+X (HKeyClearQueue): asks "Want to clear queue?" (Mode::ClearQueue,
    // a floating Yes/No panel like Bulk Add / Retry Lyrics) before queue_clear()
    // actually empties queue_. The default choice is No.
    void queue_clear();
    int clear_queue_choice_ = 1; // 0 = Yes, 1 = No
    // "q": "Really quit Mousiki?" (Mode::QuitConfirm), which also says when a file copy or a metadata fetch is still going on (both are picked up again
    // at the next start). y / ENTER on Yes quit, anything else stays.
    void quit_confirm_open();
    void quit_confirmed();
    void handle_quit_confirm_key(int key);
    std::vector<std::string> build_quit_panel() const;
    int quit_choice_ = 1; // 0 = Yes, 1 = No
    static constexpr int kQuitPanelWidth = 62;
    static constexpr int kClearQueuePanelWidth = 40;
    std::vector<std::string> build_clear_queue_panel() const;

    // "A newer version is out" (update_check.h): a small floating panel (Mode::UpdateNotice) shortly after the start,
    // [ESC] closes it, [o] opens the release page. It waits (update_pending_) until the main screen is showing.
    bool update_pending_ = false;
    std::string update_latest_, update_current_, update_url_;
    // The same panel for an old yt-dlp (ytdlp_update.h): update_kind_ 1, the sentence in update_note_; [u] updates it, [o] opens its releases page.
    int update_kind_ = 0;
    std::string update_note_;
    void ytdlp_answer(const std::string& msg); // a late answer of `update` / the panel: the status line, the log and the command line's list

    // Background tasks that are started and left to run (tags, lyrics, waveforms, translations ...): spawn_bg() starts them on
    // threads bg_ owns (task_owner.h), long loops stop early once bg_.stop_requested(), and wait_background() (main.cpp, at exit)
    // asks them to stop and joins them. A task that is still busy after that wait keeps the App alive until the process ends
    // (main.cpp leaves it), so no task can reach a destroyed App.
    TaskOwner bg_;
    template <class F> void spawn_bg(const char* what, F&& body); // app_internal.h
public:
    // Asks the background tasks to stop and waits up to `ms` for them; false when some are still running.
    bool wait_background(int ms);

private:
    // CHOOSE AUDIO DEVICE (src/app_audiodevice.cpp): a small floating panel (Mode::AudioDevice) with the sound outputs of this
    // computer; from Settings (GENERAL -> AUDIO, [ENTER]) it is drawn over the settings screen and ESC goes back there. The choice
    // is settings_.audio_device (config.txt AudioDevice=, "" = the system default); audio_device_apply() hands a changed value to
    // the player once per frame (adev_->applied = the value it has).
    static constexpr int kAudioDevicePanelWidth = 64;

    // MESSY LIBRARY? (src/app_libcheck.cpp): Settings -> GENERAL -> MESSY LIBRARY?. A report about the library (duplicates, per-track data of files that
    // are gone) and an overlay to clean up duplicates without ever deleting: the extra copies are only set aside, in a folder, after a typed confirmation.
    struct LcState;
    std::unique_ptr<LcState> lc_; // allocated in the constructor
    void libcheck_open(int page); // page 0: the report, 1: the duplicates
    void libcheck_close();
    void libcheck_key(int key);
    void libcheck_poll(); // every frame: takes the result of the background check
    void libcheck_start(); // (re)starts the background check
    void libcheck_orphans(); // the per-track data of files that are not there (lines for the report)
    void libcheck_write_report(); // the whole report as a .txt file
    void libcheck_set_aside(); // moves the marked files into the set-aside folder (after the typed confirmation)
    void libcheck_undo(); // puts the newest set-aside batch back
    void libcheck_rest(int group); // let the group rest / not rest
    std::vector<std::string> build_libcheck_panel(int W) const;
    struct AdevState; // defined in app_state_adev.h (only the files that use it include that)
    std::unique_ptr<AdevState> adev_; // allocated in the constructor

    // LISTEN (src/app_listen.cpp): another sound drives the visualisations while the player is paused.
    struct ListenState; // defined in app_state_listen.h
    std::unique_ptr<ListenState> listen_; // allocated in the constructor
    bool listening_ = false;
    int listen_viz_ = 0; // the visual in the field while listening (area_viz codes)
    bool listen_viz_possible(int viz) const;
    void listen_viz_step(int dir);
    bool listen_window_shown() const; // the picture of the listened window is on screen
    bool listen_window_waiting() const; // a new picture of it has arrived and is not shown yet
    bool listen_window_drawn_since(std::chrono::steady_clock::time_point t) const;
    bool listen_window_has_picture() const; // a window is listened to (not only a sound)
    std::string listen_source_name() const;
    void listen_window_to_extra_window(); // its newest picture into the extra video window (CTRL+E)
    bool listen_window_rows(std::vector<std::string>& rows, int W, int H, int abs_col, int abs_row, bool second_slot, bool trim_right) const;
    void listen_window_full_toggle();
    void listen_window_fx_step(int dir); // the next / previous Video Effect for the listened window's picture
    void listen_open();
    void listen_start(const CaptureSource& src);
    void listen_stop(bool resume);
    void listen_tick();
    void listen_key(int key);
    std::vector<std::string> build_listen_panel() const;
    std::string audio_device_label() const; // "System Default" or the chosen name (Settings row, status line)
    void audio_device_open(bool from_settings);
    void audio_device_close();
    void audio_device_key(int key);
    void audio_device_apply();
    std::vector<std::string> build_audio_device_panel() const;
    static constexpr int kUpdatePanelWidth = 56;
    std::vector<std::string> build_update_panel() const;

    // Shift+O (HKeyOscMenu): small overlay (Mode::OsciMenu) to tune the
    // oscilloscope's afterglow / dot threshold / tail brightness live. It is
    // a small centred floating panel (draw_floating_panel()), which leaves
    // the scope on the right of the top panel visible while it is adjusted.
    // Up/Down pick a row, Left/Right change it, R resets, ESC / Shift+O close
    // (and save the values to config.txt).
    int osci_menu_row_ = 0;
    // Shift+9 (HKeyScopeWindow): the oscilloscope in its own window (src/scope_window.h). scope_window_sync() runs
    // every frame: it sends the current scope settings / colours / title and notices a window closed from its side.
    bool scope_win_on_ = false;
    // HKeyMilkdropWindow (";" / "|"): the MilkDrop pictures in their own window (the engine stays here, the pictures go through the pipe); while it is
    // open the terminal shows a note instead of the pictures. milkdrop_window_sync() runs every frame like the others.
    mutable bool milkdrop_win_on_ = false;
    // spectro_: the `spectro_*` data of this feature, grouped (they were 6 loose members of App)
    struct SpectroState {
        // Spectrogram (src/spectrogram.h): the third lyrics-area visual (LyricViz=spectro), SHIFT+i options overlay
        // (Mode::SpectroMenu), SHIFT+u full screen. area = where this frame put the picture (row, col, cols, rows,
        // 0-based; row -1 = no picture), used = a spectrogram was drawn this frame (else the feed is switched off).
        mutable bool used = false;
        // since when no spectrogram has been on screen (spectro_keep_analysing() in app.cpp gives the memory of its analysis back after ten seconds)
        std::chrono::steady_clock::time_point hidden_since{};
        mutable int area[4] = {-1, 0, 0, 0};
        SpectroGfx gfx;
        bool full = false;
        int menu_row = 0;
        // SHIFT+8 (HKeySpectroWindow): the spectrogram in its own window, the same way as the scope window.
        bool win_on = false;
    };
    SpectroState spectro_;
    // The spectrogram of the Settings preview box (settings_preview.cpp) as a picture: where this frame put it, its settings, its own picture state
    mutable int pv_spectro_area_[4] = {-1, 0, 0, 0};
    mutable bool pv_cover_pic_ = false; // the Settings cover preview is a picture this frame (the only picture the Settings screen may show)
    mutable SpectroSettings pv_spectro_set_;
    SpectroGfx pv_spectro_gfx_;
    void settings_preview_end() const; // the MilkDrop preset of the preview is put back
    void settings_preview_set_prev(const std::string& preset) const; // a new Default Preset was chosen: it is what comes back when the preview ends
    SpectroAnalyzer* settings_preview_spectro() const; // nullptr until a preview was drawn
    // SHIFT+0: the big oscilloscope overlay (YT left, XY right). Each picture has its own scope (own phosphor buffer) fed from
    // scope_; SHIFT+a toggles the grid, SHIFT+v the axis values, SHIFT+c asks for its colour (the digits typed so far are in scope_big_color_buf_).
    bool scope_big_ = false;
    bool scope_big_color_edit_ = false;
    bool scope_metrics_open_ = false; // SHIFT+p inside it: the window for the grid metrics (units, divisions, measurements)
    int scope_metrics_row_ = 0;
    std::string scope_big_color_buf_;
    mutable OscilloscopeVisualizer scope_big_xy_, scope_big_yt_;
    std::string build_scope_big(int W, const char* clear_prefix) const;
    std::vector<std::string> build_scope_color_panel() const; // the small window SHIFT+c opens
    static constexpr int kScopeColorPanelWidth = 48;
    std::vector<std::string> build_scope_metrics_panel() const; // the window SHIFT+p opens
    static constexpr int kScopeMetricsPanelWidth = 52;
    bool scope_big_key(int key); // keys of the overlay itself; true = used
    static constexpr int kSpectroMenuPanelWidth = 52;
    std::vector<std::string> build_spectro_menu_panel() const;
    std::string build_spectro_full(int W, const char* clear_prefix) const;
    void spectro_menu_adjust(int dir);
    // The Chladni figures: options overlay (HKeyChladniMenu), full screen (HKeyChladniFull) and the extra window (HKeyChladniWindow, app_chladni.cpp).
    static constexpr int kChladniMenuPanelWidth = 52;
    int chladni_menu_row_ = 1;
    bool chladni_full_ = false;
    bool chladni_only_ = false; // [f] in the Chladni full screen: the picture alone over the whole window (no border, legend or title); not kept
    std::vector<std::string> build_chladni_menu_panel() const;
    std::string build_chladni_full(int W, const char* clear_prefix) const;
    std::vector<std::string> chladni_braille_rows(int cols, int rows, double dt) const;
    void chladni_menu_adjust(int dir);
    void handle_chladni_menu_key(int key);
    bool chladni_full_key(int key); // keys of the full screen; true = used
    void chladni_window_toggle();
    void video_window_toggle(); // HKeyVideoExtraWindow: the video of the playing track in its own window
    void video_window_sync(bool check_alive = true); // every frame while it is open: the title, the newest picture to the window
    mutable bool video_win_on_ = false; // the video is in its own window (the screen shows a note)
    mutable std::shared_ptr<VideoWinWorker> video_wk_;
    mutable std::string video_win_title_;
    void chladni_window_sync(bool check_alive = true);
    size_t frame_main_len_ = std::string::npos; // render_frame(): end of the main screen's lines (the overlays follow)
    void scope_window_toggle();
    void scope_window_sync(bool check_alive = true);
    void spectro_window_toggle();
    bool spectro_keep_analysing(bool on_screen); // the spectrogram's analysis runs this frame? (also gives its memory back after ten hidden seconds)
    void spectro_window_sync(bool check_alive = true);
    void milkdrop_window_toggle();
    void milkdrop_window_sync(bool check_alive = true);
    std::string enforce_visual_switches(int changed = -1); // returns what it changed, for the status line
    static constexpr int kOsciMenuPanelWidth = 50; // just wide enough for the key legend
    std::vector<std::string> build_osci_menu_panel() const;
    void osci_menu_adjust(int dir);
    // Shift+V (HKeyNormMenu): the loudness normalisation overlay
    // (Mode::NormMenu), built on the same small centred floating panel as
    // the oscilloscope overlay above. Rows: Normalize (on/off), Target level
    // (LUFS) and Max boost (dB) -- the three values behind NormalizeVolume /
    // NormalizeTargetLufs / NormalizeMaxBoostDb in config.txt. Every change
    // is pushed into the player immediately (it glides to the new gain within
    // about a second), so what you adjust is what you hear; a live line shows
    // the playing track's measured loudness and the gain being applied.
    // Up/Down pick a row, Left/Right change it (on the first row they flip
    // on/off), SPACE or the toggle key (HKeyToggleNormalize) switches
    // normalisation on/off from any row, R resets target and boost to their
    // defaults, ESC / Shift+V close (and save the values to config.txt).
    // SHIFT+y (HKeyBarsMenu): the options of the spectrum bars (style, the Hi-Fi rows, motion). It sits UNDER the upper pane, so the bars stay visible.
    int bars_menu_row_ = 0;
    mutable int bars_menu_scroll_ = 0; // the first row shown when the overlay has more rows than the room under the upper pane (scroll bar)
    static constexpr int kBarsMenuPanelWidth = 54;
    std::vector<int> bars_menu_rows() const;
    std::vector<std::string> build_bars_menu_panel(int main_w) const; // main_w: the width of the main screen (the height of the upper pane depends on it)
    void bars_menu_adjust(int dir);
    int norm_menu_row_ = 0;
    static constexpr int kNormMenuPanelWidth = 54; // wide enough for the key legend in the bottom border
    std::vector<std::string> build_norm_menu_panel() const;
    void norm_menu_adjust(int dir);
    void norm_apply(); // pushes settings_ -> player_
    std::unique_ptr<SleepTimer> sleep_; // the sleep timer's state and rules (sleep_timer.h) -- allocated in the constructor
    static constexpr int kSleepTimerPanelWidth = 44;
    std::vector<std::string> build_sleep_timer_panel() const;
    void sleep_timer_apply(int row); // row of the menu: 0..4 minutes, 5 stop after song, 6 fade out (toggle), 7 off
    void sleep_timer_cancel();
    void sleep_timer_tick(); // once per frame
    // ^ (HKeyCreator): the creator overlay (Mode::Creator). Turns a text or a picture into a WAV file -- either
    // oscilloscope music (left = x, right = y, the XY scope draws the picture) or a spectrogram sound (the picture is
    // the spectrogram, played as notes of a scale) -- saves it in <music folder>/creator and plays it. The work is
    // done by creator.h; this is only the panel. The settings of the panel are kept until Mousiki is closed.
    static constexpr int kCreatorPanelWidth = 62;
    std::unique_ptr<CreatorState> creator_; // the creator overlay's state (src/creator_state.h) -- allocated in the constructor
    std::vector<int> creator_rows() const; // the row ids on the screen for the current mode
    bool creator_on_text_field() const;
    std::vector<std::string> build_creator_panel() const;
    // The preview that opens after "Create": a full-screen picture of what the file draws (the XY scope in music mode, or the
    // spectrogram) that loops until ESC. It has its own scope / spectrogram and its own settings (creator_->spectro_set, the
    // parameters in build_creator_preview()), so the SHIFT+o / SHIFT+i settings are neither used nor changed. The pictures
    // are made from the samples of the file itself, in step with the player's position.
    // The microphone preview: the same big overlay, but the pictures are made from the live microphone and ENTER records it.
    void creator_live_start();
    void creator_live_tick();
    void creator_record_toggle();
    void creator_record_save();
    void creator_preview_open();
    void creator_remember_previous();
    void creator_resume_tick(); // once per frame: restarts that song as soon as the player is free
    void creator_preview_close(); // stops the playback and the loop
    void creator_preview_loop(); // the file ended: play it again
    void creator_preview_tick(); // once per frame: feeds the pictures
    void creator_preview_key(int key);
    std::string build_creator_preview(int W, const char* clear_prefix) const;
    void creator_key(int key);
    bool creator_load(); // (re)loads the picture when the source changed; false = nothing to work with
    void creator_render_and_play();
    fs::path creator_dir() const; // <first music folder>/creator
    bool creator_dir_prepare(); // creates it and marks it so the library scan skips it; true = it was not marked before
    void creator_list_refresh();
    void creator_open_file(const fs::path& wav); // plays a created file and opens its preview
    void lyrics_edit_open_over_reader(); // ... over the READ LYRICS overlay (only for the track that plays)
    void lyrics_edit_open_over_karaoke(); // the lyrics timing overlay over the karaoke screen
    void karaoke_ensure_lyrics(); // the karaoke overlay fetches the lyrics itself when the engine is off
    struct WizardState; // defined in app_state_wizard.h (only the files that use it include that)
    std::unique_ptr<WizardState> wizard_; // allocated in the constructor
    void wizard_open();
    void wizard_close();
    bool wizard_allowed_over_mode() const; // false while a text field has the keyboard
    void build_wizard_screen(std::ostringstream& frame, int W);
    // CTRL+L (kKeyCtrlL, fixed key): READ LYRICS (Mode::ReadLyrics), a full-screen reader for the saved lyrics of the
    // playing (else the hovered) track. The top pane is ONE scrollable line with the lyrics files of the track
    // (embedded / fetched / older copies, LEFT / RIGHT choose), below it the plain lyrics without timestamps
    // (UP / DOWN / SPACE / b / HOME / END scroll). `t` translates non-English lyrics into English
    // (scripts/translate_lyrics.py, in the background): the translation is saved in lyrics/translations/ and shown in
    // "( )" right below each original line; `t` again hides it, `r` translates anew.
    void readlyrics_play(); // [p]: start this track, else pause / resume it
    bool readlyrics_track_plays() const; // the track of the reader is the loaded one
    bool readlyrics_reader_working() const; // the kanji reader can still answer (it is on, not broken)
    std::vector<std::string> build_readlyrics_export_panel() const;
    void readlyrics_export_key(int key);
    int readlyrics_export_choices(std::vector<int>& flags, std::vector<std::string>& names) const; // what can be chosen now
    fs::path readlyrics_export_dir() const; // <lyrics folder>/export
    fs::path readlyrics_export_file(int flags) const; // the file an export with these contents goes to
    void readlyrics_export_do();
    std::vector<std::string> build_readlyrics_options_panel() const;
    void readlyrics_options_key(int key);
    // The running translation: what it was asked for and which lyrics it belongs to.
    std::unique_ptr<ReadLyricsState> rd_; // the READ LYRICS reader (src/readlyrics_state.h) -- allocated in the constructor
    fs::path translate_script_; // scripts/translate_lyrics.py

    void readlyrics_open();
    void readlyrics_close();
    void readlyrics_load_version(); // reads the chosen file (and its saved translation)
    void readlyrics_refresh_translations(const std::string& prefer_to,
                                         const std::string& prefer_svc = std::string()); // re-reads the saved translations of the chosen file
    void readlyrics_select_translation(int index);
    void readlyrics_toggle_translations(); // SHIFT+t: show / next translation / hide
    void readlyrics_delete_translation();
    void readlyrics_translate(); // ENTER in the translate overlay
    void readlyrics_poll(); // once per frame: takes a finished translation over
    void handle_readlyrics_key(int key);
    // CTRL+s in READ LYRICS: a search over EVERY lyrics file (by file name) in the lyrics folders of the library, as an
    // alternative to the lyrics of the current track. ENTER shows the chosen file in the reader (it is read like a
    // track's own lyrics, translations included); the reader is opened for the playing track again with CTRL+L.
    // (LyricsFileHit: see readlyrics_state.h)
    void readlyrics_search_open();
    void readlyrics_search_rebuild();
    void readlyrics_search_key(int key);
    void readlyrics_show_file(const LyricsFileHit& hit);
    // "Add manually" ([a] / CTRL+n): assigns a .lrc / .txt file to a track by hand. Two search panes: the lyrics files
    // (every lyrics folder of the library, subfolders included, or a path typed in) and the tracks of the library, whose
    // first entry is always the current track. TAB changes the pane, ENTER assigns.
    void readlyrics_add_open(); // in READ LYRICS
    void readlyrics_add_open_from_playing(); // from the re-fetch form and the karaoke screen: the reader opens for the playing track, with the overlay open
    void readlyrics_add_rebuild();
    void readlyrics_add_key(int key);
    void readlyrics_add_do();
    void readlyrics_add_clear(); // [c]: clear the locked lyrics file and track
    void readlyrics_add_unassign(); // DEL in the overlay: takes the manually added lyrics of the chosen track out of use
    fs::path readlyrics_add_target() const; // the track chosen in the lower list
    void readlyrics_add_lock_refresh(); // re-reads rd_->add_lock_info / rd_->add_manual of the locked track
    // The search of both lists: the strings that are compared are made once, and a query that only adds letters to the one before
    // looks through the matches of the one before, not through the whole library again (a keystroke costs the size of the result).
    int readlyrics_add_list_rows() const; // rows of the result lists (the same for both)
    static std::string readlyrics_add_track_text(const LocalTrack& t); // "folder - title" (just the title when the folder says nothing)
    std::string readlyrics_add_track_label(int idx) const;
    std::vector<std::string> build_readlyrics_add_panel(int W) const;
    std::vector<std::string> build_readlyrics_add_legend(int W) const; // the key legend under the panel: a small tree table, as in READ LYRICS
    static constexpr int kAddLegendRows = 4;
    // --- READ LYRICS, [SHIFT+e]: edit a translation by hand / write a new one from scratch ("Manual Translation")
    void readlyrics_te_open();
    void readlyrics_create_translation(); // SHIFT+c: an empty translation file for the chosen lyrics file
    void readlyrics_te_key(int key);
    bool readlyrics_te_save();
    void readlyrics_te_step(int dir); // to the next / previous line that has an original text
    int readlyrics_te_body_rows() const;
    bool readlyrics_te_blank(size_t i) const;
    std::vector<std::string> build_readlyrics_te_panel(int W) const;
    std::vector<std::string> build_readlyrics_te_legend(int W) const;
    static constexpr int kTeLegendRows = 5;
    std::vector<std::string> build_readlyrics_search_panel() const;
    void build_readlyrics_screen(std::ostringstream& frame, int W, int target_height);
    static constexpr int kLyricsEditPanelWidth = 60;
    void lyrics_edit_open();
    void lyrics_edit_close(); // back to the main screen
    std::vector<std::string> build_lyrics_edit_panel() const;
    std::unique_ptr<EqEditor> eq_; // the equaliser overlay's state and preset rules (eq_editor.h) -- allocated in the constructor
    static constexpr int kEqPanelWidth = 58;
    std::vector<std::string> build_eq_panel() const;
    void eq_open();
    void eq_apply(); // pushes settings_ -> player_
    void eq_set_gain(int band, float db);
    void eq_select_preset(int dir); // dir = +1 next, -1 previous
    int eq_preset_count() const; // built-in presets + custom presets
    const EqGains& eq_preset_gains(int index) const;
    std::string eq_preset_name(int index) const;
    int eq_current_preset() const; // unified index whose gains match the sliders, or -1 (Custom)
    void eq_begin_naming(); // S
    void eq_commit_name(); // ENTER in the prompt
    void eq_delete_custom(bool confirmed); // DEL / X
    void queue_move_hovering(int dir); // dir=-1 up, +1 down
    void clamp_queue_selected();
    void queue_reveal(int idx); // scroll the queue so that this entry is visible (after adding tracks)
    void handle_key(int key);
    void handle_browse_key(int key);
    bool browse_open_key(const std::string& action, int key, int lookup_key, size_t list_len);
    bool browse_nav_queue_key(const std::string& action, int key, int lookup_key, size_t list_len);
    bool browse_playback_key(const std::string& action, int key, int lookup_key, size_t list_len);
    bool browse_queue_misc_key(const std::string& action, int key, int lookup_key, size_t list_len);
    bool browse_rest_key(const std::string& action, int key, int lookup_key, size_t list_len);
    void handle_console_key(int key);
    void handle_update_notice_key(int key);
    void handle_qtp_key(int key);
    void handle_clear_queue_key(int key);
    void handle_spectro_menu_key(int key);
    void handle_osci_menu_key(int key);
    void handle_bars_menu_key(int key);
    void handle_norm_menu_key(int key);
    void handle_lyrics_edit_key(int key);
    void handle_sleep_timer_key(int key);
    void handle_equalizer_key(int key);
    void handle_karaoke_key(int key);
    void handle_cheatsheet_key(int key);
    void handle_wizard_key(int key);
    void handle_bulk_add_key(int key);
    void handle_retry_lyrics_key(int key);
    void handle_search_key(int key);
    // Actions shared by the hotkeys and the remote control (`mousiki --cmd ...`, src/remote_control.h).
    void act_play_pause();
    void act_volume_change(int delta);
    void act_mute(int how); // -1 toggle, 0 unmute, 1 mute
    void act_next();
    void act_prev();
    void act_cycle_play_mode(int dir = 1); // m: list -> repeat -> shuffle -> stop -> queue then stop
    void act_wizard_toggle(); // SHIFT+w from the remote control: open / close the help wizard
    // --- audio book player (app_audiobook.cpp) ---
    // One row of the chapter pane: a file, or (part) one of the chapters a file carries itself (an .m4b): start / end are seconds in the file.
    struct BookChapter {
        fs::path path;
        std::string title;
        double start = 0.0;
        double end = -1.0;
        bool part = false;
    };
    std::vector<BookChapter>
        chapters_; // its chapters, in natural file name order (shown in the chapter pane); a file with embedded chapters gives one row per chapter
    std::vector<BookChapter> chapter_files_; // the same without the parts: one entry per FILE (the tag editor, the renames and the totals work on files)
    int book_chapter_at(const std::string& file_name,
                        double sec) const; // the row of that file that holds second `sec` (a plain file: its row); -1 when the file is not in the book
    void book_part_tick(); // an embedded chapter ended (the position moved on into the next): repeat / stop after it, as the play mode says
    void book_build_view(); // folder_view_ for book_->nav (a flat list while a search is typed)
    void book_refresh_view(); // the books list (left pane) from the scanned library
    void book_load_chapters(const std::string& dir);
    void book_open(int row); // ENTER on a book: its chapters fill the chapter pane
    void book_fit_scroll();
    int book_current_chapter() const; // index in chapters_ of the loaded track, -1 when none
    void book_play_chapter(int idx);
    void book_step(int delta, bool direct = false); // direct (the remote app): no questions, the chapter plays from its start                // n / b
    void book_advance(); // the chapter ended
    void book_seek(int dir); // accelerating seek
    // Playback speed (audio book player only; time_stretch.h): set rounds to 0.05 and clamps to 0.5 .. 3.0, applies it at once and
    // says so in the status line (save: written to config.txt now, as the keys do); step moves it by one 0.05 step (SHIFT+LEFT / RIGHT).
    void book_speed_set(double speed, bool save);
    static constexpr double kLongSeekSeconds = 60.0; // SHIFT+Left / Right
    void book_long_seek(int dir);
    void book_speed_step(int dir);
    bool book_intercept(const std::string& action, int key); // keys of the audio book player (true = used)
    std::vector<std::string> build_chapter_panel(int total_width, int height) const;
    // ---- the album cover in the disk's place (music player; Settings -> Album Cover / Cover Mode / Cover Search; app_cover.cpp) ----
    const CoverImage* player_cover() const; // the cover of the playing track (nullptr: off, none, or still being read)
    void cover_fill(GfxFrame& g, const CoverImage& cover, int mode, double angle, int w, int h, int cws, int chs) const; // the pixels of a cover look
    const std::string* player_phone_png(std::string& key) const; // the cover look as a PNG for the remote app (nullptr: no cover)
    bool album_cover_gfx(int col, int cols, int rows) const; // as a pixel image (Kitty / Sixel) into gfx_; false: no cover / no protocol
    std::vector<std::string> album_cover_lines(int cols, int rows) const; // as braille dots (empty: no cover)
    mutable std::string cover_pic_key_; // what gfx_ holds when it holds the cover (a still picture is only built again when this changes)
    mutable std::chrono::steady_clock::time_point cover_pic_at_{};
    bool book_picture_gfx(int col, int cols, int rows) const; // the picture as a real pixel image (Kitty / Sixel) into gfx_; false: use braille
    std::vector<std::string> book_art_lines(int which, double t) const; // which: 0 the opening book, 1 the stack of books
    // The picture that takes the disk's place on the remote app's screen: the book's cover (Book Cover on) as braille dots in its own
    // colours (or in the wave's), else the standard picture; cols x rows cells. Empty while the cover is still being read.
    std::vector<std::string> book_phone_picture(int& cols, int& rows) const;
    const std::string* book_phone_png(std::string& key) const; // the same picture as a PNG for the remote app (nullptr: not ready)
    static const char* book_tag_label(int i);
    static BookTagVals book_read_tags(const fs::path& file);
    static constexpr int kBookOverlayWidth = 96; // at most (a narrow terminal gets less)
    void book_tags_open();
    void book_ov_load(int chapter); // fills book_->ov_val / book_->ov_orig from the file
    bool book_ov_dirty() const;
    void book_ov_save(bool whole_book); // queues the job: this chapter only, or the book-wide rows for every chapter
    std::vector<std::pair<fs::path, fs::path>> book_rename_plan(bool whole_book) const; // the renames a save would do (book-wide: numbered)
    void book_finish_job(BookTagJob& job); // the .cue and the renames, after the last tag write
    std::string book_cover_report() const; // what the book cover needs / why it is not shown (for the status line)
    int book_numbering() const; // 0 the file names carry no chapter number, 1 it is in front, 2 it is at the end
    bool book_overlay_key(int key);
    bool book_tags_key(int key);
    std::vector<std::string> build_book_overlay_panel(int panel_w) const;
    std::vector<std::string> build_book_tags_panel(int panel_w) const;
    int book_mark_in_chapter(int idx) const; // index in book_->marks of the newest bookmark in chapter idx, -1 when none
    // the auto-mark: written every few seconds while a chapter plays; "leave, but keep the time stamp" holds it back
    void book_automark_tick(bool force); // writes the auto-mark of the chapter that plays (force: now, whatever the interval)
    std::vector<BookStamp> book_chapter_stamps(int idx, bool with_auto) const; // auto-mark, bookmarks and notes of chapter idx
    static std::string book_stamp_name(const BookStamp& s); // "Auto-mark", "Bookmark 2", the note's title or "Note 3"
    static const char* book_stamp_type(const BookStamp& s); // "Auto-mark", "Bookmark", "Note"
    bool book_stamp_remove(BookStamp s); // deletes it from the .cue / notes file and remembers it for the undo
    bool book_stamp_restore(const BookStamp& s);
    std::string book_undo_pop(); // CTRL+SHIFT+u: brings back the last deleted time stamp; the text says what happened
    void book_stamps_changed(const std::string& dir);
    int book_automark_convert(const std::string& dir, const BookMark& am); // auto-mark -> bookmark (returns its number, 0 on an error)
    void book_continue_open(int idx); // "continue where you left?" (a chapter with an auto-mark and no bookmark)
    bool book_continue_key(int key);
    std::vector<std::string> build_book_continue_panel(int panel_w) const;
    void book_pick_open(int idx, std::vector<BookStamp> rows); // the time stamps of the chapter to choose from
    bool book_pick_key(int key);
    std::vector<std::string> build_book_pick_panel(int panel_w) const;
    // --- chapter marks and cutting a file into chapters (Phase 3; app_audiobook_chapters.cpp) ---
    void book_cm_open(); // ALT+L in the audio book player
    bool book_cm_key(int key);
    std::vector<std::string> build_book_cm_panel(int panel_w, int panel_h) const;
    void book_cm_save(); // the marks into the .cue
    void book_cm_insert(double sec, const std::string& title, bool ask_title);
    std::vector<fs::path> book_backup_files() const; // <name>.<ending>.mousiki-backup files in the open book's folder
    void book_cut_start(bool trim);
    void book_cut_step(); // one part per call (from book_poll)
    void book_cut_finish();
    void book_marks_open();
    void book_marks_fill();
    bool book_marks_key(int key);
    std::vector<std::string> build_book_marks_panel(int panel_w, int panel_h) const;
    bool book_open_dir(const std::string& dir); // opens the book of that folder (false when it is not in the library)
    void book_marks_write(const std::string& dir, const std::vector<BookMark>& marks);
    void book_bookmark_load(); // book_->dir -> book_->bookmark and book_->notes
    void book_bookmark_store(const std::string& file, double sec);
    int book_bookmark_chapter() const; // index of the chapter that carries the bookmark, -1 when none
    void book_set_bookmark_now(); // SHIFT+b
    // the question "set a bookmark?" (it pauses the audio) and the resume choices
    bool book_ask_due() const;
    void book_ask_then(const std::string& what, std::function<void()> then); // asks when it is due (then runs `then` after the answer), else runs it at once
    void book_go(int idx); // the user picks chapter idx: the question, the resume choices, then playing
    bool book_play_file(const std::string& path); // reading history: opens the book of the file and goes to its chapter
    void book_play_at(int idx, double sec); // starts chapter idx and goes to sec
    void book_resume_open(int idx, const BookMark& mark, const std::string& label = "bookmark");
    bool book_ask_key(int key);
    void book_delmark_open(int idx); // [d] in the chapter pane: the small question before the bookmark of chapter idx is deleted
    bool book_delmark_key(int key);
    std::vector<std::string> build_book_delmark_panel(int panel_w) const;
    bool book_resume_key(int key);
    std::vector<std::string> build_book_ask_panel(int panel_w) const;
    std::vector<std::string> build_book_resume_panel(int panel_w) const;
    // the note editor in the field (SHIFT+n; the viz / notes field shows it instead of the visualization)
    bool book_overlay_switch(int key); // SHIFT+s / k / m / l inside one of those overlays: the other one opens without closing first
    void book_viz_remember(); // called when a note enters the field
    void book_viz_restore(); // called when it leaves: that view is on again
    void book_note_new();
    void book_note_edit_existing(int idx);
    void book_note_to_overlay(); // CTRL+n: the note that is written (or shown) goes on in the big notes overlay
    std::string book_note_where(const std::string& file, double sec, int width) const; // "chapter  @ 0:00:05" that always keeps the time
    bool book_note_key(int key);
    void book_note_save();
    void book_note_show(const BookNote& n, bool automatic);
    void book_notes_follow(); // render loop: playback passed a note -> show it
    bool book_field_has_note() const;
    std::vector<std::string> book_note_field_rows(int w, int h) const; // what the field shows instead of the visualization
    // the notes overlay (SHIFT+l)
    std::vector<LegendRow> book_overlay_legend(int panel_w, const std::vector<LegendGroup>& groups,
                                               int max_rows) const; // the tree-table legend of the book overlays
    std::vector<int> book_notes_order() const; // entries of the list: -1 = the bookmark, else an index into book_->notes (chapter, time)
    void book_notes_open();
    bool book_notes_key(int key);
    std::vector<std::string> build_book_notes_panel(int panel_w, int panel_h) const;
    int book_ov_width(int term_w) const;
    int book_chapter_of(const std::string& file,
                        double sec = -1.0) const; // chapter row by file name (sec >= 0: the embedded chapter that holds it), -1 when none
    std::string scanned_book_path_; // the AUDIO BOOK PATH the library was scanned with (a change meanwhile means a rescan)
    void exclude_book_files(std::vector<LocalTrack>& tracks) const; // the music player's library leaves out what lies in the audio book folder
    void book_totals(double elapsed, double& total, double& done,
                     bool& complete) const; // length of the book / listened so far (sums the known chapter lengths)
    void book_poll(); // render loop: the tags of the loaded chapter, a running save
    bool request_mode_switch(int dir); // SHIFT and + / SHIFT and -: leave for the next / previous mode (false: no other mode is on)
    void sync_after_radio(); // adopt what the radio changed in config.txt meanwhile
    void remote_poll(); // commands from outside + the status file; called every frame
    void remote_app_apply(); // starts / stops the remote app's web server to match settings_
    // The remote app (src/remote_server.h, src/app_phone.cpp): the phone screen, built when a phone asks for it.
    void phone_publish();
    // The small field's view and the walk through the views ("." / ","), shared with the phone's taps (app_keys_browse.cpp).
    int small_view_current() const;
    std::vector<int> small_view_order() const;
    bool small_view_usable(int c, int cur) const;
    void small_view_set(int next);
    // The phone's visuals in the place of the disk (app_phone_viz.cpp).
    void phone_viz_step(int dir);
    int phone_viz_shown() const;
    void phone_viz_rows(std::vector<std::string>& rows, int W, int H, int first_row) const;
    std::vector<std::string> build_phone_screen(int W, int H, std::vector<remote::net::Zone>& zones) const;
    // phone_: the `phone_*` data of this feature, grouped (they were 11 loose members of App)
    struct PhonePic {
        bool active = false;
        int x = 0, y = 0, w = 0, h = 0;
        std::string key;
    };
    struct PhoneState; // defined in app_state_phone.h (only the files that use it include that)
    std::unique_ptr<PhoneState> phone_; // allocated in the constructor
    remote_ui::State remote_ov_; // Settings -> GENERAL -> REMOTE / UPDATES -> Remote App: the REMOTE APP overlay (address, QR code, port, PIN)
    void remote_overlay_draw(std::ostringstream& frame, int W) const;
    scrobble_ui::State scrobble_ov_; // Settings -> GENERAL -> SCROBBLING: the SCROBBLING overlay (Last.fm / ListenBrainz)
    void scrobble_overlay_draw(std::ostringstream& frame, int W) const;
    void scrobble_overlay_key(int key);
    void scrobble_poll(); // every frame (music player): the scrobbler's page to open, its notes
    remote_ui::Style settings_overlay_style() const; // the colours / glyphs of the overlays over the settings screen
    // Audio book mode: LISTS shows the library as a tree (the library overlay's folders, books and chapters). phone_->book_open holds
    // the opened folders; the rows are numbered from 1 for the commands book-open (folder) and track (chapter).
    std::vector<FoRow> phone_book_rows() const;
    void phone_book_reveal(); // opens the way to the book that is open and sets the page that shows it
    std::string queue_playlist(const std::string& name); // every title of a saved playlist into the queue; the message
    std::string queue_playlist_file(const std::filesystem::path& file, bool* ok); // the CLI's `load`: the same for a playlist file anywhere
    std::string queue_tracks(const Playlist& pl, const std::string& name); // what both of them do with the titles
    void ensure_visible_row_meta();
    void ensure_queue_row_meta(); // lengths of the queued local files (for the queue's total running time)
    void recompute_waveform_for_current_track();
    std::string render_frame(TerminalIO& term);
    std::optional<std::string> render_takeover_screen(int term_cols, int W, bool hard_clear); // the full-screen modes of render_frame() (app_render.cpp)

    // --- box drawing helpers (use configured border chars) ---
    std::string box_top(const std::string& label, int total_width, const std::string& border_ansi = "",
                        bool bold_ok = true) const; // (bold_ok: Thick Borders sets the title in bold; false for a label that is a song title)
    std::string local_pane_label(int total_width) const; // LOCAL AUDIO FILES title, folder name shortened to fit
    std::string box_bottom(int total_width, const std::string& footer = "", const std::string& border_ansi = "") const;
    void highlight_focus(std::string& line) const; // PANE FOCUS "Focus Highlight": this line of the focused pane in the focus colour (when on)
    std::string box_line(const std::string& content, int total_width, const std::string& border_ansi = "") const;
    // box_top()/box_line() for a row whose TAIL is a text field with a caret
    // and a marked range: the field arrives already painted (it carries
    // reverse-video escapes), so these two pad/measure against `field_cols`
    // instead of running the rendered string through display_width(), which
    // counts escape bytes as columns. `prefix` stays plain text.
    std::string box_top_field(const std::string& prefix, const std::string& field, int field_cols, int total_width, const std::string& border_ansi = "") const;
    std::string box_line_field(const std::string& prefix, const std::string& field, int field_cols, int total_width, const std::string& border_ansi = "",
                               const std::string& text_ansi = "") const; // text_ansi: colours for prefix+field+fill

    // panel builders
    struct MetaPanel; // (app_panels.cpp) the layout + rows the parts of build_metadata_panel() share
    void meta_panel_disk(MetaPanel& m) const;
    void meta_panel_info(MetaPanel& m) const;
    void meta_panel_field(MetaPanel& m) const;
    std::vector<std::string> build_metadata_panel(int width) const; // (empty when the window is too small for it)
    bool show_metadata_panel(int width) const;
    struct TopLayout;
    TopLayout top_layout(int width) const; // the columns of the top pane and the number of Multi-Viz panes
    int top_pane_height(int width) const; // the rows of the top pane's content: the disk's height, or more with Settings -> Top Pane Ratio
    std::vector<std::string> build_progress_panel(int width) const;
    std::vector<std::string> build_search_bar(int width) const;
    std::vector<std::string> build_list_panel(int width, int height) const;
    bool info_row_shown() const; // the InfoBar setting, on the music player's main screen
    int main_frame_rows() const; // the rows the main screen's boxes may fill: all of them with InfoBar=off, else one less
    std::string build_info_row(int width) const; // the info row at the bottom of the main screen (plain text, exactly `width` columns or "")
    std::vector<std::string> build_queue_panel(int width, int height,
                                               bool wide_artist = false) const; // wide_artist: the big overlay gives the artist column twice the room
};

// A background task of the App (see spawn_bg() above): a thread of bg_, joined at the end; whatever it throws becomes a log line (an
// exception escaping a std::thread would end the program). (The body is kept behind a shared_ptr: it may hold things that cannot be
// copied.)
template <class F> void App::spawn_bg(const char* what, F&& body) {
    auto b = std::make_shared<std::decay_t<F>>(std::forward<F>(body));
    bg_.spawn(what, std::function<void()>([b]() { (*b)(); }));
}

} // namespace mousiki
