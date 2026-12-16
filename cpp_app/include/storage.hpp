#pragma once

#include <string>

#include "contracts.hpp"

namespace taskflow {

class CsvStorage : public IStorage {
public:
    /// Create a CSV adapter for the specified data file.
    explicit CsvStorage(std::string filepath);
    /// Persist all tasks, preserving the previous version as a backup.
    bool save_all(const std::vector<Task>& tasks) override;
    /// Load tasks or return an empty collection when the file is absent.
    std::vector<Task> load_all() override;

private:
    std::string filepath_;
};

}  // namespace taskflow
