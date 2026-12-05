// Saving the title of a tracker module (apply_meta_entry() on .it / .xm / .s3m / .mod): the song name in the header is
// overwritten in place, other tag fields cannot be stored there.
#include "test_framework.h"
#include "meta_editor.h"
#include "chip_meta.h"
#include "path_utf8.h"

#include <fstream>
#include <sstream>

using namespace mousiki;

namespace {
fs::path write_file(const std::string& name, const std::string& bytes) {
    const fs::path p = fs::temp_directory_path() / ("mousiki_mt_" + name);
    std::ofstream(p, std::ios::binary) << bytes;
    return p;
}
std::string read_file(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}
MetaEditEntry title_entry(const fs::path& p, const std::string& title) {
    MetaEditEntry e;
    e.path = path_utf8(p);
    e.edited[static_cast<int>(MetaField::Title)] = true;
    e.value[static_cast<int>(MetaField::Title)] = title;
    return e;
}
}

TEST(meta_tracker_it_title_is_written_in_the_header) {
    std::string data = "IMPM" + std::string(26, 'x') + std::string(200, '\x07');
    const fs::path p = write_file("a.it", data);
    std::string err;
    CHECK(apply_meta_entry(title_entry(p, "My Song"), &err, nullptr));
    const std::string out = read_file(p);
    CHECK_EQ(out.size(), data.size());
    CHECK_EQ(out.substr(0, 4), std::string("IMPM"));
    CHECK_EQ(std::string(out.c_str() + 4), std::string("My Song"));
    CHECK_EQ(out.substr(30), data.substr(30));   // everything after the name is untouched
    fs::remove(p);
}

TEST(meta_tracker_xm_and_mod_titles) {
    const fs::path x = write_file("b.xm", "Extended Module: " + std::string(20, ' ') + std::string(100, 'z'));
    std::string err;
    CHECK(apply_meta_entry(title_entry(x, "XM tune"), &err, nullptr));
    CHECK_EQ(std::string(read_file(x).c_str() + 17), std::string("XM tune"));
    fs::remove(x);
    const fs::path m = write_file("c.mod", std::string(20, 'q') + std::string(100, 'z'));
    CHECK(apply_meta_entry(title_entry(m, "A very long title that does not fit"), &err, nullptr));
    CHECK_EQ(read_file(m).substr(0, 20), std::string("A very long title th"));
    fs::remove(m);
}

TEST(meta_tracker_other_fields_go_to_the_side_file) {
    const fs::path dir = fs::temp_directory_path() / "mousiki_mt_dir";
    fs::remove_all(dir);
    fs::create_directories(dir);
    const fs::path p = dir / "d.it";
    std::ofstream(p, std::ios::binary) << ("IMPM" + std::string(26, 'x') + std::string(50, 'y'));
    MetaEditEntry e = title_entry(p, "T");
    e.edited[static_cast<int>(MetaField::Artist)] = true;
    e.value[static_cast<int>(MetaField::Artist)] = "Someone";
    e.edited[static_cast<int>(MetaField::Year)] = true;
    e.value[static_cast<int>(MetaField::Year)] = "1999";
    std::string err;
    CHECK(apply_meta_entry(e, &err, nullptr));
    CHECK_EQ(std::string(read_file(p).c_str() + 4), std::string("T"));          // the title is in the file for real
    CHECK(fs::exists(dir / "chip_tracker_meta data" / "metadata.json"));         // artist and year are in the side file
    std::string artist, title = "T", album, year;
    chipmeta::overlay(p, artist, title, album, year);
    CHECK_EQ(artist, std::string("Someone"));
    CHECK_EQ(year, std::string("1999"));
    CHECK_EQ(title, std::string("T"));
    // a rename takes the entry along
    MetaEditEntry r;
    r.path = path_utf8(p);
    r.edited[static_cast<int>(MetaField::FileName)] = true;
    r.value[static_cast<int>(MetaField::FileName)] = "renamed";
    std::string np;
    CHECK(apply_meta_entry(r, &err, &np));
    std::string a2, t2, b2, y2;
    chipmeta::overlay(dir / "renamed.it", a2, t2, b2, y2);
    CHECK_EQ(a2, std::string("Someone"));
    // clearing the artist removes it again, and with nothing left the folder goes
    MetaEditEntry c;
    c.path = path_utf8(dir / "renamed.it");
    c.edited[static_cast<int>(MetaField::Artist)] = true;
    c.edited[static_cast<int>(MetaField::Year)] = true;
    CHECK(apply_meta_entry(c, &err, nullptr));
    CHECK(!fs::exists(dir / "chip_tracker_meta data"));
    fs::remove_all(dir);
}

TEST(meta_sid_title_and_artist_are_written_into_the_header) {
    std::string h = "PSID";
    h.resize(0x7C, '\0');
    h[5] = 2;
    const fs::path p = write_file("e.sid", h);
    MetaEditEntry e = title_entry(p, "Tune");
    e.edited[static_cast<int>(MetaField::Artist)] = true;
    e.value[static_cast<int>(MetaField::Artist)] = "Hubbard";
    std::string err;
    CHECK(apply_meta_entry(e, &err, nullptr));
    const std::string out = read_file(p);
    CHECK_EQ(std::string(out.c_str() + 0x16), std::string("Tune"));
    CHECK_EQ(std::string(out.c_str() + 0x36), std::string("Hubbard"));
    CHECK(!fs::exists(p.parent_path() / "chip_tracker_meta data"));             // nothing needed the side file
    fs::remove(p);
}

TEST(meta_genre_of_a_tracker_module_goes_to_the_side_file_and_comes_back) {
    const fs::path dir = fs::temp_directory_path() / "mousiki_mt_genre";
    fs::remove_all(dir);
    fs::create_directories(dir);
    const fs::path p = dir / "g.xm";
    std::ofstream(p, std::ios::binary) << ("Extended Module: " + std::string(20, ' ') + std::string(100, 'z'));
    CHECK(chipmeta::side_genre(p).empty());
    MetaEditEntry e;
    e.path = path_utf8(p);
    e.edited[static_cast<int>(MetaField::Genre)] = true;
    e.value[static_cast<int>(MetaField::Genre)] = "Chiptune";
    std::string err;
    CHECK(apply_meta_entry(e, &err, nullptr));
    CHECK_EQ(chipmeta::side_genre(p), std::string("Chiptune"));
    fs::remove_all(dir);
}

TEST(meta_fetch_options_include_the_genre_and_combine_with_the_other_tags) {
    CHECK_EQ(kMetaFetchOptCount, 7);
    CHECK_EQ(std::string(meta_fetch_opt_label(6)), std::string("genre"));
    unsigned o = kMetaFetchDefault;                        // missing only
    o = meta_fetch_opt_toggle(o, 6);                       // genre: drops missing only
    CHECK_EQ(o, 1u << 6);
    o = meta_fetch_opt_toggle(o, 3);                       // + title
    CHECK_EQ(o, (1u << 6) | (1u << 3));
    CHECK_EQ(meta_fetch_opt_summary(o), std::string("title, genre"));
    o = meta_fetch_opt_toggle(o, 1);                       // all: alone again
    CHECK_EQ(o, 1u << 1);
    CHECK_EQ(meta_fetch_opt_toggle(1u << 6, 6), 1u << 6);  // the last ticked box stays
    CHECK_EQ(std::string(meta_field_name(static_cast<int>(MetaField::Genre))), std::string("genre"));
    CHECK_EQ(std::string(meta_field_label(static_cast<int>(MetaField::Genre))), std::string("GENRE"));
}
