#pragma once

#include <string>

#include "contracts.hpp"

namespace taskflow {

class CsvStorage : public IStorage {
public:
    explicit CsvStorage(std::string filepath);
    bool save_all(const std::vector<Task>& tasks) override;
    std::vector<Task> load_all() override;

private:
    std::string filepath_;
};

}  // namespace taskflow
