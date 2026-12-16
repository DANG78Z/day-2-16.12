# TaskFlow module contracts

## Domain model

`Task` has an integer ID, a non-empty title, a priority (`LOW=1`,
`MEDIUM=2`, `HIGH=3`, `CRITICAL=4`), a completion flag, and a list of tags.
The public status is `pending` or `done`; the persisted representation retains
the completion flag for compatibility with the reference implementation.

## Storage

| Operation | Input | Result | Errors |
| --- | --- | --- | --- |
| `load_all()` | Configured path | Tasks in stable ID order | `StorageError` for unreadable or malformed data |
| `save_all(tasks)` | Complete task collection | `True` on success | `StorageError` for write/backup failures |

Python uses JSON. C++ uses escaped semicolon-delimited CSV. A missing data file
means an empty collection; malformed content is not treated as an empty file.

## Task manager

| Operation | Contract |
| --- | --- |
| `add_task(title, priority, tags)` | Trim and validate the title, priority, and tags; return the persisted task |
| `find_by_id(id)` | Return the task or `None` / `std::nullopt` |
| `get_all()` | Return a stable, ID-sorted snapshot |
| `complete_task(id)` | Mark the task done and return it; missing IDs raise `TaskNotFoundError` |
| `delete_task(id)` | Delete by ID; missing IDs raise `TaskNotFoundError` |
| `filter_by_priority(priority)` | Return tasks matching one priority |
| `filter_by_status(status)` | Return pending or completed tasks |
| `filter_by_tag(tag)` | Return tasks carrying the exact normalized tag |

Invalid input raises `ValidationError`. Storage, validation, and not-found
errors derive from the common `TaskFlowError` base class.

## Dependency direction

The manager depends on `StorageProtocol` / `IStorage`, not a concrete file
format. The CLI depends on `TaskManagerProtocol` / `ITaskManager`. The model is
shared, and neither persistence nor presentation owns domain validation.
