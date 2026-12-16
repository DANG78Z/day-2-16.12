"""In-process observer bus for TaskFlow lifecycle events."""

from collections import defaultdict
from collections.abc import Callable

from .models import Task

TaskHandler = Callable[[Task], None]


class EventBus:
    """Dispatch named task events to independent subscribers."""

    def __init__(self) -> None:
        self._subscribers: dict[str, list[TaskHandler]] = defaultdict(list)

    def subscribe(self, event_name: str, handler: TaskHandler) -> None:
        """Register a handler for one event name."""
        self._subscribers[event_name].append(handler)

    def emit(self, event_name: str, task: Task) -> None:
        """Notify subscribers in registration order."""
        for handler in self._subscribers.get(event_name, []):
            handler(task)
