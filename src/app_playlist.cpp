// app_playlist.cpp
// Part of class App (src/app.h): The playlist editor, the playlist export / import and the playlist screen.
// Split out of app.cpp; the includes are the same as there.
#include "app.h"
#include "playlist_state.h"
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
#include "update_check.h"
#include "open_url.h"
#include "app_settings_tables.h"
#include "playlist_match.h"
#include "playlist_import.h"
#include <cstring>
#include <map>
#include <set>
#include <sstream>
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
// Playlist editor overlay (Mode::Playlist, HKeyPlaylist)
// ---------------------------------------------------------------------

// The library search of the playlist and meta editors: a normal search, or -- with "/f:" (or "f:") in front of the query --
// every track whose folder matches: each word of the rest must appear in "<parent folder> <folder name>", as in the main
// UI's "/f:" list. No sort here; the callers add their own.
bool App::is_folder_query(const std::string& q) {
    size_t i = 0;
    while (i < q.size() && q[i] == ' ') ++i;
    if (q.size() >= i + 3 && q[i] == '/') ++i;
    return q.size() >= i + 2 && (q[i] == 'f' || q[i] == 'F') && q[i + 1] == ':';
}

std::vector<LocalTrack> App::filter_local_or_folders(const std::string& raw, int pane_media) const {
    std::string q = raw;
    size_t i = 0;
    while (i < q.size() && q[i] == ' ') ++i;
    if (q.size() >= i + 3 && q[i] == '/') ++i;
    const bool folders = q.size() >= i + 2 && (q[i] == 'f' || q[i] == 'F') && q[i + 1] == ':';
    if (!folders) {
        // like the main UI's search: "v:" / "x:" in front of the query (or "/v:") lists the videos / videos + audio, else the pane's SHIFT+v choice
        std::string rest = raw;
        const int mv = media_view_for(rest, pane_media);
        std::vector<LocalTrack> v = filter_and_rank_local(rest);
        apply_media_view(v, mv);
        return v;
    }
    std::vector<std::string> words;
    std::string cur;
    for (size_t k = i + 2; k <= q.size(); ++k) {
        if (k == q.size() || q[k] == ' ') {
            if (!cur.empty()) words.push_back(cur);
            cur.clear();
        } else cur += q[k];
    }
    std::vector<LocalTrack> out;
    for (const auto& t : all_local_tracks_) {
        const fs::path dir = t.path.parent_path();
        const std::string hay = path_utf8(dir.parent_path().filename()) + " " + path_utf8(dir.filename());
        bool ok = true;
        for (const auto& w : words)
            if (!contains_ci(hay, w)) {
                ok = false;
                break;
            }
        if (ok) out.push_back(t);
    }
    return out;
}

const char* App::playlist_sort_name(int mode) {
    switch (mode) {
        case 1: return "Filenames A-Z";
        case 2: return "Title A-Z";
        case 3: return "Artist A-Z";
        case 4: return "Album A-Z";
        case 5: return "Recently added";
        default: return "folder order";
    }
}

