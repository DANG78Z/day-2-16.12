"""Application metadata and shared priority configuration."""

APP_NAME = "TaskFlow CLI"
VERSION = "1.0.0"
PRIORITY_LEVELS = {
    "LOW": 1,
    "MEDIUM": 2,
    "HIGH": 3,
    "CRITICAL": 4,
}


def is_valid_priority(priority: int) -> bool:
    """Return whether priority is one of the four supported levels."""
    return priority in PRIORITY_LEVELS.values()


def get_banner() -> str:
    """Return the application banner."""
    return f"{APP_NAME} v{VERSION} - Modular task tracker"
