#pragma once

#include <chrono>
#include <string>

struct Job {
    int id{};
    std::string type;
    int priority{};
    int retries{};
    int maxRetries{3};
    std::string payload;
    std::chrono::system_clock::time_point createdAt{std::chrono::system_clock::now()};
    std::string status{"PENDING"};
};

struct JobPriority {
    bool operator()(const Job& lhs, const Job& rhs) const { // Orders higher-priority jobs first.
        if (lhs.priority != rhs.priority) {
            return lhs.priority < rhs.priority;
        }
        if (lhs.createdAt != rhs.createdAt) {
            return lhs.createdAt > rhs.createdAt;
        }
        return lhs.id > rhs.id;
    }
};
