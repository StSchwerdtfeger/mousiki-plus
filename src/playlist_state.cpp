// The playlist editor's editing rules (playlist_state.h).
#include "playlist_state.h"

#include <algorithm>
#include <unordered_map>
#include <unordered_set>

#include "path_utf8.h"

namespace mousiki {

void PlaylistState::reset_for_new() {
    export_open = false;
    tab = 0;
    edit_focus = 0;
    edit_name.clear();
    edit_orig_name.clear();
    edit_imported = false;
    edit_tracks.clear();
    edit_lib_query.clear();
    edit_lib_selected = 0;
    edit_row_sel = 0;
    folder_open.clear();
    add_undo.clear();
    edit_track_selected = 0;
    status.clear();
    edit_dirty = false;
    confirm_exit = false;
    confirm_delete = false;
    manage_query.clear();
    manage_focus = 1; // land in the list: Enter/DEL work immediately; Tab goes to the search box
}

std::vector<PlaylistLibRow> PlaylistState::lib_rows() const {
    std::vector<std::string> order;
    std::unordered_map<std::string, std::vector<int>> members;
    for (size_t i = 0; i < edit_lib_view.size(); ++i) {
        const std::string dir = path_utf8(edit_lib_view[i].path.parent_path());
        auto it = members.find(dir);
        if (it == members.end()) {
            order.push_back(dir);
            it = members.emplace(dir, std::vector<int>()).first;
        }
        it->second.push_back(static_cast<int>(i));
    }
    std::vector<PlaylistLibRow> rows;
    for (const std::string& dir : order) {
        const std::vector<int>& m = members[dir];
        const fs::path d = path_from_utf8(dir);
        PlaylistLibRow h;
        h.header = true;
        h.lib = m.front();
        h.folder = dir;
        const std::string parent = path_utf8(d.parent_path().filename());
        h.name = (parent.empty() ? std::string() : parent + " / ") + path_utf8(d.filename());
        if (h.name.empty()) h.name = dir;
        h.count = static_cast<int>(m.size());
        h.open = folder_open.count(dir) > 0;
        rows.push_back(h);
        if (!h.open) continue;
        for (int li : m) {
            PlaylistLibRow f;
            f.header = false;
            f.lib = li;
            f.folder = dir;
            f.count = 0;
            f.open = false;
            rows.push_back(f);
        }
    }
    return rows;
}

void PlaylistState::lib_move(int delta, bool folder_view) {
    if (!folder_view) {
        const int total = static_cast<int>(edit_lib_view.size());
        if (total > 0) edit_lib_selected = std::clamp(edit_lib_selected + delta, 0, total - 1);
        return;
    }
    const auto rows = lib_rows();
    if (rows.empty()) return;
    edit_row_sel = std::clamp(edit_row_sel + delta, 0, static_cast<int>(rows.size()) - 1);
    edit_lib_selected = rows[static_cast<size_t>(edit_row_sel)].lib;
}

bool PlaylistState::toggle_folder_at_cursor() {
    const auto rows = lib_rows();
    if (edit_row_sel < 0 || edit_row_sel >= static_cast<int>(rows.size()) || !rows[static_cast<size_t>(edit_row_sel)].header) return false;
    const std::string f = rows[static_cast<size_t>(edit_row_sel)].folder;
    if (!folder_open.erase(f)) folder_open.insert(f);
    return true;
}

void PlaylistState::add_hovering() {
    if (edit_lib_selected < 0 || edit_lib_selected >= static_cast<int>(edit_lib_view.size())) return;
    const auto& t = edit_lib_view[static_cast<size_t>(edit_lib_selected)];
    for (auto& existing : edit_tracks) {
        if (existing.path == t.path) {
            status = "already in the playlist";
            return;
        }
    }
    PlaylistTrack pt;
    pt.title = t.title;
    pt.artist = t.folder_artist;
    pt.path = t.path;
    pt.missing = false;
    edit_tracks.push_back(std::move(pt));
    add_undo.push_back({t.path});
    edit_dirty = true;
    status.clear();
}

void PlaylistState::add_folder(const std::vector<LocalTrack>& all) {
    if (edit_lib_selected < 0 || edit_lib_selected >= static_cast<int>(edit_lib_view.size())) return;
    const fs::path dir = edit_lib_view[static_cast<size_t>(edit_lib_selected)].path.parent_path();
    std::unordered_set<std::string> have;
    for (const auto& e : edit_tracks) have.insert(path_utf8(e.path));
    std::vector<fs::path> added;
    size_t total = 0;
    for (const auto& t : all) {
        if (t.path.parent_path() != dir) continue;
        ++total;
        if (!have.insert(path_utf8(t.path)).second) continue;
        PlaylistTrack pt;
        pt.title = t.title;
        pt.artist = t.folder_artist;
        pt.path = t.path;
        pt.missing = false;
        edit_tracks.push_back(std::move(pt));
        added.push_back(t.path);
    }
    if (total == 0) {
        status = "nothing to add -- no titles in this folder";
        return;
    }
    if (added.empty()) {
        status = "all " + std::to_string(total) + " titles of the folder are in the playlist already";
        return;
    }
    add_undo.push_back(added);
    edit_dirty = true;
    status = "added " + std::to_string(added.size()) + " titles of \"" + path_utf8(dir.filename()) + "\" (SHIFT+u takes them back)";
}

void PlaylistState::undo_add() {
    if (add_undo.empty()) {
        status = "nothing to undo";
        return;
    }
    const std::vector<fs::path> last = add_undo.back();
    add_undo.pop_back();
    size_t n = 0;
    for (const auto& p : last) {
        for (size_t i = 0; i < edit_tracks.size(); ++i)
            if (edit_tracks[i].path == p) {
                edit_tracks.erase(edit_tracks.begin() + static_cast<long>(i));
                ++n;
                break;
            }
    }
    edit_track_selected = std::clamp(edit_track_selected, 0, std::max(0, static_cast<int>(edit_tracks.size()) - 1));
    edit_dirty = true;
    status = "undone: " + std::to_string(n) + (n == 1 ? " title" : " titles") + " taken out again";
}

void PlaylistState::remove_hovering() {
    if (edit_track_selected < 0 || edit_track_selected >= static_cast<int>(edit_tracks.size())) return;
    const std::string removed_title = edit_tracks[static_cast<size_t>(edit_track_selected)].title;
    edit_tracks.erase(edit_tracks.begin() + edit_track_selected);
    status = "removed \"" + removed_title + "\"";
    edit_track_selected = std::clamp(edit_track_selected, 0, std::max(0, static_cast<int>(edit_tracks.size()) - 1));
    edit_dirty = true;
}

void PlaylistState::move_hovering(int dir) {
    if (edit_tracks.empty()) return;
    const int target = edit_track_selected + dir;
    if (target < 0 || target >= static_cast<int>(edit_tracks.size())) return; // already at an edge
    std::swap(edit_tracks[static_cast<size_t>(edit_track_selected)], edit_tracks[static_cast<size_t>(target)]);
    edit_track_selected = target;
    edit_dirty = true;
}

std::string PlaylistState::save_name() const {
    std::string name = edit_name;
    while (!name.empty() && name.front() == ' ') name.erase(name.begin());
    while (!name.empty() && name.back() == ' ') name.pop_back();
    return name;
}

bool PlaylistState::save_renames(const std::string& name) const {
    return !edit_orig_name.empty() && PlaylistManager::sanitize_name(edit_orig_name) != PlaylistManager::sanitize_name(name);
}

}  // namespace mousiki
