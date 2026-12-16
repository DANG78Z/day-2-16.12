#include <algorithm>
#include <chrono>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "manager.hpp"

int main() {
    constexpr int task_count = 20000;
    constexpr int operation_count = 10000;
    std::vector<taskflow::Task> linear_tasks;
    linear_tasks.reserve(task_count);
    taskflow::TaskManager indexed_manager(std::unique_ptr<taskflow::IStorage>{}, nullptr, false);

    for (int id = 1; id <= task_count; ++id) {
        const std::string title = "Task " + std::to_string(id);
        const int priority = id % 4 + 1;
        linear_tasks.push_back(
            {id, title, static_cast<taskflow::Priority>(priority), false, {}});
        indexed_manager.add_task(title, priority);
    }

    std::size_t checksum = 0;
    const auto linear_lookup_start = std::chrono::steady_clock::now();
    for (int id = task_count; id > task_count - operation_count; --id) {
        const auto found = std::find_if(
            linear_tasks.begin(), linear_tasks.end(),
            [id](const taskflow::Task& task) { return task.id == id; });
        if (found == linear_tasks.end()) {
            return 1;
        }
        checksum += static_cast<std::size_t>(found->id);
    }
    const auto linear_lookup_end = std::chrono::steady_clock::now();

    const auto linear_update_start = std::chrono::steady_clock::now();
    for (int id = task_count; id > task_count - operation_count; --id) {
        const auto found = std::find_if(
            linear_tasks.begin(), linear_tasks.end(),
            [id](const taskflow::Task& task) { return task.id == id; });
        if (found == linear_tasks.end()) {
            return 1;
        }
        found->is_done = true;
    }
    const auto linear_update_end = std::chrono::steady_clock::now();

    const auto indexed_lookup_start = std::chrono::steady_clock::now();
    for (int id = task_count; id > task_count - operation_count; --id) {
        const auto found = indexed_manager.find_by_id(id);
        if (!found) {
            return 1;
        }
        checksum += static_cast<std::size_t>(found->id);
    }
    const auto indexed_lookup_end = std::chrono::steady_clock::now();

    const auto indexed_update_start = std::chrono::steady_clock::now();
    for (int id = task_count; id > task_count - operation_count; --id) {
        indexed_manager.complete_task(id);
    }
    const auto indexed_update_end = std::chrono::steady_clock::now();

    const auto milliseconds = [](auto start, auto end) {
        return std::chrono::duration<double, std::milli>(end - start).count();
    };
    const double linear_lookup_ms = milliseconds(linear_lookup_start, linear_lookup_end);
    const double linear_update_ms = milliseconds(linear_update_start, linear_update_end);
    const double indexed_lookup_ms = milliseconds(indexed_lookup_start, indexed_lookup_end);
    const double indexed_update_ms = milliseconds(indexed_update_start, indexed_update_end);
    const double baseline_total = linear_lookup_ms + linear_update_ms;
    const double indexed_total = indexed_lookup_ms + indexed_update_ms;

    std::cout << "Tasks: " << task_count << "; operations: " << operation_count
              << " lookups + updates\n"
              << "List baseline: lookup " << linear_lookup_ms << " ms; update "
              << linear_update_ms << " ms; total " << baseline_total << " ms\n"
              << "Indexed manager: lookup " << indexed_lookup_ms << " ms; update "
              << indexed_update_ms << " ms; total " << indexed_total << " ms\n"
              << "Speedup: " << baseline_total / indexed_total << "x\n"
              << "Checksum: " << checksum << '\n';

    constexpr int tag_task_count = 50000;
    constexpr int tag_query_count = 1000;
    taskflow::TaskManager tag_manager(std::unique_ptr<taskflow::IStorage>{}, nullptr, false);
    std::vector<taskflow::Task> tag_linear_tasks;
    tag_linear_tasks.reserve(tag_task_count);
    for (int id = 1; id <= tag_task_count; ++id) {
        const std::vector<std::string> tags = id % 1000 == 0
                                                  ? std::vector<std::string>{"needle"}
                                                  : std::vector<std::string>{"common"};
        tag_linear_tasks.push_back({id, "Tag task", taskflow::Priority::Low, false, tags});
        tag_manager.add_task("Tag task", 1, tags);
    }

    const auto linear_tag_start = std::chrono::steady_clock::now();
    std::size_t linear_matches = 0;
    for (int query = 0; query < tag_query_count; ++query) {
        for (const auto& task : tag_linear_tasks) {
            if (std::find(task.tags.begin(), task.tags.end(), "needle") != task.tags.end()) {
                ++linear_matches;
            }
        }
    }
    const auto linear_tag_end = std::chrono::steady_clock::now();

    const auto indexed_tag_start = std::chrono::steady_clock::now();
    std::size_t indexed_matches = 0;
    for (int query = 0; query < tag_query_count; ++query) {
        indexed_matches += tag_manager.filter_by_tag("needle").size();
    }
    const auto indexed_tag_end = std::chrono::steady_clock::now();
    if (linear_matches != indexed_matches) {
        return 1;
    }
    const double linear_tag_ms = milliseconds(linear_tag_start, linear_tag_end);
    const double indexed_tag_ms = milliseconds(indexed_tag_start, indexed_tag_end);
    std::cout << "50k tag queries (" << tag_query_count << ", 50 matches each): linear "
              << linear_tag_ms << " ms; indexed " << indexed_tag_ms << " ms; speedup "
              << linear_tag_ms / indexed_tag_ms << "x\n";
    return 0;
}
