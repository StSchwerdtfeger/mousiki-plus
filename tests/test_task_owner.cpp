// Background threads that are owned and joined (task_owner.h), and the rule that no other thread is detached.
#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>

#include "task_owner.h"
#include "test_framework.h"

using namespace mousiki;
using namespace std::chrono_literals;

TEST(task_owner_joins_finished_tasks) {
    TaskOwner o;
    std::atomic<int> ran{0};
    for (int i = 0; i < 20; ++i) CHECK(o.spawn("count", [&ran] { ran.fetch_add(1); }));
    CHECK(o.join_for(2000).empty());
    CHECK_EQ(ran.load(), 20);
    CHECK_EQ(o.running(), 0);
}

TEST(task_owner_stops_a_loop_and_names_a_stuck_task) {
    TaskOwner o;
    std::atomic<bool> loop_ended{false};
    std::atomic<bool> release{false};
    CHECK(o.spawn("a loop", [&loop_ended](const StopToken& stop) {
        while (!stop.stop_requested()) std::this_thread::sleep_for(1ms);
        loop_ended = true;
    }));
    CHECK(o.spawn("a stuck call", [&release] {
        while (!release.load()) std::this_thread::sleep_for(1ms);
    }));
    CHECK_EQ(o.running(), 2);
    const auto left = o.stop_and_join(300);   // the loop ends, the stuck one does not look at the token
    CHECK(loop_ended.load());
    CHECK(left.size() == 1 && left[0] == "a stuck call");
    CHECK(!o.spawn("too late", [] {}));      // stopping: nothing new starts
    release = true;
    CHECK(o.join_for(2000).empty());         // it finishes: joined now
}

TEST(task_owner_keeps_an_exception_in_the_task) {
    TaskOwner o;
    CHECK(o.spawn("a thrower", [] { throw std::runtime_error("boom"); }));   // (a log line, not the end of the program)
    CHECK(o.join_for(2000).empty());
}

TEST(task_owner_lets_a_stuck_task_outlive_it) {
    std::atomic<bool> release{false};
    std::atomic<bool> ended{false};
    {
        TaskOwner o;
        o.spawn("outlives its owner", [&release, &ended] {
            while (!release.load()) std::this_thread::sleep_for(1ms);
            ended = true;
        });
    }   // (the owner goes; the task is let go, it holds nothing of the owner)
    release = true;
    for (int i = 0; i < 2000 && !ended.load(); ++i) std::this_thread::sleep_for(1ms);
    CHECK(ended.load());
}

// Threads are tasks of a TaskOwner. Only these live as long as the process and stay detached on purpose (each says so at the spot);
// a detach() anywhere else fails here.
TEST(no_detached_threads_but_the_known_ones) {
    namespace fs = std::filesystem;
    const fs::path root = fs::path(__FILE__).parent_path().parent_path();
    const std::map<std::string, int> allowed = {
        {"src/task_owner.cpp", 1},           // a task still running when its owner goes (the end of the process)
        {"src/main.cpp", 1},                 // the exit watchdog
        {"src/terminal_ui.cpp", 1},          // the terminal writer
        {"src/scope_window_app.cpp", 1},     // the reader threads of the window programs (blocked in fread, ended by _Exit)
        {"src/spectro_window_app.cpp", 1},
        {"src/milkdrop_window_app.cpp", 1},
    };
    std::error_code ec;
    if (!fs::exists(root / "src", ec)) return;   // (no source tree next to the test)
    for (const char* dir : {"src", "src_radio", "src_audio_book"}) {
        for (const auto& e : fs::directory_iterator(root / dir, ec)) {
            const std::string ext = e.path().extension().string();
            if (ext != ".cpp" && ext != ".h") continue;
            std::ifstream in(e.path(), std::ios::binary);
            std::stringstream ss;
            ss << in.rdbuf();
            const std::string text = ss.str();
            int n = 0;
            for (size_t p = text.find(".detach()"); p != std::string::npos; p = text.find(".detach()", p + 1)) ++n;
            const std::string rel = std::string(dir) + "/" + e.path().filename().string();
            const auto it = allowed.find(rel);
            const int ok = it == allowed.end() ? 0 : it->second;
            if (n > ok) mt::fail(__FILE__, __LINE__, rel + ": " + std::to_string(n) + " detach() -- start it with a TaskOwner (task_owner.h) instead");
        }
    }
}
