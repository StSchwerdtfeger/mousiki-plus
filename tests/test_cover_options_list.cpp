// The list of COVER OPTIONS (cover_options_list.h): which rows, in which order, what a search lists, where the picture in use goes, the
// rows the keys land on and what d / DEL does on a row.
#include <filesystem>
#include <fstream>

#include "cover_options_list.h"
#include "path_utf8.h"
#include "test_framework.h"

using namespace mousiki;
namespace fs = std::filesystem;

namespace {
CoverCandidate pic(const std::string& dir, const std::string& name) {
    CoverCandidate c;
    c.file = fs::path("lib") / dir / name;
    c.label = name;
    return c;
}
std::string names(const std::vector<MetaCovItem>& items) {
    std::string s;
    for (const MetaCovItem& it : items) {
        s += s.empty() ? "" : ",";
        if (it.special >= kCoverModeFirst) s += "m" + std::to_string(it.special - kCoverModeFirst);
        else if (it.special == 1) s += "auto";
        else if (it.special == 2) s += "none";
        else s += it.c.kind == CoverCandidate::Embedded ? std::string("emb") : path_utf8(it.c.file.filename());
    }
    return s;
}
void touch(const fs::path& p) {
    fs::create_directories(p.parent_path());
    std::ofstream(p) << "x";
}
}  // namespace

TEST(cover_options_list_without_a_search) {
    CoverListFound f;
    f.track = fs::path("lib") / "A" / "song.mp3";
    f.near_track = {pic("A", "back.png"), pic("A", "cover.png")};
    f.near_pair = {pic("A", "cover.png"), pic("B", "pair.jpg")};   // (cover.png twice: listed once)
    f.embedded = true;
    std::string msg = "kept";
    auto items = cover_options_items("", "", f, &msg);
    CHECK_EQ(names(items), std::string("m0,m1,m2,m3,m4,emb,auto,back.png,cover.png,pair.jpg"));
    CHECK_EQ(msg, std::string("kept"));   // there are pictures: no hint
    CHECK_EQ(cover_options_open_row(items, ""), 6);   // Automatic
    CHECK(cover_options_has_modes(items));
    // the picture in use goes to the top of the pictures (where the first picture stands)
    const std::string use = path_utf8(fs::path("lib") / "B" / "pair.jpg");
    items = cover_options_items("", use, f, &msg);
    CHECK_EQ(names(items), std::string("m0,m1,m2,m3,m4,pair.jpg,emb,auto,back.png,cover.png"));
    CHECK_EQ(cover_options_open_row(items, use), 5);
    CHECK_EQ(cover_options_picture_row(items, use), 5);
    // No cover: listed (and in use) only while it is the choice
    items = cover_options_items("", kCoverNone, f, &msg);
    CHECK_EQ(names(items), std::string("m0,m1,m2,m3,m4,none,emb,auto,back.png,cover.png,pair.jpg"));
    CHECK_EQ(cover_options_open_row(items, kCoverNone), 5);
    CHECK_EQ(cover_options_picture_row(items, kCoverNone), 5);   // (none in use, no Automatic: the first row that is not a mode)
}

