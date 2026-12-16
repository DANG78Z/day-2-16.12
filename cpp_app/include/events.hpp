#pragma once

#include <functional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "models.hpp"

namespace taskflow {

class EventBus {
public:
    using Handler = std::function<void(const Task&)>;

    /// Register a callback for the named task event.
    void subscribe(const std::string& event_name, Handler handler) {
        subscribers_[event_name].push_back(std::move(handler));
    }

    /// Notify subscribers in registration order.
    void emit(const std::string& event_name, const Task& task) const {
        const auto found = subscribers_.find(event_name);
        if (found == subscribers_.end()) {
            return;
        }
        for (const auto& handler : found->second) {
            handler(task);
        }
    }

private:
    std::unordered_map<std::string, std::vector<Handler>> subscribers_;
};

}  // namespace taskflow
