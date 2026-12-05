// The list of COVER OPTIONS (cover_options_list.h).
#include "cover_options_list.h"

#include <algorithm>
#include <system_error>

#include "path_utf8.h"
#include "picture_formats.h"
#include "utf8_util.h"

namespace mousiki {

namespace fs = std::filesystem;

namespace {
constexpr const char* kInsideTheFile = "inside the file";

// "folder/name.png", the label of a picture found by its path
std::string label_of(const fs::path& f) { return path_utf8(f.parent_path().filename()) + "/" + path_utf8(f.filename()); }
CoverCandidate::Kind kind_of(const fs::path& f) {
    return path_utf8(f.parent_path().filename()) == kFetchedCoversDir ? CoverCandidate::Fetched : CoverCandidate::Folder;
}
}  // namespace

const char* cover_mode_label(int mode) {
    static const char* const labels[kCoverModeRows] = {"As in the settings (default)", "The cover", "The video thumbnail, else the cover", "The plain disk",
                                                       "The cover, else the video thumbnail"};
    return labels[std::clamp(mode, 0, kCoverModeRows - 1)];
}

const char* cover_mode_status(int mode) {
    static const char* const names[kCoverModeRows] = {"as in the VIDEO SETTINGS", "the cover", "a frame of its video, else the cover", "the plain disk",
                                                      "the cover, a frame of its video when it has no cover"};
    return names[std::clamp(mode, 0, kCoverModeRows - 1)];
}

std::string cover_choice_of(const CoverCandidate& c) { return c.kind == CoverCandidate::Embedded ? std::string(kCoverEmbedded) : path_utf8(c.file); }

std::string cover_options_choice(const MetaCovItem& it) {
    if (it.special == 1) return "";
    if (it.special == 2) return kCoverNone;
    return cover_choice_of(it.c);
}

bool cover_is_picture_name(const fs::path& p) {
    const std::string e = ascii_lower_str(path_utf8(p.extension()));
    for (const char* x : kCoverPictureExtensions)
        if (e == x) return true;
    return false;
}

std::string cover_options_typed(const std::string& query) {
    std::string typed = query;
    while (!typed.empty() && (typed.back() == ' ' || typed.back() == '"')) typed.pop_back();
    while (!typed.empty() && (typed.front() == ' ' || typed.front() == '"')) typed.erase(typed.begin());
    return typed;
}

CoverListFound cover_options_gather(const fs::path& track, const std::string& pair_song, const std::string& album, const std::string& query) {
    CoverListFound f;
    f.track = track;
    const std::string q = ascii_lower_str(query);
    f.near_track = cover_candidates(track, false);
    if (!pair_song.empty()) f.near_pair = cover_candidates(path_from_utf8(pair_song), false);   // a video: the pictures around its song too
    if (q.empty() || std::string(kInsideTheFile).find(q) != std::string::npos) f.embedded = has_embedded_picture(track);
    if (!album.empty()) f.album_files = album_covers(track.parent_path(), album, track, false, false).files;
    if (q.empty()) return f;
    // the full path of a picture file typed (or pasted) into the search
    const std::string typed = cover_options_typed(query);
    const fs::path tp = path_from_utf8(typed);
    std::error_code ec;
    if (!typed.empty() && tp.is_absolute() && cover_is_picture_name(tp) && fs::is_regular_file(tp, ec)) f.typed = tp;
    // a search by file name also looks into the folders around the track (the folder above it, two levels down). At most
    // kCoverNearbyMax of them are listed; the ones found above may come again here (listed once), so that many more are kept.
    const size_t keep = static_cast<size_t>(kCoverNearbyMax) + f.near_track.size() + f.near_pair.size() + f.album_files.size() + 1;
    const fs::path root = track.parent_path().has_parent_path() ? track.parent_path().parent_path() : track.parent_path();
    ec.clear();
    fs::recursive_directory_iterator it(root, fs::directory_options::skip_permission_denied, ec), end;
    for (; !ec && it != end && f.nearby.size() < keep; it.increment(ec)) {
        if (it.depth() > 2) {
            it.disable_recursion_pending();
            continue;
        }
        std::error_code e2;
        if (!it->is_regular_file(e2) || !cover_is_picture_name(it->path())) continue;
        if (ascii_lower_str(path_utf8(it->path().filename())).find(q) == std::string::npos) continue;
        f.nearby.push_back(it->path());
    }
    return f;
}

std::vector<MetaCovItem> cover_options_items(const std::string& query, const std::string& choice, const CoverListFound& found, std::string* msg) {
    const std::string q = ascii_lower_str(query);
    std::vector<MetaCovItem> items;
    if (q.empty()) {
        for (int m = 0; m < kCoverModeRows; ++m) items.push_back({kCoverModeFirst + m, {}}); // what the disk shows of a track with a video (a mode of its own)
        items.push_back({1, {}});
    }
    std::vector<fs::path> seen;
    auto is_seen = [&](const fs::path& p) { return std::find(seen.begin(), seen.end(), p) != seen.end(); };
    auto add = [&](const CoverCandidate& c) {
        if (!q.empty() && ascii_lower_str(c.label).find(q) == std::string::npos) return;
        if (is_seen(c.file)) return;
        seen.push_back(c.file);
        items.push_back({0, c});
    };
    for (const auto& c : found.near_track) add(c);
    for (const auto& c : found.near_pair) add(c);
    if (found.embedded && (q.empty() || std::string(kInsideTheFile).find(q) != std::string::npos)) {
        CoverCandidate e;
        e.kind = CoverCandidate::Embedded;
        e.file = found.track;
        e.label = kInsideTheFile;
        items.insert(items.begin() + (q.empty() ? 5 : 0), MetaCovItem{0, e});
    }
    // the covers of the track's album (its fetched covers in other folders, the pictures chosen for it)
    for (const auto& file : found.album_files) {
        CoverCandidate c;
        c.file = file;
        c.kind = kind_of(file);
        c.label = label_of(file);
        add(c);
    }
    if (!q.empty()) {
        if (!found.typed.empty() && !is_seen(found.typed)) { // (whatever its name: it was typed)
            seen.push_back(found.typed);
            CoverCandidate c;
            c.file = found.typed;
            c.kind = CoverCandidate::Folder;
            c.label = label_of(found.typed);
            items.push_back({0, c});
        }
        int count = 0;
        for (const fs::path& p : found.nearby) {
            if (count >= kCoverNearbyMax) break;
            if (is_seen(p)) continue;
            seen.push_back(p);
            CoverCandidate c;
            c.file = p;
            c.kind = kind_of(p);
            c.label = label_of(p);
            items.push_back({0, c});
            ++count;
        }
    }
    const bool shows_none = q.empty() && choice == kCoverNone;
    if (shows_none) items.insert(items.begin() + 5, MetaCovItem{2, {}}); // (listed only while it is the choice: [DEL] on Automatic sets it)
    { // the picture in use goes to the top of the pictures: the way to the options above it is short
        const size_t top = q.empty() ? (shows_none ? 6 : 5) : 0;
        if (!choice.empty()) {
            for (size_t i = top + 1; i < items.size(); ++i) {
                const MetaCovItem& it = items[i];
                if (it.special == 0 && cover_choice_of(it.c) == choice) {
                    std::rotate(items.begin() + static_cast<long>(top), items.begin() + static_cast<long>(i), items.begin() + static_cast<long>(i) + 1);
                    break;
                }
            }
        }
    }
    if (q.empty() && msg) { // nothing to pick from: say how to get a picture in
        bool any = false;
        for (const MetaCovItem& it : items)
            if (it.special == 0) {
                any = true;
                break;
            }
        if (!any) *msg = "no picture found near this track: [/] and type the full path of a picture file (it is listed, ENTER picks it)";
    }
    return items;
}

int cover_options_open_row(const std::vector<MetaCovItem>& items, const std::string& choice) {
    for (size_t i = 0; i < items.size(); ++i) {
        const MetaCovItem& it = items[i];
        if ((choice.empty() && it.special == 1) || (choice == kCoverNone && it.special == 2) || (it.special == 0 && cover_choice_of(it.c) == choice))
            return static_cast<int>(i);
    }
    return 0;
}

int cover_options_picture_row(const std::vector<MetaCovItem>& items, const std::string& choice) {
    const int n = static_cast<int>(items.size());
    for (int i = 0; i < n; ++i) {
        const MetaCovItem& it = items[static_cast<size_t>(i)];
        if ((it.special == 1 && choice.empty()) || (it.special == 0 && !choice.empty() && cover_choice_of(it.c) == choice)) return i;
    }
    for (int i = 0; i < n; ++i)
        if (items[static_cast<size_t>(i)].special < kCoverModeFirst) return i;
    return -1;
}

bool cover_options_has_modes(const std::vector<MetaCovItem>& items) { return !items.empty() && items[0].special >= kCoverModeFirst; }

CoverDelete cover_options_delete(const MetaCovItem& it) {
    if (it.special == 1 || (it.special == 0 && it.c.kind == CoverCandidate::Embedded)) return CoverDelete::NoCover;
    if (it.special == 2) return CoverDelete::AlreadyNone;
    if (it.special != 0) return CoverDelete::Nothing;
    return cover_deletable(it.c) ? CoverDelete::Ask : CoverDelete::NotDeletable;
}

} // namespace mousiki