// The LIBRARY list of the playlist editor: the search result (or, with "/f:" in front of the query, every track whose
// folder matches -- each word of the rest must appear in "<parent folder> <folder name>", as in the main UI's "/f:" list),
// then the sort of Shift+T. Unlike the main list the sort also applies to a search result, so a found set can be put in
// order; sort 0 keeps the relevance ranking / folder order.
void App::playlist_refresh_lib_view() {
    playlist_->edit_lib_view = filter_local_or_folders(playlist_->edit_lib_query, pl_media_);
    if (playlist_->edit_sort ==
        5) {   // recently added: the video of a song is not a new file of its own (a video without a song is listed; "v:" / video only lists them all)
        std::string rest = playlist_->edit_lib_query;
        if (media_view_for(rest, pl_media_) != 2) apply_media_view(playlist_->edit_lib_view, 0);
    }
    if (playlist_->edit_sort == 5) {   // recently added: newest first (a stable sort: equal times keep their order)
        std::vector<std::pair<long long, size_t>> keyed;
        keyed.reserve(playlist_->edit_lib_view.size());
        for (size_t i = 0; i < playlist_->edit_lib_view.size(); ++i) keyed.emplace_back(added_time_of(playlist_->edit_lib_view[i].path), i);
        std::stable_sort(keyed.begin(), keyed.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
        std::vector<LocalTrack> sorted;
        sorted.reserve(keyed.size());
        for (const auto& k : keyed) sorted.push_back(std::move(playlist_->edit_lib_view[k.second]));
        playlist_->edit_lib_view = std::move(sorted);
    } else if (playlist_->edit_sort == 6) {   // a library filter (folder order / the search ranking stays)
        if (const LibFilterEntry* f = lib_filter_find(playlist_->edit_filter)) {
            std::lock_guard<std::mutex> lk(row_meta_mutex_);
            auto& v = playlist_->edit_lib_view;
            v.erase(std::remove_if(v.begin(), v.end(),
                                   [&](const LocalTrack& t) {
                                       auto it = row_meta_cache_.find(path_utf8(t.path));
                                       return !lib_filter_keep(*f, t, it == row_meta_cache_.end() ? nullptr : &it->second);
                                   }),
                    v.end());
        }
    } else if (playlist_->edit_sort != 0) {
        struct Key {
            bool empty;
            std::string s;
        };
        std::vector<std::pair<Key, size_t>> keyed;
        keyed.reserve(playlist_->edit_lib_view.size());
        {
            std::lock_guard<std::mutex> lk(row_meta_mutex_);
            for (size_t i = 0; i < playlist_->edit_lib_view.size(); ++i) {
                const LocalTrack& t = playlist_->edit_lib_view[i];
                auto it = row_meta_cache_.find(path_utf8(t.path));
                std::string k;
                if (playlist_->edit_sort == 1) k = t.title;
                else if (playlist_->edit_sort == 2) k = (it != row_meta_cache_.end() && !it->second.title.empty()) ? it->second.title : t.title;
                else if (playlist_->edit_sort == 3) k = (it != row_meta_cache_.end() && !it->second.artist.empty()) ? it->second.artist : t.folder_artist;
                else if (it != row_meta_cache_.end()) k = it->second.album;
                keyed.push_back({{k.empty(), ascii_lower_str(k)}, i});   // no album / artist: after the others
            }
        }
        std::stable_sort(keyed.begin(), keyed.end(), [](const auto& a, const auto& b) {
            if (a.first.empty != b.first.empty) return !a.first.empty;
            return a.first.s < b.first.s;
        });
        std::vector<LocalTrack> sorted;
        sorted.reserve(keyed.size());
        for (const auto& k : keyed) sorted.push_back(std::move(playlist_->edit_lib_view[k.second]));
        playlist_->edit_lib_view = std::move(sorted);
    }
    playlist_->edit_lib_selected = std::clamp(playlist_->edit_lib_selected, 0, std::max(0, static_cast<int>(playlist_->edit_lib_view.size()) - 1));
    if (is_folder_query(playlist_->edit_lib_query)) {
        const auto rows = playlist_lib_rows();
        playlist_->edit_row_sel = std::clamp(playlist_->edit_row_sel, 0, std::max(0, static_cast<int>(rows.size()) - 1));
        if (!rows.empty()) playlist_->edit_lib_selected = rows[static_cast<size_t>(playlist_->edit_row_sel)].lib;
    } else playlist_->edit_row_sel = 0;
}

void App::playlist_refresh_manage_view() {
    playlist_->manage_view = filter_playlists(playlist_->manage_query);
    if (playlist_->manage_filter == 1) {   // c: only the playlists created here (the playlist folder itself); the default and g: everything given,
        playlist_->manage_view.erase(std::remove_if(playlist_->manage_view.begin(),
                                                    playlist_->manage_view.end(),   // the playlist folder and imported_lists together
                                                    [](const PlaylistSummary& s) { return s.imported; }),
                                     playlist_->manage_view.end());   // (the export / import folders are never listed)
    }
    playlist_->manage_selected = std::clamp(playlist_->manage_selected, 0, std::max(0, static_cast<int>(playlist_->manage_view.size()) - 1));
}

// HKeyPlaylist entry point -- always starts a fresh, blank playlist on
// tab 0 (name field focused, ready to type). The only way to bring an
// *existing* playlist back into the editor is explicit: tab 1, Enter on
// it (see playlist_load_into_editor()) -- that way reopening this
// overlay never silently discards an unsaved in-progress playlist by
// accident.
void App::playlist_open_editor() {
    mode_ = Mode::Playlist;
    text_disengage();
    playlist_->reset_for_new();
    playlist_refresh_lib_view();
    playlist_refresh_manage_view();
}

void App::playlist_load_into_editor(const std::string& name) {
    auto pl = load_playlist(name);
    if (!pl) {
        playlist_->status = "could not load \"" + name + "\"";
        return;
    }
    playlist_->edit_name = pl->name;
    playlist_->edit_orig_name = pl->name;
    playlist_->edit_imported = pl->imported;
    playlist_->edit_tracks = pl->tracks;
    resolve_playlist_tracks_async();
    playlist_->edit_track_selected = 0;
    playlist_->tab = 0;
    playlist_->edit_focus = 1;
    text_disengage();
    playlist_->edit_dirty = false; // freshly loaded from disk -- matches what's saved, nothing to lose yet
    playlist_->status = "editing \"" + pl->name + "\" (" + std::to_string(pl->tracks.size()) + " tracks)";
}


// ---------------------------------------------------------------------
// Playlist export (M3U8 / M3U)
// ---------------------------------------------------------------------

void App::playlist_export_begin() {
    const int total = static_cast<int>(playlist_->manage_view.size());
    if (total == 0) {
        playlist_->status = "no playlist to export";
        return;
    }
    if (playlist_->manage_selected < 0 || playlist_->manage_selected >= total) playlist_->manage_selected = 0;
    playlist_->export_name = playlist_->manage_view[playlist_->manage_selected].name;
    // its own folder inside the playlists folder (its files are no playlists of the program: the list ignores it)
    playlist_->export_dir = settings_.playlist_export_path.empty() ? path_utf8(playlists_dir() / "export") : settings_.playlist_export_path;
    playlist_->export_all = false;
    playlist_->export_m3u = false;
    playlist_->export_files = false;
    playlist_->export_convert = 0;
    playlist_->export_field = 0;
    playlist_->export_status.clear();
    edit_owner_.clear();   // the folder field takes the caret fresh (at the end)
    playlist_->export_open = true;
}

void App::playlist_export_run() {
    std::string dir = playlist_->export_dir;
    while (!dir.empty() && (dir.front() == ' ' || dir.front() == '\t')) dir.erase(dir.begin());
    while (!dir.empty() && (dir.back() == ' ' || dir.back() == '\t')) dir.pop_back();
    if (!dir.empty() && dir[0] == '~') {
        const char* home = std::getenv("HOME");
        if (home) dir = std::string(home) + dir.substr(1);
    }
    if (dir.empty()) {
        playlist_->export_status = "enter a folder first";
        playlist_->export_field = 0;
        return;
    }

    const fs::path folder = path_from_utf8(dir);
    std::error_code ec;
    fs::create_directories(folder, ec);
    if (!fs::is_directory(folder, ec)) {
        playlist_->export_status = "cannot create the folder " + dir;
        return;
    }
    const std::string ext = playlist_->export_m3u ? ".m3u" : ".m3u8";

    // The playlists to write: the hovered one, or with the scope "whole folder" every playlist the list shows now (the created / given
    // filter and the search apply, so "c" + export writes only the created ones).
    std::vector<std::string> names;
    if (playlist_->export_all) {
        for (const auto& s : playlist_->manage_view) names.push_back(s.name);
    } else names.push_back(playlist_->export_name);
    if (names.empty()) {
        playlist_->export_status = "no playlist to export";
        return;
    }

    int lists = 0, written_total = 0, missing_total = 0, files_copied = 0;
    bool convert_on = playlist_->export_files && playlist_->export_convert > 0;
    std::string convert_note;
    if (convert_on && resolve_program("ffmpeg").empty()) {
        convert_on = false;
        convert_note = " (ffmpeg not found: nothing converted)";
    }
    std::string last_file, error;
    std::vector<ExportJob> jobs;   // with the files: what the background worker copies
    for (const std::string& name : names) {
        auto pl = load_playlist(name);
        if (!pl) {
            error = "could not load \"" + name + "\"";
            continue;
        }
        // With the files: <export folder>/<playlist name>/ holds the playlist file and a copy of every track, which the list names relative to itself
        // (so the folder can be moved or put on a stick as it is). A name two tracks share gets " (2)", " (3)" ...; a track listed twice is copied once.
        fs::path list_folder = folder;
        if (playlist_->export_files) {
            list_folder = folder / path_from_utf8(PlaylistManager::sanitize_name(pl->name));
            fs::create_directories(list_folder, ec);
            if (!fs::is_directory(list_folder, ec)) {
                error = "cannot create the folder " + path_utf8(list_folder);
                continue;
            }
        }
        const fs::path file = list_folder / path_from_utf8(PlaylistManager::sanitize_name(pl->name) + ext);
        ExportJob job;
        job.name = pl->name;
        job.dir = path_utf8(list_folder);
        std::map<std::string, std::string> copied_as; // source path -> the name inside the folder
        std::set<std::string> taken; // names used in the folder (lower case)

        // Extended M3U: one #EXTINF line (length unknown = -1, "Artist - Title")
        // and the absolute path per track. Both formats are written as UTF-8 --
        // M3U8 is defined that way, and current players read a plain .m3u as
        // UTF-8 too. Missing files are left out (and counted).
        std::ostringstream out;
        out << "#EXTM3U\n";
        out << "#PLAYLIST:" << pl->name << "\n";
        int written = 0, missing = 0;
        for (const auto& t : pl->tracks) {
            if (!fs::exists(t.path, ec)) {
                ++missing;
                continue;
            }
            std::string entry = path_utf8(fs::absolute(t.path, ec));
            if (playlist_->export_files) {
                const std::string src = path_utf8(t.path);
                auto done = copied_as.find(src);
                if (done != copied_as.end()) entry = done->second;
                else {
                    const std::string stem = path_utf8(t.path.stem());
                    std::string ext_of = path_utf8(t.path.extension());
                    // Large lossless files can become MP3 (the list then names the .mp3); lossy files are always copied as they are.
                    int preset = -1;
                    if (convert_on) {
                        const std::string e = ascii_lower_str(ext_of);
                        if (e == ".flac" || e == ".wav" || e == ".aiff" || e == ".aif" || e == ".ape" || e == ".wv" || e == ".dsf" || e == ".dff") {
                            preset = playlist_->export_convert - 1;
                            ext_of = ".mp3";
                        }
                    }
                    std::string name = stem + ext_of;
                    for (int n = 2; taken.count(ascii_lower_str(name)) > 0; ++n) name = stem + " (" + std::to_string(n) + ")" + ext_of;
                    job.files.push_back({src, name, preset}); // (copied by the background worker, see app_exportjob.cpp)
                    taken.insert(ascii_lower_str(name));
                    copied_as[src] = name;
                    entry = name;
                }
            }
            std::string title = t.title, artist = t.artist;
            {
                std::lock_guard<std::mutex> lk(row_meta_mutex_);
                auto it = row_meta_cache_.find(path_utf8(t.path));
                if (it != row_meta_cache_.end()) {
                    if (!it->second.title.empty()) title = it->second.title;
                    if (!it->second.artist.empty()) artist = it->second.artist;
                }
            }
            out << "#EXTINF:-1," << (artist.empty() ? title : artist + " - " + title) << "\n";
            out << entry << "\n";
            ++written;
        }
        std::ofstream f(file, std::ios::binary | std::ios::trunc);
        if (!f.is_open()) {
            error = "cannot write " + path_utf8(file);
            continue;
        }
        f << out.str();
        f.close();
        ++lists;
        written_total += written;
        missing_total += missing;
        last_file = path_utf8(file);
        if (playlist_->export_files && !job.files.empty()) jobs.push_back(std::move(job));
    }
    if (lists == 0) {
        playlist_->export_status = error.empty() ? "nothing exported" : error;
        return;
    }
    playlist_->export_open = false;
    playlist_->status = "exported " + (lists == 1 ? std::string("1 playlist") : std::to_string(lists) + " playlists") + " (" + std::to_string(written_total) +
        " track" + (written_total == 1 ? "" : "s") + ") to " + (lists == 1 ? last_file : dir) +
        (missing_total > 0 ? " (" + std::to_string(missing_total) + " missing, left out)" : "") + (error.empty() ? std::string() : "; " + error);
    if (!jobs.empty()) { // the lists are written; the audio files are copied in the background, the progress shows in this status line
        for (const auto& j : jobs) files_copied += static_cast<int>(j.files.size());
        int converting = 0;
        for (const auto& j : jobs)
            for (const auto& f : j.files) converting += f.preset >= 0 ? 1 : 0;
        playlist_->status += "; copying " + std::to_string(files_copied) + " file" + (files_copied == 1 ? "" : "s") +
            (converting > 0 ? " (" + std::to_string(converting) + " converted to MP3)" : std::string()) + " in the background" + convert_note;
        export_enqueue(std::move(jobs));
    }
    log_event(playlist_->status);
}

std::vector<std::string> App::build_playlist_export_panel(int panel_w) const {
    const std::string border = ansi_for(settings_.border_color, false);
    const std::string bar = border + settings_.box_vertical + "\x1b[0m";
    const std::string R = "\x1b[0m";
    const int inner = panel_w - 4;
    std::vector<std::string> lines;
    auto row = [&](const std::string& painted, int cols) {
        lines.push_back(bar + " " + painted + std::string(static_cast<size_t>(std::max(0, inner - cols)), ' ') + " " + bar);
    };
    lines.push_back(box_top(playlist_->export_all ? std::string("EXPORT PLAYLISTS")
                                                  : "EXPORT PLAYLIST \"" + truncate_str(playlist_->export_name, std::max(4, panel_w - 24)) + "\"",
                            panel_w, border));
    row("", 0);
    { // the folder field, with caret while it has the focus
        const std::string label = "Folder : ";
        const int lw = display_width(label);
        const bool f = playlist_->export_field == 0;
        std::string painted;
        int cols;
        if (f) {
            const size_t c = std::min(edit_caret_, playlist_->export_dir.size());
            const size_t a = std::min(edit_anchor_, playlist_->export_dir.size());
            EditPaint p = paint_edit_field(playlist_->export_dir, edit_owner_ == "playlist-export-dir" ? c : playlist_->export_dir.size(),
                                           edit_owner_ == "playlist-export-dir" ? a : playlist_->export_dir.size(), std::max(4, inner - lw), "", true);
            painted = p.s;
            cols = p.cols;
        } else {
            painted = truncate_str(playlist_->export_dir, std::max(4, inner - lw));
            cols = display_width(painted);
        }
        row(header_sgr(settings_) + label + R + painted, lw + cols);
    }
    { // the format row
        const std::string label = "Format : ";
        const bool f = playlist_->export_field == 1;
        const std::string hi = f ? cursor_sgr(settings_.list_cursor_color, settings_.list_cursor_bg_color) : "\x1b[1m";
        const std::string m8 = playlist_->export_m3u ? " M3U8 " : hi + "[M3U8]" + R;
        const std::string m3 = playlist_->export_m3u ? hi + "[M3U]" + R : " M3U ";
        row(header_sgr(settings_) + label + R + m8 + "  " + m3 + legend_sgr(settings_) + "   (M3U8 = UTF-8, the default)" + R,
            display_width(label) + 6 + 2 + 5 + display_width("   (M3U8 = UTF-8, the default)"));
    }
    { // the scope row: this playlist or the whole folder
        const std::string label = "Export : ";
        const bool f = playlist_->export_field == 2;
        const std::string hi = f ? cursor_sgr(settings_.list_cursor_color, settings_.list_cursor_bg_color) : "\x1b[1m";
        const std::string one = "This playlist", all = "Currently (filtered) list (" + std::to_string(playlist_->manage_view.size()) + ")";
        const std::string a1 = playlist_->export_all ? " " + one + " " : hi + "[" + one + "]" + R;
        const std::string a2 = playlist_->export_all ? hi + "[" + all + "]" + R : " " + all + " ";
        row(header_sgr(settings_) + label + R + a1 + "  " + a2, display_width(label) + display_width(one) + 2 + 2 + display_width(all) + 2);
    }
    { // the files row: the playlist file alone, or a folder with the audio files too
        const std::string label = "Files  : ";
        const bool f = playlist_->export_field == 3;
        const std::string hi = f ? cursor_sgr(settings_.list_cursor_color, settings_.list_cursor_bg_color) : "\x1b[1m";
        const std::string one = "Playlist file only", all = "With the audio files (own folder per playlist)";
        const std::string a1 = playlist_->export_files ? " " + one + " " : hi + "[" + one + "]" + R;
        const std::string a2 = playlist_->export_files ? hi + "[" + all + "]" + R : " " + all + " ";
        row(header_sgr(settings_) + label + R + a1 + "  " + a2, display_width(label) + display_width(one) + 2 + 2 + display_width(all) + 2);
    }
    { // the convert row: lossless files (large) become MP3, the rest is copied as it is
        const std::string label = "Convert: ";
        const bool f = playlist_->export_field == 4;
        const std::string hi = f ? cursor_sgr(settings_.list_cursor_color, settings_.list_cursor_bg_color) : "\x1b[1m";
        const char* names[] = {"Off", "MP3 320 kbps", "MP3 V0", "MP3 192 kbps"};
        std::string s = header_sgr(settings_) + label + R;
        int w = display_width(label);
        for (int i = 0; i < 4; ++i) {
            const std::string n = names[i];
            s += (i > 0 ? " " : "") + (playlist_->export_convert == i ? hi + "[" + n + "]" + R : " " + n + " ");
            w += (i > 0 ? 1 : 0) + display_width(n) + 2;
        }
        row(s, w);
        if (playlist_->export_files && playlist_->export_convert > 0) {
            const std::string t = truncate_str("         lossless files (FLAC, WAV ...) only; MP3, AAC, ... are copied as they are", inner);
            row("\x1b[38;5;246m" + t + R, display_width(t));
        }
    }
    {
        const std::string leaf = playlist_->export_files ? "<name>/" : "";
        const std::string file = playlist_->export_all
            ? (playlist_->export_files ? "a folder per playlist, with its list and the audio files" : "every playlist the (filtered) list shows, one file each")
            : leaf.empty() ? PlaylistManager::sanitize_name(playlist_->export_name) + (playlist_->export_m3u ? ".m3u" : ".m3u8")
                           : PlaylistManager::sanitize_name(playlist_->export_name) + "/" + PlaylistManager::sanitize_name(playlist_->export_name) +
                (playlist_->export_m3u ? ".m3u" : ".m3u8") + " + the audio files";
        const std::string t = truncate_str("File   : " + file, inner);
        row(t, display_width(t));
    }
    row("", 0);
    {
        const std::string st = truncate_str(playlist_->export_status, inner);
        row("\x1b[38;5;246m" + st + R, display_width(st));
    }
    {
        const std::string hint = truncate_str("[TAB/\u2191\u2193] Field | [\u2190\u2192] Cursor / choose | [ENTER] Export | [ESC] Cancel", inner);
        row(legend_colored(settings_, hint), display_width(hint));
    }
    lines.push_back(box_bottom(panel_w, "", border));
    return lines;
}

// ---------------------------------------------------------------------
// Playlist import (M3U8 / M3U)
// ---------------------------------------------------------------------

namespace {

std::string import_trim(std::string d) {
    while (!d.empty() && (d.front() == ' ' || d.front() == '\t')) d.erase(d.begin());
    while (!d.empty() && (d.back() == ' ' || d.back() == '\t')) d.pop_back();
    if (!d.empty() && d[0] == '~') {
        const char* home = std::getenv("HOME");
        if (home) d = std::string(home) + d.substr(1);
    }
    return d;
}

std::string import_lower_ext(const fs::path& p) {
    std::string e = path_utf8(p.extension());
    for (auto& c : e) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return e;
}

// "%20" etc. of a file:// URL
std::string import_url_decode(const std::string& s) {
    std::string o;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '%' && i + 2 < s.size() && std::isxdigit(static_cast<unsigned char>(s[i + 1])) && std::isxdigit(static_cast<unsigned char>(s[i + 2]))) {
            o.push_back(static_cast<char>(std::stoi(s.substr(i + 1, 2), nullptr, 16)));
            i += 2;
        } else o.push_back(s[i]);
    }
    return o;
}

