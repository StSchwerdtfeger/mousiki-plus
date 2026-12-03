// Saving a playlist into a folder that cannot be created: the error must name that folder, so a message such as
// "Read-only file system" can be traced back to the PlaylistsPath / music folder that caused it.
#include <fstream>

#include "playlist_manager.h"
#include "path_utf8.h"
#include "test_framework.h"

using namespace muisc;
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
