#include "analytics.hpp"

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <unordered_map>

#include "exceptions.hpp"

namespace taskflow {

SummaryReport AnalyticsService::summary(const std::vector<Task>& tasks) const {
    SummaryReport report;
    report.total = tasks.size();
    std::unordered_map<std::string, std::size_t> tag_counts;
    for (const auto& task : tasks) {
        if (task.is_done) {
            ++report.done;
        }
        ++report.by_priority[static_cast<int>(task.priority)];
        for (const auto& tag : task.tags) {
            ++tag_counts[tag];
        }
    }
    report.remaining = report.total - report.done;
    if (report.total != 0) {
        report.completion_rate =
            static_cast<double>(report.done) * 100.0 / static_cast<double>(report.total);
    }
    for (const auto& tag_count : tag_counts) {
        report.top_tags.push_back(tag_count);
    }
    std::sort(report.top_tags.begin(), report.top_tags.end(),
              [](const auto& left, const auto& right) {
                  if (left.second != right.second) {
                      return left.second > right.second;
                  }
                  return left.first < right.first;
              });
    if (report.top_tags.size() > 3) {
        report.top_tags.resize(3);
    }
    return report;
}

std::string AnalyticsService::markdown_report(const std::vector<Task>& tasks) const {
    const auto report = summary(tasks);
    std::ostringstream output;
    output << "# TaskFlow analytics\n\n"
           << "- Total tasks: " << report.total << '\n'
           << "- Completed: " << report.done << '\n'
           << "- Remaining: " << report.remaining << '\n'
           << "- Completion rate: " << std::fixed << std::setprecision(1)
           << report.completion_rate << "%\n\n"
           << "## Tasks by priority\n\n"
           << "| Priority | Count |\n| --- | ---: |\n";
    for (const auto& item : report.by_priority) {
        output << "| " << item.first << " | " << item.second << " |\n";
    }
    output << "\n## Top tags\n\n";
    if (report.top_tags.empty()) {
        output << "- None\n";
    } else {
        for (const auto& item : report.top_tags) {
            output << "- " << item.first << ": " << item.second << '\n';
        }
    }
    return output.str();
}

std::filesystem::path AnalyticsService::export_markdown(
    const std::vector<Task>& tasks, const std::filesystem::path& filename) const {
    try {
        if (filename.has_parent_path()) {
            std::filesystem::create_directories(filename.parent_path());
        }
        std::ofstream output(filename, std::ios::trunc);
        if (!output) {
            throw StorageError("Unable to open the analytics report for writing.");
        }
        output << markdown_report(tasks);
        if (!output) {
            throw StorageError("Unable to write the analytics report.");
        }
        return std::filesystem::absolute(filename);
    } catch (const std::filesystem::filesystem_error& error) {
        throw StorageError(std::string("Analytics export error: ") + error.what());
    }
}

}  // namespace taskflow
