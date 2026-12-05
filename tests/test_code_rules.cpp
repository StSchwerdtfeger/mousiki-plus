// Rules about the shape of the code that a compiler does not check.
#include <filesystem>
#include <fstream>
#include <regex>
#include <sstream>
#include <string>

#include "test_framework.h"

namespace fs = std::filesystem;

// No mutable global in a header: state that several parts of the program read and write belongs to an object that owns it (the
// App, the RadioApp, a model) and is passed to whoever needs it -- the music player's and the audio book's App are alive at the same
// time, and a header-wide flag set by one of them was seen by the other. (A constant -- constexpr, const -- is fine; a module's own
// state lives in its .cpp file, behind functions.)
TEST(no_mutable_globals_in_headers) {
    const fs::path root = fs::path(__FILE__).parent_path().parent_path();
    std::error_code ec;
    if (!fs::exists(root / "src", ec)) return;   // (no source tree next to the test)
    const std::regex global(R"(^\s*(inline|extern)\s+(static\s+)?(?!const\b|constexpr\b)[A-Za-z_:<>, ]+?\s+\bg_[A-Za-z0-9_]+\s*(=|;|\{))");
    for (const char* dir : {"src", "src_radio", "src_audio_book"}) {
        for (const auto& e : fs::directory_iterator(root / dir, ec)) {
            if (e.path().extension() != ".h") continue;
            std::ifstream in(e.path());
            int n = 0;
            for (std::string l; std::getline(in, l);) {
                ++n;
                if (std::regex_search(l, global))
                    mt::fail(__FILE__, __LINE__, std::string(dir) + "/" + e.path().filename().string() + ":" + std::to_string(n) + ": a mutable global in a header: " + l);
            }
        }
    }
}
