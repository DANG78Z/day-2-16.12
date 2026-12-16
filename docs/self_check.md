# Release self-check

Use a fresh clone directory and make no manual path edits:

1. Clone the repository and confirm the default branch is `main`.
2. Create a Python 3.10+ virtual environment and install `.[dev]`.
3. Run `ruff check python_app`, `mypy`, and `pytest -q`.
4. Run `python python_app/main.py`; add a task, list it, complete it, undo, and
   export `report summary.md`.
5. Configure and build `cpp_app` with CMake; run CTest and the C++ CLI.
6. Confirm generated data, logs, build files, and caches remain ignored.
7. Confirm the repository has tag `v1.0.0` and the working tree is clean.

The final clean-clone check is recorded in `REPORT.md`.
