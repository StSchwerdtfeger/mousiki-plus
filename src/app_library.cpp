// app_library.cpp
// Part of class App (src/app.h): The library: row titles, the search, sort and filter of the local list, folders, playlists on disk, rescan.
// Split out of app.cpp; the includes are the same as there.
#include <numeric>
#include "mem_trim.h"
#include "app.h"
#include "bg_tasks.h"
#include "playlist_state.h"
#include "video_links.h"
#include "file_prints.h"
#include "text_edit.h"
#include "overlay_common.h"
#include "remote_server.h"
#include "remote_control.h"
#include "about_text.h"
#include "border_gradient.h"
#include "mode_switch.h"
#include "book_art.h"
#include "keyboard_layout.h"
#include "path_utf8.h"
#include "utf8_util.h"
#include "console_log.h"
#include "karaoke_font.h"
#include "glyph_raster.h"
#include "chiptune.h"
#include "scope_big.h"
#include "scope_window.h"
#include "wizard.h"
#include "creator.h"
#include "mic_capture.h"
#include "process_util.h"
#include "app_internal.h"
#include "relocate_pick.h"
#include "app_state_cliov.h"
#include "update_check.h"
#include "open_url.h"
#include "app_settings_tables.h"
#include <cstring>
#include <algorithm>
#include <cctype>
#include <chrono>
#include <string_view>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <map>
#include <random>
#include <sstream>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <sys/types.h>
#include <sys/stat.h>   // file_added_time(): stat() / _wstat64()
#if defined(_WIN32)
#include "win_compat.h"
#else
#include <unistd.h>
#include <sys/utsname.h>
#endif
#if defined(__APPLE__)
#include <mach-o/dyld.h>
#endif

namespace mousiki {

// ---------------------------------------------------------------------
// Search / list state
// ---------------------------------------------------------------------

// Shared by refresh_local_view() (final, committed query) and the live
// incremental-search preview (whatever's currently typed, before Enter)
// so both behave identically -- what you see while typing is exactly
// what you'll get if you confirm it.
//
// An empty query returns the library sorted per local_sort_mode_ (see
// apply_local_sort()). A real query filters to fuzzy-matching tracks
// only and sorts PURELY by match quality, highest first -- this
// deliberately throws away the sort order entirely rather than using it
// as a tiebreak, so the best match always sits at the top regardless of
// where it happened to fall alphabetically/by-folder.
//
// Matches against filename-derived title, real artist tag, embedded
// title tag, and album tag -- using whatever's already been resolved
// for that row in row_meta_cache_, falling back to the cheap
// parent-folder guess for artist where the tag hasn't been probed yet.
// This is why matching against embedded metadata gets more complete the
// more of the library you've scrolled past / the longer the one-time
// background sweep (launch_row_meta_resolver) has had to run: each row's
// real tags only become searchable once resolved. A file whose tags
// haven't resolved yet is still findable by filename in the meantime.
// Title shown for `path` in the (search-)lists. Normally that is just the
// filename stem the row was built from; with "Show meta data only"
// (settings_.meta_only) on, the embedded title tag wins as soon as one has
// been resolved for that file, so the row shows metadata rather than a
// filename. Files with no title tag (or tags not probed yet) still fall
// back to the filename -- otherwise turning the toggle on would blank out
// an untagged library instead of just re-describing it.
std::string App::list_row_title(const fs::path& path, const std::string& filename_title) const {
    if (!settings_.meta_only) return filename_title;
    std::lock_guard<std::mutex> lk(row_meta_mutex_);
    auto it = row_meta_cache_.find(path_utf8(path));
    if (it != row_meta_cache_.end() && !it->second.title.empty()) return it->second.title;
    return filename_title;
}

std::string App::playlist_row_label(const fs::path& path, const std::string& filename_title) const {
    std::lock_guard<std::mutex> lk(row_meta_mutex_);
    auto it = row_meta_cache_.find(path_utf8(path));
    if (it != row_meta_cache_.end() && !it->second.title.empty() && it->second.title != filename_title) {
        return filename_title + "  \u2014 " + it->second.title; // em dash separator
    }
    return filename_title;
}

std::string App::marquee_or_truncate(const std::string& text, int width, int row_idx, int& tracked_idx, std::chrono::steady_clock::time_point& since) const {
    if (row_idx != tracked_idx) {
        tracked_idx = row_idx;
        since = std::chrono::steady_clock::now();
    }
    if (display_width(text) <= width || !settings_.marquee) return pad_right(truncate_str(text, width), width);   // fits, or scrolling is off: cut with "..."

    const double hold_secs = 1.2;    // pause on the title's start before scrolling
    const double cols_per_sec = 4.0; // scroll speed
    const std::string gap = "    ";  // seam between one loop and the next
    std::string loop_text = text + gap;
    int period = display_width(loop_text);
    double elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - since).count();
    int start_col = 0;
    if (elapsed > hold_secs && period > 0) {
        double scrolled = (elapsed - hold_secs) * cols_per_sec;
        start_col = static_cast<int>(scrolled) % period;
    }
    // Three repeats guarantee a full-width window is always available no
    // matter where start_col lands in the cycle.
    std::string doubled = loop_text + loop_text + loop_text;
    return pad_right(utf8_skip_take(doubled, start_col, width), width);
}


// The tracks of the list as positions in all_local_tracks_ (what the list on screen keeps: 4 bytes a row instead of a copy of the track).
std::vector<uint32_t> App::filter_and_rank_local_ids(const std::string& raw_query) const {
    std::string query;
    const int scope = local_query_scope(raw_query, query);   // 0 everything, 1 artist only, 2 album only
    if (query.empty()) {
        std::vector<uint32_t> result(all_local_tracks_.size());
        std::iota(result.begin(), result.end(), 0u);
        apply_local_sort(result);
        return result;
    }

    // The search index: the normalised strings of every track (built once per scan), the tag fields added as the
    // background sweep resolves them. A keystroke then only compares strings.
    if (search_.idx.size() != all_local_tracks_.size()) {
        search_.idx.clear();
        search_.idx.reserve(all_local_tracks_.size());
        for (const auto& t : all_local_tracks_) {
            SearchIdx e;
            e.title_n = normalize_for_search(with_latin_spelling(t.title));   // (a title in kana / Hangul / hanzi is also found by its Latin spelling)
            e.folder_artist_n = normalize_for_search(with_latin_spelling(t.folder_artist));
            search_.idx.push_back(std::move(e));
        }
    }
    {
        std::lock_guard<std::mutex> lk(row_meta_mutex_);   // once for the whole library, not once per track
        for (size_t i = 0; i < search_.idx.size(); ++i) {
            SearchIdx& e = search_.idx[i];
            if (e.tags_seen) continue;
            auto it = row_meta_cache_.find(all_local_tracks_[i].path.utf8());
            if (it == row_meta_cache_.end()) continue;
            e.tag_title_n = normalize_for_search(with_latin_spelling(it->second.title));
            e.artist_n = normalize_for_search(with_latin_spelling(it->second.artist));
            e.album_n = normalize_for_search(with_latin_spelling(it->second.album));
            e.tags_seen = it->second.tags_resolved;
        }
    }
    const PreparedQuery pq = prepare_query(query);
    // (the scan is shared between a few threads for a large library; the result is in the order of the list, as with one thread)
    std::vector<std::pair<double, uint32_t>> scored = score_library(search_.idx, pq, scope);
    std::stable_sort(scored.begin(), scored.end(), [](const auto& a, const auto& b) { return a.first > b.first; });

    std::vector<uint32_t> result;
    result.reserve(scored.size());
    for (const auto& sc : scored) result.push_back(sc.second);
    return result;
}

