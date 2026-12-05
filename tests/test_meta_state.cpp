// The meta data editor's rules that only touch its state (meta_state.h): pending edits, the fetch list, the choice among fetched
// candidates and how a fetch's answers join the session.
#include "meta_state.h"
#include "path_utf8.h"
#include "test_framework.h"

using namespace mousiki;
namespace fs = std::filesystem;

namespace {
LocalTrack track(const std::string& folder, const std::string& name) {
    LocalTrack t;
    t.path = fs::path("lib") / folder / (name + ".mp3");
    t.title = name;
    return t;
}
std::string p(const std::string& folder, const std::string& name) { return (fs::path("lib") / folder / (name + ".mp3")).u8string(); }
constexpr int kArtist = static_cast<int>(MetaField::Artist);
constexpr int kAlbum = static_cast<int>(MetaField::Album);
constexpr int kYear = static_cast<int>(MetaField::Year);
}  // namespace

TEST(meta_state_typed_value_replaces_a_fetched_suggestion) {
    MetaState m;
    CHECK(m.entry("x") == nullptr);
    MetaEditEntry& e = m.touch_entry("x");
    e.fetched[kArtist] = true;
    e.choices[kArtist] = {"A", "B"};
    m.set_field("x", kArtist, "Mine");
    const MetaEditEntry* got = m.entry("x");
    CHECK(got != nullptr);
    CHECK(got->edited[kArtist]);
    CHECK_EQ(got->value[kArtist], std::string("Mine"));
    CHECK(!got->fetched[kArtist]);
    CHECK(got->choices[kArtist].empty());
    CHECK_EQ(m.session.size(), size_t(1));   // the same entry, not a second one
}

TEST(meta_state_fetch_list_rules) {
    MetaState m;
    m.lib_view = {track("Alpha", "a1"), track("Alpha", "a2"), track("Beta", "b1")};
    CHECK(m.queue_for_fetch(p("Alpha", "a1")));
    CHECK_EQ(m.status, std::string("added to fetch list (1 queued)"));
    CHECK(!m.queue_for_fetch(p("Alpha", "a1")));
    CHECK_EQ(m.status, std::string("already on the fetch list (1 queued)"));
    CHECK(m.queue_folder_for_fetch(path_utf8(fs::path("lib") / "Alpha")));
    CHECK_EQ(m.status, std::string("added 1 title of the folder to the fetch list (1 already on it) -- 2 queued"));
    CHECK(m.queue_view_for_fetch());
    CHECK_EQ(m.status, std::string("added 1 title to the fetch list (2 already on it) -- 3 queued"));
    CHECK(!m.queue_view_for_fetch());
    CHECK_EQ(m.status, std::string("all 3 titles are on the fetch list already (3 queued)"));
    CHECK(m.unqueue(p("Alpha", "a2")));
    CHECK_EQ(m.status, std::string("removed from fetch list (2 queued)"));
    CHECK(!m.unqueue(p("Alpha", "a2")));
    CHECK_EQ(m.status, std::string("not on the fetch list"));
    // the hovered title: the fetch list's row on tab 1, the library's on tab 0
    m.tab = 1;
    m.fetch_selected = 9;
    CHECK_EQ(m.hovering_path(), p("Beta", "b1"));
    m.tab = 0;
    m.lib_selected = 1;
    CHECK_EQ(m.hovering_path(), p("Alpha", "a2"));
}

