// history.json when two copies of Mousiki use it at the same time: neither may overwrite the plays of the other.
#include "history.h"
#include "path_utf8.h"
#include "test_framework.h"

using namespace mousiki;

namespace {
HistoryPlay a_play(const char* id, long long at) {
    HistoryPlay p;
    p.id = id;
    p.title = id;
    p.len_sec = 100;
    p.started_at = at;
    return p;
}
void play(HistoryStore& h, const char* id, long long at, double sec) {
    h.begin_play(a_play(id, at));
    h.add_listened(sec);
    h.finish_live(true);
    h.save();
}
std::vector<std::string> ids(const std::string& dir) {
    HistoryStore h;
    h.set_dir(dir);
    h.load();
    std::vector<std::string> out;
    for (const auto& p : h.plays()) out.push_back(p.id);
    return out;
}
} // namespace

TEST(history_two_running_copies_keep_each_others_plays) {
    mt::TempHome home;
    const std::string dir = path_utf8(home.path() / "hist");
    HistoryStore first;
    first.set_dir(dir);
    first.load();
    play(first, "/m/start.mp3", 100, 60);
    HistoryStore second;
    second.set_dir(dir);
    second.load();
    play(first, "/m/one.mp3", 200, 60);
    play(second, "/m/two-with-a-longer-name.mp3", 300, 60); // (the first one saved after the second one loaded)
    CHECK(ids(dir) == (std::vector<std::string>{"/m/two-with-a-longer-name.mp3", "/m/one.mp3", "/m/start.mp3"}));
    play(first, "/m/three.mp3", 400, 60);
    CHECK_EQ(ids(dir).size(), static_cast<size_t>(4)); // nothing twice either
}

TEST(history_a_rename_holds_against_the_other_copys_file) {
    mt::TempHome home;
    const std::string dir = path_utf8(home.path() / "hist");
    HistoryStore first;
    first.set_dir(dir);
    first.load();
    play(first, "/m/old.mp3", 100, 60);
    HistoryStore second;
    second.set_dir(dir);
    second.load();
    play(second, "/m/other-song-with-a-longer-name.mp3", 200, 60);
    CHECK_EQ(first.rename_ids({{"/m/old.mp3", "/m/new.mp3"}}), 1); // (saves)
    CHECK(ids(dir) == (std::vector<std::string>{"/m/other-song-with-a-longer-name.mp3", "/m/new.mp3"}));
}
