"""Undo history for the most recent task-manager operation."""

from dataclasses import dataclass
from enum import Enum

from .models import Task


class HistoryAction(Enum):
    """Supported reversible state changes."""

    ADDED = "added"
    COMPLETED = "completed"
    DELETED = "deleted"


@dataclass(frozen=True, slots=True)
class HistoryEntry:
    """The task state needed to reverse one manager operation."""

    action: HistoryAction
    task: Task


class TaskHistory:
    """Keep an O(1)-per-operation stack of reversible task changes."""

    def __init__(self) -> None:
        self._entries: list[HistoryEntry] = []

    def record(self, action: HistoryAction, task: Task) -> None:
        """Record a task change without copying the complete task collection."""
        task_copy = Task(
            task.id,
            task.title,
            task.priority,
            task.is_done,
            list(task.tags),
        )
        self._entries.append(HistoryEntry(action, task_copy))

    def peek(self) -> HistoryEntry | None:
        """Return the most recent change, if one exists."""
        return self._entries[-1] if self._entries else None

    def discard(self) -> None:
        """Remove the most recent change after a successful undo."""
        if self._entries:
            self._entries.pop()
