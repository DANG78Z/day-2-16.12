"""Structural contracts between TaskFlow modules."""

from typing import Protocol

from .models import Priority, Task, TaskStatus


class StorageProtocol(Protocol):
    """Persistence contract consumed by the task manager."""

    def save_all(self, tasks: list[Task]) -> bool: ...

    def load_all(self) -> list[Task]: ...


class TaskManagerProtocol(Protocol):
    """Public task operations exposed to presentation modules."""

    def add_task(
        self, title: str, priority: int, tags: list[str] | None = None
    ) -> Task: ...

    def find_by_id(self, task_id: int) -> Task | None: ...

    def get_all(self) -> list[Task]: ...

    def complete_task(self, task_id: int) -> Task: ...

    def delete_task(self, task_id: int) -> None: ...

    def filter_by_priority(self, priority: Priority) -> list[Task]: ...

    def filter_by_status(self, status: TaskStatus) -> list[Task]: ...

    def filter_by_tag(self, tag: str) -> list[Task]: ...