std::vector<LocalTrack> App::filter_and_rank_local(const std::string& raw_query) const {
    const std::vector<uint32_t> ids = filter_and_rank_local_ids(raw_query);
    std::vector<LocalTrack> result;
    result.reserve(ids.size());
    for (uint32_t i : ids) result.push_back(all_local_tracks_[i]);
    return result;
}

// Mode 1 names what it sorts by, which follows Shift+N (see apply_local_sort()):
// the file name normally, the embedded title tag in metadata-only mode.
const char* App::sort_mode_name(int mode, bool meta_only) {
    switch (mode) {
        case 1: return meta_only ? "title A-Z" : "file name A-Z";
        case 2: return "artist A-Z";
        case 3: return "recently added";
        case 4: return "videos";
        default: return "folder order";
    }
}

// ---- library filters (lib_filter.h) -----------------------------------------------------------------------------------------------
void App::lib_filters_sync() {
    std::vector<LibFilterEntry> next;
    for (const LibFilterDef& d : load_lib_filters()) {
        LibFilterEntry e;
        e.name = d.name;
        e.query = d.query;
        e.permanent = true;
        parse_lib_filter(e.query, e.terms);
        e.needs_genre = lib_filter_needs_genre(e.terms);
        next.push_back(std::move(e));
    }
    for (auto& e : lib_filters_) {   // the temporary ones stay, unless a permanent one took their name
        if (e.permanent) continue;
        bool taken = false;
        for (const auto& n : next) taken = taken || ascii_lower_str(n.name) == ascii_lower_str(e.name);
        if (!taken) next.push_back(std::move(e));
    }
    lib_filters_ = std::move(next);
}

const App::LibFilterEntry* App::lib_filter_find(const std::string& name) const {
    const std::string k = ascii_lower_str(name);
    for (const auto& e : lib_filters_)
        if (ascii_lower_str(e.name) == k) return &e;
    return nullptr;
}

// The tags the lists have read so far count (a file whose tags are not read yet is tested by its file name, its folder and the folder's name as artist).
bool App::lib_filter_keep(const LibFilterEntry& f, const LocalTrack& t, const RowMeta* rm) const {
    LibFilterRow r;
    if (f.needs_genre) {   // (a file whose tags the sweep has not read yet is hidden until it has)
        if (!rm || !rm->tags_resolved) return false;
        r.genre = normalize_for_search(rm->genre);
    }
    r.title = normalize_for_search(rm && !rm->title.empty() ? rm->title : t.title);
    r.artist = normalize_for_search(rm && !rm->artist.empty() ? rm->artist : t.folder_artist);
    if (rm) {
        r.album = normalize_for_search(rm->album);
        r.year = rm->year;
    }
    const fs::path& p = t.path;
    r.path = normalize_for_search(path_utf8(p));
    r.file = normalize_for_search(path_utf8(p.stem()));
    r.folder = normalize_for_search(path_utf8(p.parent_path().filename()));
    r.type = ascii_lower_str(path_utf8(p.extension()));
    return lib_filter_matches(f.terms, r);
}

std::string App::local_sort_label() const {
    if (local_sort_mode_ == kSortFilter) return "filter: " + lib_filter_active_;
    return std::string("sort: ") + sort_mode_name(local_sort_mode_, settings_.meta_only);
}

std::string App::playlist_sort_label(int mode) const {
    if (mode == 6) return "filter: " + playlist_->edit_filter;
    return playlist_sort_name(mode);
}

// SHIFT+t of the library pane: folder order -> title -> artist -> recently added [-> videos] -> every library filter, then round again.
void App::cycle_local_sort() {
    lib_filters_sync();
    const int base = settings_.video_mode ? 5 : 4;
    const int total = base + static_cast<int>(lib_filters_.size());
    int cur = local_sort_mode_;
    if (cur == kSortFilter) {
        cur = -1;
        for (size_t i = 0; i < lib_filters_.size(); ++i)
            if (ascii_lower_str(lib_filters_[i].name) == ascii_lower_str(lib_filter_active_)) cur = base + static_cast<int>(i);
    }
    const int next = (cur + 1) % total;
    if (next < base) {
        local_sort_mode_ = next;
        lib_filter_active_.clear();
    } else {
        local_sort_mode_ = kSortFilter;
        lib_filter_active_ = lib_filters_[static_cast<size_t>(next - base)].name;
    }
    if (local_sort_mode_ == 3) {
        std::lock_guard<std::mutex> lk(added_time_mutex_);
        added_time_cache_.clear();
    }   // fresh times each time the mode is chosen
    refresh_local_view();
    log_event("list: " + local_sort_label());
}

long long App::added_time_of(const fs::path& p) const {
    const std::string key = path_utf8(p);
    std::lock_guard<std::mutex> lk(added_time_mutex_);
    auto it = added_time_cache_.find(key);
    if (it == added_time_cache_.end()) it = added_time_cache_.emplace(key, file_added_time(p)).first;
    return it->second;
}

