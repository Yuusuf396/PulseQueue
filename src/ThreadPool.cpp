#include "ThreadPool.h"

#include <chrono>
#include <random>
#include <sstream>
#include <string>
#include <thread>

namespace {
std::string workerScope(int workerId) { // Formats the worker label used in logs.
    return "Worker " + std::to_string(workerId);
}

std::string jobLabel(const Job& job) { // Formats a job label with type and priority.
    std::ostringstream out;
    out << "Job " << job.id << " (" << job.type << ", P" << job.priority << ")";
    return out.str();
}

bool shouldFail(const Job& job) { // Simulates a first-attempt failure for every seventh job.
    return job.id % 7 == 0 && job.retries == 0;
}
}  // namespace

ThreadPool::ThreadPool(JobQueue& queue, Logger& logger, Persistence& persistence, int workerCount)
    : queue_(queue), logger_(logger), persistence_(persistence), workerCount_(workerCount) {}

ThreadPool::~ThreadPool() { // Ensures worker threads stop before destruction.
    stop();
}

void ThreadPool::start() { // Spawns the configured worker threads.
    std::lock_guard<std::mutex> lock(stateMutex_);
    if (started_) {
        return;
    }
    started_ = true;
    workers_.reserve(static_cast<std::size_t>(workerCount_));
    for (int i = 0; i < workerCount_; ++i) {
        workers_.emplace_back(&ThreadPool::workerLoop, this, i + 1);
    }
}

void ThreadPool::stop() { // Stops the queue and joins all worker threads.
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        if (!started_) {
            return;
        }
        started_ = false;
    }
    queue_.shutdown();
    for (std::thread& worker : workers_) {
        if (worker.joinable()) {
            worker.join();
        }
    }
    workers_.clear();
}

void ThreadPool::workerLoop(int workerId) { // Processes jobs until the queue reports shutdown.
    std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<int> delayMs(200, 800);
    Job job{};
    while (queue_.pop(job)) {
        const std::string scope = workerScope(workerId);
        job.status = "RUNNING";
        persistence_.update(job);
        logger_.log(LogLevel::Info, scope, jobLabel(job) + " -> RUNNING");
        const int duration = delayMs(rng);
        std::this_thread::sleep_for(std::chrono::milliseconds(duration));
        if (shouldFail(job)) {
            job.status = "FAILED";
            persistence_.update(job);
            if (job.retries < job.maxRetries) {
                ++job.retries;
                std::ostringstream retry;
                retry << jobLabel(job) << " -> FAILED (retry " << job.retries << "/" << job.maxRetries << ")";
                logger_.log(LogLevel::Warn, scope, retry.str());
                job.status = "PENDING";
                persistence_.update(job);
                queue_.push(job);
                continue;
            }
            logger_.log(LogLevel::Error, scope, jobLabel(job) + " -> FAILED (final)");
            continue;
        }
        job.status = "DONE";
        persistence_.update(job);
        logger_.log(LogLevel::Info, scope, jobLabel(job) + " -> DONE (" + std::to_string(duration) + "ms)");
    }
}
