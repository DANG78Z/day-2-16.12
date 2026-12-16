"""Domain-specific exceptions exposed by TaskFlow modules."""


class TaskFlowError(Exception):
    """Base class for expected application errors."""


class ValidationError(TaskFlowError):
    """Raised when task input violates a domain rule."""


class TaskNotFoundError(TaskFlowError):
    """Raised when an operation references an unknown task ID."""


class StorageError(TaskFlowError):
    """Raised when task data cannot be read or written."""
