#include "JobQueue.h"

void JobQueue::push(const Job& job) { // Adds a job and wakes one waiting worker.
    {
        std::lock_guard<std::mutex> lock(mutex_);
        jobs_.push(job);
    }
    cv_.notify_one();
}

bool JobQueue::pop(Job& job) { // Waits for a job unless the queue is paused or shut down.
    std::unique_lock<std::mutex> lock(mutex_);
    cv_.wait(lock, [this] { return done_ || (!paused_ && !jobs_.empty()); });
    if (jobs_.empty()) {
        return false;
    }
    job = jobs_.top();
    jobs_.pop();
    return true;
}

void JobQueue::pause() { // Prevents workers from taking new jobs.
    std::lock_guard<std::mutex> lock(mutex_);
    paused_ = true;
}

void JobQueue::resume() { // Allows workers to resume taking jobs.
    {
        std::lock_guard<std::mutex> lock(mutex_);
        paused_ = false;
    }
    cv_.notify_all();
}

void JobQueue::shutdown() { // Wakes all workers and switches the queue into shutdown mode.
    {
        std::lock_guard<std::mutex> lock(mutex_);
        paused_ = false;
        done_ = true;
    }
    cv_.notify_all();
}

std::size_t JobQueue::size() const { // Returns the current queued job count.
    std::lock_guard<std::mutex> lock(mutex_);
    return jobs_.size();
}
