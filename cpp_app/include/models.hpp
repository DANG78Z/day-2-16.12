#pragma once

#include <string>
#include <vector>

namespace taskflow {

/// Supported priority levels, ordered from low to critical.
enum class Priority : int {
    Low = 1,
    Medium = 2,
    High = 3,
    Critical = 4,
};

/// Public lifecycle status of a task.
enum class TaskStatus {
    Pending,
    Done,
};

/// Typed task exchanged by business, storage, and presentation modules.
struct Task {
    int id = 0;
    std::string title;
    Priority priority = Priority::Medium;
    bool is_done = false;
    std::vector<std::string> tags;

    /// Convert the completion flag to the public status enumeration.
    TaskStatus status() const noexcept {
        return is_done ? TaskStatus::Done : TaskStatus::Pending;
    }
};

}  // namespace taskflow