TEST(meta_state_fetch_answers_join_the_session) {
    MetaState m;
    m.fetch_list = {"f1", "f2", "f3"};
    std::array<bool, kMetaFieldCount> only_album{};
    only_album[kAlbum] = true;
    m.fetch_want["f1"] = only_album;
    MetaFetchResult r1;
    r1.path = "f1";
    r1.ok = true;
    r1.set[kArtist] = r1.set[kAlbum] = true;
    r1.value[kArtist] = "Someone";
    r1.value[kAlbum] = "First";
    r1.choices[kAlbum] = {"First", "Second"};
    r1.choice_aux[kAlbum] = {"1999", "2004"};
    r1.note = "MusicBrainz not reachable";
    MetaFetchResult r2;
    r2.path = "f2";
    r2.ok = false;
    CHECK_EQ(m.take_fetch_results({r1, r2}), 1);
    const MetaEditEntry* e = m.entry("f1");
    CHECK(e && !e->edited[kArtist]);          // not wanted: ignored
    CHECK(e && e->edited[kAlbum] && e->fetched[kAlbum] && e->value[kAlbum] == "First");
    CHECK(e && e->needs_choice(kAlbum));
    CHECK_EQ(m.fields_needing_a_choice(), 1);
    CHECK(m.drop_fetched_from_list());
    CHECK_EQ(m.fetch_list.size(), size_t(2));   // f1 got an answer; f2 and f3 still need a try
    MetaFetchOutcome out;
    out.ok_count = 1;
    out.fail_count = 1;
    out.error = "no match";
    m.fetch_skipped = 1;
    CHECK_EQ(m.fetch_done_message(out),
             std::string(
                 "AcoustID: 1 ok, 1 failed (no match), 1 skipped (nothing missing) [MusicBrainz not reachable] -- 1 field needs a choice (ENTER on the tag)"));
    CHECK(m.fetch_note.empty() && m.fetch_skipped == 0 && m.fetch_want.empty());
}

TEST(meta_state_picking_an_album_sets_its_year) {
    MetaState m;
    MetaEditEntry& e = m.touch_entry("f");
    e.edited[kAlbum] = e.fetched[kAlbum] = true;
    e.value[kAlbum] = "First";
    e.choices[kAlbum] = {"First", "Second"};
    e.choice_aux[kAlbum] = {"1999", "2004"};
    e.edited[kYear] = e.fetched[kYear] = true;
    e.value[kYear] = "1999";
    m.field = kAlbum;
    m.open_choice("f");
    CHECK(m.choice_open);
    CHECK_EQ(m.choice_sel, 0);
    m.choice_sel = 1;
    CHECK(m.pick_choice("f"));
    CHECK(!m.choice_open);
    const MetaEditEntry* g = m.entry("f");
    CHECK(g->value[kAlbum] == "Second" && !g->fetched[kAlbum] && g->choices[kAlbum].empty());
    CHECK(g->value[kYear] == "2004" && !g->fetched[kYear]);
    CHECK_EQ(m.status, std::string("ALBUM: Second"));
    // nothing left to choose: the overlay does not open, a pick does nothing
    m.open_choice("f");
    CHECK(!m.choice_open);
    CHECK(!m.pick_choice("nope"));
}

TEST(meta_state_discarding_a_fetched_value) {
    MetaState m;
    MetaEditEntry& e = m.touch_entry("f");
    e.edited[kArtist] = e.fetched[kArtist] = true;
    e.value[kArtist] = "A";
    e.choices[kArtist] = {"A", "B"};
    m.field = kArtist;
    m.open_choice("f");
    CHECK(m.discard_choice("f"));
    CHECK(m.session.empty());   // nothing else was pending: the entry goes
    CHECK_EQ(m.status, std::string("discarded the fetched ARTIST and its options"));
}

TEST(meta_state_folder_rows_and_fetch_options) {
    MetaState m;
    m.lib_view = {track("Alpha", "a1"), track("Beta", "b1"), track("Alpha", "a2")};
    auto rows = m.folder_rows();
    CHECK_EQ(rows.size(), size_t(5));   // Alpha (2), Beta (1), all open
    CHECK(rows[0].header && rows[0].count == 2 && rows[0].name == "Alpha");
    CHECK(!rows[2].header && rows[2].num == 2 && rows[2].lib == 2);
    m.lib_selected = 2;
    CHECK_EQ(m.folder_cursor(rows), 2);
    m.folder_closed.insert(path_utf8(fs::path("lib") / "Alpha"));
    rows = m.folder_rows();
    CHECK_EQ(rows.size(), size_t(3));
    CHECK_EQ(m.folder_cursor(rows), 0);   // a file of a closed folder: its header
    // the fetch options: the last ticked box stays
    m.fetch_opts = kMetaFetchDefault;
    m.toggle_fetch_opt(0);
    CHECK_EQ(m.status, std::string("at least one fetch option has to stay ticked"));
    m.toggle_fetch_opt(1);
    CHECK(m.status.find("overwritten") != std::string::npos);
}
