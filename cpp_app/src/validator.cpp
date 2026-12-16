#include "validator.hpp"

#include "exceptions.hpp"

namespace taskflow {

std::string validate_task(
    const std::string& title, int priority,
    const std::vector<std::string>& tags) {
    const auto first = title.find_first_not_of(" \t\n\r");
    if (first == std::string::npos) {
        throw ValidationError("Task title must contain at least 3 characters.");
    }

    const auto last = title.find_last_not_of(" \t\n\r");
    const auto clean_title = title.substr(first, last - first + 1);
    if (clean_title.size() < 3 || clean_title.find_first_of("\r\n") != std::string::npos ||
        clean_title.find('\0') != std::string::npos) {
        throw ValidationError("Task title must contain at least 3 characters on one line.");
    }
    if (priority < 1 || priority > 4) {
        throw ValidationError("Priority must be an integer from 1 to 4.");
    }
    for (const auto& tag : tags) {
        if (tag.find_first_not_of(" \t") == std::string::npos) {
            throw ValidationError("Tags must not be empty.");
        }
        if (tag.find_first_of(";|,\r\n") != std::string::npos ||
            tag.find('\0') != std::string::npos) {
            throw ValidationError("Tags must not contain separators or line breaks.");
        }
    }
    return clean_title;
}

}  // namespace taskflow
