# TaskFlow CLI

TaskFlow is a modular task tracker implemented in Python 3.10+ and C++17. It
demonstrates separated domain, validation, storage, event, presentation, and
analytics modules across the ten-day modular programming practice.

See [REPORT.md](REPORT.md) for the work completed by day,
[docs/architecture.md](docs/architecture.md) for module boundaries,
[docs/contracts_spec.md](docs/contracts_spec.md) for interface contracts, and
[docs/performance.md](docs/performance.md) for measured performance.

## Features

- Create, complete, delete, filter, and search tasks; undo the last change.
- Priorities from 1 to 4, tags, completion status, and task statistics.
- JSON persistence with a `.bak` copy in Python; escaped CSV persistence in C++.
- Rotating timestamped event logs and domain-specific error handling.
- Hash-map task IDs and a reverse tag index with batch-save mode.
- Analytics and Markdown report export.

## Layout

- `python_app/taskflow/` — Python domain and application modules.
- `python_app/tests/` — pytest unit and integration tests.
- `cpp_app/include/`, `cpp_app/src/` — C++17 interfaces and implementation.
- `cpp_app/tests/` — standalone C++ test runner.
- `docs/` — architecture, contracts, test results, and benchmarks.
- `data/`, `logs/` — runtime directories; generated contents are ignored.

## Python

Python 3.10 or later:

```powershell
py -m venv .venv
.\.venv\Scripts\python.exe -m pip install -e ".[dev]"
.\.venv\Scripts\python.exe python_app\main.py
```

Run quality checks and tests:

```powershell
.\.venv\Scripts\ruff.exe check python_app
.\.venv\Scripts\mypy.exe
.\.venv\Scripts\python.exe -m pytest -q
```

Commands include `add title | priority | tag1,tag2`, `list`, `done ID`,
`del ID`, `undo`, `stats`, `filter --priority N`, `filter --status done`,
`filter --tag TAG`, `filter --search TEXT`, `report [filename.md]`, and `exit`.
The report command prints a summary and optionally exports it as Markdown.

## C++17

With CMake and an installed C++17 compiler:

```powershell
cmake -S cpp_app -B cpp_app/build
cmake --build cpp_app/build --config Release
ctest --test-dir cpp_app/build --build-config Release --output-on-failure
.\cpp_app\build\Release\taskflow_cli.exe
```

Build the benchmark with the same CMake invocation, then run
`cpp_app\build\Release\taskflow_benchmark.exe`.

## CI

GitHub Actions runs Ruff, mypy, pytest, CMake build, and CTest on pushes and pull
requests.
