#pragma once

#include <vector>

#include "models.hpp"

namespace taskflow {

enum class HistoryAction {
    Added,
    Completed,
    Deleted,
};

struct HistoryEntry {
    HistoryAction action;
    Task task;
};

class TaskHistory {
public:
    void record(HistoryAction action, const Task& task) {
        entries_.push_back({action, task});
    }

    const HistoryEntry* peek() const noexcept {
        return entries_.empty() ? nullptr : &entries_.back();
    }

    void discard() {
        if (!entries_.empty()) {
            entries_.pop_back();
        }
    }

private:
    std::vector<HistoryEntry> entries_;
};

}  // namespace taskflow
