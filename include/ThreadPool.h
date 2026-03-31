#pragma once

#include "JobQueue.h"
#include "Logger.h"
#include "Persistence.h"

#include <mutex>
#include <thread>
#include <vector>

class ThreadPool {
public:
    ThreadPool(JobQueue& queue, Logger& logger, Persistence& persistence, int workerCount = 4);
    ~ThreadPool();

    void start();
    void stop();

private:
    void workerLoop(int workerId);

    JobQueue& queue_;
    Logger& logger_;
    Persistence& persistence_;
    int workerCount_;
    std::vector<std::thread> workers_;
    std::mutex stateMutex_;
    bool started_ = false;
};
