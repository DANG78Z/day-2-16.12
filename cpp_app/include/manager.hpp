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
    explicit TaskManager(std::unique_ptr<IStorage> storage = nullptr,
                         EventBus* bus = nullptr, bool auto_save = true);
    void flush();
    bool undo();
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
