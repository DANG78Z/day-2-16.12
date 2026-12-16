"""Pure validation helpers for task input."""

from collections.abc import Sequence

from .exceptions import ValidationError


def validate_task(
    title: str, priority: int, tags: Sequence[str] = ()
) -> str:
    """Return a trimmed title or raise a domain validation error."""
    clean_title = title.strip()
    if len(clean_title) < 3 or any(char in clean_title for char in "\r\n\0"):
        raise ValidationError("Task title must contain at least 3 characters on one line.")
    if priority not in (1, 2, 3, 4):
        raise ValidationError("Priority must be an integer from 1 to 4.")
    for tag in tags:
        clean_tag = tag.strip()
        if not clean_tag:
            raise ValidationError("Tags must not be empty.")
        if any(char in clean_tag for char in ";|,\r\n\0"):
            raise ValidationError("Tags must not contain separators or line breaks.")
    return clean_title


def normalize_tags(tags: Sequence[str]) -> list[str]:
    """Trim tags and remove duplicates while preserving their order."""
    return list(dict.fromkeys(tag.strip() for tag in tags))
