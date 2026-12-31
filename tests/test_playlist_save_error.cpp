// Saving a playlist into a folder that cannot be created: the error must name that folder, so a message such as
// "Read-only file system" can be traced back to the PlaylistsPath / music folder that caused it.
#include <fstream>
#include "file_name_util.h"
#include "playlist_manager.h"
#include "path_utf8.h"
#include "test_framework.h"
using namespace mousiki;
namespace fs = std::filesystem;
TEST(playlist_save_error_names_the_folder) {
    mt::TempHome home;
    // A regular file where the playlists folder should go: creating a folder below it must fail on every platform.
    const fs::path blocker = home.path() / "not_a_folder";
    { std::ofstream(blocker) << "x"; }
    const fs::path dir = blocker / "playlists";
    Playlist pl;
    pl.name = "road";
    std::string err;
    CHECK(!PlaylistManager::save(dir, pl, &err));
    CHECK(err.find(path_utf8(dir)) != std::string::npos);   // the message names the folder that failed
}

// Playlists saved in the fallback folder (the cache folder) are copied to the real folder once it is there: only the missing ones,
// nothing overwritten or deleted, the imported_lists subfolder too.
TEST(playlist_copy_missing_copies_only_what_is_not_there) {
    mt::TempHome home;
    const fs::path from = home.path() / "cache_pl", to = home.path() / "drive_pl";
    fs::create_directories(from / PlaylistManager::kImportedDir);
    fs::create_directories(to);
    { std::ofstream(from / "a.txt") << "new"; }
    { std::ofstream(from / "b.txt") << "from cache"; }
    { std::ofstream(from / "notes.md") << "not a playlist"; }
    { std::ofstream(from / PlaylistManager::kImportedDir / "c.txt") << "imported"; }
    { std::ofstream(to / "b.txt") << "on the drive"; }
    CHECK(PlaylistManager::copy_missing(from, to) == 2);   // a.txt and imported_lists/c.txt
    CHECK(fs::exists(to / "a.txt"));
    CHECK(fs::exists(to / PlaylistManager::kImportedDir / "c.txt"));
    CHECK(!fs::exists(to / "notes.md"));
    std::string b;
    {
        std::ifstream in(to / "b.txt");
        std::getline(in, b);
    }
    CHECK(b == "on the drive");                              // not overwritten
    CHECK(fs::exists(from / "a.txt"));                       // the source stays
    CHECK(PlaylistManager::copy_missing(from, to) == 0);     // a second run has nothing to do
    CHECK(PlaylistManager::copy_missing(home.path() / "nope", to) == 0);
}

// Which folder holds the playlists: the PLAYLIST PATH, else <first music folder>/playlists when that folder exists here, else the
// cache folder's playlists (a path from another machine, a drive that is not plugged in).
TEST(playlist_default_dir_falls_back_to_the_cache_folder) {
    mt::TempHome home;
    const fs::path cache = home.path() / "cache", music = home.path() / "music";
    fs::create_directories(music);
    CHECK(PlaylistManager::default_dir("/somewhere/else", path_utf8(music), cache) == path_from_utf8("/somewhere/else"));   // set: always that
    CHECK(PlaylistManager::default_dir("", path_utf8(music), cache) == music / "playlists");
    CHECK(PlaylistManager::default_dir("", path_utf8(home.path() / "unplugged_drive"), cache) == cache / "playlists");
    CHECK(PlaylistManager::default_dir("", "", cache) == cache / "playlists");
}

// Renaming songs rewrites the playlists that hold them: when the new text cannot be written (a full disk), the old playlist stays as it is.
TEST(playlist_rename_paths_keeps_the_playlist_when_it_cannot_be_written) {
    mt::TempHome home;
    const fs::path dir = home.path() / "playlists";
    fs::create_directories(dir);
    { std::ofstream(dir / "road.txt") << "/music/old.mp3\n/music/other.mp3\n"; }
    fs::create_directories(dir / "road.txt.tmp"); // (the temporary file of the write cannot be made)
    CHECK_EQ(PlaylistManager::rename_paths(dir, {{"/music/old.mp3", "/music/new.mp3"}}), 0);
    std::ifstream in(dir / "road.txt");
    std::string first;
    std::getline(in, first);
    CHECK_EQ(first, std::string("/music/old.mp3"));
}

TEST(download_file_stem_is_a_name_every_system_takes) {
    CHECK_EQ(download_file_stem("Song", "Band"), std::string("Song - Band"));
    CHECK_EQ(download_file_stem("Who? Me: \"yes\" <1|2> *", ""), std::string("Who_ Me_ _yes_ _1_2_ _"));
    CHECK_EQ(download_file_stem("a/b\\c\nd", ""), std::string("a_b_c_d"));
    CHECK_EQ(download_file_stem("Wait...", ""), std::string("Wait"));
    CHECK_EQ(download_file_stem("", ""), std::string("track"));
    CHECK(download_file_stem("CON", "") != std::string("CON"));
}