// Applied only when browsing with no active search query -- a fuzzy
// search's relevance ranking always wins over the manual sort mode.
// Duration isn't a sort option (yet): most rows only get a real duration
// once they've been lazily probed for display, so sorting by it up front
// would show mostly-unprobed rows in an arbitrary order until the
// background resolver catches up.
void App::apply_local_sort(std::vector<uint32_t>& ids) const {
    if (local_sort_mode_ == 1) {
        // Sort by the title the row actually SHOWS: the filename-derived one,
        // or -- with "Show metadata only" (Shift+N) on -- the embedded title
        // tag where one has been resolved (list_row_title() falls back to the
        // filename otherwise, exactly like the row does). Keys are built once
        // up front instead of taking row_meta_mutex_ on every comparison.
        std::vector<std::pair<std::string, size_t>> keyed;
        keyed.reserve(ids.size());
        for (size_t i = 0; i < ids.size(); ++i) {
            const LocalTrack& t = all_local_tracks_[ids[i]];
            keyed.emplace_back(ascii_lower_str(list_row_title(t.path, t.title)), i);
        }
        std::stable_sort(keyed.begin(), keyed.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
        std::vector<uint32_t> sorted;
        sorted.reserve(ids.size());
        for (const auto& k : keyed) sorted.push_back(ids[k.second]);
        ids = std::move(sorted);
    } else if (local_sort_mode_ == 2) {
        std::stable_sort(ids.begin(), ids.end(), [this](uint32_t ia, uint32_t ib) {
            auto artist_of = [this](const LocalTrack& t) {
                std::lock_guard<std::mutex> lk(row_meta_mutex_);
                auto it = row_meta_cache_.find(path_utf8(t.path));
                return (it != row_meta_cache_.end() && !it->second.artist.empty()) ? it->second.artist : t.folder_artist;
            };
            return ascii_lower_str(artist_of(all_local_tracks_[ia])) < ascii_lower_str(artist_of(all_local_tracks_[ib]));
        });
    } else if (local_sort_mode_ == 3) {
        // Newest first: the time a file arrived (file_added_time(): later of modification and creation / change time, so
        // a file that was copied or downloaded into the library counts from then). Looked up once per file and kept
        // until the next rescan, because this runs again every time background tags re-filter the list.
        std::vector<std::pair<long long, size_t>> keyed;
        keyed.reserve(ids.size());
        for (size_t i = 0; i < ids.size(); ++i) keyed.emplace_back(added_time_of(all_local_tracks_[ids[i]].path), i);
        std::stable_sort(keyed.begin(), keyed.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
        std::vector<uint32_t> sorted;
        sorted.reserve(ids.size());
        for (const auto& k : keyed) sorted.push_back(ids[k.second]);
        ids = std::move(sorted);
    }
    // mode 0: leave as scanned (folder order) -- no-op
}

// Folder filter (HKeyFilterForFolder) stacks on top of the search/sort
// result rather than replacing it, so filtering-by-folder while a search is
// active narrows to just that folder's matches. Every place that rebuilds
// local_view_ must go through this (or refresh_local_view()): the background
// tag resolver re-filters the list every time new tags land, and a rebuild
// that skipped the folder filter silently undid 'f' a frame or two later.
// The pairing of a video with a track: an audio file of the same name in the same folder, or a link made by hand ([ Video Option ], a download).
bool App::video_is_paired(const fs::path& video) const {
    if (!paired_ok_ || paired_n_ != all_local_tracks_.size() || paired_rev_ != video_rev_) {
        auto lower = [](std::string t) {
            for (auto& c : t) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            return t;
        };
        std::unordered_set<std::string> audio_keys;
        std::unordered_set<std::string> tracks;
        for (const LocalTrack& t : all_local_tracks_) {
            if (LocalSource::is_video_file(t.path)) continue;
            audio_keys.insert(lower(path_utf8(t.path.parent_path())) + "/" + lower(path_utf8(t.path.stem())));
            tracks.insert(path_utf8(t.path));
        }
        paired_videos_.clear();
        paired_song_.clear();
        std::unordered_map<std::string, std::string> audio_of_key;
        for (const LocalTrack& t : all_local_tracks_)
            if (!LocalSource::is_video_file(t.path))
                audio_of_key.emplace(lower(path_utf8(t.path.parent_path())) + "/" + lower(path_utf8(t.path.stem())), path_utf8(t.path));
        for (const LocalTrack& t : all_local_tracks_) {
            if (!LocalSource::is_video_file(t.path)) continue;
            const auto it = audio_of_key.find(lower(path_utf8(t.path.parent_path())) + "/" + lower(path_utf8(t.path.stem())));
            if (it != audio_of_key.end()) {
                paired_videos_.insert(path_utf8(t.path));
                paired_song_[path_utf8(t.path)] = it->second;
            }
        }
        for (const auto& kv : VideoLinks::get().all())   // track -> video, made by hand
            if (kv.second != "-" && tracks.count(kv.first)) {
                paired_videos_.insert(kv.second);
                paired_song_[kv.second] = kv.first;
            }
        paired_n_ = all_local_tracks_.size();
        paired_rev_ = video_rev_;
        paired_ok_ = true;
    }
    return paired_videos_.count(path_utf8(video)) > 0;
}

fs::path App::song_of_video(const fs::path& video) const {
    if (!LocalSource::is_video_file(video) || !video_is_paired(video)) return {};
    const auto it = paired_song_.find(path_utf8(video));
    return it == paired_song_.end() ? fs::path() : path_from_utf8(it->second);
}

bool App::queue_pair_filter(QueueItem& item, std::string* note) const {
    if (!item.is_local) return true;
    const fs::path song = song_of_video(item.local_path);
    if (song.empty()) {   // a song, or a video without a song
        // A song whose video is queued already (the two were paired after the video was queued): one entry.
        if (!LocalSource::is_video_file(item.local_path)) {
            for (const QueueItem& q : queue_)
                if (q.is_local && LocalSource::is_video_file(q.local_path) && song_of_video(q.local_path) == item.local_path) {
                    if (note) *note = "already queued: " + path_utf8(item.local_path.stem()) + " (the song and its video are one entry)";
                    return false;
                }
            for (const QueueItem& q : queue_)   // the song is queued already for its video (that video row was added first)
                if (q.is_local && q.from_video && q.local_path == item.local_path) {
                    if (note) *note = "already queued: " + path_utf8(item.local_path.stem()) + " (the song and its video are one entry)";
                    return false;
                }
        }
        return true;
    }
    for (const QueueItem& q : queue_)
        if (q.is_local && (q.local_path == song || q.local_path == item.local_path)) {
            if (note) *note = "already queued: " + path_utf8(song.stem()) + " (the song and its video are one entry)";
            return false;
        }
    item.local_path = song;   // the song plays with its video
    item.from_video = true;
    item.title = clean_tag_text(path_utf8(song.stem()));
    for (const LocalTrack& t : all_local_tracks_)
        if (t.path == song) {
            item.title = t.title;
            item.artist = t.folder_artist;
            break;
        }
    return true;
}

// A video that was paired with a song after it was queued (a fetched video, a link made by hand, a moved file found again) is one entry with
// the song: it becomes the song (the title of the song), or goes when the song is queued as well. Runs when the pairing changes.
void App::queue_merge_pairs() {
    if (queue_.empty()) return;
    bool changed = false;
    std::vector<QueueItem> out;
    out.reserve(queue_.size());
    auto queued_song = [&](const fs::path& song) {
        for (const QueueItem& q : out)
            if (q.is_local && q.local_path == song) return true;
        for (const QueueItem& q : queue_)
            if (q.is_local && q.local_path == song) return true;
        return false;
    };
    for (QueueItem q : queue_) {   // (copies: nothing of queue_ is touched unless something changed)
        if (q.is_local && LocalSource::is_video_file(q.local_path)) {
            const fs::path song = song_of_video(q.local_path);
            if (!song.empty()) {
                changed = true;
                if (queued_song(song)) continue;   // (the song is in the queue: the video entry goes)
                q.local_path = song;
                q.from_video = true;
                q.title = clean_tag_text(path_utf8(song.stem()));
                for (const LocalTrack& t : all_local_tracks_)
                    if (t.path == song) {
                        q.title = t.title;
                        q.artist = t.folder_artist;
                        break;
                    }
            }
        }
        out.push_back(std::move(q));
    }
    if (!changed) return;
    queue_ = std::move(out);
    qst_.next_run = 0;
    clamp_queue_selected();
    force_redraw_ = true;
    ConsoleLog::instance().log_basic("queue: a song and its video are one entry now");
}

void App::apply_media_view(std::vector<uint32_t>& ids, int view) const {
    if (view == 1) return;
    ids.erase(std::remove_if(ids.begin(), ids.end(),
                             [&](uint32_t i) {
                                 const LocalTrack& t = all_local_tracks_[i];
                                 if (!LocalSource::is_video_file(t.path)) return view == 2;
                                 return view == 2 ? false : video_is_paired(t.path);
                             }),
              ids.end());
}

void App::apply_media_view(std::vector<LocalTrack>& v, int view) const {
    if (view == 1) return;
    v.erase(std::remove_if(v.begin(), v.end(),
                           [&](const LocalTrack& t) {
                               if (!LocalSource::is_video_file(t.path)) return view == 2;
                               return view == 2 ? false : video_is_paired(t.path);
                           }),
            v.end());
}

// Takes a "v:" / "x:" (with or without a leading "/") off the front of `query`. Returns the view of the list: v: video, x: video + audio; else the
// pane's own choice (SHIFT+v); else the Video mode decides for the list without a search (on: video + audio), a search lists "audio".
int App::media_view_for(std::string& query, int pane, bool search_default_audio) const {
    size_t i = 0;
    while (i < query.size() && query[i] == ' ') ++i;
    if (i < query.size() && query[i] == '/') ++i;
    if (query.size() >= i + 2 && query[i + 1] == ':') {
        const char c = static_cast<char>(std::tolower(static_cast<unsigned char>(query[i])));
        if (c == 'v' || c == 'x') {
            query = query.substr(i + 2);
            while (!query.empty() && query.front() == ' ') query.erase(query.begin());
            return c == 'v' ? 2 : 1;
        }
    }
    if (pane >= 0) return pane;
    if (!query.empty() && search_default_audio) return 0;
    return settings_.video_mode ? 1 : 0;
}

std::vector<uint32_t> App::filter_and_rank_local_view_ids(const std::string& query_in) const {
    std::string query = query_in;
    int mv = media_view_for(query, local_sort_mode_ == 4 ? 2 : -1);   // SHIFT+t's last step: only the video files
    if (local_sort_mode_ == 3 && mv == 1) mv = 0;   // recently added: the video of a song is not a new file of its own (a video without a song is listed)
    std::vector<uint32_t> view = filter_and_rank_local_ids(query);
    apply_media_view(view, mv);
    if (local_sort_mode_ == kSortFilter) {   // SHIFT+t's library filters
        if (const LibFilterEntry* f = lib_filter_find(lib_filter_active_)) {
            std::lock_guard<std::mutex> lk(row_meta_mutex_);
            view.erase(std::remove_if(view.begin(), view.end(),
                                      [&](uint32_t i) {
                                          const LocalTrack& t = all_local_tracks_[i];
                                          auto it = row_meta_cache_.find(path_utf8(t.path));
                                          return !lib_filter_keep(*f, t, it == row_meta_cache_.end() ? nullptr : &it->second);
                                      }),
                       view.end());
        }
    }
    if (folder_filter_.empty()) return view;
    std::vector<uint32_t> filtered;
    filtered.reserve(view.size());
    for (uint32_t i : view) {
        if (path_utf8(all_local_tracks_[i].path.parent_path()) == folder_filter_) filtered.push_back(i);
    }
    return filtered;
}

std::vector<LocalTrack> App::filter_and_rank_local_view(const std::string& query_in) const {
    const std::vector<uint32_t> ids = filter_and_rank_local_view_ids(query_in);
    std::vector<LocalTrack> result;
    result.reserve(ids.size());
    for (uint32_t i : ids) result.push_back(all_local_tracks_[i]);
    return result;
}

void App::refresh_local_view() {
    if (audiobook_) {
        book_refresh_view();
        return;
    }   // (the audio book player has no track list, only the books)
    local_view_ = filter_and_rank_local_view_ids(last_local_query_);
    selected_ = 0;
    scroll_ = 0;
}

// Rebuilds the local list after something changed HOW rows are titled or
// ordered (the Shift+N metadata-only toggle), keeping the cursor on the same
// track instead of jumping to the top like refresh_local_view() does.
void App::resort_local_view_keep_selection() {
    if (list_source_ != ListSource::Local) return;
    fs::path prev;
    const bool had = selected_ >= 0 && selected_ < static_cast<int>(local_view_.size());
    if (had) prev = local_view_[static_cast<size_t>(selected_)].path;
    local_view_ = filter_and_rank_local_view_ids(last_local_query_);
    selected_ = 0;
    if (had) {
        for (size_t i = 0; i < local_view_.size(); ++i)
            if (local_view_[i].path == prev) {
                selected_ = static_cast<int>(i);
                break;
            }
    }
    scroll_ = std::max(0, selected_ - list_nav_rows() / 2);
    if (scroll_ > selected_) scroll_ = selected_;
}


// Re-runs the local library scan over whatever settings_.local_music_paths
// holds right now, then rebuilds the view on top of the result. This is
// what makes a path edited in the PATHS tab take effect immediately --
// Editing a local path in Settings rescans the library at once. The change is written to
// config.txt when settings are saved ([S] or quit).
// After a rescan the saved playlists are brought up to date as well, not only
// when they are saved again: tracks whose file moved are pointed at the new
// path (and the playlist file is rewritten), and the cached tags of every
// playlist track are dropped so they are read from the files again.
void App::refresh_playlists_after_rescan() {
    int rewritten = 0;
    std::vector<std::string> keys;
    for (const fs::path& dir : playlist_dirs()) {
        for (const auto& summary : PlaylistManager::list(dir)) {
            auto pl = PlaylistManager::load(dir, summary.name);
            if (!pl) continue;
            Playlist moved = *pl;
            relocate_missing_tracks(moved);
            bool changed = false;
            for (size_t i = 0; i < moved.tracks.size(); ++i) {
                if (moved.tracks[i].path != pl->tracks[i].path) changed = true;
                keys.push_back(path_utf8(moved.tracks[i].path));
            }
            std::string err;
            if (changed && PlaylistManager::save(dir, moved, &err)) ++rewritten;
        }
    }
    {
        // Titles already in the queue: files moved since they were queued are found again,
        // and their tags are read anew (the queue shows the artist from the tags).
        Playlist q;
        std::vector<size_t> at;
        for (size_t i = 0; i < queue_.size(); ++i) {
            if (!queue_[i].is_local) continue;
            PlaylistTrack t;
            t.path = queue_[i].local_path;
            std::error_code ec;
            t.missing = !fs::exists(t.path, ec);
            q.tracks.push_back(std::move(t));
            at.push_back(i);
        }
        relocate_missing_tracks(q);
        for (size_t k = 0; k < at.size(); ++k) {
            QueueItem& it = queue_[at[k]];
            if (q.tracks[k].path != it.local_path) {
                if (has_track_ && current_.path == it.local_path) current_.path = q.tracks[k].path;
                it.local_path = q.tracks[k].path;
                it.title = clean_tag_text(path_utf8(it.local_path.stem()));
                it.artist = folder_artist_for(it.local_path);
            }
            keys.push_back(path_utf8(it.local_path));
        }
    }
    if (!playlist_->edit_tracks.empty()) {
        Playlist open;
        open.tracks = playlist_->edit_tracks;
        relocate_missing_tracks(open);
        playlist_->edit_tracks = open.tracks;   // not marked as changed: the saved file was already updated above
        for (const auto& t : playlist_->edit_tracks) keys.push_back(path_utf8(t.path));
    }
    {
        std::lock_guard<std::mutex> lk(row_meta_mutex_);
        for (const auto& k : keys) row_meta_cache_.erase(k);
    }
    search_.idx.clear();
    resolve_playlist_tracks_async();
    if (rewritten > 0) log_event("playlists updated after the rescan: " + std::to_string(rewritten));
}

// The folders the library scan walks: the local music paths (with the download / cache folders), or in the audio book
// player only the AUDIO BOOK PATH.
std::vector<std::string> App::library_roots() const {
    if (audiobook_) return settings_.audiobook_path.empty() ? std::vector<std::string>{} : std::vector<std::string>{settings_.audiobook_path};
    return settings_.local_music_paths;
}

void App::rescan_library() {
    {
        std::lock_guard<std::mutex> lk(added_time_mutex_);
        added_time_cache_.clear();
    }   // "recently added" sort: files may have arrived
    // Keep the streamed-track cache folder in the list even if the edit
    // happened to drop it, for the same reason the constructor injects it
    // at all: downloaded songs belong in the local view.
    std::string cache_dir_str = path_utf8(cache_.cache_dir());
    if (!audiobook_ && std::find(settings_.local_music_paths.begin(), settings_.local_music_paths.end(), cache_dir_str) == settings_.local_music_paths.end()) {
        settings_.local_music_paths.push_back(cache_dir_str);
    }
    // And the configured download folder, for the same reason: whatever
    // yt-dlp writes has to be scannable without a second LocalMusicPath
    // line, which is what the DOWNLOAD PATH setting promises. Skipped
    // while it is still the default -- that IS the cache dir just above.
    std::string download_dir_str = path_utf8(cache_.download_dir());
    if (!audiobook_ && download_dir_str != cache_dir_str &&
        std::find(settings_.local_music_paths.begin(), settings_.local_music_paths.end(), download_dir_str) == settings_.local_music_paths.end()) {
        settings_.local_music_paths.push_back(download_dir_str);
    }

    // A local diagnostics vector, not local_scan_diagnostics_ -- that one
    // is read back once at startup by run() (before any rescan can happen)
    // and never again, so per-scan results go straight to the log instead.
    std::vector<std::string> diagnostics;
    if (!audiobook_) {   // (the covers fetched into the library's folders are found for a file outside them, by the album's name)
        std::vector<fs::path> roots;
        for (const std::string& r : library_roots()) roots.push_back(path_from_utf8(r));
        set_cover_library_roots(roots);
    }
    local_view_.clear();   // (its positions belong to the old list: refresh_local_view() below makes it again)
    all_local_tracks_ = local_source_.scan(library_roots(), &diagnostics);
    exclude_book_files(all_local_tracks_);
    if (VideoLinks::get().size() > 0) {   // a song or a video that was moved (outside Mousiki) is found again by its file name
        std::vector<std::string> songs, vids;
        bool broken = false;
        std::error_code ec;
        for (const auto& kv : VideoLinks::get().all())
            if (!fs::exists(path_from_utf8(kv.second), ec)) broken = true;
        std::vector<LocalTrack> scanned;
        const std::vector<LocalTrack>* src = &all_local_tracks_;
        if (broken && !settings_.video_mode) {   // (the library list holds no videos while the Video mode is off: look at the folders once)
            LocalSource ls;
            ls.set_include_video(true);
            std::vector<std::string> diag;
            scanned = ls.scan(library_roots(), &diag);
            src = &scanned;
        }
        for (const auto& t : *src) (LocalSource::is_video_file(t.path) ? vids : songs).push_back(path_utf8(t.path));
        const int a = VideoLinks::get().mend(vids);
        const int b = VideoLinks::get().mend_tracks(songs);
        if (a + b > 0) {
            video_for_track_.clear();
            ++video_rev_;
            ConsoleLog::instance().log_basic("video connections: " + std::to_string(a) + " moved video(s) and " + std::to_string(b) +
                                             " moved song(s) found again by file name");
        }
    }
    if (!audiobook_) { // what is kept per file path (a track's own style and options, the plays of the history) follows a file that was moved outside Mousiki
        std::vector<std::string> existing;
        existing.reserve(all_local_tracks_.size());
        for (const auto& t : all_local_tracks_) existing.push_back(path_utf8(t.path));
        const int a = cover_store_mend_tracks(existing);
        const int b = history_.mend_ids(existing);
        if (a + b > 0)
            ConsoleLog::instance().log_basic("moved files found again by file name: " + std::to_string(a) + " track style(s) / options, " + std::to_string(b) +
                                             " title(s) of the listening history");
        record_file_prints(); // (after the mending: the files that have data of their own, as they are now)
    }
    scanned_book_path_ = settings_.audiobook_path;
    rebuild_local_copy_index();
    search_.idx.clear();
    refresh_local_view(); // applies the active query/sort/filter to the new set
    release_free_memory();
    for (const auto& line : diagnostics) ConsoleLog::instance().log_basic(line);

    if (!audiobook_) refresh_playlists_after_rescan();

    // Newly added files need their tags resolved too -- for search and for
    // metadata-only rows. Re-arm the background sweep, which skips every
    // path already present in row_meta_cache_; if a previous sweep is
    // still winding down the two simply overlap, idempotently.
    row_meta_resolver_started_.store(false, std::memory_order_relaxed);
    launch_row_meta_resolver();
}


void App::update_live_search_preview() {
    std::string buf = search_.buffer;
    while (!buf.empty() && buf.front() == ' ') buf.erase(buf.begin());
    while (!buf.empty() && buf.back() == ' ') buf.pop_back();

    if (cli_in_search() || cs_in_search()) { // "c:" is the command line, "cs:" the search of the scripts: the list stays as it was before the search was opened
        if (cs_in_search()) {
            cliov_->filter = cli::trim(buf.substr(buf.find(':') + 1));
            cliov_refresh();
        }
        list_source_ = pre_search_list_source_;
        if (audiobook_) folder_view_ = filter_folders(last_folder_query_);
        else local_view_ = filter_and_rank_local_view_ids(pre_search_local_query_);
        selected_ = 0;
        scroll_ = 0;
        return;
    }
    if (audiobook_) { // the audio book player only searches its books (the folders): plain words, an "f:" in front is allowed
        std::string q = buf;
        if (q.size() >= 2 && ascii_lower_str(q.substr(0, 2)) == "f:") q = q.substr(2);
        while (!q.empty() && q.front() == ' ') q.erase(q.begin());
        list_source_ = ListSource::Folder;
        folder_view_ = filter_folders(q);
        selected_ = 0;
        scroll_ = 0;
        return;
    }
    size_t plen = 0;
    if (online_prefix(buf, plen) >= 0 ||
        (buf.size() >= 3 && ascii_lower_str(buf.substr(0, 3)) == "yv:")) { // online (and "yv:", the video search): nothing until ENTER
        list_source_ = pre_search_list_source_;
        local_view_ = filter_and_rank_local_view_ids(pre_search_local_query_);
        selected_ = 0;
        scroll_ = 0;
        return;
    }

    // "p:" (playlist search) is local like a plain query -- no network
    // call to defer -- so unlike "y:" above, it's fine to actually run
    // the filter live on every keystroke rather than waiting for Enter.
    if (buf.size() >= 2 && ascii_lower_str(buf.substr(0, 2)) == "p:") {
        std::string q = buf.substr(2);
        while (!q.empty() && q.front() == ' ') q.erase(q.begin());
        list_source_ = ListSource::Playlist;
        playlist_->view = filter_playlists(q);
        selected_ = 0;
        scroll_ = 0;
        return;
    }

    // "f:" (folder search) is local too -- filter the folder list live.
    if (buf.size() >= 2 && ascii_lower_str(buf.substr(0, 2)) == "f:") {
        std::string q = buf.substr(2);
        while (!q.empty() && q.front() == ' ') q.erase(q.begin());
        list_source_ = ListSource::Folder;
        folder_view_ = filter_folders(q);
        selected_ = 0;
        scroll_ = 0;
        return;
    }

    list_source_ = ListSource::Local;
    local_view_ = filter_and_rank_local_view_ids(buf);
    selected_ = 0;
    scroll_ = 0;
}

void App::submit_search() {
    std::string buf = search_.buffer;
    // trim
    while (!buf.empty() && buf.front() == ' ') buf.erase(buf.begin());
    while (!buf.empty() && buf.back() == ' ') buf.pop_back();

    if (audiobook_) { // search the books (see update_live_search_preview())
        std::string q = buf;
        if (q.size() >= 2 && ascii_lower_str(q.substr(0, 2)) == "f:") q = q.substr(2);
        while (!q.empty() && q.front() == ' ') q.erase(q.begin());
        last_folder_query_ = q;
        list_source_ = ListSource::Folder;
        folder_view_ = filter_folders(q);
        selected_ = 0;
        scroll_ = 0;
        return;
    }
    size_t plen = 0;
    if (buf.size() >= 3 && ascii_lower_str(buf.substr(0, 3)) == "yv:") { // /yv: search videos on YouTube (SEARCH YT) to download
        std::string query = buf.substr(3);
        while (!query.empty() && query.front() == ' ') query.erase(query.begin());
        video_search_open(query);
        return;
    }
    if (const int src = online_prefix(buf, plen); src >= 0) { // y: YouTube, sc: SoundCloud, b: Bandcamp
        std::string query = buf.substr(plen);
        while (!query.empty() && query.front() == ' ') query.erase(query.begin());
        last_online_query_ = query;
        last_online_source_ = src;
        list_source_ = ListSource::Online;
        if (search_.in_progress.load()) {
            status_line_ = "still searching, hang on ...";
            return;
        }
        launch_search_async(query.empty() ? "music" : query, src);
    } else if (buf.size() >= 2 && ascii_lower_str(buf.substr(0, 2)) == "p:") {
        std::string query = buf.substr(2);
        while (!query.empty() && query.front() == ' ') query.erase(query.begin());
        last_playlist_query_ = query;
        list_source_ = ListSource::Playlist;
        qst_.focus = false; // the saved playlists pane takes the focus, also when the queue had it before
        playlist_->view = filter_playlists(query);
        selected_ = 0;
        scroll_ = 0;
    } else if (buf.size() >= 2 && ascii_lower_str(buf.substr(0, 2)) == "f:") {
        std::string query = buf.substr(2);
        while (!query.empty() && query.front() == ' ') query.erase(query.begin());
        last_folder_query_ = query;
        list_source_ = ListSource::Folder;
        folder_view_ = filter_folders(query);
        selected_ = 0;
        scroll_ = 0;
    } else {
        last_local_query_ = buf;
        list_source_ = ListSource::Local;
        refresh_local_view();
    }
}

// "/f:" folder search: every folder that directly holds at least one scanned
// track, filtered by the query. Each whitespace-separated word of the query
// must appear (case-insensitively) in "<parent folder> <folder name>", so
// "beatles abbey" finds Music/The Beatles/Abbey Road. An empty query lists
// every folder. Sorted by folder name.
std::vector<FolderSummary> App::filter_folders(const std::string& query) const {
    std::map<std::string, FolderSummary> by_path;
    for (const auto& t : all_local_tracks_) {
        fs::path dir = t.path.parent_path();
        std::string key = path_utf8(dir);
        auto it = by_path.find(key);
        if (it == by_path.end()) {
            FolderSummary f;
            f.path = key;
            f.name = path_utf8(dir.filename());
            if (f.name.empty()) f.name = key; // drive root etc.
            f.parent = path_utf8(dir.parent_path().filename());
            f.track_count = 1;
            by_path.emplace(key, std::move(f));
        } else {
            ++it->second.track_count;
        }
    }

    std::vector<std::string> words;
    {
        std::string cur;
        for (char c : query) {
            if (c == ' ') {
                if (!cur.empty()) {
                    words.push_back(cur);
                    cur.clear();
                }
            } else cur += c;
        }
        if (!cur.empty()) words.push_back(cur);
    }

    std::vector<FolderSummary> out;
    out.reserve(by_path.size());
    for (auto& [key, f] : by_path) {
        const std::string hay = f.parent + " " + f.name;
        bool ok = true;
        for (const auto& w : words)
            if (!contains_ci(hay, w)) {
                ok = false;
                break;
            }
        if (ok) out.push_back(f);
    }
    std::stable_sort(out.begin(), out.end(), [](const FolderSummary& a, const FolderSummary& b) { return ascii_lower_str(a.name) < ascii_lower_str(b.name); });
    return out;
}

// Enter on a row of the "/f:" list: list all files of that folder in the
// LOCAL AUDIO FILES pane. Same mechanism as the 'f' filter (folder_filter_),
// so [c] clears it again and the pane title shows the folder name. Any
// active local query is dropped so really every file of the folder shows up.
void App::open_selected_folder() {
    if (audiobook_) {
        book_open(selected_);
        return;
    }
    if (folder_view_.empty() || selected_ < 0 || selected_ >= static_cast<int>(folder_view_.size())) return;
    folder_filter_ = folder_view_[static_cast<size_t>(selected_)].path;
    last_local_query_.clear();
    local_sort_mode_ = 0; // folder order, like 'f'
    list_source_ = ListSource::Local;
    refresh_local_view();
    log_event("filtered: " + path_utf8(path_from_utf8(folder_filter_).filename()));
}

// Local, case-insensitive substring match on playlist name -- cheap
// enough (just a directory scan) to re-run on every keystroke, same as
// the "p:" live preview above does.
std::vector<PlaylistSummary> App::filter_playlists(const std::string& query) const {
    auto all = playlist_summaries();
    if (query.empty()) return all;
    std::vector<PlaylistSummary> out;
    out.reserve(all.size());
    for (auto& p : all)
        if (contains_ci(p.name, query)) out.push_back(p);
    return out;
}

// The folder NEW playlists are written to and deleted from: the first
// configured PlaylistsPath (settings_.playlists_paths[0] -- config.txt's
// PlaylistsPath= line, editable from the PATHS tab's PLAYLIST PATH
// list), otherwise settings_.local_music_paths[0]/playlists -- or, when
// that music folder does not exist (or none is configured), the cache folder's
// playlists subfolder (the cache folder is also what load_library() injects as
// the music folder when none is configured).
// Unrelated to HKeyDownloadStream's folder, which comes from the
// separate DOWNLOAD PATH setting (cache_.download_dir()) instead.
// Computed fresh every call, not cached, so it always reflects whatever
// the user currently has set in Settings.
fs::path App::playlists_dir() const {
    return PlaylistManager::default_dir(settings_.playlists_paths.empty() ? std::string() : settings_.playlists_paths[0],
                                        settings_.local_music_paths.empty() ? std::string() : settings_.local_music_paths[0], cache_.cache_dir());
    // (the fallback is the cache folder: it exists on every system, and Windows has no HOME/Music to rely on)
}

void App::sync_fallback_playlists() {
    // The answer of the last check (it ran on a helper thread: a music folder on a network share that is away can make the file system
    // calls wait for seconds, and the screen must not wait with them).
    if (playlist_sync_.valid()) {
        if (playlist_sync_.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return;
        const PlaylistSyncResult r = playlist_sync_.get();
        playlist_sync_ = {};
        playlists_synced_to_ = r.key;
        if (r.copied > 0) status_line_ = std::to_string(r.copied) + " playlist" + (r.copied == 1 ? "" : "s") + " copied from the cache folder to " + r.key;
    }
    const auto now = std::chrono::steady_clock::now();
    if (playlists_sync_at_.time_since_epoch().count() != 0 && now - playlists_sync_at_ < std::chrono::seconds(10)) return;
    playlists_sync_at_ = now;
    const std::string pl = settings_.playlists_paths.empty() ? std::string() : settings_.playlists_paths[0];
    const std::string music = settings_.local_music_paths.empty() ? std::string() : settings_.local_music_paths[0];
    const fs::path cache = cache_.cache_dir();
    const std::string synced = playlists_synced_to_;
    playlist_sync_ = bg_async([pl, music, cache, synced]() {
        PlaylistSyncResult r; // key empty: the real folder is away (or the fallback is in use): the next time it is back counts
        const fs::path fallback = cache / "playlists", dir = PlaylistManager::default_dir(pl, music, cache);
        std::error_code ec;
        // present: the folder is there, or at least the one it lies in (<music folder>/playlists does not exist before the first playlist is saved)
        const bool present = fs::is_directory(dir, ec) || (dir.has_parent_path() && fs::is_directory(dir.parent_path(), ec));
        if (!present || fs::equivalent(dir, fallback, ec)) return r;
        r.key = path_utf8(dir);
        if (r.key != synced) r.copied = PlaylistManager::copy_missing(fallback, dir);
        return r;
    });
}

// Every folder playlists are searched in: all of the configured ones, or
// the single folder playlists_dir() resolves to when none is (so every
// caller always has at least one directory to look in). Blanks are
// skipped -- an empty entry is what a "+ new path" line looks like until
// the user has finished typing it -- and duplicates collapse, since
// scanning the same folder twice would just re-yield its playlists.
std::vector<fs::path> App::playlist_dirs() const {
    std::vector<fs::path> out;
    for (const auto& p : settings_.playlists_paths) {
        if (p.empty()) continue;
        fs::path dir = path_from_utf8(p);
        if (std::find(out.begin(), out.end(), dir) == out.end()) out.push_back(dir);
    }
    if (out.empty()) out.push_back(playlists_dir());
    return out;
}

// Playlists across every folder in playlist_dirs(), merged into one
// list: what both the main "/p:" list and the playlist editor's manage
// tab show. De-duplicated by case-insensitive name with the first folder
// containing it winning (so a row always resolves to one concrete file,
// wherever it gets opened from), then re-sorted with exactly the
// case-insensitive order PlaylistManager::list() already guarantees
// within a single folder -- so several configured folders read as one
// alphabetized list rather than as concatenated per-folder blocks.
std::vector<PlaylistSummary> App::playlist_summaries() const {
    std::vector<PlaylistSummary> merged;
    std::unordered_set<std::string> seen;
    for (const fs::path& dir : playlist_dirs()) {
        for (PlaylistSummary& s : PlaylistManager::list(dir)) {
            if (seen.insert(ascii_lower_str(s.name)).second) merged.push_back(std::move(s));
        }
    }
    std::sort(merged.begin(), merged.end(),
              [](const PlaylistSummary& a, const PlaylistSummary& b) { return ascii_lower_str(a.name) < ascii_lower_str(b.name); });
    return merged;
}

// Loads a playlist by name from whichever playlist_dirs() folder has it
// -- first match wins, the same rule playlist_summaries() de-duplicated
// with, so what the list showed always loads. nullopt when no folder
// holds that name (anymore).
std::optional<Playlist> App::load_playlist(const std::string& name) const {
    for (const fs::path& dir : playlist_dirs()) {
        if (auto pl = PlaylistManager::load(dir, name)) {
            relocate_missing_tracks(*pl);
            return pl;
        }
    }
    return std::nullopt;
}

// A playlist stores paths. When a file is gone from its stored path (moved to
// another folder, or a folder renamed), look for the same file name in the
// library (every folder added in the settings) and use that path. The match in
// a folder of the same name wins, else a single match is taken; with several
// and no clear one the track stays missing (relocate_pick.h). The playlist file
// itself is rewritten only when it is saved.
void App::queue_self_heal(bool force) {
    if (audiobook_ || queue_.empty() || all_local_tracks_.empty()) return;
    const auto now = std::chrono::steady_clock::now();
    if (!force && now < heal_next_) return;
    heal_next_ = now + std::chrono::seconds(force ? 3 : 20);
    const size_t n = queue_.size();
    if (n == 0) return; // (checked above already; the % n below must not divide by zero)
    const size_t look = force ? n : std::min<size_t>(n, 300);
    if (heal_cursor_ >= n) heal_cursor_ = 0;
    std::vector<size_t> miss;
    for (size_t k = 0; k < look; ++k) {
        const size_t i = (heal_cursor_ + k) % n;
        const QueueItem& it = queue_[i];
        if (!it.is_local || it.local_path.empty()) continue;
        std::error_code ec;
        if (!fs::exists(it.local_path, ec) && !ec) miss.push_back(i);
    }
    heal_cursor_ = (heal_cursor_ + look) % n;
    if (miss.empty()) return;
    auto relocate = [&](const std::vector<size_t>& idx) {
        Playlist q;
        for (size_t i : idx) {
            PlaylistTrack t;
            t.path = queue_[i].local_path;
            t.missing = true;
            q.tracks.push_back(std::move(t));
        }
        relocate_missing_tracks(q);
        int moved = 0;
        std::vector<size_t> left;
        for (size_t k = 0; k < idx.size(); ++k) {
            QueueItem& it = queue_[idx[k]];
            if (q.tracks[k].missing || q.tracks[k].path == it.local_path) {
                left.push_back(idx[k]);
                continue;
            }
            if (has_track_ && current_.path == it.local_path) current_.path = q.tracks[k].path;
            it.local_path = q.tracks[k].path;
            it.title = clean_tag_text(path_utf8(it.local_path.stem()));
            it.artist = folder_artist_for(it.local_path); // (the tags are read again: row_meta_cache_ gives the artist from them)
            ++moved;
        }
        return std::make_pair(moved, left);
    };
    auto [moved, left] = relocate(miss);
    size_t key = 0;
    if (!left.empty()) { // not in the library as it is: the file may be in a folder that was not scanned since it moved here -- one rescan for this set
        for (size_t i : left) key = key * 1099511628211ULL + std::hash<std::string>()(path_utf8(queue_[i].local_path));
        if (key != heal_tried_) {
            heal_tried_ = key;
            rescan_library(); // (refresh_playlists_after_rescan() brings the queue up to date as well)
            std::vector<size_t> again;
            for (size_t i : left) {
                std::error_code ec;
                if (i < queue_.size() && queue_[i].is_local && !fs::exists(queue_[i].local_path, ec)) again.push_back(i);
            }
            moved += static_cast<int>(left.size() - again.size());
        }
    }
    if (moved > 0) {
        status_line_ = "queue: " + std::to_string(moved) + " moved file(s) found again by their file name";
        ConsoleLog::instance().log_basic(status_line_);
        qst_.next_run = 0;
        force_redraw_ = true;
    }
}

void App::relocate_missing_tracks(Playlist& pl) const {
    bool any = false;
    for (const auto& t : pl.tracks)
        if (t.missing) {
            any = true;
            break;
        }
    if (!any) return;
    std::unordered_multimap<std::string, const LocalTrack*> by_name;
    for (const auto& lt : all_local_tracks_) by_name.emplace(ascii_lower_str(path_utf8(lt.path.filename())), &lt);
    for (auto& t : pl.tracks) {
        if (!t.missing) continue;
        auto range = by_name.equal_range(ascii_lower_str(path_utf8(t.path.filename())));
        std::vector<const LocalTrack*> cand;
        std::vector<fs::path> cand_paths;
        for (auto it = range.first; it != range.second; ++it) {
            cand.push_back(it->second);
            cand_paths.push_back(it->second->path);
        }
        const int at = pick_relocated_track(t.path, cand_paths); // see relocate_pick.h: never a guess between several
        if (at < 0) continue;
        const LocalTrack* pick = cand[static_cast<size_t>(at)];
        t.path = pick->path;
        t.title = clean_tag_text(path_utf8(t.path.stem()));
        t.artist = folder_artist_for(t.path);
        t.missing = false;
    }
}

} // namespace mousiki

namespace mousiki {

void App::record_file_prints() {
    std::set<std::string> keys = history_.local_paths();
    for (const std::string& k : cover_store_track_keys()) keys.insert(k);
    for (const auto& kv : VideoLinks::get().all()) {
        keys.insert(kv.first);
        keys.insert(kv.second);
    }
    if (keys.size() > 20000) return; // (a huge history: not at every scan)
    FilePrints& fp = FilePrints::get();
    for (const std::string& k : keys) {
        if (k.empty() || k.compare(0, 3, "yt:") == 0) continue;
        std::error_code ec;
        const fs::path p = path_from_utf8(k);
        const auto sz = fs::file_size(p, ec);
        if (ec) continue; // (not there: the print it had stays -- it is what finds the file again)
        fp.set(k, static_cast<long long>(sz), fp.duration_ms_of(k));
    }
    if (settings_.leave_out_deleted) fp.forget_missing(60); // (Leave Out Deleted Files: the ones not seen for 60 days)
    fp.save_if_dirty();
}

void App::rebuild_local_copy_index() {
    auto idx = std::make_shared<std::unordered_map<std::string, std::string>>();
    idx->reserve(all_local_tracks_.size());
    for (const auto& t : all_local_tracks_) {
        if (LocalSource::is_video_file(t.path)) continue;
        // (a download's name is its stem: the same normalisation as the one a title goes through to be a file name)
        idx->emplace(CacheManager::stem_for(path_utf8(t.path.stem())), path_utf8(t.path)); // (the first of equal names stays)
    }
    std::lock_guard<std::mutex> lk(local_copy_mu_);
    local_copy_idx_ = std::move(idx);
    dl_state_memo_.clear();
}

fs::path App::local_copy_of(const std::string& stem) const {
    std::shared_ptr<const std::unordered_map<std::string, std::string>> idx;
    {
        std::lock_guard<std::mutex> lk(local_copy_mu_);
        idx = local_copy_idx_;
    }
    if (!idx) return {};
    const auto it = idx->find(stem);
    if (it == idx->end()) return {};
    const fs::path p = path_from_utf8(it->second);
    std::error_code ec;
    return fs::exists(p, ec) ? p : fs::path(); // (a file removed since the scan is not a copy)
}

fs::path App::local_copy_by_id(const std::string& id) const {
    if (id.empty()) return {};
    std::string hit;
    {
        std::lock_guard<std::mutex> lk(row_meta_mutex_);
        for (const auto& kv : row_meta_cache_)
            if (kv.second.vid == id) {
                hit = kv.first;
                break;
            }
    }
    if (hit.empty()) return {};
    const fs::path p = path_from_utf8(hit);
    std::error_code ec;
    return fs::exists(p, ec) ? p : fs::path();
}

int App::download_state(const OnlineResult& r) const {
    if (r.video_id.empty() || r.video_id.find("://") != std::string::npos) return 0;
    const long long now = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
    const std::string memo_key = r.video_id + "\t" + r.title;
    const auto memo = dl_state_memo_.find(memo_key);
    if (memo != dl_state_memo_.end() && now - memo->second.second < 3000) return memo->second.first;
    const int st = download_state_now(r);
    if (dl_state_memo_.size() > 2000) dl_state_memo_.clear();
    dl_state_memo_[memo_key] = {st, now};
    return st;
}

int App::download_state_now(const OnlineResult& r) const {
    const std::string key = cache_.cache_key(r.title, r.video_id);
    if (cache_.is_cached(key, "opus")) return 1;
    const std::string id_stem = CacheManager::stem_for(r.title + " [" + r.video_id + "]");
    const bool hist = cache_.in_history(r.video_id);
    if (!local_copy_by_id(r.video_id).empty()) return 1;
    if (!local_copy_of(id_stem).empty()) return 1;
    if (key != r.title) {
        if (!local_copy_of(CacheManager::stem_for(key)).empty()) return 1;
    } else if (hist && !local_copy_of(CacheManager::stem_for(r.title)).empty()) return 1;
    return hist ? 2 : 0;
}

} // namespace mousiki
