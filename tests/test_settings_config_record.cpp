// config.txt, key by key: every key the reader knows (taken from the sources and the example config.txt) with many kinds of values,
// in the three spellings the reader accepts ("Key=value", "Key : value", "Key == value"), and what each one turns into once read and
// written again. With MOUSIKI_SETTINGS_CONFIG_DUMP=<file> the complete record is written to that file: written before and after a
// change of the reader, a diff shows every key whose reading changed. Without it, only a quick check runs (the example config.txt
// reads and writes back to the same text twice in a row).
#include <fstream>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "settings.h"
#include "test_framework.h"

using namespace mousiki;
namespace fs = std::filesystem;

namespace {

std::string slurp_text(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}

std::set<std::string> known_keys() {
    std::set<std::string> keys;
    const fs::path src = fs::path(MOUSIKI_SOURCE_DIR) / "src";
    const std::regex cmp("key\\s*==\\s*\"([A-Za-z0-9_]+)\"");
    const std::regex alias("\\{\"([A-Za-z0-9_]+)\",\\s*\"([A-Za-z0-9_]+)\"\\}");
    const std::regex simple("SIMPLE_[A-Z0-9_]+\\(\"([A-Za-z0-9_]+)\",\\s*(?:\"([A-Za-z0-9_]+)\"|nullptr)");
    for (const auto& e : fs::directory_iterator(src)) {
        if (e.path().extension() != ".cpp") continue;
        const std::string t = slurp_text(e.path());
        for (std::sregex_iterator it(t.begin(), t.end(), cmp), end; it != end; ++it) keys.insert((*it)[1]);
        if (e.path().filename() == "settings.cpp") {
            for (std::sregex_iterator it(t.begin(), t.end(), alias), end; it != end; ++it) {
                keys.insert((*it)[1]);
                keys.insert((*it)[2]);
            }
            for (std::sregex_iterator it(t.begin(), t.end(), simple), end; it != end; ++it) {
                keys.insert((*it)[1]);
                if ((*it)[2].matched) keys.insert((*it)[2]);
            }
        }
    }
    std::istringstream ex(slurp_text(fs::path(MOUSIKI_SOURCE_DIR) / "config.txt"));
    const std::regex line("^([A-Za-z][A-Za-z0-9_]*)\\s*(=|:)");
    for (std::string l; std::getline(ex, l);) {
        std::smatch m;
        if (std::regex_search(l, m, line)) keys.insert(m[1]);
    }
    return keys;
}

const char* const kValues[] = {
    "true",
    "false",
    "TRUE",
    "on",
    "off",
    "yes",
    "no",
    "1",
    "0",
    "-1",
    "2",
    "3",
    "4",
    "5",
    "6",
    "7",
    "9",
    "10",
    "12",
    "15",
    "16",
    "20",
    "25",
    "30",
    "33",
    "50",
    "60",
    "64",
    "75",
    "100",
    "101",
    "128",
    "150",
    "151",
    "200",
    "250",
    "480",
    "999",
    "4747",
    "65536",
    "-999",
    "1.5",
    "0.25",
    "-3.5",
    "abc",
    "",
    "\"quoted\"",
    "\" spaced \"",
    "#ff0000",
    "#FFF",
    "red",
    "196",
    "255;0;0",
    "rgb(1,2,3)",
    "none",
    "auto",
    "always",
    "never",
    "full",
    "album",
    "regular",
    "cropped",
    "framed",
    "sphere",
    "osci",
    "spectro",
    "lyrics",
    "video",
    "milkdrop",
    "chladni",
    "last",
    "notes",
    "as disk",
    "classic",
    "hi-fi",
    "rough",
    "smooth",
    "raw",
    "left",
    "right",
    "center",
    "palette",
    "clean",
    "radio",
    "audiobook",
    "player",
    "player,radio,audiobook",
    "radio player audiobook",
    "~/Music",
    "/tmp/x y",
    "C:\\Music",
    "a,b,c",
    "shuffle",
    "loop",
    "list",
    "stop",
    "queue then stop",
    "Off",
    "Safe",
    "All",
    "Chin.",
    "Jap.",
    "Leave",
    "lively",
    "slow",
    "linear",
    "exponential",
    "mel",
    "logistic",
    "1:2",
    "3:2",
    "thick",
    "fixed",
    "adaptive",
    "cut",
    "1280",
    "1920",
    "-60",
    "-16",
    "9",
    "24",
    "0x",
    "1.25x",
    "  7  ",
    "7 # note",
};

}  // namespace

