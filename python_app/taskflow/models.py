"""Typed domain entities shared by TaskFlow modules."""

from dataclasses import dataclass, field
from enum import Enum, IntEnum


class Priority(IntEnum):
    """Supported task priority levels."""

    LOW = 1
    MEDIUM = 2
    HIGH = 3
    CRITICAL = 4


class TaskStatus(str, Enum):
    """User-facing task status values."""

    PENDING = "pending"
    DONE = "done"


@dataclass(slots=True)
class Task:
    """A task exchanged between the application modules."""

    id: int
    title: str
    priority: Priority
    is_done: bool = False
    tags: list[str] = field(default_factory=list)

    @property
    def status(self) -> TaskStatus:
        """Return the public status corresponding to ``is_done``."""
        return TaskStatus.DONE if self.is_done else TaskStatus.PENDING
