"""Compare linear list lookup with TaskManager's ID/tag indexes."""

import time
import tracemalloc

from taskflow.manager import TaskManager
from taskflow.models import Priority, Task

TASK_COUNT = 20_000
OPERATION_COUNT = 10_000
TAG_TASK_COUNT = 50_000
TAG_QUERY_COUNT = 1_000


def main() -> None:
    """Run repeatable lookup and completion workloads."""
    tracemalloc.start()
    manager = TaskManager(auto_save=False)
    build_start = time.perf_counter()
    for task_id in range(1, TASK_COUNT + 1):
        manager.add_task(f"Task {task_id:05d}", task_id % 4 + 1, ["benchmark"])
    build_seconds = time.perf_counter() - build_start
    _, peak_memory = tracemalloc.get_traced_memory()
    tracemalloc.stop()

    lookup_ids = range(TASK_COUNT, TASK_COUNT - OPERATION_COUNT, -1)
    indexed_start = time.perf_counter()
    for task_id in lookup_ids:
        if manager.find_by_id(task_id) is None:
            raise RuntimeError(f"Indexed lookup failed for task {task_id}.")
    indexed_lookup_seconds = time.perf_counter() - indexed_start

    update_ids = range(TASK_COUNT, TASK_COUNT - OPERATION_COUNT, -1)
    indexed_start = time.perf_counter()
    for task_id in update_ids:
        manager.complete_task(task_id)
    indexed_update_seconds = time.perf_counter() - indexed_start

    linear_tasks = [
        Task(task_id, f"Task {task_id:05d}", Priority(task_id % 4 + 1))
        for task_id in range(1, TASK_COUNT + 1)
    ]
    linear_start = time.perf_counter()
    for task_id in range(TASK_COUNT, TASK_COUNT - OPERATION_COUNT, -1):
        next(task for task in linear_tasks if task.id == task_id)
    linear_lookup_seconds = time.perf_counter() - linear_start

    linear_start = time.perf_counter()
    for task_id in range(TASK_COUNT, TASK_COUNT - OPERATION_COUNT, -1):
        next(task for task in linear_tasks if task.id == task_id).is_done = True
    linear_update_seconds = time.perf_counter() - linear_start

    indexed_total = indexed_lookup_seconds + indexed_update_seconds
    linear_total = linear_lookup_seconds + linear_update_seconds
    print(f"Tasks: {TASK_COUNT}; operations: {OPERATION_COUNT} lookups + updates")
    print(f"Build: {build_seconds:.3f}s")
    print(
        f"List baseline: lookup {linear_lookup_seconds:.3f}s; "
        f"update {linear_update_seconds:.3f}s; total {linear_total:.3f}s"
    )
    print(
        f"Indexed manager: lookup {indexed_lookup_seconds:.3f}s; "
        f"update {indexed_update_seconds:.3f}s; total {indexed_total:.3f}s"
    )
    print(f"Speedup: {linear_total / indexed_total:.1f}x")
    print(f"Peak traced memory: {peak_memory / 1024:.1f} KiB")

    tag_manager = TaskManager(auto_save=False)
    tagged_tasks: list[Task] = []
    for task_id in range(1, TAG_TASK_COUNT + 1):
        tags = ["needle"] if task_id % 1_000 == 0 else ["common"]
        task = tag_manager.add_task(f"Tag task {task_id:05d}", 1, tags)
        tagged_tasks.append(task)

    tag_start = time.perf_counter()
    for _ in range(TAG_QUERY_COUNT):
        indexed_matches = tag_manager.filter_by_tag("needle")
    indexed_tag_seconds = time.perf_counter() - tag_start

    tag_start = time.perf_counter()
    for _ in range(TAG_QUERY_COUNT):
        linear_matches = [task for task in tagged_tasks if "needle" in task.tags]
    linear_tag_seconds = time.perf_counter() - tag_start

    if len(indexed_matches) != len(linear_matches):
        raise RuntimeError("Indexed tag filtering returned an unexpected result.")
    print(
        f"50k tag queries ({TAG_QUERY_COUNT}, {len(indexed_matches)} matches each): "
        f"linear {linear_tag_seconds:.3f}s; indexed {indexed_tag_seconds:.3f}s; "
        f"speedup {linear_tag_seconds / indexed_tag_seconds:.1f}x"
    )


if __name__ == "__main__":
    main()
