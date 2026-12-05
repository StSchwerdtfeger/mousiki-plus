// Library filters (lib_filter.h): the query language, matching, and the file of the permanent ones.
#include "test_framework.h"
#include "lib_filter.h"
#include "text_edit.h"

using namespace mousiki;

namespace {
LibFilterRow row(const std::string& artist, const std::string& title, const std::string& album, const std::string& year, const std::string& path) {
    LibFilterRow r;
    r.artist = normalize_for_search(artist);
    r.title = normalize_for_search(title);
    r.album = normalize_for_search(album);
    r.year = year;
    r.path = normalize_for_search(path);
    const size_t slash = path.rfind('/'), dot = path.rfind('.');
    r.file = normalize_for_search(path.substr(slash + 1, dot - slash - 1));
    const size_t prev = path.rfind('/', slash - 1);
    r.folder = normalize_for_search(path.substr(prev + 1, slash - prev - 1));
    r.type = path.substr(dot);
    return r;
}
bool match(const std::string& q, const LibFilterRow& r) {
    std::vector<LibFilterTerm> t;
    std::string err;
    CHECK(parse_lib_filter(q, t, &err));
    return lib_filter_matches(t, r);
}
}

TEST(lib_filter_words_phrases_and_exclusions) {
    const LibFilterRow r = row("John Coltrane", "Blue Train", "Blue Train", "1958", "/music/Jazz/Coltrane/01 Blue Train.flac");
    CHECK(match("coltrane", r));
    CHECK(match("COLTRANE train", r));                 // every word, any order, any case
    CHECK(!match("coltrane miles", r));
    CHECK(match("\"blue train\"", r));
    CHECK(!match("\"train blue\"", r));
    CHECK(match("jazz -live", r));                     // a word of the path, an excluded one that is not there
    CHECK(!match("jazz -coltrane", r));
    CHECK(match("jose", row("Jos\xC3\xA9 Gonz\xC3\xA1lez", "x", "", "", "/m/a/b.mp3")));   // accents do not matter
}

TEST(lib_filter_fields_years_and_types) {
    const LibFilterRow r = row("John Coltrane", "Blue Train", "Giant Steps", "1959", "/music/Jazz/Coltrane/01 Blue Train.flac");
    CHECK(match("artist:coltrane", r));
    CHECK(!match("title:coltrane", r));
    CHECK(match("album:\"giant steps\" title:blue", r));
    CHECK(match("year:1959", r));
    CHECK(match("year:195", r));                       // a prefix of the digits
    CHECK(match("year:1950-1959", r));
    CHECK(!match("year:1960-1970", r));
    CHECK(match("year:1960-1950", row("a", "b", "c", "1955", "/m/c/d.mp3")));   // a range the wrong way round still works
    CHECK(match("type:flac", r));
    CHECK(match("type:.flac", r));
    CHECK(!match("type:mp3", r));
    CHECK(match("folder:coltrane", r));
    CHECK(match("file:\"01 blue\"", r));
    CHECK(match("-type:mp3 coltrane", r));
    CHECK(!match("year:1999", row("a", "b", "c", "", "/m/c/d.mp3")));   // no year at all: no match
}

TEST(lib_filter_refuses_what_it_cannot_use) {
    std::vector<LibFilterTerm> t;
    std::string err;
    CHECK(!parse_lib_filter("", t, &err));
    CHECK(!parse_lib_filter("   ", t, &err));
    CHECK(!parse_lib_filter("-live", t, &err));                 // only exclusions: everything but ... is no filter
    CHECK(!parse_lib_filter("mood:happy", t, &err));
    CHECK(err.find("unknown field") != std::string::npos);
    CHECK(!parse_lib_filter("\"open", t, &err));
    CHECK(!parse_lib_filter("year:abc", t, &err));
    CHECK(!parse_lib_filter("artist:", t, &err));
    CHECK(parse_lib_filter("artist:\"The Cure\" -live year:1980-1989", t, &err));
    CHECK_EQ(t.size(), static_cast<size_t>(3));
    CHECK(t[1].neg);
    CHECK_EQ(t[2].alts[0].year_lo, 1980);
    CHECK_EQ(t[2].alts[0].year_hi, 1989);
    CHECK(valid_lib_filter_name("90s rock"));
    CHECK(!valid_lib_filter_name(""));
    CHECK(!valid_lib_filter_name(" x"));
    CHECK(!valid_lib_filter_name("a=b"));
    CHECK(!valid_lib_filter_name(std::string(33, 'a')));
}

TEST(lib_filter_permanent_filters_are_kept_in_a_file) {
    mt::TempHome home;
    CHECK(load_lib_filters().empty());
    CHECK(save_lib_filters({{"jazz", "artist:coltrane type:flac"}, {"90s", "year:1990-1999"}}));
    const auto back = load_lib_filters();
    CHECK_EQ(back.size(), static_cast<size_t>(2));
    CHECK_EQ(back[0].name, std::string("jazz"));
    CHECK_EQ(back[1].query, std::string("year:1990-1999"));
    CHECK(save_lib_filters({}));
    CHECK(load_lib_filters().empty());
}

TEST(lib_filter_genre_and_several_words_with_commas) {
    LibFilterRow r = row("John Coltrane", "Blue Train", "Blue Train", "1958", "/music/Jazz/Coltrane/01 Blue Train.flac");
    r.genre = normalize_for_search("Hard Bop");
    CHECK(lib_filter_needs_genre([&] {
        std::vector<LibFilterTerm> t;
        parse_lib_filter("genre:jazz", t);
        return t;
    }()));
    CHECK(!lib_filter_needs_genre([&] {
        std::vector<LibFilterTerm> t;
        parse_lib_filter("jazz", t);
        return t;
    }()));
    CHECK(match("genre:bop", r));
    CHECK(match("genre:rock,jazz,bop", r));              // any of the words
    CHECK(!match("genre:rock,jazz", r));
    CHECK(match("genre:\"hard bop\",rock", r));          // a phrase among the words
    CHECK(match("genre:rock,\"hard bop\"", r));
    CHECK(match("-genre:rock,pop coltrane", r));         // none of them
    CHECK(!match("-genre:rock,bop coltrane", r));
    CHECK(match("genre:bop artist:coltrane,davis year:1950-1959,1970-1979", r));
    CHECK(!match("genre:bop genre:vocal", r));           // separate terms: all of them
    r.genre = normalize_for_search("Hard Bop; Jazz");
    CHECK(match("genre:bop genre:jazz", r));             // a track with both genres
    std::vector<LibFilterTerm> t;
    std::string err;
    CHECK(!parse_lib_filter("genre:,", t, &err));
}
