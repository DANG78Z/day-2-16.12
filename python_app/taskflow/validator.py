"""Pure validation helpers for task input."""

from collections.abc import Sequence


def validate_task_data(
    title: str, priority: int, tags: Sequence[str] = ()
) -> tuple[bool, str]:
    """Return whether the task fields satisfy the domain rules."""
    clean_title = title.strip()
    if len(clean_title) < 3 or any(char in clean_title for char in "\r\n\0"):
        return False, "Task title must contain at least 3 characters on one line."
    if priority not in (1, 2, 3, 4):
        return False, "Priority must be an integer from 1 to 4."
    for tag in tags:
        clean_tag = tag.strip()
        if not clean_tag:
            return False, "Tags must not be empty."
        if any(char in clean_tag for char in ";|,\r\n\0"):
            return False, "Tags must not contain separators or line breaks."
    return True, "OK"


def normalize_tags(tags: Sequence[str]) -> list[str]:
    """Trim tags and remove duplicates while preserving their order."""
    return list(dict.fromkeys(tag.strip() for tag in tags))
