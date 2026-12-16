# Test report — practice day 7

## Python

- Command: `python -m pytest -q python_app/tests` with `PYTHONPATH=python_app`
- Result: **28 passed**
- Coverage includes validation boundaries, task CRUD/indexing, failed-save
  rollback, undo, JSON backup/reload/corruption, and CLI error handling.

## C++17

- Built with MSVC `/std:c++17 /EHsc /W4 /WX`.
- Result: **10 passed**
- Coverage includes validation, CRUD, filters/search, reload-safe IDs,
  save-failure rollback, undo, and CSV quoting/backup round-trip.

The C++ test runner was compiled and executed locally; no sanitizer report is
available on this Windows compiler setup.
