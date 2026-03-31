#include "Logger.h"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>

Logger::Logger(const std::string& path) { // Opens the file sink in append mode.
    stream_.open(path, std::ios::app);
}

void Logger::log(LogLevel level, const std::string& scope, const std::string& message) { // Writes a formatted line to stdout and the log file.
    std::lock_guard<std::mutex> lock(mutex_);
    const std::string line = "[" + timestamp() + "] [" + levelName(level) + "]  [" + scope + "] " + message;
    std::cout << line << std::endl;
    if (stream_) {
        stream_ << line << '\n';
        stream_.flush();
    }
}

void Logger::flush() { // Flushes both output sinks.
    std::lock_guard<std::mutex> lock(mutex_);
    std::cout << std::flush;
    if (stream_) {
        stream_.flush();
    }
}

std::string Logger::timestamp() const { // Formats the current local time for log lines.
    const auto now = std::chrono::system_clock::now();
    const std::time_t raw = std::chrono::system_clock::to_time_t(now);
    const std::tm local = *std::localtime(&raw);
    std::ostringstream out;
    out << std::put_time(&local, "%Y-%m-%d %H:%M:%S");
    return out.str();
}

const char* Logger::levelName(LogLevel level) { // Converts a log level to its display token.
    switch (level) {
        case LogLevel::Info: return "INFO";
        case LogLevel::Warn: return "WARN";
        case LogLevel::Error: return "ERROR";
    }
    return "INFO";
}
