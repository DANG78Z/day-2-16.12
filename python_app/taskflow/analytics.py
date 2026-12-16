"""Task analytics built on the public task model."""

from collections import Counter
from typing import TypedDict

from .models import Task


class TaskSummary(TypedDict):
    """Stable shape returned by the summary service."""

    total: int
    done: int
    completion_rate: float
    by_priority: dict[int, int]


class AnalyticsService:
    """Calculate read-only summaries without changing the manager."""

    def summary(self, tasks: list[Task]) -> TaskSummary:
        """Return totals and completion counts grouped by priority."""
        total = len(tasks)
        done = sum(task.is_done for task in tasks)
        by_priority = Counter(int(task.priority) for task in tasks)
        return {
            "total": total,
            "done": done,
            "completion_rate": round(done / total * 100, 1) if total else 0.0,
            "by_priority": dict(sorted(by_priority.items())),
        }
