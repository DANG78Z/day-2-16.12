#pragma once

#include <stdexcept>
#include <string>

namespace taskflow {

/// Base class for expected TaskFlow application errors.
class TaskFlowError : public std::runtime_error {
public:
    explicit TaskFlowError(const std::string& message) : std::runtime_error(message) {}
};

/// Raised when user-supplied task data violates a domain rule.
class ValidationError : public TaskFlowError {
public:
    explicit ValidationError(const std::string& message) : TaskFlowError(message) {}
};

/// Raised when an operation references an unknown task ID.
class TaskNotFoundError : public TaskFlowError {
public:
    explicit TaskNotFoundError(const std::string& message) : TaskFlowError(message) {}
};

/// Raised when task persistence or logging fails.
class StorageError : public TaskFlowError {
public:
    explicit StorageError(const std::string& message) : TaskFlowError(message) {}
};

}  // namespace taskflow
