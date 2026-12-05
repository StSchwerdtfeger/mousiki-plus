// The meta data editor's rules that only touch its state (meta_state.h).
#include "meta_state.h"

#include <algorithm>
#include <unordered_map>
#include <unordered_set>

#include "path_utf8.h"

namespace mousiki {

const MetaEditEntry* MetaState::entry(const std::string& path) const {
    for (const auto& e : session)
        if (e.path == path) return &e;
    return nullptr;
}

MetaEditEntry& MetaState::touch_entry(const std::string& path) {
    for (auto& e : session)
        if (e.path == path) return e;
    MetaEditEntry e;
    e.path = path;
    session.push_back(std::move(e));
    return session.back();
}

void MetaState::set_field(const std::string& path, int f, const std::string& v) {
    MetaEditEntry& e = touch_entry(path);
    e.edited[f] = true;
    e.value[f] = v;
    e.fetched[f] = false;           // typed over: it is the user's own value now, not a fetched suggestion
    e.choices[f].clear();
    e.choice_aux[f].clear();
}

std::string MetaState::hovering_path() const {
    if (tab == 1) { // the fetch list's rows ARE the titles
        if (fetch_list.empty()) return {};
        const int i = std::clamp(fetch_selected, 0, static_cast<int>(fetch_list.size()) - 1);
        return fetch_list[static_cast<size_t>(i)];
    }
    if (lib_view.empty()) return {};
    const int i = std::clamp(lib_selected, 0, static_cast<int>(lib_view.size()) - 1);
    return path_utf8(lib_view[static_cast<size_t>(i)].path);
}

std::vector<MetaFolderRow> MetaState::folder_rows() const {
    std::vector<std::string> order;
    std::unordered_map<std::string, std::vector<int>> members;
    for (size_t i = 0; i < lib_view.size(); ++i) {
        const std::string dir = path_utf8(lib_view[i].path.parent_path());
        auto it = members.find(dir);
        if (it == members.end()) {
            order.push_back(dir);
            it = members.emplace(dir, std::vector<int>()).first;
        }
        it->second.push_back(static_cast<int>(i));
    }
    std::vector<MetaFolderRow> rows;
    for (const std::string& dir : order) {
        const std::vector<int>& m = members[dir];
        MetaFolderRow h;
        h.header = true;
        h.lib = m.front();
        h.folder = dir;
        h.name = path_utf8(path_from_utf8(dir).filename());
        if (h.name.empty()) h.name = dir;
        h.count = static_cast<int>(m.size());
        h.closed = folder_closed.count(dir) > 0;
        rows.push_back(h);
        if (h.closed) continue;
        int n = 0;
        for (int li : m) {
            MetaFolderRow f;
            f.lib = li;
            f.folder = dir;
            f.num = ++n;
            rows.push_back(f);
        }
    }
    return rows;
}

int MetaState::folder_cursor(const std::vector<MetaFolderRow>& rows) const {
    if (!folder_hover.empty())
        for (size_t i = 0; i < rows.size(); ++i)
            if (rows[i].header && rows[i].folder == folder_hover) return static_cast<int>(i);
    for (size_t i = 0; i < rows.size(); ++i)
        if (!rows[i].header && rows[i].lib == lib_selected) return static_cast<int>(i);
    if (lib_selected >= 0 && lib_selected < static_cast<int>(lib_view.size())) {
        const std::string dir = path_utf8(lib_view[static_cast<size_t>(lib_selected)].path.parent_path());
        for (size_t i = 0; i < rows.size(); ++i)
            if (rows[i].header && rows[i].folder == dir) return static_cast<int>(i);
    }
    return 0;
}

void MetaState::open_choice(const std::string& path) {
    const MetaEditEntry* e = entry(path);
    if (!e || field < 0 || field >= kMetaFieldCount || !e->needs_choice(field)) return;
    choice_open = true;
    choice_field = field;
    choice_sel = 0;
    for (size_t k = 0; k < e->choices[field].size(); ++k) {
        if (e->choices[field][k] == e->value[field]) {
            choice_sel = static_cast<int>(k);
            break;
        }
    }
}

bool MetaState::pick_choice(const std::string& path) {
    const MetaEditEntry* ce = entry(path);
    const int f = choice_field;
    if (!ce || f < 1 || f >= kMetaFieldCount || choice_sel < 0 || choice_sel >= static_cast<int>(ce->choices[f].size())) {
        choice_open = false;
        return false;
    }
    MetaEditEntry& e = touch_entry(path);
    const size_t k = static_cast<size_t>(choice_sel);
    e.value[f] = e.choices[f][k];
    e.edited[f] = true;
    // An album carries its year: while the year is still a fetched suggestion, it follows the album that was picked.
    const int ya = static_cast<int>(MetaField::Year);
    if (f == static_cast<int>(MetaField::Album) && k < e.choice_aux[f].size() && !e.choice_aux[f][k].empty() && e.fetched[ya] && e.edited[ya]) {
        e.value[ya] = e.choice_aux[f][k];
        e.choices[ya].clear();
        e.choice_aux[ya].clear();
        e.fetched[ya] = false;
    }
    e.choices[f].clear();
    e.choice_aux[f].clear();
    e.fetched[f] = false;             // decided: from now on it is drawn like any confirmed edit
    choice_open = false;
    status = std::string(meta_field_label(f)) + ": " + e.value[f];
    return true;
}

bool MetaState::discard_choice(const std::string& path) {
    const int f = choice_field;
    choice_open = false;
    if (f < 1 || f >= kMetaFieldCount) return false;
    for (size_t i = 0; i < session.size(); ++i) {
        if (session[i].path != path) continue;
        session[i].clear_field(f);      // back to what the file has
        if (!session[i].any_edited()) session.erase(session.begin() + static_cast<long>(i));
        break;
    }
    status = std::string("discarded the fetched ") + meta_field_label(f) + " and its options";
    return true;
}

bool MetaState::queue_for_fetch(const std::string& path) {
    for (const auto& p : fetch_list) {
        if (p == path) {
            status = "already on the fetch list (" + std::to_string(fetch_list.size()) + " queued)";
            return false;
        }
    }
    fetch_list.push_back(path);
    fetch_selected = static_cast<int>(fetch_list.size()) - 1;
    status = "added to fetch list (" + std::to_string(fetch_list.size()) + " queued)";
    return true;
}

bool MetaState::queue_view_for_fetch() {
    if (lib_view.empty()) {
        status = "nothing to add -- the library pane is empty";
        return false;
    }
    std::unordered_set<std::string> queued(fetch_list.begin(), fetch_list.end());
    size_t added = 0;
    for (const auto& t : lib_view) {
        std::string path = path_utf8(t.path);
        if (queued.insert(path).second) {
            fetch_list.push_back(std::move(path));
            ++added;
        }
    }
    if (added == 0) {
        status = "all " + std::to_string(lib_view.size()) + " titles are on the fetch list already (" + std::to_string(fetch_list.size()) + " queued)";
        return false;
    }
    status = "added " + std::to_string(added) + (added == 1 ? " title" : " titles") + " to the fetch list" +
        (added < lib_view.size() ? " (" + std::to_string(lib_view.size() - added) + " already on it)" : std::string()) + " -- " +
        std::to_string(fetch_list.size()) + " queued";
    return true;
}

bool MetaState::queue_folder_for_fetch(const std::string& folder) {
    std::unordered_set<std::string> queued(fetch_list.begin(), fetch_list.end());
    size_t total = 0, added = 0;
    for (const auto& t : lib_view) {
        if (path_utf8(t.path.parent_path()) != folder) continue;
        ++total;
        std::string path = path_utf8(t.path);
        if (queued.insert(path).second) {
            fetch_list.push_back(std::move(path));
            ++added;
        }
    }
    if (total == 0) {
        status = "nothing to add -- no titles in this folder";
        return false;
    }
    if (added == 0) {
        status = "all " + std::to_string(total) + " titles of the folder are on the fetch list already (" + std::to_string(fetch_list.size()) + " queued)";
        return false;
    }
    status = "added " + std::to_string(added) + (added == 1 ? " title" : " titles") + " of the folder to the fetch list" +
        (added < total ? " (" + std::to_string(total - added) + " already on it)" : std::string()) + " -- " + std::to_string(fetch_list.size()) + " queued";
    return true;
}

bool MetaState::unqueue(const std::string& path) {
    for (size_t i = 0; i < fetch_list.size(); ++i) {
        if (fetch_list[i] == path) {
            fetch_list.erase(fetch_list.begin() + static_cast<long>(i));
            status = "removed from fetch list (" + std::to_string(fetch_list.size()) + " queued)";
            return true;
        }
    }
    status = "not on the fetch list";
    return false;
}

void MetaState::toggle_fetch_opt(int i) {
    const unsigned before = fetch_opts;
    fetch_opts = meta_fetch_opt_toggle(fetch_opts, i);
    if (fetch_opts == before) {
        status = "at least one fetch option has to stay ticked";
        return;
    }
    const bool overwrites = !(fetch_opts & 1u);
    status = "fetches: " + meta_fetch_opt_summary(fetch_opts) +
        (overwrites ? " (existing tags of those kinds are overwritten)" : " (existing tags stay as they are)");
}

int MetaState::take_fetch_results(const std::vector<MetaFetchResult>& results) {
    int applied = 0;
    for (const auto& r : results) {
        if (!r.ok) continue;
        // Only the tags this entry was allowed to fetch are written; the rest of the answer is ignored.
        std::array<bool, kMetaFieldCount> want{};
        want.fill(true);
        auto wit = fetch_want.find(r.path);
        if (wit != fetch_want.end()) want = wit->second;
        MetaEditEntry& e = touch_entry(r.path);
        bool any = false;
        for (int i = 1; i < kMetaFieldCount; ++i) { // 0 = file name: AcoustID never renames anything
            if (!r.set[i] || !want[i]) continue;
            e.edited[i] = true;
            e.fetched[i] = true;                    // a fetched suggestion (several candidates -> shown in the legend colour)
            e.value[i] = r.value[i];
            e.choices[i] = r.choices[i];
            e.choice_aux[i] = r.choice_aux[i];
            if (!e.choices[i].empty()) e.value[i] = e.choices[i].front();   // the shown value is the first candidate
            any = true;
        }
        if (!r.note.empty() && fetch_note.empty()) fetch_note = r.note;
        if (any) {
            ++applied;
            fetch_ok_paths.push_back(r.path);
        }
    }
    return applied;
}

bool MetaState::drop_fetched_from_list() {
    bool changed = false;
    if (!fetch_ok_paths.empty() && !fetch_list.empty()) {
        std::vector<std::string> keep;
        for (const auto& p : fetch_list) {
            if (std::find(fetch_ok_paths.begin(), fetch_ok_paths.end(), p) == fetch_ok_paths.end()) keep.push_back(p);
        }
        fetch_list = std::move(keep);
        changed = true;
    }
    fetch_ok_paths.clear();
    return changed;
}

int MetaState::fields_needing_a_choice() const {
    int n = 0;
    for (const auto& en : session)
        for (int i = 0; i < kMetaFieldCount; ++i)
            if (en.needs_choice(i)) ++n;
    return n;
}

std::string MetaState::fetch_done_message(const MetaFetchOutcome& outcome) {
    const int need_choice = fields_needing_a_choice();
    std::string msg;
    if (outcome.cancelled) {
        msg = "AcoustID: cancelled after " + std::to_string(outcome.ok_count) + " ok";
        if (outcome.fail_count > 0) msg += ", " + std::to_string(outcome.fail_count) + " failed";
        msg += " -- the titles not fetched yet stay on the fetch list";
    } else if (outcome.python_missing || outcome.script_missing) {
        msg = "AcoustID: " + outcome.error;
    } else if (outcome.ok_count > 0 || outcome.fail_count > 0) {
        msg = "AcoustID: " + std::to_string(outcome.ok_count) + " ok";
        if (outcome.fail_count > 0) {
            msg += ", " + std::to_string(outcome.fail_count) + " failed";
            if (!outcome.error.empty()) msg += " (" + outcome.error + ")";
        }
    } else {
        msg = "AcoustID: " + (outcome.error.empty() ? std::string("no result") : outcome.error);
    }
    if (fetch_skipped > 0) msg += ", " + std::to_string(fetch_skipped) + " skipped (nothing missing)";
    if (!fetch_note.empty()) msg += " [" + fetch_note + "]";
    if (need_choice > 0) msg += " -- " + std::to_string(need_choice) + " field" + (need_choice == 1 ? " needs" : "s need") + " a choice (ENTER on the tag)";
    fetch_skipped = 0;
    fetch_note.clear();
    fetch_want.clear();
    return msg;
}

}  // namespace mousiki
