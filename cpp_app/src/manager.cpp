#include "manager.hpp"

#include <algorithm>
#include <cctype>
#include <stdexcept>
#include <utility>

#include "validator.hpp"
#include "exceptions.hpp"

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

TaskManager::TaskManager(std::unique_ptr<IStorage> storage, EventBus* bus, bool auto_save)
    : storage_(std::move(storage)), bus_(bus), auto_save_(auto_save) {
    if (!storage_) {
        return;
    }
    for (const auto& task : storage_->load_all()) {
        if (task.id <= 0 || !tasks_.emplace(task.id, task).second) {
            throw StorageError("Task storage contains an invalid or duplicate ID.");
        }
        if (task.id >= next_id_) {
            next_id_ = task.id + 1;
        }
        for (const auto& tag : task.tags) {
            tag_index_[tag].insert(task.id);
        }
    }
}

void TaskManager::emit(const std::string& event_name, const Task& task) const {
    if (bus_ != nullptr) {
        bus_->emit(event_name, task);
    }
}

void TaskManager::save_snapshot(const std::vector<Task>& tasks) {
    if (storage_ && auto_save_ && !storage_->save_all(tasks)) {
        throw StorageError("Task storage rejected the save operation.");
    }
}

void TaskManager::flush() {
    if (!storage_) {
        throw StorageError("No task storage has been configured.");
    }
    if (!storage_->save_all(get_all())) {
        throw StorageError("Task storage rejected the save operation.");
    }
}

Task TaskManager::add_task(const std::string& title, int priority,
                           const std::vector<std::string>& tags) {
    const auto clean_title = validate_task(title, priority, tags);
    std::vector<std::string> normalized_tags;
    for (const auto& tag : tags) {
        const auto clean_tag = trim_tag(tag);
        if (std::find(normalized_tags.begin(), normalized_tags.end(), clean_tag) ==
            normalized_tags.end()) {
            normalized_tags.push_back(clean_tag);
        }
    }
    Task task{next_id_, clean_title,
              static_cast<Priority>(priority), false, std::move(normalized_tags)};
    if (storage_ && auto_save_) {
        auto snapshot = get_all();
        snapshot.push_back(task);
        save_snapshot(snapshot);
    }
    history_.record(HistoryAction::Added, task);
    tasks_.emplace(task.id, task);
    for (const auto& tag : task.tags) {
        tag_index_[tag].insert(task.id);
    }
    ++next_id_;
    emit("task_added", task);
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
        const Task missing{task_id, {}, Priority::Medium, false, {}};
        emit("task_not_found", missing);
        throw TaskNotFoundError("Task ID was not found.");
    }
    Task updated = found->second;
    updated.is_done = true;
    if (storage_ && auto_save_) {
        auto snapshot = get_all();
        for (auto& task : snapshot) {
            if (task.id == task_id) {
                task = updated;
                break;
            }
        }
        save_snapshot(snapshot);
    }
    history_.record(HistoryAction::Completed, found->second);
    found->second = updated;
    emit("task_completed", found->second);
    return found->second;
}

void TaskManager::delete_task(int task_id) {
    const auto found = tasks_.find(task_id);
    if (found == tasks_.end()) {
        const Task missing{task_id, {}, Priority::Medium, false, {}};
        emit("task_not_found", missing);
        throw TaskNotFoundError("Task ID was not found.");
    }
    const Task removed = found->second;
    if (storage_ && auto_save_) {
        auto snapshot = get_all();
        snapshot.erase(std::remove_if(snapshot.begin(), snapshot.end(),
                                     [task_id](const Task& task) { return task.id == task_id; }),
                       snapshot.end());
        save_snapshot(snapshot);
    }
    history_.record(HistoryAction::Deleted, removed);
    tasks_.erase(found);
    for (const auto& tag : removed.tags) {
        const auto indexed = tag_index_.find(tag);
        if (indexed != tag_index_.end()) {
            indexed->second.erase(task_id);
            if (indexed->second.empty()) {
                tag_index_.erase(indexed);
            }
        }
    }
    emit("task_deleted", removed);
}

bool TaskManager::undo() {
    const auto* entry = history_.peek();
    if (entry == nullptr) {
        return false;
    }

    const auto change = *entry;
    auto snapshot = get_all();
    if (change.action == HistoryAction::Added) {
        snapshot.erase(std::remove_if(snapshot.begin(), snapshot.end(),
                                     [&change](const Task& task) {
                                         return task.id == change.task.id;
                                     }),
                       snapshot.end());
    } else if (change.action == HistoryAction::Deleted) {
        snapshot.push_back(change.task);
        std::sort(snapshot.begin(), snapshot.end(),
                  [](const Task& left, const Task& right) { return left.id < right.id; });
    } else {
        for (auto& task : snapshot) {
            if (task.id == change.task.id) {
                task = change.task;
                break;
            }
        }
    }
    if (storage_ && auto_save_ && !storage_->save_all(snapshot)) {
        throw StorageError("Task storage rejected the undo operation.");
    }

    if (change.action == HistoryAction::Added) {
        const auto found = tasks_.find(change.task.id);
        if (found != tasks_.end()) {
            for (const auto& tag : found->second.tags) {
                auto indexed = tag_index_.find(tag);
                if (indexed != tag_index_.end()) {
                    indexed->second.erase(change.task.id);
                    if (indexed->second.empty()) {
                        tag_index_.erase(indexed);
                    }
                }
            }
            tasks_.erase(found);
        }
    } else if (change.action == HistoryAction::Deleted) {
        tasks_[change.task.id] = change.task;
        for (const auto& tag : change.task.tags) {
            tag_index_[tag].insert(change.task.id);
        }
        if (change.task.id >= next_id_) {
            next_id_ = change.task.id + 1;
        }
    } else {
        tasks_[change.task.id] = change.task;
    }
    history_.discard();
    emit("task_undone", change.task);
    return true;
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
    std::vector<Task> result;
    const auto indexed = tag_index_.find(tag);
    if (indexed == tag_index_.end()) {
        return result;
    }
    result.reserve(indexed->second.size());
    for (const int task_id : indexed->second) {
        result.push_back(tasks_.at(task_id));
    }
    std::sort(result.begin(), result.end(),
              [](const Task& left, const Task& right) { return left.id < right.id; });
    return result;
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
