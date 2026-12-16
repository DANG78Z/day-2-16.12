#pragma once

#include <cstdint>
#include <filesystem>
#include <string>

#include "models.hpp"

namespace taskflow {

class EventLogger {
public:
    /// Configure a timestamped rotating log file.
    explicit EventLogger(std::filesystem::path path = "logs/taskflow.log",
                         std::uintmax_t max_bytes = 50 * 1024);
    /// Append one event, rotating the previous file at the configured size.
    void log_event(const std::string& event_name, const Task& task, bool warning = false);

private:
    std::filesystem::path path_;
    std::uintmax_t max_bytes_;
};

}  // namespace taskflow
