// Saving a file so that a power cut cannot leave it empty (durable_file.h): the rename after the flush, over an old file or not.
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include "durable_file.h"
#include "settings.h"
#include "test_framework.h"

using namespace mousiki;
namespace fs = std::filesystem;

namespace {
std::string read_all(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}
void write(const fs::path& p, const std::string& s) { std::ofstream(p, std::ios::binary | std::ios::trunc) << s; }
}  // namespace

TEST(durable_rename_replaces_and_creates) {
    const fs::path dir = fs::temp_directory_path() / "mousiki_durable_test";
    fs::remove_all(dir);
    fs::create_directories(dir);
    write(dir / "a.tmp", "new");
    std::error_code ec;
    durable_rename(dir / "a.tmp", dir / "a.txt", ec);   // no old file
    CHECK(!ec);
    CHECK_EQ(read_all(dir / "a.txt"), std::string("new"));
    CHECK(!fs::exists(dir / "a.tmp"));
    write(dir / "a.tmp", "newer");
    durable_rename(dir / "a.tmp", dir / "a.txt", ec);   // over the old one
    CHECK(!ec);
    CHECK_EQ(read_all(dir / "a.txt"), std::string("newer"));
    durable_rename(dir / "missing.tmp", dir / "b.txt", ec);   // nothing to rename: the error of the rename
    CHECK(static_cast<bool>(ec));
    CHECK(!fs::exists(dir / "b.txt"));
    CHECK(flush_file_to_disk(dir / "a.txt"));
    CHECK(!flush_file_to_disk(dir / "missing.txt"));
    flush_folder_to_disk(dir);   // (no result: it must simply not fail)
    // the config files' writer goes through it
    CHECK(write_text_atomic(dir / "c.txt", "Volume=50\n", /*binary=*/true));   // (text mode writes \r\n on Windows)
    CHECK_EQ(read_all(dir / "c.txt"), std::string("Volume=50\n"));
    CHECK(!fs::exists(dir / "c.txt.tmp"));
    fs::remove_all(dir);
}
