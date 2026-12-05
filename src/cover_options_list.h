// The list of COVER OPTIONS (the meta editor's first button under the fields): what the disk shows of a track with a video (five modes),
// "Automatic", "No cover" (only while it is the choice) and the pictures that can be the track's cover. Its rules without the rest of the
// player: cover_options_gather() looks on the disk (the pictures near the track and its paired song, the picture inside the file, the
// covers of its album, a picture file typed as a full path, the pictures in the folders around the track whose names match the search),
// cover_options_items() makes the list from that. The overlay's keys and drawing stay in App (app_metacover.cpp); the choices are kept by
// the cover store (cover_store.h). (tests: tests/test_cover_options_list.cpp)
#pragma once
#include <filesystem>
#include <string>
#include <vector>

#include "cover_store.h"

namespace muisc {

// One row of the list. special: 0 a picture (c), 1 Automatic (the search decides), 2 No cover, 10..14 what the disk shows (mode 0..4).
struct MetaCovItem { int special = 0; CoverCandidate c; };

// The modes of what the disk shows of a track with a video (cover_track_video_mode()): rows 10..14 of the list.
inline constexpr int kCoverModeRows = 5;
inline constexpr int kCoverModeFirst = 10;
// "As in the settings (default)", "The cover", ... (the list's labels)
const char* cover_mode_label(int mode);
// "as in the VIDEO SETTINGS", "the cover", ... (the status line after ENTER on a mode)
const char* cover_mode_status(int mode);

// The choice a picture stands for (a file path, or kCoverEmbedded for the picture inside the file).
std::string cover_choice_of(const CoverCandidate& c);
// The choice ENTER makes of a row: "" (Automatic), kCoverNone (No cover) or the picture's.
std::string cover_options_choice(const MetaCovItem& it);
bool cover_is_picture_name(const std::filesystem::path& p);
// The search with spaces and quotes around it taken away (a pasted path): a picture file of this name is listed wherever it lives.
std::string cover_options_typed(const std::string& query);

// What was found on the disk for one track and one search.
struct CoverListFound {
    std::filesystem::path track;              // the track itself (the picture inside it)
    std::vector<CoverCandidate> near_track;   // cover_candidates(track): its folder and its fetched covers
    std::vector<CoverCandidate> near_pair;    // the same for the song a video is paired with
    bool embedded = false;                    // the file has a picture inside (looked at only when the search can list it)
    std::vector<std::filesystem::path> album_files;   // the covers of the track's album (album_covers())
    std::filesystem::path typed;              // the search is the full path of a picture file that exists
    std::vector<std::filesystem::path> nearby;   // the pictures around the track whose names match the search, in the order they were found
};
// Looks on the disk. `pair_song`: the song the track (a video) is paired with ("" = none); `album`: the track's album tag ("" = none).
CoverListFound cover_options_gather(const std::filesystem::path& track, const std::string& pair_song, const std::string& album,
                                    const std::string& query);
// How many matching pictures around the track are listed at most.
inline constexpr int kCoverNearbyMax = 300;

// The list: with an empty search the five modes, Automatic, (No cover while it is `choice`,) the picture inside the file and the
// pictures; with a search only the pictures whose labels (or file names) match. The picture in use goes to the top of the pictures.
// `msg` is set to a hint when there is no picture at all to pick (an empty search), else left alone.
std::vector<MetaCovItem> cover_options_items(const std::string& query, const std::string& choice, const CoverListFound& found,
                                             std::string* msg);
// The row the list opens on: the choice in use (Automatic for none), else the first.
int cover_options_open_row(const std::vector<MetaCovItem>& items, const std::string& choice);
// TAB onto the pictures: the one in use (else Automatic, else the first row that is not a mode); -1 = none.
int cover_options_picture_row(const std::vector<MetaCovItem>& items, const std::string& choice);
bool cover_options_has_modes(const std::vector<MetaCovItem>& items);

// d / DEL on a row.
enum class CoverDelete {
    NoCover,       // Automatic or the picture inside the file: the track gets no cover at all
    AlreadyNone,   // the No cover row
    Nothing,       // a mode: nothing to delete
    NotDeletable,  // a picture that cannot be deleted
    Ask,           // a picture file: ask first, then delete it from the disk
};
CoverDelete cover_options_delete(const MetaCovItem& it);

}  // namespace muisc
