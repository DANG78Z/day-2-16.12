import pytest

from taskflow.exceptions import ValidationError
from taskflow.validator import normalize_tags, validate_task


def test_validate_trims_title_and_accepts_supported_priority() -> None:
    assert validate_task("  Write tests  ", 4, [" unit "]) == "Write tests"


@pytest.mark.parametrize("title", ["", "  ", "ab", "line\nbreak"])
def test_validate_rejects_empty_or_short_title(title: str) -> None:
    with pytest.raises(ValidationError):
        validate_task(title, 2)


@pytest.mark.parametrize("priority", [0, -1, 5])
def test_validate_rejects_priority_outside_range(priority: int) -> None:
    with pytest.raises(ValidationError):
        validate_task("Valid title", priority)


def test_validate_rejects_invalid_tag_and_normalizes_duplicates() -> None:
    with pytest.raises(ValidationError):
        validate_task("Valid title", 2, ["bad;tag"])
    assert normalize_tags([" work ", "work", "urgent"]) == ["work", "urgent"]
