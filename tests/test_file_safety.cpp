// What must never lose or damage a user's files: cutting and tagging with ffmpeg, the book's .cue and notes files when they cannot be
// read, the radio's station list, very long recordings and a timeshift buffer on a full disk.
#include "test_framework.h"
#include "book_cue.h"
#include "book_notes.h"
#include "ffmpeg_copy.h"
#include "path_utf8.h"
#include "process_util.h"
#include "radio_stations.h"
#include "settings.h"
#include "timeshift_store.h"

#include <filesystem>
#include <fstream>
#include <sstream>

using namespace mousiki;
namespace fs = std::filesystem;

namespace {
fs::path temp_dir(const char* name) {
    const fs::path d = fs::temp_directory_path() / (std::string("mousiki_safety_test_") + name);
    std::error_code ec;
    fs::remove_all(d, ec);
    fs::create_directories(d);
    return d;
}
std::string slurp(const fs::path& f) {
    std::ifstream in(f, std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}
void put(const fs::path& f, const std::string& text) { std::ofstream(f, std::ios::binary) << text; }
bool have_tools() { return run_capture({"ffmpeg", "-version"}, false).ok() && run_capture({"ffprobe", "-version"}, false).ok(); }
double seconds_of(const fs::path& f) {
    const ProcResult r = run_capture({"ffprobe", "-v", "error", "-show_entries", "format=duration", "-of", "default=nw=1:nk=1", path_utf8(f)}, false);
    return std::strtod(r.out.c_str(), nullptr);
}
} // namespace

TEST(an_m4b_with_chapters_can_be_tagged_and_cut) {
    if (!have_tools()) return;   // (no ffmpeg here)
    const fs::path d = temp_dir("m4b");
    put(d / "meta.txt",
        ";FFMETADATA1\n[CHAPTER]\nTIMEBASE=1/1000\nSTART=0\nEND=5000\ntitle=One\n"
        "[CHAPTER]\nTIMEBASE=1/1000\nSTART=5000\nEND=10000\ntitle=Two\n");
    CHECK(run_capture({"ffmpeg", "-y", "-v", "error", "-f", "lavfi", "-i", "sine=d=10", "-i", path_utf8(d / "meta.txt"), "-map_metadata", "1", "-c:a", "aac",
                       path_utf8(d / "book.m4b")},
                      true)
              .ok());
    std::vector<std::string> tag = ffmpeg_copy_input(path_utf8(d / "book.m4b"));
    tag.insert(tag.end(), {"-map_metadata", "0", "-c", "copy", "-metadata", "title=New", path_utf8(d / "tagged.m4b")});
    CHECK(run_capture(tag, true).ok());
    const ProcResult ch = run_capture({"ffprobe", "-v", "error", "-show_chapters", path_utf8(d / "tagged.m4b")}, false);
    CHECK(ch.out.find("title=Two") != std::string::npos);   // the chapters are still there
    std::vector<std::string> cut = ffmpeg_copy_input(path_utf8(d / "book.m4b"), {"-ss", "0"});
    cut.insert(cut.end(), {"-t", "4"});
    const std::vector<std::string> codec = ffmpeg_cut_codec(path_utf8(d / "book.m4b"));
    cut.insert(cut.end(), codec.begin(), codec.end());
    cut.push_back(path_utf8(d / "part.m4b"));
    CHECK(run_capture(cut, true).ok());
    CHECK(std::abs(seconds_of(d / "part.m4b") - 4.0) < 0.2);
}

TEST(a_cut_flac_part_has_its_own_length) {
    if (!have_tools()) return;
    const fs::path d = temp_dir("flac");
    CHECK(run_capture({"ffmpeg", "-y", "-v", "error", "-f", "lavfi", "-i", "sine=d=12", path_utf8(d / "a.FLAC")}, true).ok());
    std::vector<std::string> cut = ffmpeg_copy_input(path_utf8(d / "a.FLAC"), {"-ss", "3"});
    cut.insert(cut.end(), {"-t", "4"});
    const std::vector<std::string> codec = ffmpeg_cut_codec(path_utf8(d / "a.FLAC"));
    cut.insert(cut.end(), codec.begin(), codec.end());
    cut.push_back(path_utf8(d / "b.flac"));
    CHECK(run_capture(cut, true).ok());
    CHECK(std::abs(seconds_of(d / "b.flac") - 4.0) < 0.2);
}

TEST(a_cue_that_cannot_be_read_is_never_written_over) {
    const fs::path d = temp_dir("cue");
    const fs::path f = d / "book.cue";
    fs::create_directory(f);   // something is there that cannot be read as a file (root can read any file, so not chmod)
    BookCue c;
    CHECK(!c.load(f));
    fs::remove(f);
    put(f, "REM BOOKMARK \"a.mp3\" 12.0 1\n");   // readable again between the load and the save
    c.set_raw("REM AUTOMARK", "\"a.mp3\" 1.0 2");
    CHECK(!c.save(f));
    CHECK_EQ(slurp(f), std::string("REM BOOKMARK \"a.mp3\" 12.0 1\n"));
    CHECK(c.load(f));
    CHECK(c.save(f));
}

TEST(notes_that_cannot_be_read_are_never_written_over) {
    const fs::path d = temp_dir("notes");
    const fs::path f = d / "book_notes.txt";
    fs::create_directory(f);
    std::vector<BookNote> v;
    CHECK(!book_notes::load(f, v));
    fs::remove(f);
    put(f, "keep me\n");
    CHECK(!book_notes::save(f, v));
    CHECK_EQ(slurp(f), std::string("keep me\n"));
    CHECK(book_notes::load(f, v));
    CHECK(book_notes::save(f, v));
}

TEST(station_list_keeps_hash_names_and_dial_frequencies) {
    const fs::path d = temp_dir("stations");
    const std::string file = path_utf8(d / "stations.txt");
    put(d / "stations.txt", "# a comment\nPlain | g | DE | MP3 | 128 | http://a.example/1\n");
    radio::set_storage_files(file, path_utf8(d / "lists.txt"), path_utf8(d / "presets.txt"));
    std::vector<radio::Station> all = radio::load_stations(nullptr);
    CHECK_EQ(all.size(), static_cast<size_t>(1));
    radio::Station s;
    s.name = "#1 Hits FM";
    s.url = "http://a.example/2";
    s.dial_mhz = radio::dial_for_name(s.name) > 100.0 ? 88.1 : 101.3;
    all.push_back(s);
    CHECK(radio::save_all_stations(all));
    const std::vector<radio::Station> back = radio::load_stations(nullptr);
    radio::set_storage_files("", "", "");
    CHECK_EQ(back.size(), static_cast<size_t>(2));
    if (back.size() != 2) return;
    CHECK_EQ(back[1].name, std::string("#1 Hits FM"));
    CHECK(std::abs(back[1].dial_mhz - s.dial_mhz) < 0.05);
    CHECK(!back[1].favorite);
}

TEST(a_recording_over_4_gb_keeps_a_usable_header) {
    CHECK_EQ(radio::wav_data_bytes(48000), 192000u);
    CHECK_EQ(radio::wav_data_bytes(48000LL * 3600 * 7), 0xFFFFFFFFu - 36u);   // 7 hours: the largest size, not a wrapped one
}

TEST(a_timeshift_buffer_that_cannot_be_written_says_so) {
    std::error_code ec;
    if (!fs::exists("/dev/full", ec)) return;   // (Linux only: a disk that is always full)
    {   // a file that cannot even be opened (its folder is a file): failed from the start, and still so after a new tune
        const auto blocker = std::filesystem::temp_directory_path() / "mousiki_ts_blocker";
        { std::ofstream(blocker) << "a file, not a folder"; }
        radio::TimeshiftStore none;
        CHECK(!none.open((blocker / "shift.pcm").string(), 48000));
        CHECK(none.failed());
        none.reset();
        CHECK(none.failed());
        std::filesystem::remove(blocker);
    }
    radio::TimeshiftStore st;
    if (!st.open("/dev/full", radio::kRate * 60)) return;
    const std::vector<float> sound(static_cast<size_t>(radio::kRate) * radio::kChannels, 0.25f);
    CHECK(st.write(st.reset(), sound.data(), static_cast<size_t>(radio::kRate)));   // the station plays on
    CHECK(st.failed());
    std::vector<int16_t> out(200);
    CHECK_EQ(st.read_raw(0, out.data(), 100), static_cast<size_t>(0));
}

#if !defined(_WIN32)
TEST(saving_keeps_a_linked_config_file_a_link) {
    const fs::path d = temp_dir("link");
    put(d / "dotfiles.txt", "old\n");
    fs::create_symlink(d / "dotfiles.txt", d / "config.txt");
    CHECK(write_text_atomic(d / "config.txt", "new\n", true));
    CHECK(fs::is_symlink(d / "config.txt"));
    CHECK_EQ(slurp(d / "dotfiles.txt"), std::string("new\n"));
}
#endif
