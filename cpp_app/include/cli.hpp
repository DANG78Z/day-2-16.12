#pragma once

#include <functional>
#include <istream>
#include <ostream>
#include <string>
#include <unordered_map>
#include <vector>

#include "analytics.hpp"
#include "manager.hpp"

namespace taskflow {

class CLIController {
public:
    /// Build a CLI controller around an injected manager and streams.
    CLIController(TaskManager& manager, AnalyticsService& analytics, std::istream& input,
                  std::ostream& output);
    /// Read and dispatch commands until exit or end-of-input.
    void run();

private:
    using Command = std::function<void(const std::string&)>;

    void add(const std::string& arguments);
    void list(const std::string& arguments);
    void complete(const std::string& arguments);
    void remove(const std::string& arguments);
    void stats(const std::string& arguments);
    void filter(const std::string& arguments);
    void undo(const std::string& arguments);
    void report(const std::string& arguments);
    void print_tasks(const std::vector<Task>& tasks);

    TaskManager& manager_;
    AnalyticsService& analytics_;
    std::istream& input_;
    std::ostream& output_;
    std::unordered_map<std::string, Command> commands_;
};

}  // namespace taskflow
