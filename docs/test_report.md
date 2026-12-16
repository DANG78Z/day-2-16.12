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

The C++ test runner was also built through CMake/CTest. MSVC AddressSanitizer
(``/fsanitize=address``) passed all 10 cases. UndefinedBehaviorSanitizer is not
available in this MSVC setup.

## Mutation checks

`python_app/mutation_checks.py` runs three temporary mutants against isolated
copies of the test suite: an inverted priority comparison, a completion flag
that never becomes true, and an incorrect remaining-task count. The tests
detected all three; the working source was not modified by the mutation run.
