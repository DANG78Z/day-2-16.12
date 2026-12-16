#include <iostream>
#include <memory>

#include "cli.hpp"
#include "config.hpp"
#include "exceptions.hpp"
#include "logger.hpp"
#include "storage.hpp"

int main() {
    using namespace taskflow;
    try {
        EventBus bus;
        EventLogger logger;
        for (const auto& event_name :
             {"task_added", "task_completed", "task_deleted", "task_not_found",
              "task_undone"}) {
            const bool warning = event_name == std::string("task_not_found");
            bus.subscribe(event_name, [&logger, event_name, warning](const Task& task) {
                logger.log_event(event_name, task, warning);
            });
        }
        auto storage = std::make_unique<CsvStorage>("data/tasks.csv");
        TaskManager manager(std::move(storage), &bus);
        std::cout << get_banner() << '\n';
        AnalyticsService analytics;
        CLIController cli(manager, analytics, std::cin, std::cout);
        cli.run();
        return 0;
    } catch (const TaskFlowError& error) {
        std::cerr << "[Fatal] " << error.what() << '\n';
        return 1;
    }
}
