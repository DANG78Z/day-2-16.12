#pragma once

#include <string>

namespace taskflow {

inline constexpr char APP_NAME[] = "TaskFlow CLI";
inline constexpr char VERSION[] = "1.0.0";

bool is_valid_priority(int priority) noexcept;
std::string get_banner();

}  // namespace taskflow
