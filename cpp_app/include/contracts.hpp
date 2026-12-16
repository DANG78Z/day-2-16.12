#pragma once

#include <optional>
#include <string>
#include <vector>

#include "models.hpp"

namespace taskflow {

class IStorage {
public:
    virtual ~IStorage() = default;
    virtual bool save_all(const std::vector<Task>& tasks) = 0;
    virtual std::vector<Task> load_all() = 0;
};

class ITaskManager {
public:
    virtual ~ITaskManager() = default;
    virtual Task add_task(const std::string& title, int priority,
                          const std::vector<std::string>& tags = {}) = 0;
    virtual std::optional<Task> find_by_id(int task_id) const = 0;
    virtual std::vector<Task> get_all() const = 0;
    virtual Task complete_task(int task_id) = 0;
    virtual void delete_task(int task_id) = 0;
    virtual std::vector<Task> filter_by_priority(Priority priority) const = 0;
    virtual std::vector<Task> filter_by_status(TaskStatus status) const = 0;
    virtual std::vector<Task> filter_by_tag(const std::string& tag) const = 0;
};

}  // namespace taskflow
