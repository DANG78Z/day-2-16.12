#pragma once

#include <optional>
#include <memory>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "contracts.hpp"
#include "events.hpp"
#include "history.hpp"

namespace taskflow {

class TaskManager : public ITaskManager {
public:
    /// Inject persistence, event notifications, and optional batch-save mode.
    explicit TaskManager(std::unique_ptr<IStorage> storage = nullptr,
                         EventBus* bus = nullptr, bool auto_save = true);
    /// Persist the current state after deferred batch operations.
    void flush();
    /// Reverse the latest add, completion, or deletion.
    bool undo();
    /// Add a validated task and return its value.
    Task add_task(const std::string& title, int priority,
                  const std::vector<std::string>& tags = {}) override;
    /// Find a task by its ID.
    std::optional<Task> find_by_id(int task_id) const override;
    /// Return tasks sorted by ID.
    std::vector<Task> get_all() const override;
    /// Mark a task complete.
    Task complete_task(int task_id) override;
    /// Delete a task by ID.
    void delete_task(int task_id) override;
    /// Filter tasks by priority.
    std::vector<Task> filter_by_priority(Priority priority) const override;
    /// Filter tasks by status.
    std::vector<Task> filter_by_status(TaskStatus status) const override;
    /// Look up tasks through the reverse tag index.
    std::vector<Task> filter_by_tag(const std::string& tag) const override;
    /// Search title text without regard to case.
    std::vector<Task> search_by_title(const std::string& query) const;
    /// Return total, done, and remaining counts in that order.
    std::vector<int> statistics() const;

private:
    void save_snapshot(const std::vector<Task>& tasks);
    void emit(const std::string& event_name, const Task& task) const;

    std::unique_ptr<IStorage> storage_;
    EventBus* bus_ = nullptr;
    std::unordered_map<int, Task> tasks_;
    std::unordered_map<std::string, std::unordered_set<int>> tag_index_;
    TaskHistory history_;
    int next_id_ = 1;
    bool auto_save_ = true;
};

}  // namespace taskflow
