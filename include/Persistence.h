#pragma once

#include "Job.h"

#include <mutex>
#include <string>
#include <utility>
#include <vector>

class Persistence {
public:
    explicit Persistence(const std::string& path);

    std::vector<Job> recover();
    void append(const Job& job);
    void update(const Job& job);
    std::pair<int, int> counts() const;

private:
    static bool parse(const std::string& line, Job& job);
    static std::string encode(const Job& job);
    void rewriteLocked();

    std::string path_;
    mutable std::mutex mutex_;
    std::vector<Job> jobs_;
};
