#include "logger.hpp"

#include <chrono>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <utility>

#include "exceptions.hpp"

namespace taskflow {

EventLogger::EventLogger(std::filesystem::path path, std::uintmax_t max_bytes)
    : path_(std::move(path)), max_bytes_(max_bytes) {}

void EventLogger::log_event(const std::string& event_name, const Task& task, bool warning) {
    try {
        if (path_.has_parent_path()) {
            std::filesystem::create_directories(path_.parent_path());
        }
        const auto backup = std::filesystem::path(path_.string() + ".1");
        if (std::filesystem::exists(path_) &&
            std::filesystem::file_size(path_) >= max_bytes_) {
            std::error_code error;
            std::filesystem::remove(backup, error);
            error.clear();
            std::filesystem::rename(path_, backup, error);
            if (error) {
                throw StorageError("Unable to rotate the TaskFlow log: " + error.message());
            }
        }

        const auto now = std::chrono::system_clock::to_time_t(
            std::chrono::system_clock::now());
        std::tm local_time{};
#ifdef _WIN32
        if (localtime_s(&local_time, &now) != 0) {
            throw StorageError("Unable to format the TaskFlow log timestamp.");
        }
#else
        if (localtime_r(&now, &local_time) == nullptr) {
            throw StorageError("Unable to format the TaskFlow log timestamp.");
        }
#endif
        std::ofstream output(path_, std::ios::app);
        if (!output) {
            throw StorageError("Unable to open the TaskFlow log.");
        }
        output << std::put_time(&local_time, "%Y-%m-%dT%H:%M:%S") << ' '
               << (warning ? "WARNING" : "INFO") << ' ' << event_name << " task #"
               << task.id << ": " << task.title << '\n';
        if (!output) {
            throw StorageError("Unable to write the TaskFlow log.");
        }
    } catch (const std::filesystem::filesystem_error& error) {
        throw StorageError(std::string("TaskFlow log error: ") + error.what());
    }
}

}  // namespace taskflow
