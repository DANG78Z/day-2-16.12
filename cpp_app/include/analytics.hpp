#pragma once

#include <cstddef>
#include <filesystem>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "models.hpp"

namespace taskflow {

/// Read-only analytics for task collections.
struct SummaryReport {
    std::size_t total = 0;
    std::size_t done = 0;
    std::size_t remaining = 0;
    double completion_rate = 0.0;
    std::map<int, std::size_t> by_priority;
    std::vector<std::pair<std::string, std::size_t>> top_tags;
};

/// Build and export summaries without changing the task manager.
class AnalyticsService {
public:
    /// Calculate totals, completion, priority counts, and the top three tags.
    SummaryReport summary(const std::vector<Task>& tasks) const;
    /// Render a human-readable Markdown summary.
    std::string markdown_report(const std::vector<Task>& tasks) const;
    /// Write a report to disk and return the resulting path.
    std::filesystem::path export_markdown(const std::vector<Task>& tasks,
                                          const std::filesystem::path& filename) const;
};

}  // namespace taskflow
