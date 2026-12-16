"""Command-line controller for TaskFlow."""

from collections.abc import Callable

from .analytics import AnalyticsService
from .config import get_banner
from .contracts import TaskManagerProtocol
from .exceptions import TaskFlowError
from .models import Priority, Task, TaskStatus


class CLIController:
    """Parse commands and render results without owning domain logic."""

    def __init__(
        self,
        manager: TaskManagerProtocol,
        analytics: AnalyticsService,
        input_fn: Callable[[str], str] = input,
        output_fn: Callable[[str], None] = print,
    ) -> None:
        self._manager = manager
        self._analytics = analytics
        self._input = input_fn
        self._output = output_fn
        self._commands: dict[str, Callable[[str], bool]] = {
            "add": self._add,
            "list": self._list,
            "done": self._complete,
            "del": self._delete,
            "stats": self._stats,
            "filter": self._filter,
            "undo": self._undo,
            "report": self._report,
            "exit": self._exit,
        }

    def run(self) -> None:
        """Read commands until exit or end-of-input."""
        self._output(
            f"{get_banner()}. Commands: add, list, done, del, undo, stats, filter, report, exit"
        )
        while True:
            try:
                raw = self._input("> ")
            except EOFError:
                return
            command, _, arguments = raw.strip().partition(" ")
            handler = self._commands.get(command.lower())
            if handler is None:
                self._output("Unknown command.")
                continue
            try:
                if not handler(arguments.strip()):
                    return
            except (TaskFlowError, ValueError) as error:
                self._output(f"[Error] {error}")

    def _add(self, arguments: str) -> bool:
        parts = [part.strip() for part in arguments.split("|")]
        if not parts[0]:
            raise ValueError("Usage: add title | priority | tag1,tag2")
        priority = int(parts[1]) if len(parts) > 1 and parts[1] else 2
        tags = [tag.strip() for tag in parts[2].split(",")] if len(parts) > 2 else []
        task = self._manager.add_task(parts[0], priority, tags)
        self._output(f"[OK] Added #{task.id}: {task.title} (P{task.priority})")
        return True

    def _list(self, arguments: str) -> bool:
        self._print_tasks(self._manager.get_all())
        return True

    def _complete(self, arguments: str) -> bool:
        task = self._manager.complete_task(int(arguments))
        self._output(f"[OK] Completed #{task.id}")
        return True

    def _delete(self, arguments: str) -> bool:
        task_id = int(arguments)
        self._manager.delete_task(task_id)
        self._output(f"[OK] Deleted #{task_id}")
        return True

    def _stats(self, arguments: str) -> bool:
        self._output(str(self._manager.statistics()))
        return True

    def _filter(self, arguments: str) -> bool:
        option, separator, value = arguments.partition(" ")
        if not separator or not value:
            raise ValueError(
                "Usage: filter --priority N | --status pending|done | --tag TAG | --search TEXT"
            )
        if option == "--priority":
            tasks = self._manager.filter_by_priority(Priority(int(value)))
        elif option == "--status":
            tasks = self._manager.filter_by_status(TaskStatus(value.lower()))
        elif option == "--tag":
            tasks = self._manager.filter_by_tag(value)
        elif option == "--search":
            tasks = self._manager.search_by_title(value)
        else:
            raise ValueError("Supported filters: --priority, --status, --tag, --search.")
        self._print_tasks(tasks)
        return True

    def _report(self, arguments: str) -> bool:
        tasks = self._manager.get_all()
        self._output(self._analytics.markdown_report(tasks))
        if arguments:
            path = self._analytics.export_markdown(tasks, arguments)
            self._output(f"[OK] Report exported to {path}")
        return True

    def _undo(self, arguments: str) -> bool:
        if not self._manager.undo():
            self._output("Nothing to undo.")
        else:
            self._output("[OK] Last task change undone.")
        return True

    def _exit(self, arguments: str) -> bool:
        return False

    def _print_tasks(self, tasks: list[Task]) -> None:
        for task in tasks:
            marker = "x" if task.is_done else " "
            tags = f" [{', '.join(task.tags)}]" if task.tags else ""
            self._output(f"[{marker}] #{task.id} (P{task.priority}) {task.title}{tags}")
