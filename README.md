# TaskFlow

TaskFlow is a modular command-line task tracker built in Python and C++17 as the
deliverable for the ten-day modular programming practice.

The project is developed day by day. See [REPORT.md](REPORT.md) for the completed
work and [docs/architecture.md](docs/architecture.md) for the module boundaries.

## Project layout

- `python_app/` — Python application and tests.
- `cpp_app/` — C++17 application, library modules, and tests.
- `docs/` — architecture, contracts, performance, and test reports.
- `data/` and `logs/` — runtime directories; generated contents are ignored.

## Quick start

Python 3.10+:

```powershell
py python_app/main.py
```

C++17 (after CMake is available):

```powershell
cmake -S cpp_app -B cpp_app/build
cmake --build cpp_app/build
```
