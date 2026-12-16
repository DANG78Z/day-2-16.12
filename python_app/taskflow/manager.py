"""In-memory task operations, independent of user input and persistence."""

from collections.abc import Sequence
from copy import deepcopy

from .models import Priority, Task, TaskStatus
from .validator import normalize_tags, validate_task_data


class TaskManager:
    """Own and manipulate tasks using an ID-indexed in-memory collection."""

    def __init__(self) -> None:
        self._tasks: dict[int, Task] = {}
        self._next_id = 1

    def add_task(
        self, title: str, priority: int, tags: Sequence[str] = ()
    ) -> Task:
        """Validate and add a task, returning the created task."""
        valid, message = validate_task_data(title, priority, tags)
        if not valid:
            raise ValueError(message)
        task = Task(
            id=self._next_id,
            title=title.strip(),
            priority=Priority(priority),
            tags=normalize_tags(tags),
        )
        self._tasks[task.id] = task
        self._next_id += 1
        return deepcopy(task)

    def complete_task(self, task_id: int) -> Task:
        """Mark a task complete and return it."""
        task = self._tasks.get(task_id)
        if task is None:
            raise KeyError(f"Task #{task_id} was not found.")
        task.is_done = True
        return deepcopy(task)

    def delete_task(self, task_id: int) -> None:
        """Delete a task by ID."""
        if task_id not in self._tasks:
            raise KeyError(f"Task #{task_id} was not found.")
        del self._tasks[task_id]

    def find_by_id(self, task_id: int) -> Task | None:
        """Return a task by ID in constant expected time."""
        task = self._tasks.get(task_id)
        return deepcopy(task) if task is not None else None

    def get_all(self) -> list[Task]:
        """Return tasks in ascending ID order."""
        return [deepcopy(self._tasks[task_id]) for task_id in sorted(self._tasks)]

    def get_by_priority(self, priority: Priority) -> list[Task]:
        """Return tasks matching a priority."""
        return [task for task in self.get_all() if task.priority == priority]

    def filter_by_priority(self, priority: Priority) -> list[Task]:
        """Return tasks matching a priority, as exposed by the manager contract."""
        return self.get_by_priority(priority)

    def filter_by_status(self, status: TaskStatus) -> list[Task]:
        """Return tasks matching the requested completion status."""
        is_done = status is TaskStatus.DONE
        return [task for task in self.get_all() if task.is_done is is_done]

    def filter_by_tag(self, tag: str) -> list[Task]:
        """Return tasks carrying the exact normalized tag."""
        clean_tag = tag.strip()
        return [task for task in self.get_all() if clean_tag in task.tags]

    def search_by_title(self, query: str) -> list[Task]:
        """Find title matches without regard to case."""
        needle = query.casefold()
        return [task for task in self.get_all() if needle in task.title.casefold()]

    def statistics(self) -> dict[str, int]:
        """Return total, completed, and remaining task counts."""
        done = sum(task.is_done for task in self._tasks.values())
        total = len(self._tasks)
        return {"total": total, "done": done, "remaining": total - done}