TEST(cover_options_list_with_a_search) {
    CoverListFound f;
    f.track = fs::path("lib") / "A" / "song.mp3";
    f.near_track = {pic("A", "back.png"), pic("A", "cover.png")};
    f.embedded = true;
    f.album_files = {fs::path("lib") / "C" / "fetched_covers" / "Backside.jpg"};
    f.typed = fs::path("x") / "typed.gif";
    f.nearby = {fs::path("lib") / "A" / "back.png", fs::path("lib") / "D" / "backyard.png"};
    std::string msg;
    auto items = cover_options_items("BACK", "", f, &msg);
    CHECK_EQ(names(items), std::string("back.png,Backside.jpg,typed.gif,backyard.png"));   // no modes, no Automatic; back.png once
    CHECK(!cover_options_has_modes(items));
    CHECK(items[1].c.kind == CoverCandidate::Fetched && items[1].c.label == "fetched_covers/Backside.jpg");
    CHECK(items[3].c.kind == CoverCandidate::Folder && items[3].c.label == "D/backyard.png");
    CHECK(msg.empty());
    // the picture inside the file matches a search for its label (cover_options_gather() lists only the pictures around the track whose
    // names match: none here)
    f.nearby.clear();
    items = cover_options_items("inside", "", f, &msg);
    CHECK_EQ(names(items), std::string("emb,typed.gif"));
    CHECK_EQ(cover_options_picture_row(items, ""), 0);
    // at most kCoverNearbyMax pictures around the track
    f.nearby.clear();
    for (int i = 0; i < kCoverNearbyMax + 20; ++i) f.nearby.push_back(fs::path("lib") / "E" / ("back" + std::to_string(i) + ".png"));
    items = cover_options_items("back", "", f, &msg);
    CHECK_EQ(items.size(), size_t(3 + kCoverNearbyMax));
}

TEST(cover_options_list_hint_and_choices) {
    CoverListFound f;
    std::string msg;
    auto items = cover_options_items("", "", f, &msg);
    CHECK_EQ(names(items), std::string("m0,m1,m2,m3,m4,auto"));
    CHECK(msg.find("no picture found near this track") == 0);
    CHECK_EQ(cover_options_choice(items[5]), std::string(""));
    MetaCovItem none{2, {}};
    CHECK_EQ(cover_options_choice(none), std::string(kCoverNone));
    MetaCovItem emb{0, {}};
    emb.c.kind = CoverCandidate::Embedded;
    CHECK_EQ(cover_options_choice(emb), std::string(kCoverEmbedded));
    CHECK(cover_options_delete(items[5]) == CoverDelete::NoCover);
    CHECK(cover_options_delete(emb) == CoverDelete::NoCover);
    CHECK(cover_options_delete(none) == CoverDelete::AlreadyNone);
    CHECK(cover_options_delete(items[0]) == CoverDelete::Nothing);
    CHECK_EQ(std::string(cover_mode_label(3)), std::string("The plain disk"));
    CHECK_EQ(std::string(cover_mode_status(3)), std::string("the plain disk"));
    CHECK_EQ(cover_options_typed("  \"/a/b c.png\" "), std::string("/a/b c.png"));
    CHECK(cover_is_picture_name("x.JPG") && !cover_is_picture_name("x.txt"));
}

TEST(cover_options_gather_looks_around_the_track) {
    const fs::path root = fs::temp_directory_path() / "mousiki_cover_options_test";
    fs::remove_all(root);
    touch(root / "lib" / "Album" / "song.wav");
    touch(root / "lib" / "Album" / "cover.png");
    touch(root / "lib" / "Album" / "notes.txt");
    touch(root / "lib" / "Other" / "zeta_pic.png");
    touch(root / "lib" / "Other" / "a" / "b" / "c" / "zeta_deep.png");   // three levels below the folder above the track: not looked at
    const fs::path track = root / "lib" / "Album" / "song.wav";
    CoverListFound f = cover_options_gather(track, "", "", "");
    CHECK_EQ(f.near_track.size(), size_t(1));
    CHECK(f.nearby.empty() && f.typed.empty());   // (no search: nothing around the track)
    f = cover_options_gather(track, "", "", "zeta");
    CHECK_EQ(f.nearby.size(), size_t(1));
    CHECK(!f.nearby.empty() && f.nearby[0].filename() == "zeta_pic.png");
    const std::string typed = path_utf8(root / "lib" / "Other" / "zeta_pic.png");
    f = cover_options_gather(track, "", "", " \"" + typed + "\"");
    CHECK(f.typed == root / "lib" / "Other" / "zeta_pic.png");
    std::string msg;
    const auto items = cover_options_items(" \"" + typed + "\"", "", f, &msg);
    CHECK_EQ(names(items), std::string("zeta_pic.png"));
    fs::remove_all(root);
}
