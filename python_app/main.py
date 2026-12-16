"""TaskFlow entry point."""

from taskflow.config import get_banner


def main() -> None:
    """Print the startup banner."""
    print(get_banner())


if __name__ == "__main__":
    main()
