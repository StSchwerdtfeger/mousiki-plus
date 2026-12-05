// Background threads that are owned and joined. A TaskOwner keeps every thread it started; spawn() reaps the finished ones as it goes,
// request_stop() tells the tasks to end early (a task that loops looks at its StopToken), and join_for() joins them within a deadline.
//
// Why a deadline: a task can sit in a call that cannot be interrupted -- a network read on a dead socket, an ffmpeg run on a slow drive,
// a DNS lookup. Joining that without a limit would hang the end of the program. So the end works like this: request_stop(), give the
// tasks a moment (main.cpp also ends the helper programs they wait for), join everything that has finished; a task still running after
// the deadline is named in the log and left to the end of the process (main.cpp then ends without running the destructors, so the task
// meets nothing destroyed). In the normal case every thread is joined. (tests: tests/test_task_owner.cpp)
//
// Threads that live as long as the process and end with it (the terminal writer, the reader threads of the window programs, the exit
// watchdog) are not tasks: they stay detached on purpose, each with a note at the spot. tests/test_task_owner.cpp lists them and fails
// on a new detach() anywhere else.
#pragma once
#include <atomic>
#include <condition_variable>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace mousiki {

// What a task looks at to end early.
class StopToken {
public:
    explicit StopToken(std::shared_ptr<const std::atomic<bool>> flag) : flag_(std::move(flag)) {}
    bool stop_requested() const { return flag_ && flag_->load(); }

private:
    std::shared_ptr<const std::atomic<bool>> flag_;
};

class TaskOwner {
public:
    TaskOwner() = default;
    // Asks the tasks to stop and joins those that have finished; one that still runs is left to the end of the process (logged).
    ~TaskOwner();
    TaskOwner(const TaskOwner&) = delete;
    TaskOwner& operator=(const TaskOwner&) = delete;

    // Runs fn() on a thread this owner keeps. An exception out of fn() becomes a log line ("internal error in <what>: ..."). Returns
    // false (nothing started) once stopping was requested.
    bool spawn(const char* what, std::function<void()> fn);
    bool spawn(const char* what, std::function<void(const StopToken&)> fn);

    void request_stop();
    bool stop_requested() const { return stop_->load(); }
    StopToken token() const { return StopToken(stop_); }
    int running() const;   // tasks started and not finished

    // Waits up to `ms` until every task has finished (without asking them to stop), joins the finished ones and returns the names of
    // those still running (empty: all joined).
    std::vector<std::string> join_for(int ms);
    // request_stop(), then join_for(ms).
    std::vector<std::string> stop_and_join(int ms) {
        request_stop();
        return join_for(ms);
    }

private:
    struct Task {
        std::string what;
        std::thread thread;
        std::shared_ptr<std::atomic<bool>> done;
    };
    void reap_locked();   // joins the finished tasks (mu_ held)

    std::shared_ptr<std::atomic<bool>> stop_ = std::make_shared<std::atomic<bool>>(false);
    mutable std::mutex mu_;
    std::shared_ptr<std::condition_variable> cv_ = std::make_shared<std::condition_variable>();
    std::shared_ptr<std::mutex> cv_mu_ = std::make_shared<std::mutex>();
    std::vector<Task> tasks_;
};

// The process' own owner: helpers of the cover loading and the previews (bg_async), the remote app's connections, the radio's searches,
// probes and recordings, small one-off jobs. Never destroyed; main.cpp joins it at the end (bg_wait_all()).
TaskOwner& background_tasks();

}  // namespace mousiki
