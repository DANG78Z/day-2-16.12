#pragma once

#include <optional>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "contracts.hpp"

namespace taskflow {

class TaskManager : public ITaskManager {
public:
    using LogHook = std::function<void(const std::string&, const Task&, bool)>;

    explicit TaskManager(std::unique_ptr<IStorage> storage = nullptr, bool auto_save = true);
    void set_log_hook(LogHook hook);
    void flush();
    Task add_task(const std::string& title, int priority,
                  const std::vector<std::string>& tags = {}) override;
    std::optional<Task> find_by_id(int task_id) const override;
    std::vector<Task> get_all() const override;
    Task complete_task(int task_id) override;
    void delete_task(int task_id) override;
    std::vector<Task> filter_by_priority(Priority priority) const override;
    std::vector<Task> filter_by_status(TaskStatus status) const override;
    std::vector<Task> filter_by_tag(const std::string& tag) const override;
    std::vector<Task> search_by_title(const std::string& query) const;
    std::vector<int> statistics() const;

private:
    void save_snapshot(const std::vector<Task>& tasks);

    std::unique_ptr<IStorage> storage_;
    std::unordered_map<int, Task> tasks_;
    int next_id_ = 1;
    bool auto_save_ = true;
    LogHook log_hook_;
};

}  // namespace taskflow
