from taskflow.analytics import AnalyticsService
from taskflow.models import Priority, Task


def test_summary_handles_empty_tasks_without_division_by_zero() -> None:
    summary = AnalyticsService().summary([])
    assert summary == {
        "total": 0,
        "done": 0,
        "completion_rate": 0.0,
        "by_priority": {},
        "top_tags": [],
    }


def test_summary_counts_priorities_completion_and_top_tags() -> None:
    tasks = [
        Task(1, "First task", Priority.HIGH, True, ["work", "shared"]),
        Task(2, "Second task", Priority.LOW, False, ["shared", "docs"]),
        Task(3, "Third task", Priority.LOW, False, ["shared", "docs"]),
        Task(4, "Fourth task", Priority.MEDIUM, False, ["notes"]),
    ]

    summary = AnalyticsService().summary(tasks)

    assert summary["total"] == 4
    assert summary["done"] == 1
    assert summary["completion_rate"] == 25.0
    assert summary["by_priority"] == {1: 2, 2: 1, 3: 1}
    assert summary["top_tags"] == [("shared", 3), ("docs", 2), ("notes", 1)]


def test_markdown_export_writes_utf8_report(tmp_path) -> None:
    task = Task(1, "Проверить сборку", Priority.HIGH, True, ["релиз"])
    destination = tmp_path / "reports" / "summary.md"

    exported = AnalyticsService().export_markdown([task], destination)

    content = destination.read_text(encoding="utf-8")
    assert exported == destination.resolve()
    assert "# TaskFlow analytics" in content
    assert "Completion rate: 100.0%" in content
    assert "- релиз: 1" in content
