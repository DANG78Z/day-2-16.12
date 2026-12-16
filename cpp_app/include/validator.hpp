#pragma once

#include <string>
#include <vector>

namespace taskflow {

/// Validate fields and return a normalized title or throw ValidationError.
std::string validate_task(
    const std::string& title, int priority,
    const std::vector<std::string>& tags = {});

}  // namespace taskflow
