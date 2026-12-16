"""Task analytics built on the public task model."""

from collections import Counter
from pathlib import Path
from typing import TypedDict

from .exceptions import StorageError
from .models import Task


class TaskSummary(TypedDict):
    """Stable shape returned by the summary service."""

    total: int
    done: int
    completion_rate: float
    by_priority: dict[int, int]
    top_tags: list[tuple[str, int]]


class AnalyticsService:
    """Calculate read-only summaries without changing the manager."""

    def summary(self, tasks: list[Task]) -> TaskSummary:
        """Return totals and completion counts grouped by priority."""
        total = len(tasks)
        done = sum(task.is_done for task in tasks)
        by_priority = Counter(int(task.priority) for task in tasks)
        tag_counts = Counter(tag for task in tasks for tag in task.tags)
        return {
            "total": total,
            "done": done,
            "completion_rate": round(done / total * 100, 1) if total else 0.0,
            "by_priority": dict(sorted(by_priority.items())),
            "top_tags": sorted(tag_counts.items(), key=lambda item: (-item[1], item[0]))[:3],
        }

    def markdown_report(self, tasks: list[Task]) -> str:
        """Render a deterministic Markdown analytics report."""
        report = self.summary(tasks)
        lines = [
            "# TaskFlow analytics",
            "",
            f"- Total tasks: {report['total']}",
            f"- Completed: {report['done']}",
            f"- Remaining: {report['total'] - report['done']}",
            f"- Completion rate: {report['completion_rate']:.1f}%",
            "",
            "## Tasks by priority",
            "",
            "| Priority | Count |",
            "| --- | ---: |",
        ]
        lines.extend(
            f"| {priority} | {count} |" for priority, count in report["by_priority"].items()
        )
        lines.extend(["", "## Top tags", ""])
        if report["top_tags"]:
            lines.extend(f"- {tag}: {count}" for tag, count in report["top_tags"])
        else:
            lines.append("- None")
        return "\n".join(lines) + "\n"

    def export_markdown(self, tasks: list[Task], filename: str | Path) -> Path:
        """Write the Markdown report and return its absolute destination."""
        path = Path(filename)
        try:
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(self.markdown_report(tasks), encoding="utf-8")
        except OSError as error:
            raise StorageError(f"Unable to export analytics report to {path}: {error}") from error
        return path.resolve()
