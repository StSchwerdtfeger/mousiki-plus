// Library filters: a saved or temporary "view" of the library that SHIFT+t offers as extra steps (after the sorts) in the
// library pane and in the library pane of the playlist editor. A filter is a name and a query:
//
//   words                 every word has to be somewhere in the title, artist, album or path (case and accents do not matter)
//   "two words"           a phrase
//   -word                 the word must NOT be there (-artist:name, -"a phrase" too)
//   artist: title: album: genre: year: folder: file: type: path:   the word has to be in that field only
//   genre:rock,jazz       several words with commas: ANY of them (also artist:a,b; -genre:pop,metal: none of them)
//   genre:rock genre:jazz separate terms all have to hold (a track with both genres)
//   year:1999  year:1990-1999   (a year, or a range of years)      type:flac  type:mp3 ...  (the file extension)
//
// Pure text handling (no App): the commands, the lists and the tests share it.
#pragma once
#include <string>
#include <vector>

namespace mousiki {

struct LibFilterTerm {
    enum Field { Any, Artist, Title, Album, Year, Folder, File, Type, Path, Genre };
    Field field = Any;
    bool neg = false;
    // The words (commas in the query): the term holds when ANY of them matches.
    struct Alt {
        std::string text;      // normalized (normalize_for_search)
        int year_lo = 0, year_hi = 0;   // for Year: the range; 0 = a prefix of digits in `text`
    };
    std::vector<Alt> alts;
};

// One row to test, every field already normalized with normalize_for_search().
struct LibFilterRow {
    std::string artist, title, album, genre, year, folder, file, type, path;
};

bool lib_filter_needs_genre(const std::vector<LibFilterTerm>& terms);   // a `genre:` term: the genre of every file has to be read

// Parses a query; false (with `err`) when it has no term, a field name is unknown, or a quote is not closed.
bool parse_lib_filter(const std::string& query, std::vector<LibFilterTerm>& out, std::string* err = nullptr);
bool lib_filter_matches(const std::vector<LibFilterTerm>& terms, const LibFilterRow& row);

// "name = query" lines (# comments), <config folder>/cli/filters.txt. A name has letters, digits, space, - _ . (1..32 characters).
struct LibFilterDef {
    std::string name, query;
};
bool valid_lib_filter_name(const std::string& name);
std::vector<LibFilterDef> load_lib_filters();
bool save_lib_filters(const std::vector<LibFilterDef>& defs);

} // namespace mousiki
