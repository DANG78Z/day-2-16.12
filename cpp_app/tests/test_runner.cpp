#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "exceptions.hpp"
#include "analytics.hpp"
#include "manager.hpp"
#include "storage.hpp"

namespace {

void check(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

class FakeStorage : public taskflow::IStorage {
public:
    std::vector<taskflow::Task> tasks;
    bool fail_save = false;

    bool save_all(const std::vector<taskflow::Task>& snapshot) override {
        if (fail_save) {
            return false;
        }
        tasks = snapshot;
        return true;
    }

    std::vector<taskflow::Task> load_all() override {
        return tasks;
    }
};

void test_add_assigns_ids_and_trims_title() {
    taskflow::TaskManager manager;
    const auto task = manager.add_task("  First task  ", 2, {"work"});
    check(task.id == 1 && task.title == "First task", "add did not normalize task");
}

void test_invalid_input_raises_validation_error() {
    taskflow::TaskManager manager;
    bool raised = false;
    try {
        manager.add_task("ab", 9);
    } catch (const taskflow::ValidationError&) {
        raised = true;
    }
    check(raised && manager.get_all().empty(), "invalid task was accepted");
}

void test_complete_task_updates_status() {
    taskflow::TaskManager manager;
    const auto task = manager.add_task("Complete this", 2);
    check(manager.complete_task(task.id).status() == taskflow::TaskStatus::Done,
          "completion state was not updated");
}

void test_missing_id_raises_task_not_found() {
    taskflow::TaskManager manager;
    bool raised = false;
    try {
        manager.complete_task(999);
    } catch (const taskflow::TaskNotFoundError&) {
        raised = true;
    }
    check(raised, "missing ID did not raise TaskNotFoundError");
}

void test_delete_removes_task() {
    taskflow::TaskManager manager;
    const auto task = manager.add_task("Delete this", 1);
    manager.delete_task(task.id);
    check(manager.get_all().empty(), "delete did not remove the task");
}

void test_filters_and_search() {
    taskflow::TaskManager manager;
    const auto urgent = manager.add_task("Urgent release", 4, {"release"});
    manager.add_task("Write docs", 2, {"docs"});
    check(manager.filter_by_priority(taskflow::Priority::Critical).size() == 1,
          "priority filter failed");
    check(manager.filter_by_tag("release").front().id == urgent.id, "tag filter failed");
    check(manager.search_by_title("RELEASE").front().id == urgent.id, "title search failed");
}

void test_loaded_ids_are_restored() {
    auto storage = std::make_unique<FakeStorage>();
    auto* storage_view = storage.get();
    storage_view->tasks.push_back(
        {5, "Existing task", taskflow::Priority::High, false, {}});
    taskflow::TaskManager manager(std::move(storage));
    check(manager.add_task("New task", 1).id == 6, "next ID did not follow stored tasks");
}

void test_failed_save_rolls_back_add() {
    auto storage = std::make_unique<FakeStorage>();
    auto* storage_view = storage.get();
    storage_view->fail_save = true;
    taskflow::TaskManager manager(std::move(storage));
    bool raised = false;
    try {
        manager.add_task("Retry this", 2);
    } catch (const taskflow::StorageError&) {
        raised = true;
    }
    check(raised && manager.get_all().empty(), "failed save changed manager state");
    storage_view->fail_save = false;
    check(manager.add_task("Retry this", 2).id == 1, "failed save consumed an ID");
}

void test_undo_reverses_completion_deletion_and_addition() {
    taskflow::TaskManager manager;
    const auto task = manager.add_task("Undo sequence", 2, {"history"});
    manager.complete_task(task.id);
    check(manager.undo(), "completion undo was unavailable");
    check(manager.find_by_id(task.id)->status() == taskflow::TaskStatus::Pending,
          "completion undo did not restore pending status");
    manager.delete_task(task.id);
    check(manager.undo(), "deletion undo was unavailable");
    check(manager.filter_by_tag("history").size() == 1, "deletion undo did not restore tag index");
    check(manager.undo(), "addition undo was unavailable");
    check(manager.get_all().empty(), "addition undo did not remove the task");
    check(!manager.undo(), "empty history unexpectedly reported an undo");
}

void test_csv_round_trip_and_backup() {
    const auto path =
        std::filesystem::temp_directory_path() / "taskflow_practice_test.csv";
    auto backup = path;
    backup.replace_extension(".bak");
    std::filesystem::remove(path);
    std::filesystem::remove(backup);
    taskflow::CsvStorage storage(path.string());
    const std::vector<taskflow::Task> tasks{
        {1, "Value; with \"quotes\"", taskflow::Priority::High, true, {"csv"}}};
    storage.save_all(tasks);
    storage.save_all({});
    check(std::filesystem::exists(backup), "CSV backup was not created");
    check(storage.load_all().empty(), "CSV empty snapshot was not restored");
    taskflow::CsvStorage backup_storage(backup.string());
    const auto restored = backup_storage.load_all();
    check(restored.size() == 1 && restored[0].title == tasks[0].title &&
              restored[0].tags == tasks[0].tags,
          "CSV quoting or round trip failed");
    std::filesystem::remove(path);
    std::filesystem::remove(backup);
}

void test_analytics_summary_and_markdown_export() {
    taskflow::AnalyticsService analytics;
    const auto empty = analytics.summary({});
    check(empty.total == 0 && empty.completion_rate == 0.0 && empty.top_tags.empty(),
          "empty analytics summary was not safe");
    const std::vector<taskflow::Task> tasks{
        {1, "First task", taskflow::Priority::High, true, {"work", "shared"}},
        {2, "Second task", taskflow::Priority::Low, false, {"shared"}},
        {3, "Third task", taskflow::Priority::Low, false, {"shared"}}};
    const auto summary = analytics.summary(tasks);
    check(summary.total == 3 && summary.done == 1 && summary.remaining == 2,
          "analytics totals were incorrect");
    check(summary.completion_rate > 33.3 && summary.completion_rate < 33.4,
          "analytics completion rate was incorrect");
    check(summary.top_tags.front().first == "shared" &&
              summary.top_tags.front().second == 3,
          "analytics top tags were incorrect");

    const auto path =
        std::filesystem::temp_directory_path() / "taskflow_analytics_test.md";
    analytics.export_markdown(tasks, path);
    std::ifstream input(path);
    const std::string contents((std::istreambuf_iterator<char>(input)),
                               std::istreambuf_iterator<char>());
    check(contents.find("# TaskFlow analytics") != std::string::npos &&
              contents.find("shared: 3") != std::string::npos,
          "analytics Markdown was not exported");
    input.close();
    std::filesystem::remove(path);
}

}  // namespace

int main() {
    const std::vector<std::pair<std::string, void (*)()>> tests{
        {"add and trim", test_add_assigns_ids_and_trims_title},
        {"validation", test_invalid_input_raises_validation_error},
        {"completion", test_complete_task_updates_status},
        {"not found", test_missing_id_raises_task_not_found},
        {"deletion", test_delete_removes_task},
        {"filters and search", test_filters_and_search},
        {"reload IDs", test_loaded_ids_are_restored},
        {"save rollback", test_failed_save_rolls_back_add},
        {"undo", test_undo_reverses_completion_deletion_and_addition},
        {"CSV round trip", test_csv_round_trip_and_backup},
        {"analytics", test_analytics_summary_and_markdown_export},
    };
    try {
        for (const auto& test : tests) {
            test.second();
            std::cout << "[PASS] " << test.first << '\n';
        }
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return 1;
    }
    std::cout << tests.size() << " C++ tests passed.\n";
    return 0;
}
