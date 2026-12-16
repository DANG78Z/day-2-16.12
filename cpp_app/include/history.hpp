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
    /// Save a single operation delta for later reversal.
    void record(HistoryAction action, const Task& task) {
        entries_.push_back({action, task});
    }

    /// Return the latest undo entry, or null when no changes are available.
    const HistoryEntry* peek() const noexcept {
        return entries_.empty() ? nullptr : &entries_.back();
    }

    /// Remove the latest entry after a successful undo.
    void discard() {
        if (!entries_.empty()) {
            entries_.pop_back();
        }
    }

private:
    std::vector<HistoryEntry> entries_;
};

}  // namespace taskflow
