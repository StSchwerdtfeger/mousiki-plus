// Background threads that are owned and joined (task_owner.h).
#include "task_owner.h"

#include <chrono>
#include <exception>

#include "console_log.h"

namespace mousiki {

bool TaskOwner::spawn(const char* what, std::function<void()> fn) {
    return spawn(what, [f = std::move(fn)](const StopToken&) { f(); });
}

bool TaskOwner::spawn(const char* what, std::function<void(const StopToken&)> fn) {
    std::lock_guard<std::mutex> lk(mu_);
    if (stop_->load()) return false;
    reap_locked();
    Task t;
    t.what = what ? what : "a background task";
    t.done = std::make_shared<std::atomic<bool>>(false);
    // (the thread holds only shared state, never `this`: a task left to the end of the process outlives its owner)
    t.thread = std::thread([fn = std::move(fn), done = t.done, cv = cv_, cv_mu = cv_mu_, stop_token = token(), name = t.what]() {
        try {
            fn(stop_token);
        } catch (const std::exception& e) { ConsoleLog::instance().log_basic("internal error in " + name + ": " + e.what()); } catch (...) {
            ConsoleLog::instance().log_basic("internal error in " + name + " (unknown exception)");
        }
        {
            std::lock_guard<std::mutex> g(*cv_mu);
            done->store(true);
        }
        cv->notify_all();
    });
    tasks_.push_back(std::move(t));
    return true;
}

void TaskOwner::request_stop() {
    {
        std::lock_guard<std::mutex> g(*cv_mu_);
        stop_->store(true);
    }
    cv_->notify_all();
}

int TaskOwner::running() const {
    std::lock_guard<std::mutex> lk(mu_);
    int n = 0;
    for (const Task& t : tasks_)
        if (!t.done->load()) ++n;
    return n;
}

void TaskOwner::reap_locked() {
    for (size_t i = 0; i < tasks_.size();) {
        if (tasks_[i].done->load()) {
            if (tasks_[i].thread.joinable()) tasks_[i].thread.join();   // (it has finished its work: this returns at once)
            tasks_.erase(tasks_.begin() + static_cast<long>(i));
        } else {
            ++i;
        }
    }
}

std::vector<std::string> TaskOwner::join_for(int ms) {
    std::vector<std::shared_ptr<std::atomic<bool>>> flags;
    {
        std::lock_guard<std::mutex> lk(mu_);
        for (const Task& t : tasks_) flags.push_back(t.done);
    }
    {
        std::unique_lock<std::mutex> g(*cv_mu_);
        cv_->wait_for(g, std::chrono::milliseconds(ms < 0 ? 0 : ms), [&] {
            for (const auto& f : flags)
                if (!f->load()) return false;
            return true;
        });
    }
    std::lock_guard<std::mutex> lk(mu_);
    reap_locked();
    std::vector<std::string> left;
    for (const Task& t : tasks_) left.push_back(t.what);
    return left;
}

TaskOwner::~TaskOwner() {
    request_stop();
    std::lock_guard<std::mutex> lk(mu_);
    reap_locked();
    for (Task& t : tasks_) {
        // Still running when its owner goes (it sits in a call that cannot be interrupted): it is left to end with the process -- the only
        // place a task is let go. It holds no pointer to the owner (see spawn()).
        ConsoleLog::instance().log_basic("background task still busy at the end: " + t.what);
        if (t.thread.joinable()) t.thread.detach();
    }
    tasks_.clear();
}

TaskOwner& background_tasks() {
    static TaskOwner* owner = new TaskOwner();   // (never destroyed: main.cpp joins it at the end, bg_wait_all())
    return *owner;
}

}  // namespace mousiki
