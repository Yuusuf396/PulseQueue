#include "Scheduler.h"

#include <algorithm>
#include <chrono>

Scheduler::Scheduler(JobQueue& queue, Persistence& persistence) : queue_(queue), persistence_(persistence) {} // Binds the scheduler to the queue and persistence store.

Scheduler::~Scheduler() { // Ensures the scheduler thread stops before destruction.
    stop();
}

void Scheduler::start() { // Starts the delayed-job dispatcher thread.
    std::lock_guard<std::mutex> lock(mutex_);
    if (running_) {
        return;
    }
    stopping_ = false;
    running_ = true;
    thread_ = std::thread(&Scheduler::run, this);
}

void Scheduler::stop() { // Stops the dispatcher thread and waits for it to exit.
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!running_) {
            return;
        }
        stopping_ = true;
    }
    cv_.notify_all();
    if (thread_.joinable()) {
        thread_.join();
    }
    std::lock_guard<std::mutex> lock(mutex_);
    running_ = false;
}

void Scheduler::addDelayed(const Job& job, int delayMs) { // Adds a job that should be released after the requested delay.
    {
        std::lock_guard<std::mutex> lock(mutex_);
        delayed_.push_back({job, std::chrono::steady_clock::now() + std::chrono::milliseconds(delayMs)});
    }
    cv_.notify_all();
}

void Scheduler::run() { // Moves ready delayed jobs into the main queue every 100ms.
    std::vector<Job> ready;
    for (;;) {
        std::unique_lock<std::mutex> lock(mutex_);
        cv_.wait_for(lock, std::chrono::milliseconds(100), [this] { return stopping_; });
        if (stopping_) {
            break;
        }
        const auto now = std::chrono::steady_clock::now();
        delayed_.erase(std::remove_if(delayed_.begin(), delayed_.end(), [&](const ScheduledJob& entry) {
            if (entry.fireAt > now) {
                return false;
            }
            ready.push_back(entry.job);
            return true;
        }), delayed_.end());
        lock.unlock();
        for (const Job& job : ready) {
            persistence_.append(job);
            queue_.push(job);
        }
        ready.clear();
    }
}
