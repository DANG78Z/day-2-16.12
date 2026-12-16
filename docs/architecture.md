# TaskFlow architecture

TaskFlow separates the console interface, business rules, domain model, and
persistence. Dependencies point inward: the CLI calls the manager; the manager
uses the task model, validation rules, storage contract, and event bus. Storage
and logging do not depend on the CLI.

| Module | Inputs | Outputs and responsibility |
| --- | --- | --- |
| `models` | Validated task fields | Typed `Task`, priority, and status values shared between modules |
| `validator` | Title, priority, and tags | Normalized values or a domain validation error |
| `storage` | Tasks and a configured path | Persisted/reloaded tasks through the storage contract |
| `manager` | Storage and event-bus dependencies; user-requested operations | CRUD, filtering, search, statistics, and indexed task state |
| `cli` | Command text and manager/analytics services | User-facing results, validation feedback, and report export |

`events` provides observer-style notifications without coupling the manager to
the logger. `analytics` consumes tasks through the public model and creates
summaries and Markdown reports. `main.py` and `main.cpp` are composition roots.

## Data flow

1. The CLI parses a command and passes typed values to the manager.
2. The manager validates input, updates its in-memory indexes, and asks the
   injected storage implementation to persist changes.
3. On success, the manager publishes a lifecycle event; subscribers such as the
   logger handle it independently.
4. Analytics reads a snapshot of tasks and may export a Markdown report.

Python and C++ implement the same domain behavior. Python persists JSON; C++17
persists escaped semicolon-delimited CSV.