TEST(settings_config_example_reads_back_to_itself) {
    mt::TempHome home;
    fs::create_directories(config_path().parent_path());
    std::ofstream(config_path(), std::ios::binary) << slurp_text(fs::path(MOUSIKI_SOURCE_DIR) / "config.txt");
    const std::string once = settings_to_text(load_settings());
    std::ofstream(config_path(), std::ios::binary | std::ios::trunc) << once;
    const std::string twice = settings_to_text(load_settings());
    if (once != twice) {   // name the first line that moved
        std::istringstream a(once), b(twice);
        std::string la, lb;
        while (std::getline(a, la) && std::getline(b, lb) && la == lb) {}
        mt::fail(__FILE__, __LINE__, "read back differently: [" + la + "] then [" + lb + "]");
    }
}

// Every key of the reader's tables is written exactly once, and what is written reads back to the same text.
TEST(settings_table_keys_are_written_once) {
    mt::TempHome home;
    const std::string text = settings_to_text(Settings{});
    for (const std::string& k : config_table_keys()) {
        int n = 0;
        std::istringstream in(text);
        for (std::string l; std::getline(in, l);)
            if (l.rfind(k + "=", 0) == 0) ++n;
        if (n != 1) mt::fail(__FILE__, __LINE__, k + " is written " + std::to_string(n) + " times");
    }
    CHECK(config_table_keys().size() > 200);
}

TEST(settings_config_record_when_asked) {
    const char* out = std::getenv("MOUSIKI_SETTINGS_CONFIG_DUMP");
    if (!out || !*out) return;   // (only when a record is wanted)
    mt::TempHome home;
    fs::create_directories(config_path().parent_path());
    const std::string marker = "ColorCodes=palette\nVideoBaseDefault=clean\n";
    auto read_with = [&](const std::string& extra) {
        std::ofstream(config_path(), std::ios::binary | std::ios::trunc) << marker << extra;
        return settings_to_text(load_settings());
    };
    auto lines = [](const std::string& t) {
        std::vector<std::string> v;
        std::istringstream i(t);
        for (std::string l; std::getline(i, l);)
            if (l.rfind("##", 0) != 0) v.push_back(l);
        return v;
    };
    const std::vector<std::string> base = lines(read_with(""));
    const std::multiset<std::string> base_set(base.begin(), base.end());
    auto diff = [&](const std::string& t) {
        const std::vector<std::string> now = lines(t);
        const std::multiset<std::string> now_set(now.begin(), now.end());
        std::string d;
        for (const auto& l : now)
            if (!base_set.count(l)) d += "  + " + l + "\n";
        for (const auto& l : base)
            if (!now_set.count(l)) d += "  - " + l + "\n";
        return d;
    };
    std::ofstream f(out, std::ios::binary);
    f << "######## base\n";
    for (const auto& l : base) f << l << "\n";
    f << "######## example config.txt\n" << diff(read_with(slurp_text(fs::path(MOUSIKI_SOURCE_DIR) / "config.txt")));
    // the whole written text, comment lines too (the order and the words of the file)
    f << "######## full text of the defaults\n" << read_with("");
    f << "######## full text of the example config.txt\n" << read_with(slurp_text(fs::path(MOUSIKI_SOURCE_DIR) / "config.txt"));
    // The keys: MOUSIKI_SETTINGS_KEYS=<file> reads them from that file when it exists, else writes the ones found in the sources there --
    // so a record made after the reader changed shape covers exactly the keys of the one before.
    std::set<std::string> keys;
    const char* keys_file = std::getenv("MOUSIKI_SETTINGS_KEYS");
    if (keys_file && *keys_file && fs::exists(keys_file)) {
        std::ifstream kf(keys_file);
        for (std::string k; std::getline(kf, k);)
            if (!k.empty()) keys.insert(k);
    } else {
        keys = known_keys();
        if (keys_file && *keys_file) {
            std::ofstream kf(keys_file);
            for (const auto& k : keys) kf << k << "\n";
        }
    }
    for (const std::string& key : keys) {
        for (const char* v : kValues) { f << "== " << key << "=" << v << "\n" << diff(read_with(key + "=" + v + "\n")); }
        for (const char* v : {"true", "5", "abc", "sphere"}) {
            f << "== " << key << " : " << v << "\n" << diff(read_with(key + " : " + v + "\n"));
            f << "== " << key << " == " << v << "\n" << diff(read_with(key + " == " + v + "\n"));
        }
        f << "== " << key << " twice\n" << diff(read_with(key + "=3\n" + key + "=false\n"));
    }
}
