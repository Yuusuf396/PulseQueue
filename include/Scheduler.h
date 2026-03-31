#pragma once

#include "JobQueue.h"
#include "Persistence.h"

#include <condition_variable>
#include <mutex>
#include <thread>
#include <vector>

class Scheduler {
public:
    Scheduler(JobQueue& queue, Persistence& persistence);
    ~Scheduler();

    void start();
    void stop();
    void addDelayed(const Job& job, int delayMs);

private:
    struct ScheduledJob {
        Job job;
        std::chrono::steady_clock::time_point fireAt;
    };

    void run();

    JobQueue& queue_;
    Persistence& persistence_;
    std::vector<ScheduledJob> delayed_;
    std::mutex mutex_;
    std::condition_variable cv_;
    std::thread thread_;
    bool running_ = false;
    bool stopping_ = false;
};
