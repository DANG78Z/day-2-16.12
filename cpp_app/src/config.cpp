#include "config.hpp"

namespace taskflow {

bool is_valid_priority(int priority) noexcept {
    return priority >= 1 && priority <= 4;
}

std::string get_banner() {
    return std::string(APP_NAME) + " v" + VERSION + " - Modular task tracker";
}

}  // namespace taskflow
