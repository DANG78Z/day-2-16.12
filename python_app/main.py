"""TaskFlow composition root and console entry point."""

import logging
from collections.abc import Callable

from taskflow.analytics import AnalyticsService
from taskflow.cli import CLIController
from taskflow.config import get_banner
from taskflow.events import EventBus
from taskflow.logger import EventLogger
from taskflow.manager import TaskManager
from taskflow.models import Task
from taskflow.storage import JsonStorage


def build_cli(
    data_path: str = "data/tasks.json",
    log_path: str = "logs/taskflow.log",
    input_fn: Callable[[str], str] = input,
    output_fn: Callable[[str], None] = print,
) -> CLIController:
    """Assemble application services using injected storage and event handlers."""
    bus = EventBus()
    logger = EventLogger(log_path)
    for event_name in (
        "task_added",
        "task_completed",
        "task_deleted",
        "task_not_found",
        "task_undone",
    ):
        level = logging.WARNING if event_name == "task_not_found" else logging.INFO

        def log_task(task: Task, name: str = event_name, event_level: int = level) -> None:
            logger.log_event(name, task, event_level)

        bus.subscribe(event_name, log_task)
    manager = TaskManager(storage=JsonStorage(data_path), bus=bus)
    return CLIController(manager, AnalyticsService(), input_fn, output_fn)


def main() -> None:
    """Start the interactive TaskFlow CLI."""
    cli = build_cli()
    cli.run()


if __name__ == "__main__":
    main()