// Text encodings of playlist files: UTF-8 (with or without BOM) is read as is; UTF-16 (BOM) is converted; any other
// line that is not valid UTF-8 is taken as Windows-1252 (what old Windows players wrote) and converted to UTF-8.
std::string import_cp1252_to_utf8(const std::string& s) {
    static const unsigned short hi[32] = {0x20AC, 0x81,   0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021, 0x02C6, 0x2030, 0x0160,
                                          0x2039, 0x0152, 0x8D,   0x017D, 0x8F,   0x90,   0x2018, 0x2019, 0x201C, 0x201D, 0x2022,
                                          0x2013, 0x2014, 0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0x9D,   0x017E, 0x0178};
    std::string o;
    for (unsigned char c : s) {
        unsigned cp = (c >= 0x80 && c < 0xA0) ? hi[c - 0x80] : c;
        if (cp < 0x80) o.push_back(static_cast<char>(cp));
        else if (cp < 0x800) {
            o.push_back(static_cast<char>(0xC0 | (cp >> 6)));
            o.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else {
            o.push_back(static_cast<char>(0xE0 | (cp >> 12)));
            o.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            o.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        }
    }
    return o;
}

std::string import_utf16_to_utf8(const std::string& s, bool big_endian) {
    std::string o;
    auto unit = [&](size_t i) -> unsigned {
        const unsigned a = static_cast<unsigned char>(s[i]), b = static_cast<unsigned char>(s[i + 1]);
        return big_endian ? (a << 8 | b) : (b << 8 | a);
    };
    for (size_t i = 2; i + 1 < s.size(); i += 2) {
        unsigned cp = unit(i);
        if (cp >= 0xD800 && cp < 0xDC00 && i + 3 < s.size()) {
            const unsigned lo = unit(i + 2);
            if (lo >= 0xDC00 && lo < 0xE000) {
                cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                i += 2;
            }
        }
        if (cp >= 0xD800 && cp < 0xE000) cp = 0xFFFD;
        if (cp < 0x80) o.push_back(static_cast<char>(cp));
        else if (cp < 0x800) {
            o.push_back(static_cast<char>(0xC0 | (cp >> 6)));
            o.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else if (cp < 0x10000) {
            o.push_back(static_cast<char>(0xE0 | (cp >> 12)));
            o.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            o.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else {
            o.push_back(static_cast<char>(0xF0 | (cp >> 18)));
            o.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
            o.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            o.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        }
    }
    return o;
}

} // namespace

// Reads one playlist file: extended-M3U / plain M3U(8), or PLS ("[playlist]" with FileN= / TitleN= lines). The optional
// "#PLAYLIST:" name and the track paths. Relative paths are resolved against the file's own folder;
// stream URLs are skipped (a playlist here is local files only), "file://" URLs are unwrapped.
// Encodings: UTF-8, UTF-16 (with BOM), and Windows-1252 / Latin-1 for lines that are not valid UTF-8.
// Returns false if the file cannot be read.
// `extinf_out` (optional, one per track) gets the "Artist - Title" of the entry's #EXTINF line ({} when it has none).
bool import_parse_m3u(const fs::path& file, std::string* name_out, std::vector<fs::path>* tracks_out, int* skipped_urls, std::vector<ExtInf>* extinf_out) {
    std::string all;
    {
        std::ifstream in(file, std::ios::binary);
        if (!in.is_open()) return false;
        std::ostringstream ss;
        ss << in.rdbuf();
        all = ss.str();
    }
    if (all.size() >= 2 && static_cast<unsigned char>(all[0]) == 0xFF && static_cast<unsigned char>(all[1]) == 0xFE) all = import_utf16_to_utf8(all, false);
    else if (all.size() >= 2 && static_cast<unsigned char>(all[0]) == 0xFE && static_cast<unsigned char>(all[1]) == 0xFF) all = import_utf16_to_utf8(all, true);
    if (all.compare(0, 3, "\xEF\xBB\xBF") == 0) all.erase(0, 3); // UTF-8 BOM

    std::error_code ec;
    ExtInf pending;
    // one track line (raw = the line as in the file, line = the same in UTF-8)
    auto add_track = [&](std::string line, const std::string& raw) {
        if (line.compare(0, 7, "http://") == 0 || line.compare(0, 8, "https://") == 0) {
            if (skipped_urls) ++*skipped_urls;
            pending = ExtInf();
            return;
        }
        if (line.compare(0, 7, "file://") == 0) {
            line = import_url_decode(line.substr(7));
            if (line.compare(0, 10, "localhost/") == 0) line.erase(0, 9); // file://localhost/home/...
            if (line.size() >= 3 && line[0] == '/' && std::isalpha(static_cast<unsigned char>(line[1])) && line[2] == ':' &&
                (line.size() == 3 || line[3] == '/' || line[3] == '\\'))
                line.erase(0, 1); // file:///C:/Music/a.mp3 -> C:/Music/a.mp3 (a drive letter: the slash before it is the URL's)
        }
        fs::path p = path_from_utf8(line);
#if !defined(_WIN32)
        if (line != raw && !fs::exists(p, ec)) { // not UTF-8 in the file: a name stored as the same raw bytes?
            std::string r = raw;
            if (r.compare(0, 7, "file://") == 0) r = import_url_decode(r.substr(7));
            if (fs::exists(path_from_utf8(r), ec)) {
                p = path_from_utf8(r);
                line = r;
            }
        }
        if (line.find('\\') != std::string::npos && !fs::exists(p, ec)) { // made on Windows
            std::string alt = line;
            std::replace(alt.begin(), alt.end(), '\\', '/');
            p = path_from_utf8(alt);
        }
#endif
        if (p.is_relative()) p = file.parent_path() / p;
        if (tracks_out) tracks_out->push_back(p.lexically_normal());
        if (extinf_out) extinf_out->push_back(pending);
        pending = ExtInf();
    };

    struct PlsEntry {
        std::string file, raw, title;
        bool has = false;
    };
    std::map<int, PlsEntry> pls;
    bool is_pls = false, first_line = true;

    size_t pos = 0;
    while (pos <= all.size()) {
        size_t nl = all.find('\n', pos);
        if (nl == std::string::npos) nl = all.size();
        std::string raw = all.substr(pos, nl - pos);
        pos = nl + 1;
        while (!raw.empty() && (raw.back() == '\r' || raw.back() == '\n')) raw.pop_back();
        if (raw.empty()) continue;
        std::string line = utf8_is_valid(raw) ? raw : import_cp1252_to_utf8(raw);
        if (first_line) {
            first_line = false;
            std::string low = ascii_lower_str(import_trim(line));
            if (low == "[playlist]") {
                is_pls = true;
                continue;
            }
        }
        if (is_pls) {
            const size_t eq = line.find('=');
            if (eq == std::string::npos) continue;
            std::string key = ascii_lower_str(import_trim(line.substr(0, eq)));
            std::string val = line.substr(eq + 1), rawval = raw.substr(raw.find('=') + 1);
            auto num = [&](size_t prefix) {
                try {
                    return std::stoi(key.substr(prefix));
                } catch (...) { return -1; }
            };
            if (key.compare(0, 4, "file") == 0 && key.size() > 4) {
                const int n = num(4);
                if (n >= 0) {
                    auto& e = pls[n];
                    e.file = import_trim(val);
                    e.raw = import_trim(rawval);
                    e.has = true;
                }
            } else if (key.compare(0, 5, "title") == 0 && key.size() > 5) {
                const int n = num(5);
                if (n >= 0) pls[n].title = import_trim(val);
            }
            continue;
        }
        if (line[0] == '#') {
            if (name_out && line.compare(0, 10, "#PLAYLIST:") == 0) {
                std::string n = line.substr(10);
                while (!n.empty() && n.front() == ' ') n.erase(n.begin());
                if (!n.empty()) *name_out = n;
            }
            if (line.compare(0, 8, "#EXTINF:") == 0) { // "#EXTINF:215,Artist - Title"
                pending = ExtInf();
                const size_t comma = line.find(',');
                if (comma != std::string::npos) {
                    std::string t = line.substr(comma + 1);
                    while (!t.empty() && t.front() == ' ') t.erase(t.begin());
                    while (!t.empty() && t.back() == ' ') t.pop_back();
                    const size_t sep = t.find(" - ");
                    if (sep != std::string::npos) {
                        pending.artist = t.substr(0, sep);
                        pending.title = t.substr(sep + 3);
                    } else pending.title = t;
                }
            }
            continue;
        }
        add_track(line, raw);
    }
    for (const auto& kv : pls) {
        if (!kv.second.has || kv.second.file.empty()) continue;
        pending = ExtInf();
        const std::string& t = kv.second.title;
        const size_t sep = t.find(" - ");
        if (sep != std::string::npos) {
            pending.artist = t.substr(0, sep);
            pending.title = t.substr(sep + 3);
        } else pending.title = t;
        add_track(kv.second.file, kv.second.raw);
    }
    return true;
}

void App::playlist_import_begin() {
    // its own folder inside the playlists folder: the files to import are put there and stay there (a copy goes to imported_lists)
    playlist_->import_dir = settings_.playlist_import_path.empty() ? path_utf8(playlists_dir() / "import") : settings_.playlist_import_path;
    {
        std::error_code mk;
        if (settings_.playlist_import_path.empty()) fs::create_directories(path_from_utf8(playlist_->import_dir), mk);
    }
    playlist_->import_all = false;
    playlist_->import_field = 0;
    playlist_->import_status.clear();
    edit_owner_.clear(); // the folder field takes the caret fresh (at the end)
    playlist_->import_open = true;
    playlist_import_scan();
}

void App::playlist_import_scan() {
    playlist_->import_files.clear();
    playlist_->import_counts.clear();
    playlist_->import_marked.clear();
    playlist_->import_selected = 0;
    const std::string dir = import_trim(playlist_->import_dir);
    if (dir.empty()) {
        playlist_->import_status = "enter a folder";
        return;
    }
    std::error_code ec;
    const fs::path folder = path_from_utf8(dir);
    if (!fs::is_directory(folder, ec)) {
        playlist_->import_status = "not a folder";
        return;
    }
    std::vector<fs::path> found;
    for (fs::directory_iterator it(folder, fs::directory_options::skip_permission_denied, ec), end; !ec && it != end; it.increment(ec)) {
        std::error_code e2;
        if (!it->is_regular_file(e2)) continue;
        const std::string ext = import_lower_ext(it->path());
        if (ext == ".m3u" || ext == ".m3u8" || ext == ".pls") found.push_back(it->path());
    }
    std::sort(found.begin(), found.end(), [](const fs::path& a, const fs::path& b) {
        std::string x = path_utf8(a.filename()), y = path_utf8(b.filename());
        for (auto& c : x) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        for (auto& c : y) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return x < y;
    });
    for (const auto& f : found) {
        std::vector<fs::path> tr;
        import_parse_m3u(f, nullptr, &tr, nullptr);
        playlist_->import_files.push_back(path_utf8(f));
        playlist_->import_counts.push_back(static_cast<int>(tr.size()));
    }
    playlist_->import_marked.assign(playlist_->import_files.size(), 0);
    playlist_->import_status = playlist_->import_files.empty() ? "no .m3u / .m3u8 / .pls files in this folder" : "";
}

void App::playlist_import_run() {
    if (playlist_->import_files.empty()) {
        playlist_->import_status = "nothing to import in this folder";
        return;
    }
    // the marked files; with none marked, the hovered one
    std::vector<int> pick;
    for (size_t i = 0; i < playlist_->import_marked.size(); ++i)
        if (playlist_->import_marked[i]) pick.push_back(static_cast<int>(i));
    if (playlist_->import_all) {
        pick.clear();
        for (size_t i = 0; i < playlist_->import_files.size(); ++i) pick.push_back(static_cast<int>(i));
    } // the whole folder
    else if (pick.empty())
        pick.push_back(std::clamp(playlist_->import_selected, 0, static_cast<int>(playlist_->import_files.size()) - 1));

    const fs::path dir = playlists_dir();
    int imported = 0, tracks_total = 0, missing_total = 0, urls = 0, by_name = 0, by_tags = 0;
    std::string last_name, error;
    std::error_code ec;
    // Entries whose file does not exist here (a list from another computer) are looked for in the library: by file name,
    // then by title and artist (playlist_match.h). The matcher is built when the first such entry turns up.
    std::vector<MatchTrack> lib_tracks;
    std::unique_ptr<PlaylistMatcher> matcher;
    auto matcher_get = [&]() -> PlaylistMatcher& {
        if (!matcher) {
            std::lock_guard<std::mutex> lk(row_meta_mutex_);
            lib_tracks.reserve(all_local_tracks_.size());
            for (const auto& t : all_local_tracks_) {
                MatchTrack m;
                m.path = path_utf8(t.path);
                m.stem = t.title;
                m.folder = t.folder_artist;
                const auto it = row_meta_cache_.find(m.path);
                if (it != row_meta_cache_.end() && it->second.tags_resolved) {
                    m.tag_title = it->second.title;
                    m.tag_artist = it->second.artist;
                }
                lib_tracks.push_back(std::move(m));
            }
            matcher.reset(new PlaylistMatcher(lib_tracks));
        }
        return *matcher;
    };
    for (int idx : pick) {
        const fs::path file = path_from_utf8(playlist_->import_files[idx]);
        std::string name;
        std::vector<fs::path> paths;
        std::vector<ExtInf> infos;
        if (!import_parse_m3u(file, &name, &paths, &urls, &infos)) {
            error = "cannot read " + path_utf8(file.filename());
            continue;
        }
        if (paths.empty()) {
            error = path_utf8(file.filename()) + " has no tracks";
            continue;
        }
        if (name.empty()) name = path_utf8(file.stem());
        // The editor's name field takes 25 characters; keep imported names inside that, and never
        // overwrite a playlist that already exists -- " (2)", " (3)" ... instead.
        const std::string base = utf8_take(name, 25);
        std::string unique = base;
        for (int n = 2; PlaylistManager::load(dir, unique).has_value() && n < 1000; ++n) {
            const std::string suffix = " (" + std::to_string(n) + ")";
            unique = utf8_take(base, 25 - static_cast<int>(suffix.size())) + suffix;
        }
        Playlist pl;
        pl.name = unique;
        pl.imported = true; // a copy in <playlists>/imported_lists; the file in the import folder stays where it is
        for (size_t pi = 0; pi < paths.size(); ++pi) {
            const fs::path& p = paths[pi];
            PlaylistTrack t;
            t.path = p;
            t.title = path_utf8(p.stem());
            t.artist = folder_artist_for(p);
            t.missing = !fs::exists(p, ec);
            if (t.missing && !all_local_tracks_.empty()) { // not here: is the song in the own library?
                MatchEntry me;
                me.path = path_utf8(p);
                if (pi < infos.size()) {
                    me.extinf_artist = infos[pi].artist;
                    me.extinf_title = infos[pi].title;
                }
                const MatchResult mr = matcher_get().find(me);
                if (mr.kind != MatchKind::None && mr.index >= 0) {
                    const LocalTrack& lt = all_local_tracks_[static_cast<size_t>(mr.index)];
                    t.path = lt.path;
                    t.title = lt.title;
                    t.artist = lt.folder_artist;
                    t.missing = false;
                    if (mr.kind == MatchKind::FileName) ++by_name;
                    else ++by_tags;
                }
            }
            if (t.missing) ++missing_total;
            pl.tracks.push_back(std::move(t));
        }
        std::string err;
        if (!PlaylistManager::save(dir, pl, &err)) {
            error = "save failed: " + err;
            continue;
        }
        ++imported;
        tracks_total += static_cast<int>(pl.tracks.size());
        last_name = unique;
    }
    if (imported == 0) {
        playlist_->import_status = error.empty() ? "nothing imported" : error;
        return;
    }

    playlist_->import_open = false;
    playlist_refresh_manage_view();
    if (list_source_ == ListSource::Playlist) playlist_->view = filter_playlists(last_playlist_query_);
    playlist_->status = "imported " + std::to_string(imported) + " playlist" + (imported == 1 ? "" : "s") +
        (imported == 1 ? " \"" + last_name + "\"" : std::string()) + " (" + std::to_string(tracks_total) + " track" + (tracks_total == 1 ? "" : "s") + ")" +
        (by_name + by_tags > 0 ? ", " + std::to_string(by_name + by_tags) + " found in your library (" + std::to_string(by_name) + " by file name, " +
                 std::to_string(by_tags) + " by title and artist)"
                               : std::string()) +
        (missing_total > 0 ? ", " + std::to_string(missing_total) + " file(s) not found (kept, skipped when queued)" : std::string()) +
        (urls > 0 ? ", " + std::to_string(urls) + " stream URL(s) left out" : std::string()) + (error.empty() ? std::string() : "; " + error);
    log_event(playlist_->status);
}

std::vector<std::string> App::build_playlist_import_panel(int panel_w) const {
    const std::string border = ansi_for(settings_.border_color, false);
    const std::string bar = border + settings_.box_vertical + "\x1b[0m";
    const std::string R = "\x1b[0m";
    const int inner = panel_w - 4;
    std::vector<std::string> lines;
    auto row = [&](const std::string& painted, int cols) {
        lines.push_back(bar + " " + painted + std::string(static_cast<size_t>(std::max(0, inner - cols)), ' ') + " " + bar);
    };
    lines.push_back(box_top("IMPORT PLAYLISTS", panel_w, border));
    row("", 0);
    { // the folder field, with caret while it has the focus
        const std::string label = "Folder : ";
        const int lw = display_width(label);
        std::string painted;
        int cols;
        if (playlist_->import_field == 0) {
            const bool mine = edit_owner_ == "playlist-import-dir";
            const size_t c = std::min(edit_caret_, playlist_->import_dir.size());
            const size_t a = std::min(edit_anchor_, playlist_->import_dir.size());
            EditPaint p = paint_edit_field(playlist_->import_dir, mine ? c : playlist_->import_dir.size(), mine ? a : playlist_->import_dir.size(),
                                           std::max(4, inner - lw), "", true);
            painted = p.s;
            cols = p.cols;
        } else {
            painted = truncate_str(playlist_->import_dir, std::max(4, inner - lw));
            cols = display_width(painted);
        }
        row(header_sgr(settings_) + label + R + painted, lw + cols);
    }
    { // the scope row: the marked / hovered files or the whole folder
        const std::string label = "Import : ";
        const bool f = playlist_->import_field == 2;
        const std::string hi = f ? cursor_sgr(settings_.list_cursor_color, settings_.list_cursor_bg_color) : "\x1b[1m";
        const std::string one = "Marked / hovered", all = "Whole folder (" + std::to_string(playlist_->import_files.size()) + ")";
        const std::string a1 = playlist_->import_all ? " " + one + " " : hi + "[" + one + "]" + R;
        const std::string a2 = playlist_->import_all ? hi + "[" + all + "]" + R : " " + all + " ";
        row(header_sgr(settings_) + label + R + a1 + "  " + a2, display_width(label) + display_width(one) + 2 + 2 + display_width(all) + 2);
    }
    {
        const std::string t =
            "Playlists found (" + std::to_string(playlist_->import_files.size()) + ")" + (playlist_->import_files.empty() ? std::string() : "   [x] = marked");
        row(header_sgr(settings_) + truncate_str(t, inner) + R, display_width(truncate_str(t, inner)));
    }
    constexpr int kRows = 8;
    const int total = static_cast<int>(playlist_->import_files.size());
    const int sel = std::clamp(playlist_->import_selected, 0, std::max(0, total - 1));
    const int scroll = std::clamp(sel - kRows / 2, 0, std::max(0, total - kRows));
    for (int r = 0; r < kRows; ++r) {
        const int i = scroll + r;
        if (i >= total) {
            row("", 0);
            continue;
        }
        const bool marked = i < static_cast<int>(playlist_->import_marked.size()) && playlist_->import_marked[i];
        const std::string cnt = std::to_string(playlist_->import_counts[i]) + (playlist_->import_counts[i] == 1 ? " track" : " tracks");
        const std::string fname = path_utf8(path_from_utf8(playlist_->import_files[i]).filename());
        const int name_w = std::max(5, inner - 4 - 2 - static_cast<int>(cnt.size()));
        std::string text = std::string(marked ? "[x] " : "[ ] ") + pad_right(truncate_str(fname, name_w), name_w) + "  " + cnt;
        text = pad_right(truncate_str(text, inner), inner);
        const bool hov = i == sel;
        const std::string ansi = hov ? cursor_sgr(settings_.list_cursor_color, settings_.list_cursor_bg_color)
                                     : ansi_for(settings_.list_color, false) + bg_ansi_for(settings_.list_inactive_bg_color);
        lines.push_back(bar + " " + ansi + text + R + " " + bar);
    }
    row("", 0);
    {
        const std::string st = truncate_str(playlist_->import_status, inner);
        row("\x1b[38;5;246m" + st + R, display_width(st));
    }
    {
        const std::string hint =
            truncate_str(playlist_->import_field == 0       ? "[TAB] List | [↑↓] Select | [ENTER] Import | [ESC] Cancel"
                             : playlist_->import_field == 2 ? "[TAB] Folder | [←→] Marked / whole folder | [ENTER] Import | [ESC] Cancel"
                                                            : "[TAB] Scope | [↑↓] Select | [SPACE] Mark | [a] All | [ENTER] Import | [ESC] Cancel",
                         inner);
        row(legend_colored(settings_, hint), display_width(hint));
    }
    lines.push_back(box_bottom(panel_w, "", border));
    return lines;
}

// The rows of the folder view: per folder (in the order of the library list) a header, then -- when opened -- its files.
std::vector<App::PlLibRow> App::playlist_lib_rows() const { return playlist_->lib_rows(); }
void App::playlist_lib_move(int delta) { playlist_->lib_move(delta, is_folder_query(playlist_->edit_lib_query)); }
void App::playlist_add_folder_to_edit() { playlist_->add_folder(all_local_tracks_); } // SHIFT+a
void App::playlist_undo_add() { playlist_->undo_add(); } // SHIFT+u
void App::playlist_add_hovering_to_edit() { playlist_->add_hovering(); }
void App::playlist_remove_hovering_track() { playlist_->remove_hovering(); }
void App::playlist_move_hovering_track(int dir) { playlist_->move_hovering(dir); } // keys 4 / 5

// Tab 1's DEL, fired only after playlist_->confirm_delete has been
// confirmed with Y -- see handle_playlist_key().
void App::playlist_delete_selected() {
    if (playlist_->manage_selected < 0 || playlist_->manage_selected >= static_cast<int>(playlist_->manage_view.size())) return;
    std::string name = playlist_->manage_view[playlist_->manage_selected].name;
    std::string error;
    if (!PlaylistManager::remove(playlists_dir(), name, &error)) {
        playlist_->status = "delete failed: " + error;
        return;
    }
    playlist_->status = "deleted \"" + name + "\"";
    playlist_refresh_manage_view();
    // Same reasoning as playlist_save_current(): keep the main UI's "/p:"
    // browse view in sync if it's currently showing playlists.
    if (list_source_ == ListSource::Playlist) playlist_->view = filter_playlists(last_playlist_query_);
}

// HOME -- saves and STAYS in the playlist menu (ESC leaves it), so the
// confirmation shows in the menu's own status row. Only the "Save before
// exiting?" prompt passes leave=true: there the save is part of leaving.
// Deliberately not a plain letter (an earlier version used "S", which meant
// typing an "s" into the name field or the library search saved and kicked
// you out mid-keystroke); HOME can never appear inside typed text.
void App::playlist_save_current(bool leave) {
    const std::string name = playlist_->save_name();
    if (name.empty()) {
        playlist_->status = "enter a name first";
        playlist_->edit_focus = 0;
        return;
    }
    Playlist pl;
    pl.name = name;
    pl.imported = playlist_->edit_imported;
    pl.tracks = playlist_->edit_tracks;
    std::string error;
    // A playlist that was loaded and got another name is RENAMED: the file of the old name goes away after the save (no copy stays behind).
    // Another existing playlist with the new name is never overwritten by a rename.
    const bool renamed = playlist_->save_renames(name);
    if (!playlist_->edit_imported && playlist_->edit_orig_name.empty()) { // a new one must not shadow a given list of the same name
        if (auto ex = load_playlist(name); ex && ex->imported) {
            playlist_->status = "an imported playlist named \"" + name + "\" exists: choose another name";
            playlist_->edit_focus = 0;
            return;
        }
    }
    if (renamed && load_playlist(name)) {
        playlist_->status = "a playlist named \"" + name + "\" exists already: choose another name";
        playlist_->edit_focus = 0;
        return;
    }
    if (!PlaylistManager::save(playlists_dir(), pl, &error)) {
        playlist_->status = "save failed: " + error;
        return;
    }
    if (renamed) {
        std::string rm_err;
        if (!PlaylistManager::remove(playlists_dir(), playlist_->edit_orig_name, &rm_err)) playlist_->status = "saved, but the old file stayed: " + rm_err;
    }
    playlist_->edit_orig_name = name;
    status_line_ = "saved playlist \"" + name + "\" (" + std::to_string(pl.tracks.size()) + " tracks)";
    playlist_->status = status_line_; // the menu stays open now, so say it here too
    // If the main UI is currently browsing "/p:" results, refresh them
    // so a newly-saved (or renamed) playlist shows up immediately.
    if (list_source_ == ListSource::Playlist) playlist_->view = filter_playlists(last_playlist_query_);
    playlist_->edit_dirty = false;
    if (leave) mode_ = Mode::Browse;
}

void App::handle_playlist_key(int key) {
    // "Save before exiting?" prompt -- shown instead of the hint line
    // when ESC is pressed on tab 0 with unsaved changes (see below).
    // Swallows every key except the three it cares about so nothing
    // gets edited underneath it by accident.
    if (playlist_->confirm_exit) {
        if (key == 'y' || key == 'Y') {
            playlist_->confirm_exit = false;
            playlist_save_current(true);
            return;
        }
        if (key == 'n' || key == 'N') {
            playlist_->confirm_exit = false;
            mode_ = Mode::Browse;
            return;
        }
        if (key == 27) { playlist_->confirm_exit = false; } // cancel the prompt, keep editing
        return;
    }

    // "Really delete this playlist?" prompt -- shown instead of the hint
    // line when DEL is pressed on tab 1 (see below). Same swallow-every-
    // other-key shape as playlist_->confirm_exit above, so nothing on tab
    // 1 can be triggered by accident while it's up.
    if (playlist_->confirm_delete) {
        if (key == 'y' || key == 'Y') {
            playlist_->confirm_delete = false;
            playlist_delete_selected();
            return;
        }
        if (key == 'n' || key == 'N') {
            playlist_->confirm_delete = false;
            return;
        }
        if (key == 27) { playlist_->confirm_delete = false; } // cancel the prompt
        return;
    }

    // Import overlay ('i' on the Saved Playlists tab): owns every key while open.
    if (playlist_->import_open) {
        const bool arrow = last_key_was_arrow();
        const int total = static_cast<int>(playlist_->import_files.size());
        if (key == 27) {
            playlist_->import_open = false;
            return;
        }
        if (key == '\r' || key == '\n' || key == kKeyCtrlS) {
            playlist_import_run();
            return;
        }
        if (key == 9) {
            playlist_->import_field = (playlist_->import_field + 1) % 3;
            return;
        }
        if (playlist_->import_field == 2) { // scope row: the marked / hovered files <-> the whole folder
            if ((arrow && (key == 'C' || key == 'D')) || key == ' ') playlist_->import_all = !playlist_->import_all;
            return;
        }
        if (arrow && key == 'A') {
            playlist_->import_selected = std::max(0, playlist_->import_selected - nav_jump(10));
            return;
        }
        if (arrow && key == 'B') {
            if (total > 0) playlist_->import_selected = std::min(total - 1, playlist_->import_selected + nav_jump(10));
            return;
        }
        if (playlist_->import_field == 1) { // the list: SPACE marks, 'a' marks / unmarks all
            if (key == ' ' && total > 0) {
                const int i = std::clamp(playlist_->import_selected, 0, total - 1);
                playlist_->import_marked[i] = !playlist_->import_marked[i];
            } else if (key == 'a' || key == 'A') {
                const bool any_unmarked = std::find(playlist_->import_marked.begin(), playlist_->import_marked.end(), 0) != playlist_->import_marked.end();
                std::fill(playlist_->import_marked.begin(), playlist_->import_marked.end(), any_unmarked ? 1 : 0);
            }
            return;
        }
        edit_focus("playlist-import-dir", playlist_->import_dir);
        if (edit_text_key(playlist_->import_dir, edit_caret_, edit_anchor_, key, 240, &playlist_->import_status)) playlist_import_scan();
        return;
    }

    // Export overlay ('e' on the Saved Playlists tab): owns every key while open.
    if (playlist_->export_open) {
        const bool arrow = last_key_was_arrow();
        if (key == 27) {
            playlist_->export_open = false;
            return;
        }
        if (key == '\r' || key == '\n') {
            playlist_export_run();
            return;
        }
        if (key == kKeyCtrlS) {
            playlist_export_run();
            return;
        }
        if (key == 9 || (arrow && key == 'B')) {
            playlist_->export_field = (playlist_->export_field + 1) % 5;
            return;
        }
        if (arrow && key == 'A') {
            playlist_->export_field = (playlist_->export_field + 4) % 5;
            return;
        }
        if (playlist_->export_field == 1) { // format row: Left/Right or SPACE flip M3U8 <-> M3U
            if ((arrow && (key == 'C' || key == 'D')) || key == ' ') playlist_->export_m3u = !playlist_->export_m3u;
            return;
        }
        if (playlist_->export_field == 3) { // files row: the playlist file only <-> with the audio files
            if ((arrow && (key == 'C' || key == 'D')) || key == ' ') playlist_->export_files = !playlist_->export_files;
            return;
        }
        if (playlist_->export_field == 4) { // convert row: Off, MP3 320, V0, 192
            if (arrow && key == 'C') playlist_->export_convert = (playlist_->export_convert + 1) % 4;
            else if (arrow && key == 'D') playlist_->export_convert = (playlist_->export_convert + 3) % 4;
            else if (key == ' ') playlist_->export_convert = (playlist_->export_convert + 1) % 4;
            return;
        }
        if (playlist_->export_field == 2) { // scope row: this playlist <-> the whole folder
            if ((arrow && (key == 'C' || key == 'D')) || key == ' ') playlist_->export_all = !playlist_->export_all;
            return;
        }
        edit_focus("playlist-export-dir", playlist_->export_dir);
        edit_text_key(playlist_->export_dir, edit_caret_, edit_anchor_, key, 240, &playlist_->export_status);
        return;
    }

    // Which text box (if any) has the keyboard right now -- the same owner
    // names edit_focus() uses. Empty on the two plain lists.
    const char* field = playlist_->tab == 1 ? (playlist_->manage_focus == 0 ? "playlist-manage-search" : "")
        : playlist_->edit_focus == 0        ? "playlist-name"
        : playlist_->edit_focus == 1        ? "playlist-lib-search"
                                            : "";

    if (key == 27) { // ESC
        // First ESC after typing: leave the field (Left/Right switch tabs
        // again, the text stays). Only an ESC outside a field leaves the menu.
        if (*field && text_engaged(field)) {
            text_disengage();
            return;
        }
        if (playlist_->tab == 0 && playlist_->edit_dirty) {
            playlist_->confirm_exit = true;
            return;
        }
        mode_ = Mode::Browse;
        return;
    }
    if (key == kKeyCtrlS) {
        if (playlist_->tab == 0) playlist_save_current();
        else playlist_->status = "switch to Create/Edit (\u2190\u2192) to save a playlist";
        return;
    }
    // Arrows collapse to 'A'..'D' app-wide; last_key_was_arrow() is what
    // tells a real arrow from a typed capital.
    home_end_as_ctrl_arrow(key); // HOME / END: the first / last row of the list that has the keys (not while text is being typed)
    const bool arrow = last_key_was_arrow();
    if (!arrow && key_is("HKeyTranslit", key)) {
        toggle_latin_letters();
        return;
    } // SHIFT+" : Latin letters on / off (create / edit and manage tabs)
    // Tab switch: plain Left/Right, as in the meta editor and Settings --
    // EXCEPT while a text box is in use. A box only counts as in use once
    // something was typed / edited in it (text_engage()); until then the
    // arrows switch tabs, afterwards they move the caret, and ESC hands
    // them back to the tabs. Alt+Left/Right keeps working from everywhere.
    const bool lr = arrow && (key == 'C' || key == 'D');
    if (key == kKeyAltLeft || key == kKeyAltRight || (lr && !(*field && text_engaged(field)))) {
        playlist_->tab = (playlist_->tab + 1) % 2;
        text_disengage();
        if (playlist_->tab == 1) playlist_refresh_manage_view();
        return;
    }

    if (playlist_->tab == 1) {
        // --- Tab 1: browse/manage saved playlists ---
        int total = static_cast<int>(playlist_->manage_view.size());
        if (key == 9) { // Tab -- search box <-> list
            playlist_->manage_focus = (playlist_->manage_focus == 0) ? 1 : 0;
            text_disengage();
            return;
        }
        if (playlist_->manage_focus == 0) { // search box -- filter, caret, marking, clipboard
            // Up/Down keep walking the filtered list while the box is
            // focused, same as the main UI's "/" search does.
            if (arrow && (key == 'A' || key == 'B')) {
                if (key == 'A') {
                    playlist_->manage_selected = std::max(0, playlist_->manage_selected - nav_jump(10));
                    return;
                }
                if (total > 0) playlist_->manage_selected = std::min(total - 1, playlist_->manage_selected + nav_jump(10));
                return;
            }
            if (key == '\r' || key == '\n') {
                playlist_->manage_focus = 1;
                text_disengage();
                return;
            } // Enter: leave the box, take the list
            edit_focus("playlist-manage-search", playlist_->manage_query);
            text_engage("playlist-manage-search");
            if (edit_text_key(playlist_->manage_query, edit_caret_, edit_anchor_, key, 80, &playlist_->status)) playlist_refresh_manage_view();
            return;
        }
        if (arrow && key == 'A') { // up
            playlist_->manage_selected = std::max(0, playlist_->manage_selected - nav_jump(10));
            return;
        }
        if (arrow && key == 'B') { // down
            if (total > 0) playlist_->manage_selected = std::min(total - 1, playlist_->manage_selected + nav_jump(10));
            return;
        }
        if (key == '\r' || key == '\n') {
            if (total > 0 && playlist_->manage_selected < total) { playlist_load_into_editor(playlist_->manage_view[playlist_->manage_selected].name); }
            return;
        }
        if (key == kKeyDelete && total > 0 && playlist_->manage_selected < total) {
            playlist_->confirm_delete = true;
            return;
        }
        if (key == 'c' || key == 'C' || key == 'g' || key == 'G') { // filter: created here / given (imported); the same key again shows all
            const int want = (key == 'c' || key == 'C') ? 1 : 2;
            playlist_->manage_filter = playlist_->manage_filter == want ? 0 : want; // (2 = "all given": the same list as the default, labelled)
            playlist_->manage_selected = 0;
            playlist_refresh_manage_view();
            playlist_->status = playlist_->manage_filter == 1 ? "only the playlists created here, in the playlist folder (c again: all)"
                : playlist_->manage_filter == 2               ? "all given playlists: the playlist folder and imported_lists together"
                                                              : "all playlists";
            return;
        }
        if (key == 'e' || key == 'E') {
            playlist_export_begin();
            return;
        } // export as M3U8 / M3U
        if (key == 'i' || key == 'I') {
            playlist_import_begin();
            return;
        } // import M3U8 / M3U files
        return;
    }

    // --- Tab 0: create/edit ---
    if (key == 9) { // Tab -- cycle focus: name field -> library picker -> track list -> ...
        playlist_->edit_focus = (playlist_->edit_focus + 1) % 3;
        text_disengage();
        return;
    }

    if (playlist_->edit_focus == 0) { // name field
        if (key == '\r' || key == '\n') {
            if (!text_engaged("playlist-name")) { // ENTER on the name field opens its edit mode (LEFT/RIGHT switch the tabs until then)
                edit_focus("playlist-name", playlist_->edit_name);
                text_engage("playlist-name");
                return;
            }
            playlist_->edit_focus = 1;
            text_disengage();
            return; // confirm name, jump to picking tracks
        }
        if (arrow && (key == 'A' || key == 'B')) return; // single line, nothing to move to
        edit_focus("playlist-name", playlist_->edit_name);
        text_engage("playlist-name");
        // Caret, marking, clipboard and typing in one call -- Up/Down
        // arrows included (edit_text_key drops them, this box has no
        // vertical anything to navigate), where the old code had to
        // blacklist 'A'/'B' so they could not be typed either.
        const std::string before = playlist_->edit_name;
        if (edit_text_key(playlist_->edit_name, edit_caret_, edit_anchor_, key, 25, &playlist_->status) && playlist_->edit_name != before)
            playlist_->edit_dirty = true;
        else if (playlist_->edit_name == before && !arrow && key >= 32 && key != 127 && utf8_cuts(playlist_->edit_name).size() > 25 &&
                 edit_anchor_ == edit_caret_)
            playlist_->status = "a name has 25 characters at most";
        return;
    }

    if (playlist_->edit_focus == 1) { // library picker -- typing filters live, same as the main search box
        const bool fm = is_folder_query(playlist_->edit_lib_query);
        if (arrow && key == 'A') {
            playlist_lib_move(-nav_jump(10));
            return;
        }
        if (arrow && key == 'B') {
            playlist_lib_move(nav_jump(10));
            return;
        }
        if (key == '\r' || key == '\n') {
            if (fm && playlist_->toggle_folder_at_cursor()) return; // a folder row opens / closes, a file row is added
            playlist_add_hovering_to_edit();
            return;
        }
        // Shift+T sorts, Shift+R rescans, Shift+A adds the whole folder, Shift+U takes the last add back -- while the box has not
        // been typed into yet (a capital typed as text is just a letter: start a search with a small letter, or leave the box with ESC first).
        if (!arrow && !text_engaged("playlist-lib-search")) {
            if (key == 'A') {
                playlist_add_folder_to_edit();
                return;
            }
            if (key == 'U') {
                playlist_undo_add();
                return;
            }
            if (key == 'V') { // SHIFT+v: the library lists audio / video + audio / video
                pl_media_ = (pl_media_ < 0 ? (settings_.video_mode ? 1 : 0) : pl_media_) + 1;
                if (pl_media_ > 2) pl_media_ = 0;
                playlist_refresh_lib_view();
                playlist_->status = std::string("library: ") + media_view_name(pl_media_) + " (" + std::to_string(playlist_->edit_lib_view.size()) + " files)";
                return;
            }
            if (resolve_hotkey_action(key) == "HKeyRescan") {
                rescan_now();
                playlist_refresh_lib_view();
                playlist_->status = status_line_;
                return;
            }
        }
        if (!text_engaged("playlist-lib-search") && resolve_hotkey_action(key) == "HKeyCycleSortMode") {
            lib_filters_sync();
            const int total = 6 + static_cast<int>(lib_filters_.size());
            int cur = playlist_->edit_sort;
            if (cur == 6) {
                cur = -1;
                for (size_t i = 0; i < lib_filters_.size(); ++i)
                    if (ascii_lower_str(lib_filters_[i].name) == ascii_lower_str(playlist_->edit_filter)) cur = 6 + static_cast<int>(i);
            }
            const int next = (cur + 1) % total;
            if (next < 6) {
                playlist_->edit_sort = next;
                playlist_->edit_filter.clear();
            } else {
                playlist_->edit_sort = 6;
                playlist_->edit_filter = lib_filters_[static_cast<size_t>(next - 6)].name;
            }
            if (playlist_->edit_sort == 5) {
                std::lock_guard<std::mutex> lk(added_time_mutex_);
                added_time_cache_.clear();
            }
            playlist_refresh_lib_view();
            playlist_->status = std::string(playlist_->edit_sort == 6 ? "" : "sort: ") + playlist_sort_label(playlist_->edit_sort) + " (" +
                std::to_string(playlist_->edit_lib_view.size()) + " files)";
            return;
        }
        edit_focus("playlist-lib-search", playlist_->edit_lib_query);
        text_engage("playlist-lib-search");
        if (edit_text_key(playlist_->edit_lib_query, edit_caret_, edit_anchor_, key, 120, &playlist_->status)) playlist_refresh_lib_view();
        return;
    }

    // playlist_->edit_focus == 2: the in-progress playlist's track list
    {
        int total = static_cast<int>(playlist_->edit_tracks.size());
        if (arrow && key == 'A') {
            playlist_->edit_track_selected = std::max(0, playlist_->edit_track_selected - nav_jump(10));
            return;
        }
        if (arrow && key == 'B') {
            if (total > 0) playlist_->edit_track_selected = std::min(total - 1, playlist_->edit_track_selected + nav_jump(10));
            return;
        }
        // DEL, Backspace, or 'd' (lowercase only -- a typed capital C/D
        // is intercepted above as the Left/Right arrow, so it only reaches
        // here as a genuine arrow, which does nothing).
        if (key == kKeyDelete || key == 127 || key == 8 || key == 'd') {
            playlist_remove_hovering_track();
            return;
        }
        // 4/5 move the hovering track up/down -- same keys as the main
        // queue's HKeyQueueMoveUp/Down, kept as literal codes (like the
        // rest of this function) rather than routed through
        // resolve_hotkey_action() since this whole handler already
        // works in raw arrow-collapsed key codes, not configurable
        // hotkeys.
        if (key == '4') {
            playlist_move_hovering_track(-1);
            return;
        }
        if (key == '5') {
            playlist_move_hovering_track(1);
            return;
        }
        return;
    }
}


// SEARCH LIBRARY: the library filter's own boxed pane (title row, input row,
// bottom row), coloured with the Colors tab's SEARCH row like every other
// search bar. The input is live while the LIBRARY pane has focus -- the
// caret/selection shows then, a placeholder when it is empty and idle.
std::vector<std::string> App::build_playlist_search_panel(int total_width) const {
    const std::string border_ansi = ansi_for(settings_.border_color, false);
    const std::string border_ansi_bottom = ansi_for(settings_.border_color_bottom, false);
    std::vector<std::string> out;
    out.push_back(box_top(std::string("SEARCH LIBRARY") + (playlist_->edit_focus == 1 ? focus_indicator(settings_, border_ansi) : std::string()), total_width,
                          border_ansi));

    const std::string prefix = "Search: ";
    const int field_w = std::max(1, total_width - 4 - static_cast<int>(prefix.size()));
    std::string field;
    int field_cols = 0;
    if (playlist_->edit_focus == 1) { // keys go to the box: caret + block cursor
        const bool typed = !playlist_->edit_lib_query.empty();
        EditPaint p =
            paint_edit_field(playlist_->edit_lib_query, edit_caret_, edit_anchor_, field_w, typed ? search_sgr(settings_) : search_idle_sgr(settings_), true);
        field = search_run(settings_, p.s, typed);
        field_cols = p.cols;
    } else {
        const bool typed = !playlist_->edit_lib_query.empty();
        const std::string plain = truncate_str(typed ? playlist_->edit_lib_query : std::string("(type to filter)"), field_w);
        field = search_run(settings_, plain, typed);
        field_cols = static_cast<int>(display_width(plain));
    }
    out.push_back(box_line_field(prefix, field, field_cols, total_width, border_ansi, search_idle_sgr(settings_)));
    out.push_back(box_bottom(total_width, "", border_ansi_bottom));
    return out;
}

std::vector<std::string> App::build_playlist_library_panel(int total_width, int height) const {
    int inner = total_width - 4;
    std::string border_ansi = ansi_for(settings_.border_color, false);
    std::string border_ansi_bottom = ansi_for(settings_.border_color_bottom, false);
    std::string bar = border_ansi + settings_.box_vertical + "\x1b[0m";
    std::vector<std::string> out;

    // The query has its own SEARCH LIBRARY pane above (build_playlist_search_panel());
    // typing still goes to it while this pane has focus, so the focus triangle
    // sits here, where Up/Down and ENTER act.
    out.push_back(box_top(std::string("LIBRARY") + (pl_media_ >= 0 ? std::string(" [") + media_view_name(pl_media_) + "]" : std::string()) +
                              (playlist_->edit_sort ? std::string(" (") + playlist_sort_label(playlist_->edit_sort) + ")" : std::string()) +
                              (playlist_->edit_focus == 1 ? focus_indicator(settings_, border_ansi) : std::string()),
                          total_width, border_ansi));

    // Four columns -- Filename (narrow) | Title | Artist | Album -- separated by
    // " | ", with a header row of their own right under the title row.
    // Filename is the file's stem, Title/Artist come from the resolved
    // tags (row_meta_cache_) with the same folder-name fallback the main
    // list uses for Artist; an untagged Title shows "-". No index column:
    // the header promises exactly these three and each gets a third.
    const std::string col_sep = " | ";
    const int sep_w = static_cast<int>(col_sep.size());
    // Filename (half of its former third) | Title | Artist | Album: the rest is shared by the last three
    const int col1_w = std::max(3, (std::max(3, inner - 2 * sep_w) / 3) / 2);
    const int avail = std::max(3, inner - 3 * sep_w - col1_w);
    const int col2_w = avail / 3;
    const int col3_w = avail / 3;
    const int col4_w = avail - col2_w - col3_w;
    {
        const std::string head_sep(col_sep.size(), ' '); // (the names only, without the "|" of the rows below)
        std::string header = pad_right(truncate_str("Filename", col1_w), col1_w) + head_sep + pad_right(truncate_str("Title", col2_w), col2_w) + head_sep +
            pad_right(truncate_str("Artist", col3_w), col3_w) + head_sep + pad_right(truncate_str("Album", col4_w), col4_w);
        out.push_back(bar + " " + header_sgr(settings_) + pad_right(truncate_str(header, inner), inner) + "\x1b[0m " + bar);
    }

    const bool fm = is_folder_query(playlist_->edit_lib_query);
    const std::vector<PlLibRow> frows = fm ? playlist_lib_rows() : std::vector<PlLibRow>();
    int total = fm ? static_cast<int>(frows.size()) : static_cast<int>(playlist_->edit_lib_view.size());
    const int cursor = fm ? playlist_->edit_row_sel : playlist_->edit_lib_selected;
    int scroll = std::clamp(cursor - height / 2, 0, std::max(0, total - height));
    for (int row = 0; row < height; ++row) {
        int idx = scroll + row;
        std::string content;
        const bool hdr = fm && idx < total && frows[static_cast<size_t>(idx)].header;
        if (hdr) {
            const PlLibRow& r = frows[static_cast<size_t>(idx)];
            content =
                std::string(r.open ? "\xe2\x96\xbe " : "\xe2\x96\xb8 ") + apply_font_map(r.name, settings_.font_map) + "  (" + std::to_string(r.count) + ")";
        } else if (idx < total) {
            const auto& t = playlist_->edit_lib_view[static_cast<size_t>(fm ? frows[static_cast<size_t>(idx)].lib : idx)];
            std::string tag_title, tag_artist, tag_album;
            {
                std::lock_guard<std::mutex> lk(row_meta_mutex_);
                auto it = row_meta_cache_.find(path_utf8(t.path));
                if (it != row_meta_cache_.end()) {
                    tag_title = it->second.title;
                    tag_artist = it->second.artist;
                    tag_album = it->second.album;
                }
            }
            if (tag_title.empty()) tag_title = "-";
            if (tag_album.empty()) tag_album = "-";
            if (tag_artist.empty()) tag_artist = t.folder_artist.empty() ? std::string("-") : t.folder_artist;
            std::string c_file = apply_font_map(t.title, settings_.font_map);
            std::string c_title = apply_font_map(tag_title, settings_.font_map);
            std::string c_artist = apply_font_map(tag_artist, settings_.font_map);
            std::string c_album = apply_font_map(tag_album, settings_.font_map);
            // Every column padded to its own fixed width *before*
            // concatenating (rather than truncating the assembled whole
            // afterward) -- matches build_list_panel()'s row construction,
            // so one title's display_width() landing a column short can't
            // shift every border to its right. The hovering row's
            // filename scrolls (marquee) when it doesn't fit.
            bool row_focused_sel = (playlist_->edit_focus == 1) && (idx == cursor);
            std::string file_shown = row_focused_sel ? marquee_or_truncate(c_file, col1_w, idx, marquee_.pl_lib_row_idx, marquee_.pl_lib_since)
                                                     : pad_right(truncate_str(c_file, col1_w), col1_w);
            content = file_shown + col_sep +
                (row_focused_sel ? marquee_or_truncate(c_title, col2_w, idx, marquee_.pl_lib_row_idx, marquee_.pl_lib_since)
                                 : pad_right(truncate_str(c_title, col2_w), col2_w)) +
                col_sep +
                (row_focused_sel ? marquee_or_truncate(c_artist, col3_w, idx, marquee_.pl_lib_row_idx, marquee_.pl_lib_since)
                                 : pad_right(truncate_str(c_artist, col3_w), col3_w)) +
                col_sep +
                (row_focused_sel ? marquee_or_truncate(c_album, col4_w, idx, marquee_.pl_lib_row_idx, marquee_.pl_lib_since)
                                 : pad_right(truncate_str(c_album, col4_w), col4_w));
            if (fm) content = "  " + content; // the files of an opened folder hang indented under it
        }
        bool sel = (playlist_->edit_focus == 1) && (idx == cursor) && idx < total;
        std::string padded = pad_right(truncate_str(content, inner), inner);
        if (sel) {
            std::string cursor_ansi = cursor_sgr(settings_.list_cursor_color, settings_.list_cursor_bg_color);
            out.push_back(bar + " " + cursor_ansi + padded + "\x1b[0m " + bar);
        } else {
            std::string list_ansi = ansi_for(settings_.list_color, false) + bg_ansi_for(settings_.list_inactive_bg_color);
            if (hdr) list_ansi += header_sgr(settings_);
            out.push_back(bar + " " + list_ansi + padded + "\x1b[0m " + bar);
        }
    }
    std::string footer;
    int remaining = total - (scroll + height);
    if (remaining > 0) footer = "( " + std::to_string(remaining) + " more )";
    out.push_back(box_bottom(total_width, footer, border_ansi_bottom));
    return out;
}

std::vector<std::string> App::build_playlist_tracks_panel(int total_width, int height) const {
    int inner = total_width - 4;
    std::string border_ansi = ansi_for(settings_.border_color, false);
    std::string border_ansi_bottom = ansi_for(settings_.border_color_bottom, false);
    std::string bar = border_ansi + settings_.box_vertical + "\x1b[0m";
    std::vector<std::string> out;

    // When focused, also show WHICH row the cursor is on ("3/12"), so the
    // selection is readable even on a terminal/colour scheme where the
    // highlighted row is hard to see.
    std::string sel_pos;
    if (playlist_->edit_focus == 2 && !playlist_->edit_tracks.empty()) {
        sel_pos = "  " + std::to_string(playlist_->edit_track_selected + 1) + "/" + std::to_string(playlist_->edit_tracks.size());
    }
    std::string label = "PLAYLIST TRACKS (" + std::to_string(playlist_->edit_tracks.size()) + ")" + sel_pos +
        (playlist_->edit_focus == 2 ? focus_indicator(settings_, border_ansi) : ""); // filled triangle: focus indicator,
    // same purpose as LIBRARY's "\u2588" text
    // cursor but this panel has no text field
    // of its own to blink a cursor in
    out.push_back(box_top(label, total_width, border_ansi));

    int total = static_cast<int>(playlist_->edit_tracks.size());
    if (total == 0) {
        int mid = height / 2;
        for (int row = 0; row < height; ++row) {
            std::string content;
            if (row == mid) {
                std::string text = apply_font_map("ENTER ON A LIBRARY TRACK TO ADD IT", settings_.font_map);
                int left = std::max(0, (inner - display_width(text)) / 2);
                content = std::string(left, ' ') + text;
            }
            std::string padded = pad_right(truncate_str(content, inner), inner);
            // Highlighted even with nothing to select, same cursor-color
            // treatment a real row gets below -- otherwise an empty,
            // focused panel is visually identical to an unfocused one.
            if (playlist_->edit_focus == 2) {
                std::string cursor_ansi = cursor_sgr(settings_.queue_cursor_color, settings_.queue_cursor_bg_color);
                out.push_back(bar + " " + cursor_ansi + padded + "\x1b[0m " + bar);
            } else {
                std::string queue_ansi = ansi_for(settings_.queue_color, false);
                out.push_back(bar + " " + queue_ansi + padded + "\x1b[0m " + bar);
            }
        }
        out.push_back(box_bottom(total_width, "", border_ansi_bottom));
        return out;
    }

    // Same three equal columns as the LIBRARY pane above (Filename | Title |
    // Artist, identical widths so they line up under its header) -- but no
    // header row of its own, and no index column.
    const std::string col_sep = " | ";
    const int sep_w = static_cast<int>(col_sep.size());
    const int col1_w = std::max(3, (std::max(3, inner - 2 * sep_w) / 3) / 2);
    const int avail = std::max(3, inner - 3 * sep_w - col1_w);
    const int col2_w = avail / 3;
    const int col3_w = avail / 3;
    const int col4_w = avail - col2_w - col3_w;

    int scroll = std::clamp(playlist_->edit_track_selected - height / 2, 0, std::max(0, total - height));
    for (int row = 0; row < height; ++row) {
        int idx = scroll + row;
        std::string content;
        if (idx < total) {
            const auto& t = playlist_->edit_tracks[idx];
            std::string tag_title, tag_artist, tag_album;
            {
                std::lock_guard<std::mutex> lk(row_meta_mutex_);
                auto it = row_meta_cache_.find(path_utf8(t.path));
                if (it != row_meta_cache_.end()) {
                    tag_title = it->second.title;
                    tag_artist = it->second.artist;
                    tag_album = it->second.album;
                }
            }
            if (tag_title.empty()) tag_title = "-";
            if (tag_album.empty()) tag_album = "-";
            if (tag_artist.empty()) { tag_artist = folder_artist_for(t.path); }
            std::string file_txt = t.missing ? (t.title + " [missing]") : t.title;
            std::string c_file = apply_font_map(file_txt, settings_.font_map);
            std::string c_title = apply_font_map(tag_title, settings_.font_map);
            std::string c_artist = apply_font_map(tag_artist, settings_.font_map);
            std::string c_album = apply_font_map(tag_album, settings_.font_map);
            bool row_focused_sel = (playlist_->edit_focus == 2) && (idx == playlist_->edit_track_selected);
            std::string file_shown = row_focused_sel ? marquee_or_truncate(c_file, col1_w, idx, marquee_.pl_track_row_idx, marquee_.pl_track_since)
                                                     : pad_right(truncate_str(c_file, col1_w), col1_w);
            content = file_shown + col_sep +
                (row_focused_sel ? marquee_or_truncate(c_title, col2_w, idx, marquee_.pl_track_row_idx, marquee_.pl_track_since)
                                 : pad_right(truncate_str(c_title, col2_w), col2_w)) +
                col_sep +
                (row_focused_sel ? marquee_or_truncate(c_artist, col3_w, idx, marquee_.pl_track_row_idx, marquee_.pl_track_since)
                                 : pad_right(truncate_str(c_artist, col3_w), col3_w)) +
                col_sep +
                (row_focused_sel ? marquee_or_truncate(c_album, col4_w, idx, marquee_.pl_track_row_idx, marquee_.pl_track_since)
                                 : pad_right(truncate_str(c_album, col4_w), col4_w));
        }
        bool sel = (playlist_->edit_focus == 2) && (idx == playlist_->edit_track_selected) && idx < total;
        std::string padded = pad_right(truncate_str(content, inner), inner);
        if (sel) {
            std::string cursor_ansi = cursor_sgr(settings_.queue_cursor_color, settings_.queue_cursor_bg_color);
            out.push_back(bar + " " + cursor_ansi + padded + "\x1b[0m " + bar);
        } else {
            std::string queue_ansi = ansi_for(settings_.queue_color, false) + bg_ansi_for(settings_.queue_inactive_bg_color);
            if (idx < total && playlist_->edit_tracks[static_cast<size_t>(idx)].missing) // a file that is gone: the row in the top border colour
                queue_ansi = ansi_for(settings_.border_color, false) + bg_ansi_for(settings_.queue_inactive_bg_color);
            out.push_back(bar + " " + queue_ansi + padded + "\x1b[0m " + bar);
        }
    }
    std::string footer;
    int remaining = total - (scroll + height);
    if (remaining > 0) footer = "( " + std::to_string(remaining) + " more )";
    out.push_back(box_bottom(total_width, footer, border_ansi_bottom));
    return out;
}

// SEARCH PLAYLISTS: the saved-playlists filter in a pane of its own, coloured
// like every search bar (query highlighted only as far as it reaches).
std::vector<std::string> App::build_playlist_manage_search_panel(int total_width) const {
    const std::string border_ansi = ansi_for(settings_.border_color, false);
    const std::string border_ansi_bottom = ansi_for(settings_.border_color_bottom, false);
    std::vector<std::string> out;
    out.push_back(box_top(std::string("SEARCH PLAYLISTS") + (playlist_->manage_focus == 0 ? focus_indicator(settings_, border_ansi) : std::string()),
                          total_width, border_ansi));
    const std::string prefix = "Search: ";
    std::string field;
    int field_cols = 0;
    const bool typed = !playlist_->manage_query.empty();
    if (playlist_->manage_focus == 0) { // focus is in the box: caret + block cursor
        EditPaint p = paint_edit_field(playlist_->manage_query, edit_caret_, edit_anchor_, std::max(1, total_width - 4 - static_cast<int>(prefix.size())),
                                       typed ? search_sgr(settings_) : search_idle_sgr(settings_), true);
        field = search_run(settings_, p.s, typed);
        field_cols = p.cols;
    } else { // focus elsewhere: plain text, with the placeholder hint
        const std::string plain = typed ? playlist_->manage_query : std::string("(type to filter)");
        field = search_run(settings_, plain, typed);
        field_cols = static_cast<int>(display_width(plain));
    }
    out.push_back(box_line_field(prefix, field, field_cols, total_width, border_ansi, search_idle_sgr(settings_)));
    out.push_back(box_bottom(total_width, "", border_ansi_bottom));
    return out;
}

std::vector<std::string> App::build_playlist_manage_panel(int total_width, int height) const {
    int inner = total_width - 4;
    std::string border_ansi = ansi_for(settings_.border_color, false);
    std::string border_ansi_bottom = ansi_for(settings_.border_color_bottom, false);
    std::string bar = border_ansi + settings_.box_vertical + "\x1b[0m";
    std::vector<std::string> out;
    // The ◀ marks whichever pane has the keys: this list when the search pane
    // (build_playlist_manage_search_panel(), drawn right above) is not the one.
    out.push_back(box_top(std::string("SAVED PLAYLISTS") +
                              (playlist_->manage_filter == 1       ? " [CREATED]"
                                   : playlist_->manage_filter == 2 ? " [ALL GIVEN]"
                                                                   : "") +
                              (playlist_->manage_focus == 1 ? focus_indicator(settings_, border_ansi) : std::string()),
                          total_width, border_ansi));

    const int list_height = std::max(1, height); // the caller already left room for the search pane

    int total = static_cast<int>(playlist_->manage_view.size());
    if (total == 0) {
        int mid = list_height / 2;
        for (int row = 0; row < list_height; ++row) {
            std::string content;
            if (row == mid) {
                std::string text = apply_font_map(playlist_->manage_query.empty() ? "NO SAVED PLAYLISTS YET" : "NO MATCHING PLAYLISTS", settings_.font_map);
                int left = std::max(0, (inner - display_width(text)) / 2);
                content = std::string(left, ' ') + text;
            }
            std::string padded = pad_right(truncate_str(content, inner), inner);
            std::string list_ansi = ansi_for(settings_.list_color, false);
            out.push_back(bar + " " + list_ansi + padded + "\x1b[0m " + bar);
        }
        out.push_back(box_bottom(total_width, "", border_ansi_bottom));
        return out;
    }

    int scroll = std::clamp(playlist_->manage_selected - list_height / 2, 0, std::max(0, total - list_height));
    const int idx_w = index_width(static_cast<size_t>(std::max(0, total)));
    for (int row = 0; row < list_height; ++row) {
        int idx = scroll + row;
        std::string content;
        if (idx < total) {
            const auto& p = playlist_->manage_view[idx];
            const int count_w = 10;
            int name_w = std::max(5, inner - idx_w - 2 - 2 - count_w);
            std::string t_idx = apply_font_map(std::to_string(idx + 1), settings_.font_map);
            std::string t_name = apply_font_map(p.name, settings_.font_map);
            if (p.imported && playlist_->manage_filter != 1) t_name += " \u2193"; // a given (imported) one, between the created ones
            std::string t_count = std::to_string(p.track_count) + (p.track_count == 1 ? " track" : " tracks");
            content = pad_right(t_idx, idx_w) + settings_.list_separator + " " + pad_right(truncate_str(t_name, name_w), name_w) + settings_.list_separator +
                " " + pad_right(t_count, count_w);
        }
        bool sel = (idx == playlist_->manage_selected) && idx < total;
        std::string padded = pad_right(truncate_str(content, inner), inner);
        if (sel) {
            std::string cursor_ansi = cursor_sgr(settings_.list_cursor_color, settings_.list_cursor_bg_color);
            out.push_back(bar + " " + cursor_ansi + padded + "\x1b[0m " + bar);
        } else {
            std::string list_ansi = ansi_for(settings_.list_color, false) + bg_ansi_for(settings_.list_inactive_bg_color);
            out.push_back(bar + " " + list_ansi + padded + "\x1b[0m " + bar);
        }
    }
    std::string footer;
    int remaining = total - (scroll + list_height);
    if (remaining > 0) footer = "( " + std::to_string(remaining) + " more )";
    out.push_back(box_bottom(total_width, footer, border_ansi_bottom));
    return out;
}

// Assembles the full-screen playlist editor overlay. Structured like the
// Browse view's own stack of boxed panels (a header box, then side-by-
// side boxed sub-panels, then a plain hint/status line) rather than
// Settings' absolute-positioned single mega-box -- same box-drawing
// vocabulary (box_top/box_line/box_bottom), simpler composition.
void App::build_playlist_screen(std::ostringstream& frame, int W, int target_height) const {
    if (W < 60) W = 60;
    std::string border = ansi_for(settings_.border_color, false);
    std::string border_bottom = ansi_for(settings_.border_color_bottom, false);
    const std::string HI = "\x1b[7m", R = "\x1b[0m";

    int fixed_rows = 3; // the two strip lines + bottom border
    { // title on the border line + the settings-style tab strip (no numbers); the pane below stays separate.
        // On the CREATE / EDIT tab the name field sits on the strip's second line, left of the tab indicators
        // (which are pushed to the right so the 25 characters of a name always fit).
        const int name_max = 25;
        const std::string prefix = " Name: ";
        const std::string dirty_mark = playlist_->edit_dirty ? " *" : "";
        const int mark_w = static_cast<int>(dirty_mark.size());
        const int field_w = name_max + 1; // 25 characters + the caret block
        const int inner_w = static_cast<int>(prefix.size()) + field_w + 2 + 2 + 1; // room for " *" and the " â" focus mark always: the strip never jumps
        std::string line2;
        int line2_cols = 0;
        if (playlist_->tab == 0) {
            std::string field;
            int field_cols = 0;
            if (playlist_->edit_focus == 0) {
                if (text_engaged("playlist-name")) { // edit mode: the CHANGE colours of the Colors tab (as in the meta editor and Settings)
                    EditPaint p = paint_edit_field(playlist_->edit_name, edit_caret_, edit_anchor_, field_w, change_sgr(settings_), true);
                    field = change_sgr(settings_) + p.s + "\x1b[0m";
                    field_cols = p.cols;
                } else {
                    field = truncate_str(playlist_->edit_name.empty() ? std::string("(ENTER = type a name)") : playlist_->edit_name, field_w);
                    field_cols = static_cast<int>(display_width(field));
                }
            } else {
                field = truncate_str(playlist_->edit_name.empty() ? std::string("(untitled)") : playlist_->edit_name, field_w);
                field_cols = static_cast<int>(display_width(field));
            }
            std::string focus_mark;
            int focus_w = 0;
            if (playlist_->edit_focus == 0) {
                focus_mark = " " + focus_sgr(settings_) + "\xe2\x97\x80" + "\x1b[0m";
                focus_w = 2;
            }
            line2 = prefix + field + dirty_mark + "\x1b[0m" + focus_mark;
            line2_cols = static_cast<int>(prefix.size()) + field_cols + mark_w + focus_w;
        }
        const auto strip = menu_tab_strip(W, "PLAYLISTS", {"CREATE / EDIT", "SAVED PLAYLISTS"}, playlist_->tab, border, border, settings_.box_upper_left,
                                          settings_.box_upper_right, settings_.box_vertical, inner_w, line2, line2_cols,
                                          ansi_for(settings_.tab_current_color, false), ansi_for(settings_.tab_other_color, false));
        frame << strip.first << "\n" << strip.second << "\n";
    }
    frame << box_bottom(W, "", border_bottom) << "\n";

    // Sized to the room the terminal has (via target_height) with an 8-row
    // floor on short terminals. It has no fixed cap, so a maximised window is filled to the bottom.
    // Sized against BOTH bounds that matter (same reasoning as
    // build_meta_screen()): target_height is player_view_height(), but
    // clamp_output_rows() keeps term_rows_ - 1 lines and a full-width
    // prompt here can wrap, so never lay out taller than the screen.
    int budget = std::min(target_height, term_rows_ - 1);
    // -5: the panel box's own top+bottom border rows (added by
    // build_playlist_*_panel(), which draw a box around the panel_h rows
    // they're handed) plus the TWO legend lines + status line below it. The
    // old "-2" forgot the border rows, which made the frame 1-2 lines too
    // tall and chopped the green status line -- "removed ...", "deleted ...",
    // "added ..." -- off every single frame. Keeping that sum exact is also
    // what stops the second legend row (the text-field keys) from pushing
    // the frame past term_rows_ - 1 and scrolling the terminal.
    int panel_h = std::max(8, budget - fixed_rows - 5); // no upper cap: fills a maximised window (-5: 2 border rows + the 2-row legend + the status row)
    if (playlist_->tab == 0) {
        // Stacked, full width: playlist box (above), LIBRARY, then TRACKS.
        // The two panes together take exactly the lines the old side-by-
        // side pair did (panel_h rows + 2 borders), so the whole screen
        // keeps its height. LIBRARY spends 3 lines on chrome (top border,
        // Filename|Title|Artist header, bottom border), TRACKS 2, which
        // leaves panel_h - 3 data rows to split roughly 1:3.
        // The SEARCH LIBRARY pane above them costs 3 more lines (top border,
        // input row, bottom border), which come out of the TRACKS pane.
        // LIBRARY has two rows more and TRACKS two fewer than the plain 1:3 split, and the third legend row ("Sort")
        // costs TRACKS one more, so the frame keeps its height.
        int data_rows = std::max(5, panel_h - 6);
        int lib_rows = std::max(2, data_rows / 4);
        int track_rows = data_rows - lib_rows;
        lib_rows += 2;
        track_rows = std::max(2, track_rows - 3);
        for (auto& l : build_playlist_search_panel(W)) frame << l << "\n";
        for (auto& l : build_playlist_library_panel(W, lib_rows)) frame << l << "\n";
        for (auto& l : build_playlist_tracks_panel(W, track_rows)) frame << l << "\n";
    } else {
        // The SEARCH PLAYLISTS pane takes 3 lines, so the list
        // gives up two rows net and the screen keeps its height.
        for (auto& l : build_playlist_manage_search_panel(W)) frame << l << "\n";
        for (auto& l : build_playlist_manage_panel(W, panel_h - 3)) frame << l << "\n";
    }

    // Footer: a full key legend (gray, "\x1b[90m") plus a status line
    // (green, "\x1b[38;5;246m") below it -- exactly the colors and layout
    // Settings' own footer uses (see build_settings_screen()'s
    // "[TAB] Switch | ... " line and its status_line_ line just below).
    if (playlist_->confirm_exit) {
        std::string prompt = "Save changes to \"" + (playlist_->edit_name.empty() ? std::string("(untitled)") : playlist_->edit_name) +
            "\" before exiting?   [Y]es   [N]o   [ESC] cancel";
        frame << "\x1b[43;30m " << prompt << " \x1b[0m\n";
        frame
            << "\n\n"; // the legend's two rows + the status row stay reserved (the prompt is the first of the three), so a prompt never changes the layout above it
    } else if (playlist_->confirm_delete) {
        std::string name = (playlist_->manage_selected >= 0 && playlist_->manage_selected < static_cast<int>(playlist_->manage_view.size()))
            ? playlist_->manage_view[playlist_->manage_selected].name
            : std::string();
        std::string prompt = "Delete playlist \"" + name + "\"? This can't be undone.   [Y]es   [N]o   [ESC] cancel";
        frame << "\x1b[41;97m " << prompt << " \x1b[0m\n";
        frame << "\n\n";
    } else {
        // Left/Right and ESC say what they do RIGHT NOW (see
        // handle_playlist_key()): in a text box that was typed into they move
        // the caret / leave the box, everywhere else they switch the tab /
        // close the editor.
        const char* field = playlist_->tab == 1 ? (playlist_->manage_focus == 0 ? "playlist-manage-search" : "")
            : playlist_->edit_focus == 0        ? "playlist-name"
            : playlist_->edit_focus == 1        ? "playlist-lib-search"
                                                : "";
        const bool in_text = *field && text_engaged(field);
        // The legend is a small tree table, like the meta editor's: two rows (Move / list keys)
        // on both tabs, so the footer always has the same height and fits 120 x 30 (shorter labels on narrower terminals).
        const std::string lr = in_text ? "[\u2190\u2192] Cursor" : "[\u2190\u2192] Switch Tab\001Tab";
        const std::string esc = in_text ? "[ESC] Leave field" : "[ESC] Clear / Exit\001Exit";
        std::vector<LegendGroup> groups;
        if (playlist_->tab == 1) {
            groups.push_back(
                {"Move",
                 {lr, "[TAB] Focus", "[\u2191\u2193] Navi.", "[SHIFT+\u2191\u2193] Page", "[CTRL+\u2191\u2193] Top/bottom\001Top/bot.", "[ENTER] Load", esc}});
            groups.push_back({"Playlist", {"[DEL] Delete", "[e/i] Export/Import", "[c/g] Created / All given\001Filter"}});
        } else {
            groups.push_back({"Move",
                              {lr, "[TAB] Focus", "[\u2191\u2193] Navi.", "[SHIFT+\u2191\u2193] Page", "[CTRL+\u2191\u2193] Top/bottom\001Top/bot.",
                               "[ENTER] Add/Load", esc}});
            groups.push_back({"Tracks", {"[DEL] Remove", "[4/5] Move \u2191\u2193", "[CTRL+s] Save", "[SHIFT+a] Add folder", "[SHIFT+u] Undo add"}});
            groups.push_back({"Sort", {"[SHIFT+t] Sort / filter", "[/f:] Search folders", "[SHIFT+v] Audio / Video", "[SHIFT+r] Rescan"}});
        }
        {
            const auto lrows = layout_legend_tree(groups, W - 1);
            for (size_t i = 0; i < lrows.size(); ++i) frame << " " << paint_legend(settings_, lrows, i, border, 0, true) << "\n";
        }
        // The track under the cursor is a file that is gone: say so, in the header colour (its row is in the border colour)
        const bool hover_missing = playlist_->tab == 0 && playlist_->edit_focus == 2 && playlist_->edit_track_selected >= 0 &&
            playlist_->edit_track_selected < static_cast<int>(playlist_->edit_tracks.size()) &&
            playlist_->edit_tracks[static_cast<size_t>(playlist_->edit_track_selected)].missing;
        if (hover_missing) frame << ansi_for(settings_.header_color, false) << "missing file" << "\x1b[0m\n";
        else if (!playlist_->status.empty()) frame << "\x1b[38;5;246m" << playlist_->status << "\x1b[0m\n";
        else frame << "\n";
    }
}

} // namespace mousiki
