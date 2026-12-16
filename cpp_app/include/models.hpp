#pragma once

#include <string>
#include <vector>

namespace taskflow {

enum class Priority : int {
    Low = 1,
    Medium = 2,
    High = 3,
    Critical = 4,
};

enum class TaskStatus {
    Pending,
    Done,
};

struct Task {
    int id = 0;
    std::string title;
    Priority priority = Priority::Medium;
    bool is_done = false;
    std::vector<std::string> tags;

    TaskStatus status() const noexcept {
        return is_done ? TaskStatus::Done : TaskStatus::Pending;
    }
};

}  // namespace taskflow
