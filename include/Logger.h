#pragma once

#include <fstream>
#include <mutex>
#include <string>

enum class LogLevel { Info, Warn, Error };

class Logger {
public:
    explicit Logger(const std::string& path);

    void log(LogLevel level, const std::string& scope, const std::string& message);
    void flush();

private:
    std::string timestamp() const;
    static const char* levelName(LogLevel level);

    mutable std::mutex mutex_;
    std::ofstream stream_;
};
