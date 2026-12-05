// Background work that nobody waits for: helper tasks of the cover loading and the previews. They run on threads of the process' task
// owner (task_owner.h: joined at the end, within a deadline -- a std::async future would block the end of the program until its ffmpeg
// has finished), at most a few heavy ones at a time (scrolling through pictures does not start thirty ffmpeg runs), and a task that finds
// the program ending (or its result no longer wanted) does not start its work at all.
#pragma once
#include <atomic>
#include <exception>
#include <future>
#include <stdexcept>
#include <memory>
#include <thread>
#include <type_traits>
#include <utility>

#include "task_owner.h"

namespace mousiki {

// True from the moment the program starts to end (set by bg_wait_all()).
std::atomic<bool>& bg_stopping();

// Sets bg_stopping(), asks every task of background_tasks() to stop and joins them within `ms`. false: some are still running (they are
// named in the log; the caller ends the process without running destructors, so that no task meets a destroyed object).
bool bg_wait_all(int ms);
// Waits (at most `ms`) until no task of background_tasks() is running, without asking them to stop (tests: nothing of one test runs into
// the next).
bool bg_idle_wait(int ms);

// Holds one of the places for heavy runs (3): the constructor waits for a free one (or for bg_stopping()); ok() says whether it got one.
class BgSlot {
public:
    BgSlot();
    ~BgSlot();
    BgSlot(const BgSlot&) = delete;
    BgSlot& operator=(const BgSlot&) = delete;
    bool ok() const { return got_; }

private:
    bool got_ = false;
};

// Runs fn() on a thread of background_tasks(); the result (or the exception) is in the returned future. The future can be dropped at any
// time. Once the program is ending the task is not started: the future holds an exception then.
template <class F> auto bg_async(F fn) -> std::shared_future<std::invoke_result_t<F>> {
    using R = std::invoke_result_t<F>;
    auto prom = std::make_shared<std::promise<R>>();
    std::shared_future<R> fut = prom->get_future().share();
    const bool started = background_tasks().spawn("a cover / preview helper", [prom, fn = std::move(fn)]() mutable {
        try {
            prom->set_value(fn());
        } catch (...) {
            try {
                prom->set_exception(std::current_exception());
            } catch (...) {}
        }
    });
    if (!started) {
        try {
            prom->set_exception(std::make_exception_ptr(std::runtime_error("the program is ending")));
        } catch (...) {}
    }
    return fut;
}

} // namespace mousiki
