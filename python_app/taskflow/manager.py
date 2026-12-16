"""In-memory task operations, independent of user input and persistence."""

from collections.abc import Sequence
from copy import deepcopy

from .exceptions import StorageError, TaskNotFoundError
from .contracts import StorageProtocol
from .events import EventBus
from .history import HistoryAction, TaskHistory
from .models import Priority, Task, TaskStatus
from .validator import normalize_tags, validate_task


class TaskManager:
    """Own and manipulate tasks using an ID-indexed in-memory collection."""

    def __init__(
        self,
        storage: StorageProtocol | None = None,
        bus: EventBus | None = None,
        auto_save: bool = True,
    ) -> None:
        self._storage = storage
        self.auto_save = auto_save
        self._tasks: dict[int, Task] = {}
        self._tag_index: dict[str, set[int]] = {}
        self._history = TaskHistory()
        loaded_tasks = storage.load_all() if storage is not None else []
        for task in loaded_tasks:
            if task.id <= 0 or task.id in self._tasks:
                raise StorageError(f"Invalid or duplicate task ID: {task.id}.")
            self._tasks[task.id] = deepcopy(task)
            self._index_task(task)
        self._next_id = max(self._tasks, default=0) + 1
        self._bus = bus

    def _index_task(self, task: Task) -> None:
        for tag in task.tags:
            self._tag_index.setdefault(tag, set()).add(task.id)

    def _unindex_task(self, task: Task) -> None:
        for tag in task.tags:
            task_ids = self._tag_index.get(tag)
            if task_ids is None:
                continue
            task_ids.discard(task.id)
            if not task_ids:
                del self._tag_index[tag]

    def _save_snapshot(self, tasks: list[Task]) -> None:
        if self._storage is not None and self.auto_save:
            if not self._storage.save_all(tasks):
                raise StorageError("Task storage rejected the save operation.")

    def flush(self) -> None:
        """Persist the current snapshot, including deferred batch changes."""
        if self._storage is None:
            raise StorageError("No task storage has been configured.")
        if not self._storage.save_all(self.get_all()):
            raise StorageError("Task storage rejected the save operation.")

    def _emit(self, event_name: str, task: Task) -> None:
        if self._bus is not None:
            self._bus.emit(event_name, deepcopy(task))

    def add_task(
        self, title: str, priority: int, tags: Sequence[str] | None = None
    ) -> Task:
        """Validate and add a task, returning the created task."""
        task_tags = tags or ()
        clean_title = validate_task(title, priority, task_tags)
        task = Task(
            id=self._next_id,
            title=clean_title,
            priority=Priority(priority),
            tags=normalize_tags(task_tags),
        )
        if self._storage is not None and self.auto_save:
            self._save_snapshot([*self.get_all(), task])
        self._history.record(HistoryAction.ADDED, task)
        self._tasks[task.id] = task
        self._index_task(task)
        self._next_id += 1
        self._emit("task_added", task)
        return deepcopy(task)

    def complete_task(self, task_id: int) -> Task:
        """Mark a task complete and return it."""
        task = self._tasks.get(task_id)
        if task is None:
            missing = Task(task_id, "", Priority.MEDIUM)
            self._emit("task_not_found", missing)
            raise TaskNotFoundError(f"Task #{task_id} was not found.")
        updated = deepcopy(task)
        updated.is_done = True
        if self._storage is not None and self.auto_save:
            snapshot = [updated if item.id == task_id else item for item in self.get_all()]
            self._save_snapshot(snapshot)
        self._history.record(HistoryAction.COMPLETED, task)
        self._tasks[task_id] = updated
        self._emit("task_completed", updated)
        return deepcopy(updated)

    def delete_task(self, task_id: int) -> None:
        """Delete a task by ID."""
        task = self._tasks.get(task_id)
        if task is None:
            missing = Task(task_id, "", Priority.MEDIUM)
            self._emit("task_not_found", missing)
            raise TaskNotFoundError(f"Task #{task_id} was not found.")
        if self._storage is not None and self.auto_save:
            snapshot = [item for item in self.get_all() if item.id != task_id]
            self._save_snapshot(snapshot)
        self._history.record(HistoryAction.DELETED, task)
        del self._tasks[task_id]
        self._unindex_task(task)
        self._emit("task_deleted", task)

    def undo(self) -> bool:
        """Reverse the most recent add, completion, or deletion."""
        entry = self._history.peek()
        if entry is None:
            return False

        task = entry.task
        snapshot = self.get_all()
        if entry.action is HistoryAction.ADDED:
            snapshot = [item for item in snapshot if item.id != task.id]
        elif entry.action is HistoryAction.DELETED:
            snapshot.append(task)
            snapshot.sort(key=lambda item: item.id)
        else:
            snapshot = [
                task if item.id == task.id else item
                for item in snapshot
            ]
        if self._storage is not None and self.auto_save:
            self._save_snapshot(snapshot)

        if entry.action is HistoryAction.ADDED:
            added = self._tasks.pop(task.id)
            self._unindex_task(added)
        elif entry.action is HistoryAction.DELETED:
            restored = deepcopy(task)
            self._tasks[restored.id] = restored
            self._index_task(restored)
        else:
            self._tasks[task.id] = deepcopy(task)
        self._history.discard()
        self._emit("task_undone", task)
        return True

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
        task_ids = self._tag_index.get(clean_tag, set())
        return [deepcopy(self._tasks[task_id]) for task_id in sorted(task_ids)]

    def search_by_title(self, query: str) -> list[Task]:
        """Find title matches without regard to case."""
        needle = query.casefold()
        return [task for task in self.get_all() if needle in task.title.casefold()]

    def statistics(self) -> dict[str, int]:
        """Return total, completed, and remaining task counts."""
        done = sum(task.is_done for task in self._tasks.values())
        total = len(self._tasks)
        return {"total": total, "done": done, "remaining": total - done}
