#pragma once

#include <string>
#include <vector>

namespace taskflow {

struct ValidationResult {
    bool valid;
    std::string message;
};

ValidationResult validate_task_data(
    const std::string& title, int priority,
    const std::vector<std::string>& tags = {});

}  // namespace taskflow
