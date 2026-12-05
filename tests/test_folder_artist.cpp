// The "artist" a list shows for a file whose tags are not read: the folder's name, but never for a library folder itself (the download folder).
#include "test_framework.h"
#include "local_source.h"

using namespace mousiki;

TEST(folder_artist_is_none_for_a_library_folder_itself) {
    set_library_root_dirs({"/music", "/music/MeowerShell-yt-dlp/", "/other/dl"});
    CHECK_EQ(folder_artist_for("/music/MeowerShell-yt-dlp/Song.opus"), std::string("-"));   // the download folder, nested in another root
    CHECK_EQ(folder_artist_for("/music/Song.mp3"), std::string("-"));                       // directly in a root
    CHECK_EQ(folder_artist_for("/other/dl/Song.mp3"), std::string("-"));
    CHECK_EQ(folder_artist_for("/music/Beatles/Song.mp3"), std::string("Beatles"));          // an artist folder keeps its name
    CHECK_EQ(folder_artist_for("/music/MeowerShell-yt-dlp/Sub/Song.mp3"), std::string("Sub"));
    CHECK_EQ(folder_artist_for("Song.mp3"), std::string("-"));                               // no folder at all
    set_library_root_dirs({});
}
