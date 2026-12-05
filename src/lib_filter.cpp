#include "lib_filter.h"
#include "durable_file.h"
#include "cli_core.h"
#include "path_utf8.h"
#include "text_edit.h"
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <system_error>

namespace mousiki {

namespace {

LibFilterTerm::Field field_of(const std::string& k, bool& ok) {
    ok = true;
    if (k == "artist") return LibFilterTerm::Artist;
    if (k == "title") return LibFilterTerm::Title;
    if (k == "album") return LibFilterTerm::Album;
    if (k == "year") return LibFilterTerm::Year;
    if (k == "folder") return LibFilterTerm::Folder;
    if (k == "file" || k == "name") return LibFilterTerm::File;
    if (k == "type" || k == "ext") return LibFilterTerm::Type;
    if (k == "genre") return LibFilterTerm::Genre;
    if (k == "path") return LibFilterTerm::Path;
    ok = false;
    return LibFilterTerm::Any;
}

bool all_digits(const std::string& s) {
    if (s.empty()) return false;
    for (char c : s)
        if (!std::isdigit(static_cast<unsigned char>(c))) return false;
    return true;
}

} // namespace

bool parse_lib_filter(const std::string& query, std::vector<LibFilterTerm>& out, std::string* err) {
    out.clear();
    size_t i = 0;
    const size_t n = query.size();
    while (i < n) {
        while (i < n && (query[i] == ' ' || query[i] == '\t')) ++i;
        if (i >= n) break;
        LibFilterTerm t;
        if (query[i] == '-' && i + 1 < n && query[i + 1] != ' ') {
            t.neg = true;
            ++i;
        }
        // a word, "a phrase", or key:word / key:"a phrase"
        std::string key, word;
        size_t j = i;
        while (j < n && query[j] != ' ' && query[j] != '\t' && query[j] != ':' && query[j] != '"') ++j;
        if (j < n && query[j] == ':' && j > i) {
            key = ascii_lower_str(query.substr(i, j - i));
            i = j + 1;
        }
        {   // the word runs to the next space outside quotes; the quotes themselves are dropped ("hip hop",rock  rock,"hip hop"  "a phrase")
            bool quoted = false;
            while (i < n && (quoted || (query[i] != ' ' && query[i] != '\t'))) {
                if (query[i] == '"') quoted = !quoted;
                else word += query[i];
                ++i;
            }
            if (quoted) {
                if (err) *err = "a quote is not closed";
                return false;
            }
        }
        if (!key.empty()) {
            bool ok = false;
            t.field = field_of(key, ok);
            if (!ok) {
                if (err) *err = "unknown field \"" + key + ":\" (artist title album genre year folder file type path)";
                return false;
            }
        }
        if (word.empty()) {
            if (err) *err = key.empty() ? "an empty word" : "\"" + key + ":\" needs a word";
            return false;
        }
        if (t.field == LibFilterTerm::Type)
            while (!word.empty() && word[0] == '.') word.erase(0, 1);   // (type:.flac = type:flac)
        // "rock,jazz": any of the words (a comma inside a quoted phrase splits it as well)
        size_t from = 0;
        for (;;) {
            const size_t comma = word.find(',', from);
            std::string piece = word.substr(from, comma == std::string::npos ? std::string::npos : comma - from);
            while (!piece.empty() && piece.front() == ' ') piece.erase(0, 1);
            while (!piece.empty() && piece.back() == ' ') piece.pop_back();
            if (!piece.empty()) {
                LibFilterTerm::Alt alt;
                if (t.field == LibFilterTerm::Type)
                    while (!piece.empty() && piece[0] == '.') piece.erase(0, 1);
                if (t.field == LibFilterTerm::Year) {
                    const size_t dash = piece.find('-');
                    if (dash != std::string::npos && all_digits(piece.substr(0, dash)) && all_digits(piece.substr(dash + 1))) {
                        alt.year_lo = std::atoi(piece.substr(0, dash).c_str());
                        alt.year_hi = std::atoi(piece.substr(dash + 1).c_str());
                        if (alt.year_lo > alt.year_hi) std::swap(alt.year_lo, alt.year_hi);
                    } else if (!all_digits(piece)) {
                        if (err) *err = "year: needs digits (1999) or a range (1990-1999)";
                        return false;
                    }
                }
                alt.text = normalize_for_search(piece);
                t.alts.push_back(std::move(alt));
            }
            if (comma == std::string::npos) break;
            from = comma + 1;
        }
        if (t.alts.empty()) {
            if (err) *err = "an empty word";
            return false;
        }
        out.push_back(std::move(t));
    }
    if (out.empty()) {
        if (err) *err = "a filter needs at least one word";
        return false;
    }
    bool positive = false;
    for (const auto& t : out) positive = positive || !t.neg;
    if (!positive) {
        if (err) *err = "a filter needs at least one word that is not excluded with -";
        return false;
    }
    return true;
}

static bool alt_hits(const LibFilterTerm& t, const LibFilterTerm::Alt& a, const LibFilterRow& row) {
    auto in = [&](const std::string& hay) { return hay.find(a.text) != std::string::npos; };
    switch (t.field) {
        case LibFilterTerm::Artist: return in(row.artist);
        case LibFilterTerm::Title: return in(row.title);
        case LibFilterTerm::Album: return in(row.album);
        case LibFilterTerm::Genre: return in(row.genre);
        case LibFilterTerm::Folder: return in(row.folder);
        case LibFilterTerm::File: return in(row.file);
        case LibFilterTerm::Path: return in(row.path);
        case LibFilterTerm::Type: return row.type == a.text || row.type == "." + a.text;   // (the row's extension, with or without its dot)
        case LibFilterTerm::Year:
            if (a.year_hi > 0) {
                const int y = row.year.size() >= 4 && all_digits(row.year.substr(0, 4)) ? std::atoi(row.year.substr(0, 4).c_str()) : 0;
                return y >= a.year_lo && y <= a.year_hi && y > 0;
            }
            return !row.year.empty() && row.year.compare(0, a.text.size(), a.text) == 0;
        case LibFilterTerm::Any: return in(row.title) || in(row.artist) || in(row.album) || in(row.path);
    }
    return false;
}

bool lib_filter_matches(const std::vector<LibFilterTerm>& terms, const LibFilterRow& row) {
    for (const auto& t : terms) {
        bool hit = false;
        for (const auto& a : t.alts)
            if (alt_hits(t, a, row)) {
                hit = true;
                break;
            }
        if (hit == t.neg) return false;   // a wanted word that is missing, or an excluded one that is there
    }
    return true;
}

bool lib_filter_needs_genre(const std::vector<LibFilterTerm>& terms) {
    for (const auto& t : terms)
        if (t.field == LibFilterTerm::Genre) return true;
    return false;
}

bool valid_lib_filter_name(const std::string& name) {
    if (name.empty() || name.size() > 32 || name.front() == ' ' || name.back() == ' ') return false;
    for (char c : name)
        if (!(std::isalnum(static_cast<unsigned char>(c)) || c == ' ' || c == '-' || c == '_' || c == '.' || (static_cast<unsigned char>(c) >= 0x80)))
            return false;
    return true;
}

static std::filesystem::path filters_path() { return cli::dir() / "filters.txt"; }

std::vector<LibFilterDef> load_lib_filters() {
    std::vector<LibFilterDef> out;
    std::ifstream f(filters_path(), std::ios::binary);
    std::string l;
    while (std::getline(f, l)) {
        l = cli::trim(l);
        if (l.empty() || l[0] == '#') continue;
        const size_t eq = l.find('=');
        if (eq == std::string::npos) continue;
        LibFilterDef d{cli::trim(l.substr(0, eq)), cli::trim(l.substr(eq + 1))};
        std::vector<LibFilterTerm> terms;
        if (valid_lib_filter_name(d.name) && parse_lib_filter(d.query, terms)) out.push_back(std::move(d));
    }
    return out;
}

bool save_lib_filters(const std::vector<LibFilterDef>& defs) {
    std::error_code ec;
    std::filesystem::create_directories(cli::dir(), ec);
    const auto p = filters_path();
    auto tmp = p;
    tmp += ".tmp";
    {
        std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
        if (!f) return false;
        f << "# permanent library filters of Mousiki Plus: name = query  (SHIFT+t cycles through them after the sorts; `filter` on the command line)\n";
        for (const auto& d : defs) f << d.name << " = " << d.query << "\n";
        if (!f) return false;
    }
    durable_rename(tmp, p, ec);
    if (ec) {
        std::filesystem::remove(tmp, ec);
        return false;
    }
    return true;
}

} // namespace mousiki
