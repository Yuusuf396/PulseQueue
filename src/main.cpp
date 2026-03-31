#include "JobQueue.h"
#include "Logger.h"
#include "Persistence.h"
#include "Scheduler.h"
#include "ThreadPool.h"

#include <chrono>
#include <iostream>
#include <string>
#include <vector>

namespace {
Job makeJob(int id, const std::string& type, int priority, int maxRetries, const std::string& payload) { // Builds a new pending job with the requested attributes.
    return Job{id, type, priority, 0, maxRetries, payload, std::chrono::system_clock::now(), "PENDING"};
}

void enqueue(JobQueue& queue, Persistence& persistence, const Job& job) { // Persists a new job and pushes it into the queue.
    persistence.append(job);
    queue.push(job);
}
}  // namespace

int main() { // Boots PulseQueue, seeds work, and runs the command loop.
    Logger logger("pulsequeue.log");
    Persistence persistence("jobs.dat");
    JobQueue queue;
    ThreadPool pool(queue, logger, persistence, 4);
    Scheduler scheduler(queue, persistence);

    const std::vector<Job> recovered = persistence.recover();
    logger.log(LogLevel::Info, "Main", "PulseQueue starting");
    pool.start();
    scheduler.start();
    for (const Job& job : recovered) {
        queue.push(job);
    }
    if (!recovered.empty()) {
        logger.log(LogLevel::Info, "Main", "Recovered " + std::to_string(recovered.size()) + " interrupted jobs");
    }

    for (int id = 1; id <= 5; ++id) enqueue(queue, persistence, makeJob(id, "EMAIL", 1, 3, "user@example.com"));
    for (int id = 6; id <= 9; ++id) enqueue(queue, persistence, makeJob(id, "REPORT", 3, 2, "q4_financials"));
    for (int id = 10; id <= 12; ++id) enqueue(queue, persistence, makeJob(id, "EXPORT", 5, 1, "dataset_v2"));
    for (int id = 13; id <= 15; ++id) enqueue(queue, persistence, makeJob(id, "NOTIFY", 2, 3, "alert_system"));

    scheduler.addDelayed(makeJob(16, "REPORT", 4, 2, "q1_metrics"), 1000);
    scheduler.addDelayed(makeJob(17, "EXPORT", 5, 1, "dataset_v3"), 2000);
    scheduler.addDelayed(makeJob(18, "NOTIFY", 2, 3, "delayed_alert"), 3000);

    logger.log(LogLevel::Info, "Main", "PulseQueue started; commands: status, pause, resume, quit");
    std::string command;
    while (std::getline(std::cin, command)) {
        if (command == "status") {
            const auto counts = persistence.counts();
            logger.log(LogLevel::Info, "Main", "Queue depth: " + std::to_string(queue.size()) +
                ", DONE: " + std::to_string(counts.first) + ", FAILED: " + std::to_string(counts.second));
        } else if (command == "pause") {
            queue.pause();
            logger.log(LogLevel::Info, "Main", "Queue paused");
        } else if (command == "resume") {
            queue.resume();
            logger.log(LogLevel::Info, "Main", "Queue resumed");
        } else if (command == "quit") {
            logger.log(LogLevel::Info, "Main", "Shutdown requested");
            break;
        } else if (!command.empty()) {
            logger.log(LogLevel::Warn, "Main", "Unknown command. Use: status, pause, resume, quit");
        }
    }

    scheduler.stop();
    pool.stop();
    logger.flush();
    return 0;
}
