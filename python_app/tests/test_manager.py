import pytest

from taskflow.exceptions import StorageError, TaskNotFoundError, ValidationError
from taskflow.manager import TaskManager
from taskflow.models import Priority, Task, TaskStatus


class FakeStorage:
    def __init__(
        self, tasks: list[Task] | None = None, simulate_io_error: bool = False
    ) -> None:
        self.tasks = list(tasks or [])
        self.simulate_io_error = simulate_io_error

    def load_all(self) -> list[Task]:
        return list(self.tasks)

    def save_all(self, tasks: list[Task]) -> bool:
        if self.simulate_io_error:
            raise StorageError("simulated disk failure")
        self.tasks = list(tasks)
        return True


def test_add_assigns_ids_and_normalizes_fields() -> None:
    manager = TaskManager()
    first = manager.add_task("  First task  ", 1, [" work ", "work"])
    second = manager.add_task("Second task", 2)
    assert (first.id, second.id) == (1, 2)
    assert first.title == "First task"
    assert first.tags == ["work"]


def test_add_rejects_invalid_input_without_mutating_collection() -> None:
    manager = TaskManager()
    with pytest.raises(ValidationError):
        manager.add_task("ab", 2)
    assert manager.get_all() == []


def test_complete_task_updates_status_and_status_filter() -> None:
    manager = TaskManager()
    task = manager.add_task("Complete this", 2)
    completed = manager.complete_task(task.id)
    assert completed.status is TaskStatus.DONE
    assert manager.filter_by_status(TaskStatus.DONE) == [completed]
    assert manager.filter_by_status(TaskStatus.PENDING) == []


def test_missing_task_operations_raise_domain_error() -> None:
    manager = TaskManager()
    with pytest.raises(TaskNotFoundError):
        manager.complete_task(999)
    with pytest.raises(TaskNotFoundError):
        manager.delete_task(999)


def test_delete_removes_only_selected_task() -> None:
    manager = TaskManager()
    first = manager.add_task("First task", 2)
    manager.add_task("Second task", 3)
    manager.delete_task(first.id)
    assert [task.title for task in manager.get_all()] == ["Second task"]


def test_priority_tag_and_case_insensitive_title_filters() -> None:
    manager = TaskManager()
    urgent = manager.add_task("Urgent release", 4, ["release"])
    manager.add_task("Write docs", 2, ["docs"])
    assert manager.filter_by_priority(Priority.CRITICAL) == [urgent]
    assert manager.filter_by_tag("release") == [urgent]
    assert manager.search_by_title("RELEASE") == [urgent]


def test_statistics_cover_empty_and_completed_collections() -> None:
    manager = TaskManager()
    assert manager.statistics() == {"total": 0, "done": 0, "remaining": 0}
    task = manager.add_task("One item", 1)
    manager.complete_task(task.id)
    assert manager.statistics() == {"total": 1, "done": 1, "remaining": 0}


def test_returned_tasks_are_snapshots_not_mutable_internal_state() -> None:
    manager = TaskManager()
    task = manager.add_task("Keep stable", 1, ["safe"])
    task.tags.append("external")
    assert manager.find_by_id(task.id).tags == ["safe"]


def test_load_restores_next_id_from_existing_tasks() -> None:
    storage = FakeStorage([Task(7, "Existing task", Priority.HIGH)])
    manager = TaskManager(storage)
    assert manager.add_task("New task", 1).id == 8


def test_failed_save_rolls_back_add_and_keeps_id_available() -> None:
    storage = FakeStorage(simulate_io_error=True)
    manager = TaskManager(storage)
    with pytest.raises(StorageError):
        manager.add_task("Retry this", 2)
    storage.simulate_io_error = False
    assert manager.add_task("Retry this", 2).id == 1


def test_undo_reverses_completion_deletion_and_addition() -> None:
    manager = TaskManager()
    task = manager.add_task("Undo sequence", 2, ["history"])
    manager.complete_task(task.id)
    assert manager.undo()
    assert manager.find_by_id(task.id).status is TaskStatus.PENDING

    manager.delete_task(task.id)
    assert manager.undo()
    assert manager.filter_by_tag("history")[0].id == task.id

    assert manager.undo()
    assert manager.get_all() == []
    assert not manager.undo()
