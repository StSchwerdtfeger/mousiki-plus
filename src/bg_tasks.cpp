#include "bg_tasks.h"

#include <chrono>
#include <condition_variable>
#include <mutex>
#include <string>
#include <vector>

#include "console_log.h"

namespace mousiki {
namespace {
struct BgState {
    std::mutex mu;
    std::condition_variable cv;
    int slots = 0;     // heavy runs holding a place
    std::atomic<bool> stopping{false};
};
BgState& st() {
    static BgState* s = new BgState();   // (never destroyed: a task may still count itself out while the program ends)
    return *s;
}
constexpr int kMaxHeavy = 3;
}  // namespace

std::atomic<bool>& bg_stopping() { return st().stopping; }

bool bg_wait_all(int ms) {
    BgState& s = st();
    {
        std::lock_guard<std::mutex> lk(s.mu);
        s.stopping.store(true);
    }
    s.cv.notify_all();   // (a task waiting for a heavy slot gives up)
    const std::vector<std::string> left = background_tasks().stop_and_join(ms);
    if (!left.empty()) {
        std::string names;
        for (const std::string& n : left) names += (names.empty() ? "" : ", ") + n;
        ConsoleLog::instance().log_basic("quit: background task(s) still busy -- left to end with the process: " + names);
    }
    return left.empty();
}

bool bg_idle_wait(int ms) { return background_tasks().join_for(ms).empty(); }

BgSlot::BgSlot() {
    BgState& s = st();
    std::unique_lock<std::mutex> lk(s.mu);
    s.cv.wait(lk, [&] { return s.slots < kMaxHeavy || s.stopping.load(); });
    if (s.stopping.load()) return;
    ++s.slots;
    got_ = true;
}

BgSlot::~BgSlot() {
    if (!got_) return;
    BgState& s = st();
    {
        std::lock_guard<std::mutex> lk(s.mu);
        --s.slots;
    }
    s.cv.notify_all();
}

} // namespace mousiki
