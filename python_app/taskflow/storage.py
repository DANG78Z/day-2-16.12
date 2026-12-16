"""JSON-backed task persistence with backup and atomic replacement."""

import json
import os
import shutil
import tempfile
from dataclasses import asdict
from pathlib import Path
from typing import Any

from .exceptions import StorageError, ValidationError
from .models import Priority, Task
from .validator import normalize_tags, validate_task


class JsonStorage:
    """Persist task snapshots as UTF-8 JSON."""

    def __init__(self, filepath: str | Path) -> None:
        self.path = Path(filepath)

    def load_all(self) -> list[Task]:
        """Load tasks, returning an empty list when the file is absent."""
        if not self.path.exists():
            return []
        try:
            raw: Any = json.loads(self.path.read_text(encoding="utf-8"))
            if not isinstance(raw, list):
                raise ValueError("the JSON root must be a list")
            return [self._task_from_dict(item) for item in raw]
        except (
            OSError,
            UnicodeDecodeError,
            json.JSONDecodeError,
            KeyError,
            TypeError,
            ValueError,
            ValidationError,
        ) as error:
            raise StorageError(f"Unable to load task data from {self.path}: {error}") from error

    def save_all(self, tasks: list[Task]) -> bool:
        """Write a task snapshot and preserve the previous file as ``.bak``."""
        temporary_path: Path | None = None
        try:
            self.path.parent.mkdir(parents=True, exist_ok=True)
            if self.path.exists():
                shutil.copy2(self.path, self.path.with_suffix(".bak"))
            with tempfile.NamedTemporaryFile(
                mode="w",
                encoding="utf-8",
                dir=self.path.parent,
                prefix=f".{self.path.name}.",
                suffix=".tmp",
                delete=False,
            ) as temporary_file:
                temporary_path = Path(temporary_file.name)
                json.dump(
                    [asdict(task) for task in tasks],
                    temporary_file,
                    ensure_ascii=False,
                    indent=2,
                )
                temporary_file.write("\n")
                temporary_file.flush()
                os.fsync(temporary_file.fileno())
            temporary_path.replace(self.path)
            return True
        except (OSError, TypeError, ValueError) as error:
            raise StorageError(f"Unable to save task data to {self.path}: {error}") from error
        finally:
            if temporary_path is not None and temporary_path.exists():
                temporary_path.unlink()

    @staticmethod
    def _task_from_dict(item: Any) -> Task:
        if not isinstance(item, dict):
            raise ValueError("each task entry must be an object")
        task_id = item["id"]
        title = item["title"]
        priority = item["priority"]
        is_done = item.get("is_done", False)
        tags = item.get("tags", [])
        if (
            type(task_id) is not int
            or not isinstance(title, str)
            or type(priority) is not int
            or type(is_done) is not bool
            or not isinstance(tags, list)
            or not all(isinstance(tag, str) for tag in tags)
        ):
            raise ValueError("task fields have invalid types")
        clean_title = validate_task(title, priority, tags)
        return Task(
            id=task_id,
            title=clean_title,
            priority=Priority(priority),
            is_done=is_done,
            tags=normalize_tags(tags),
        )
