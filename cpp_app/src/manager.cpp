#include "manager.hpp"

#include <algorithm>
#include <cctype>
#include <stdexcept>
#include <utility>

#include "validator.hpp"

namespace taskflow {
namespace {

std::string lowercase(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return value;
}

std::string trim_tag(const std::string& tag) {
    const auto first = tag.find_first_not_of(" \t");
    const auto last = tag.find_last_not_of(" \t");
    return first == std::string::npos ? std::string{} : tag.substr(first, last - first + 1);
}

}  // namespace

Task TaskManager::add_task(const std::string& title, int priority,
                           const std::vector<std::string>& tags) {
    const auto validation = validate_task_data(title, priority, tags);
    if (!validation.valid) {
        throw std::invalid_argument(validation.message);
    }
    const auto first = title.find_first_not_of(" \t\n\r");
    const auto last = title.find_last_not_of(" \t\n\r");
    std::vector<std::string> normalized_tags;
    for (const auto& tag : tags) {
        const auto clean_tag = trim_tag(tag);
        if (std::find(normalized_tags.begin(), normalized_tags.end(), clean_tag) ==
            normalized_tags.end()) {
            normalized_tags.push_back(clean_tag);
        }
    }
    Task task{next_id_, title.substr(first, last - first + 1),
              static_cast<Priority>(priority), false, std::move(normalized_tags)};
    tasks_.emplace(task.id, task);
    ++next_id_;
    return task;
}

std::optional<Task> TaskManager::find_by_id(int task_id) const {
    const auto found = tasks_.find(task_id);
    if (found == tasks_.end()) {
        return std::nullopt;
    }
    return found->second;
}

std::vector<Task> TaskManager::get_all() const {
    std::vector<Task> result;
    result.reserve(tasks_.size());
    for (const auto& entry : tasks_) {
        result.push_back(entry.second);
    }
    std::sort(result.begin(), result.end(),
              [](const Task& left, const Task& right) { return left.id < right.id; });
    return result;
}

Task TaskManager::complete_task(int task_id) {
    const auto found = tasks_.find(task_id);
    if (found == tasks_.end()) {
        throw std::out_of_range("Task ID was not found.");
    }
    found->second.is_done = true;
    return found->second;
}

void TaskManager::delete_task(int task_id) {
    if (tasks_.erase(task_id) == 0) {
        throw std::out_of_range("Task ID was not found.");
    }
}

std::vector<Task> TaskManager::filter_by_priority(Priority priority) const {
    auto tasks = get_all();
    tasks.erase(std::remove_if(tasks.begin(), tasks.end(),
                               [priority](const Task& task) { return task.priority != priority; }),
                tasks.end());
    return tasks;
}

std::vector<Task> TaskManager::filter_by_status(TaskStatus status) const {
    const bool is_done = status == TaskStatus::Done;
    auto tasks = get_all();
    tasks.erase(std::remove_if(tasks.begin(), tasks.end(),
                               [is_done](const Task& task) { return task.is_done != is_done; }),
                tasks.end());
    return tasks;
}

std::vector<Task> TaskManager::filter_by_tag(const std::string& tag) const {
    auto tasks = get_all();
    tasks.erase(std::remove_if(tasks.begin(), tasks.end(),
                               [&tag](const Task& task) {
                                   return std::find(task.tags.begin(), task.tags.end(), tag) ==
                                          task.tags.end();
                               }),
                tasks.end());
    return tasks;
}

std::vector<Task> TaskManager::search_by_title(const std::string& query) const {
    const auto needle = lowercase(query);
    auto tasks = get_all();
    tasks.erase(std::remove_if(tasks.begin(), tasks.end(), [&needle](const Task& task) {
                    return lowercase(task.title).find(needle) == std::string::npos;
                }),
                tasks.end());
    return tasks;
}

std::vector<int> TaskManager::statistics() const {
    const auto done = static_cast<int>(filter_by_status(TaskStatus::Done).size());
    return {static_cast<int>(tasks_.size()), done, static_cast<int>(tasks_.size()) - done};
}

}  // namespace taskflow
