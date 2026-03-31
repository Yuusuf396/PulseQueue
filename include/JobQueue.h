#pragma once

#include "Job.h"

#include <condition_variable>
#include <cstddef>
#include <mutex>
#include <queue>
#include <vector>

class JobQueue {
public:
    void push(const Job& job);
    bool pop(Job& job);
    void pause();
    void resume();
    void shutdown();
    std::size_t size() const;

private:
    mutable std::mutex mutex_;
    std::condition_variable cv_;
    std::priority_queue<Job, std::vector<Job>, JobPriority> jobs_;
    bool paused_ = false;
    bool done_ = false;
};
