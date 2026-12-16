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
| Python | 6.093 s | 5.974 s | 0.122 s | 0.238 s | 33.5x |
| C++17 | 325.059 ms | 404.722 ms | 2.739 ms | 4.186 ms | 105.4x |

Python build time was 1.163 s with peak traced memory of 4,036.4 KiB.

The tag-index follow-up uses 50,000 tasks and 1,000 lookups for a tag occurring
in 50 tasks. Linear scan took 2.933 s in Python and 3,594.97 ms in C++17;
the reverse index took 0.586 s and 34.923 ms, respectively (5.0x and 102.9x).
Benchmarks are comparative diagnostics, not absolute latency guarantees.
