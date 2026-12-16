# Performance report — practice day 8

## Workload

- 20,000 tasks.
- 10,000 lookups and 10,000 completion updates.
- Baseline: linear scan through a list/vector by ID.
- Optimized: dictionary/hash-map by ID; tag lookup uses a reverse index.
- Batch mode disables per-operation disk saves; call `flush()` once after a batch.

## Measurements

Recorded locally after running `python_app/benchmark.py` and
`cpp_app/benchmark.cpp` with optimized in-memory operations. Times are
machine-dependent; both runs used 20,000 tasks and 10,000 lookups plus 10,000
completion updates.

| Runtime | Baseline lookup | Baseline update | Indexed lookup | Indexed update | Total speedup |
| --- | ---: | ---: | ---: | ---: | ---: |
| Python | 6.010 s | 5.989 s | 0.118 s | 0.295 s | 29.1x |
| C++17 | 165.105 ms | 149.734 ms | 0.633 ms | 2.043 ms | 117.7x |

Python build time was 1.192 s with peak traced memory of 5,963.4 KiB.

The tag-index follow-up uses 50,000 tasks and 1,000 lookups for a tag occurring
in 50 tasks. Linear scan took 3.426 s in Python and 604.554 ms in C++17;
the reverse index took 0.579 s and 5.632 ms, respectively (5.9x and 107.3x).
Benchmarks are comparative diagnostics, not absolute latency guarantees.
