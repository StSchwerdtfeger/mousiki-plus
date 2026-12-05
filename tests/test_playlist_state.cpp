// The playlist editor's editing rules (playlist_state.h): adding (once), a whole folder, undo, remove, move, the folder view, the name.
#include <filesystem>

#include "playlist_state.h"
#include "test_framework.h"

using namespace mousiki;
namespace fs = std::filesystem;

namespace {
LocalTrack track(const std::string& folder, const std::string& name) {
    LocalTrack t;
    t.path = fs::path("lib") / folder / (name + ".mp3");
    t.title = name;
    t.folder_artist = folder;
    return t;
}
std::vector<LocalTrack> library() { return {track("Alpha", "a1"), track("Alpha", "a2"), track("Beta", "b1"), track("Beta", "b2"), track("Beta", "b3")}; }
std::string titles(const PlaylistState& p) {
    std::string s;
    for (const auto& t : p.edit_tracks) s += (s.empty() ? "" : ",") + t.title;
    return s;
}
}  // namespace

TEST(playlist_state_adds_a_title_once_and_takes_it_back) {
    PlaylistState p;
    p.reset_for_new();
    p.edit_lib_view = library();
    p.add_hovering();
    CHECK_EQ(titles(p), std::string("a1"));
    CHECK(p.edit_dirty);
    CHECK_EQ(p.edit_tracks[0].artist, std::string("Alpha"));
    p.add_hovering();
    CHECK_EQ(p.status, std::string("already in the playlist"));
    CHECK_EQ(titles(p), std::string("a1"));
    p.lib_move(+3, false);
    p.add_hovering();
    CHECK_EQ(titles(p), std::string("a1,b2"));
    p.lib_move(+10, false);   // (stops at the last file)
    CHECK_EQ(p.edit_lib_selected, 4);
    p.undo_add();
    CHECK_EQ(titles(p), std::string("a1"));
    CHECK_EQ(p.status, std::string("undone: 1 title taken out again"));
    p.undo_add();
    p.undo_add();
    CHECK_EQ(p.status, std::string("nothing to undo"));
}

TEST(playlist_state_adds_a_folder_without_doubles) {
    PlaylistState p;
    const std::vector<LocalTrack> all = library();
    p.edit_lib_view = all;
    p.edit_lib_selected = 3;   // b2
    p.add_hovering();
    p.add_folder(all);
    CHECK_EQ(titles(p), std::string("b2,b1,b3"));
    CHECK_EQ(p.status, std::string("added 2 titles of \"Beta\" (SHIFT+u takes them back)"));
    p.add_folder(all);
    CHECK_EQ(p.status, std::string("all 3 titles of the folder are in the playlist already"));
    p.undo_add();   // the folder's two
    CHECK_EQ(titles(p), std::string("b2"));
    CHECK_EQ(p.status, std::string("undone: 2 titles taken out again"));
}

TEST(playlist_state_moves_and_removes_titles) {
    PlaylistState p;
    p.edit_lib_view = library();
    for (int i = 0; i < 3; ++i) {
        p.edit_lib_selected = i;
        p.add_hovering();
    }
    p.edit_dirty = false;
    p.move_hovering(-1);   // at the top: nothing
    CHECK_EQ(titles(p), std::string("a1,a2,b1"));
    CHECK(!p.edit_dirty);
    p.move_hovering(+1);
    CHECK_EQ(titles(p), std::string("a2,a1,b1"));
    CHECK_EQ(p.edit_track_selected, 1);
    CHECK(p.edit_dirty);
    p.edit_track_selected = 2;
    p.remove_hovering();
    CHECK_EQ(titles(p), std::string("a2,a1"));
    CHECK_EQ(p.status, std::string("removed \"b1\""));
    CHECK_EQ(p.edit_track_selected, 1);   // the cursor stays on the list
}

TEST(playlist_state_folder_view_groups_the_hits) {
    PlaylistState p;
    p.edit_lib_view = library();
    auto rows = p.lib_rows();
    CHECK_EQ(rows.size(), size_t(2));   // two closed folders
    CHECK(rows[0].header);
    CHECK_EQ(rows[0].count, 2);
    CHECK_EQ(rows[1].count, 3);
    CHECK(rows[1].name.find("Beta") != std::string::npos);
    p.lib_move(+1, true);   // the second folder
    CHECK_EQ(p.edit_lib_selected, 2);
    CHECK(p.toggle_folder_at_cursor());   // opens it
    rows = p.lib_rows();
    CHECK_EQ(rows.size(), size_t(5));
    p.lib_move(+1, true);   // its first file
    CHECK(!p.toggle_folder_at_cursor());   // a file row: not a folder (ENTER adds it)
    CHECK_EQ(p.edit_lib_selected, 2);
    p.lib_move(-1, true);
    CHECK(p.toggle_folder_at_cursor());   // closes it again
    CHECK_EQ(p.lib_rows().size(), size_t(2));
}

TEST(playlist_state_name_and_rename) {
    PlaylistState p;
    p.edit_name = "  Road Trip ";
    CHECK_EQ(p.save_name(), std::string("Road Trip"));
    CHECK(!p.save_renames("Road Trip"));   // a new playlist is never a rename
    p.edit_orig_name = "Road Trip";
    CHECK(!p.save_renames("Road Trip"));
    CHECK(p.save_renames("Road Trip Two"));
    p.reset_for_new();
    CHECK(p.edit_name.empty() && p.edit_orig_name.empty() && p.edit_tracks.empty() && p.manage_focus == 1 && p.tab == 0);
}
