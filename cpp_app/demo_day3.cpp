#include <iostream>

#include "manager.hpp"

int main() {
    taskflow::TaskManager manager;
    const auto task = manager.add_task("Prepare demo", 2, {"practice"});
    manager.complete_task(task.id);
    std::cout << manager.get_all().size() << " task; "
              << manager.statistics()[1] << " completed\n";
    return 0;
}
