"""Verify that focused manager tests detect representative logic regressions."""

import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

PROJECT_ROOT = Path(__file__).resolve().parent
MUTATIONS = (
    (
        "priority filter uses the wrong comparison",
        "return self.get_by_priority(priority)",
        "return [task for task in self.get_all() if task.priority != priority]",
        "test_priority_tag_and_case_insensitive_title_filters",
    ),
    (
        "completion does not mark a task done",
        "updated.is_done = True",
        "updated.is_done = False",
        "test_complete_task_updates_status_and_status_filter",
    ),
    (
        "remaining count is calculated incorrectly",
        '"remaining": total - done',
        '"remaining": done',
        "test_statistics_cover_empty_and_completed_collections",
    ),
)


def main() -> None:
    """Run each mutant against the test that guards its behavior."""
    for name, original, mutated, test_name in MUTATIONS:
        with tempfile.TemporaryDirectory(prefix="taskflow-mutation-") as directory:
            root = Path(directory)
            python_root = root / "python_app"
            shutil.copytree(PROJECT_ROOT / "taskflow", python_root / "taskflow")
            shutil.copytree(PROJECT_ROOT / "tests", python_root / "tests")

            manager_path = python_root / "taskflow" / "manager.py"
            source = manager_path.read_text(encoding="utf-8")
            if original not in source:
                raise RuntimeError(f"Mutation target was not found: {name}")
            manager_path.write_text(source.replace(original, mutated, 1), encoding="utf-8")

            environment = os.environ.copy()
            environment["PYTHONPATH"] = str(python_root)
            result = subprocess.run(
                [
                    sys.executable,
                    "-m",
                    "pytest",
                    "-q",
                    str(python_root / "tests" / "test_manager.py"),
                    f"-k={test_name}",
                ],
                cwd=root,
                env=environment,
                capture_output=True,
                text=True,
                check=False,
            )
            if result.returncode == 0:
                raise RuntimeError(f"Surviving mutation: {name}")
            if "failed" not in result.stdout:
                raise RuntimeError(
                    f"Mutation did not reach an assertion failure: {name}\n"
                    f"{result.stdout}\n{result.stderr}"
                )
            print(f"[KILLED] {name}")
    print(f"{len(MUTATIONS)} of {len(MUTATIONS)} representative mutations detected.")


if __name__ == "__main__":
    main()
