#pragma once

#include <optional>
#include <string>
#include <vector>

#include "models.hpp"

namespace taskflow {

/// Format-independent persistence interface used by TaskManager.
class IStorage {
public:
    virtual ~IStorage() = default;
    /// Replace the persisted snapshot with the supplied tasks.
    virtual bool save_all(const std::vector<Task>& tasks) = 0;
    /// Load the persisted snapshot, or return an empty collection if absent.
    virtual std::vector<Task> load_all() = 0;
};

/// Public CRUD and filtering interface used by presentation modules.
class ITaskManager {
public:
    virtual ~ITaskManager() = default;
    /// Validate, create, persist, and return a task.
    virtual Task add_task(const std::string& title, int priority,
                          const std::vector<std::string>& tags = {}) = 0;
    /// Find a task by ID without exposing internal storage.
    virtual std::optional<Task> find_by_id(int task_id) const = 0;
    /// Return a stable, ID-sorted task snapshot.
    virtual std::vector<Task> get_all() const = 0;
    /// Mark a task complete.
    virtual Task complete_task(int task_id) = 0;
    /// Delete a task by ID.
    virtual void delete_task(int task_id) = 0;
    /// Filter tasks by priority.
    virtual std::vector<Task> filter_by_priority(Priority priority) const = 0;
    /// Filter tasks by completion state.
    virtual std::vector<Task> filter_by_status(TaskStatus status) const = 0;
    /// Filter tasks by exact tag.
    virtual std::vector<Task> filter_by_tag(const std::string& tag) const = 0;
};

}  // namespace taskflow
