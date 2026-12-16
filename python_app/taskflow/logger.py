"""Rotating event logger used by TaskFlow application wiring."""

import logging
from datetime import datetime
from pathlib import Path

from .exceptions import StorageError
from .models import Task


class EventLogger:
    """Write timestamped task events to a bounded log file."""

    def __init__(
        self, filepath: str | Path = "logs/taskflow.log", max_bytes: int = 50 * 1024
    ) -> None:
        if max_bytes <= 0:
            raise ValueError("max_bytes must be positive.")
        self._path = Path(filepath)
        self._max_bytes = max_bytes

    def log_event(
        self, event_name: str, task: Task, level: int = logging.INFO
    ) -> None:
        """Record one lifecycle event."""
        try:
            self._path.parent.mkdir(parents=True, exist_ok=True)
            if self._path.exists() and self._path.stat().st_size >= self._max_bytes:
                backup = self._path.with_suffix(self._path.suffix + ".1")
                backup.unlink(missing_ok=True)
                self._path.replace(backup)
            timestamp = datetime.now().astimezone().isoformat(timespec="seconds")
            level_name = logging.getLevelName(level)
            with self._path.open("a", encoding="utf-8") as log_file:
                log_file.write(
                    f"{timestamp} {level_name} {event_name} "
                    f"task #{task.id}: {task.title}\n"
                )
        except OSError as error:
            raise StorageError(f"Unable to write the TaskFlow log: {error}") from error
