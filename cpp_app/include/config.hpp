#pragma once

#include <string>

namespace taskflow {

inline constexpr char APP_NAME[] = "TaskFlow CLI";
inline constexpr char VERSION[] = "1.0.0";

/// Return whether the integer maps to a supported priority.
bool is_valid_priority(int priority) noexcept;
/// Build the user-facing application banner.
std::string get_banner();

}  // namespace taskflow
