#include "cli.hpp"

#include <algorithm>
#include <cctype>
#include <sstream>

#include "exceptions.hpp"

namespace taskflow {
namespace {

std::string trim(std::string value) {
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return {};
    }
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

int parse_integer(const std::string& value) {
    std::size_t parsed = 0;
    try {
        const int number = std::stoi(value, &parsed);
        if (parsed != value.size()) {
            throw ValidationError("Expected a whole number.");
        }
        return number;
    } catch (const std::invalid_argument&) {
        throw ValidationError("Expected a whole number.");
    } catch (const std::out_of_range&) {
        throw ValidationError("Number is outside the supported range.");
    }
}

std::vector<std::string> split(const std::string& value, char delimiter) {
    std::vector<std::string> result;
    std::stringstream stream(value);
    std::string item;
    while (std::getline(stream, item, delimiter)) {
        result.push_back(trim(item));
    }
    return result;
}

}  // namespace

CLIController::CLIController(TaskManager& manager, AnalyticsService& analytics,
                             std::istream& input, std::ostream& output)
    : manager_(manager), analytics_(analytics), input_(input), output_(output) {
    commands_ = {
        {"add", [this](const std::string& value) { add(value); }},
        {"list", [this](const std::string& value) { list(value); }},
        {"done", [this](const std::string& value) { complete(value); }},
        {"del", [this](const std::string& value) { remove(value); }},
        {"stats", [this](const std::string& value) { stats(value); }},
        {"filter", [this](const std::string& value) { filter(value); }},
        {"undo", [this](const std::string& value) { undo(value); }},
        {"report", [this](const std::string& value) { report(value); }},
        {"exit", [this](const std::string&) { input_.setstate(std::ios::eofbit); }},
    };
}

void CLIController::run() {
    output_ << "Commands: add, list, done, del, undo, stats, filter, report, exit\n";
    std::string line;
    while (output_ << "> " && std::getline(input_, line)) {
        line = trim(line);
        const auto split_at = line.find_first_of(" \t");
        const auto command = line.substr(0, split_at);
        const auto arguments = split_at == std::string::npos ? std::string{} : trim(line.substr(split_at));
        const auto found = commands_.find(command);
        if (found == commands_.end()) {
            output_ << "Unknown command.\n";
            continue;
        }
        try {
            found->second(arguments);
            if (command == "exit") {
                return;
            }
        } catch (const TaskFlowError& error) {
            output_ << "[Error] " << error.what() << '\n';
        }
    }
}

void CLIController::add(const std::string& arguments) {
    const auto parts = split(arguments, '|');
    if (parts.empty() || parts[0].empty()) {
        throw ValidationError("Usage: add title | priority | tag1,tag2");
    }
    const int priority = parts.size() > 1 && !parts[1].empty() ? parse_integer(parts[1]) : 2;
    const auto tags = parts.size() > 2 ? split(parts[2], ',') : std::vector<std::string>{};
    const auto task = manager_.add_task(parts[0], priority, tags);
    output_ << "[OK] Added #" << task.id << ": " << task.title << " (P"
            << static_cast<int>(task.priority) << ")\n";
}

void CLIController::list(const std::string&) {
    print_tasks(manager_.get_all());
}

void CLIController::complete(const std::string& arguments) {
    const auto task = manager_.complete_task(parse_integer(arguments));
    output_ << "[OK] Completed #" << task.id << '\n';
}

void CLIController::remove(const std::string& arguments) {
    const int task_id = parse_integer(arguments);
    manager_.delete_task(task_id);
    output_ << "[OK] Deleted #" << task_id << '\n';
}

void CLIController::stats(const std::string&) {
    const auto values = manager_.statistics();
    output_ << "Total: " << values[0] << ", done: " << values[1]
            << ", remaining: " << values[2] << '\n';
}

void CLIController::undo(const std::string&) {
    if (manager_.undo()) {
        output_ << "[OK] Last task change undone.\n";
    } else {
        output_ << "Nothing to undo.\n";
    }
}

void CLIController::report(const std::string& filename) {
    const auto tasks = manager_.get_all();
    output_ << analytics_.markdown_report(tasks);
    if (!filename.empty()) {
        const auto path = analytics_.export_markdown(tasks, filename);
        output_ << "[OK] Report exported to " << path.string() << '\n';
    }
}

void CLIController::filter(const std::string& arguments) {
    std::istringstream input(arguments);
    std::string option;
    std::string value;
    input >> option;
    std::getline(input, value);
    value = trim(value);
    if (value.empty()) {
        throw ValidationError("Usage: filter --priority N | --status pending|done | --tag TAG | --search TEXT");
    }
    if (option == "--priority") {
        const auto priority = parse_integer(value);
        if (priority < 1 || priority > 4) {
            throw ValidationError("Priority must be from 1 to 4.");
        }
        print_tasks(manager_.filter_by_priority(static_cast<Priority>(priority)));
    } else if (option == "--status") {
        if (value == "done") {
            print_tasks(manager_.filter_by_status(TaskStatus::Done));
        } else if (value == "pending") {
            print_tasks(manager_.filter_by_status(TaskStatus::Pending));
        } else {
            throw ValidationError("Status must be pending or done.");
        }
    } else if (option == "--tag") {
        print_tasks(manager_.filter_by_tag(value));
    } else if (option == "--search") {
        print_tasks(manager_.search_by_title(value));
    } else {
        throw ValidationError("Supported filters: --priority, --status, --tag, --search.");
    }
}

void CLIController::print_tasks(const std::vector<Task>& tasks) {
    for (const auto& task : tasks) {
        output_ << '[' << (task.is_done ? 'x' : ' ') << "] #" << task.id << " (P"
                << static_cast<int>(task.priority) << ") " << task.title << '\n';
    }
}

}  // namespace taskflow
