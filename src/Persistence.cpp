#include "Persistence.h"

#include <fstream>
#include <sstream>

namespace {
std::string sanitize(const std::string& value) { // Removes field delimiters from persisted payloads.
    std::string clean = value;
    for (char& ch : clean) {
        if (ch == '|' || ch == '\n' || ch == '\r') {
            ch = ' ';
        }
    }
    return clean;
}
}  // namespace

Persistence::Persistence(const std::string& path) : path_(path) { // Ensures the persistence file exists before use.
    std::ofstream touch(path_, std::ios::app);
}

std::vector<Job> Persistence::recover() { // Loads persisted jobs and returns the ones that should be re-queued.
    std::lock_guard<std::mutex> lock(mutex_);
    jobs_.clear();
    std::ifstream input(path_);
    std::vector<Job> recovered;
    std::string line;
    while (std::getline(input, line)) {
        Job job{};
        if (!parse(line, job)) {
            continue;
        }
        if (job.status == "RUNNING") {
            job.status = "PENDING";
        }
        jobs_.push_back(job);
        if (job.status == "PENDING") {
            job.createdAt = std::chrono::system_clock::now();
            recovered.push_back(job);
        }
    }
    rewriteLocked();
    return recovered;
}

void Persistence::append(const Job& job) { // Appends a new job record or replaces an existing one by id.
    std::lock_guard<std::mutex> lock(mutex_);
    for (Job& stored : jobs_) {
        if (stored.id == job.id) {
            stored = job;
            rewriteLocked();
            return;
        }
    }
    jobs_.push_back(job);
    std::ofstream output(path_, std::ios::app);
    output << encode(job) << '\n';
}

void Persistence::update(const Job& job) { // Rewrites storage with an updated job status.
    std::lock_guard<std::mutex> lock(mutex_);
    for (Job& stored : jobs_) {
        if (stored.id == job.id) {
            stored = job;
            rewriteLocked();
            return;
        }
    }
    jobs_.push_back(job);
    rewriteLocked();
}

std::pair<int, int> Persistence::counts() const { // Counts DONE and FAILED jobs from the in-memory index.
    std::lock_guard<std::mutex> lock(mutex_);
    int done = 0;
    int failed = 0;
    for (const Job& job : jobs_) {
        done += job.status == "DONE";
        failed += job.status == "FAILED";
    }
    return {done, failed};
}

bool Persistence::parse(const std::string& line, Job& job) { // Parses one persisted record into a Job object.
    std::stringstream stream(line);
    std::vector<std::string> parts;
    std::string part;
    while (std::getline(stream, part, '|')) {
        parts.push_back(part);
    }
    if (parts.size() != 7) {
        return false;
    }
    try {
        job.id = std::stoi(parts[0]);
        job.type = parts[1];
        job.priority = std::stoi(parts[2]);
        job.retries = std::stoi(parts[3]);
        job.maxRetries = std::stoi(parts[4]);
        job.payload = parts[5];
        job.status = parts[6];
        job.createdAt = std::chrono::system_clock::now();
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

std::string Persistence::encode(const Job& job) { // Serializes a Job into the storage file format.
    std::ostringstream out;
    out << job.id << '|' << job.type << '|' << job.priority << '|' << job.retries << '|'
        << job.maxRetries << '|' << sanitize(job.payload) << '|' << job.status;
    return out.str();
}

void Persistence::rewriteLocked() { // Rewrites the storage file from the current in-memory index.
    std::ofstream output(path_, std::ios::trunc);
    for (const Job& job : jobs_) {
        output << encode(job) << '\n';
    }
}
