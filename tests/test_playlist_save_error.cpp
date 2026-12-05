// Saving a playlist into a folder that cannot be created: the error must name that folder, so a message such as
// "Read-only file system" can be traced back to the PlaylistsPath / music folder that caused it.
#include <fstream>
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
