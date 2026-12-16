#pragma once

#include <stdexcept>
#include <string>

namespace taskflow {

class TaskFlowError : public std::runtime_error {
public:
    explicit TaskFlowError(const std::string& message) : std::runtime_error(message) {}
};

class ValidationError : public TaskFlowError {
public:
    explicit ValidationError(const std::string& message) : TaskFlowError(message) {}
};

class TaskNotFoundError : public TaskFlowError {
public:
    explicit TaskNotFoundError(const std::string& message) : TaskFlowError(message) {}
};

class StorageError : public TaskFlowError {
public:
    explicit StorageError(const std::string& message) : TaskFlowError(message) {}
};

}  // namespace taskflow
