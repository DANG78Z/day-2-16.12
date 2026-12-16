"""Demonstrate the in-memory task manager and validator."""

from taskflow.manager import TaskManager


def main() -> None:
    manager = TaskManager()
    task = manager.add_task("Prepare demo", 2, ["practice"])
    manager.complete_task(task.id)
    print(manager.get_all())
    print(manager.statistics())


if __name__ == "__main__":
    main()
