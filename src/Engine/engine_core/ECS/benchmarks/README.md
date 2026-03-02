# ECS Benchmark Suite

## Requirements

- g++ (GCC) supporting C++17
- Python 3 with `pandas` and `openpyxl` installed

## Build & Run

From the folder containing your ECS headers and the bench files:

1. Build & run all benches automatically:

```bash
python3 run_benchmarks.py
```

This will build each bench, run them for 100k and 1M entities (50 ticks), and write `ecs_bench_results.xlsx`.

2. Or compile a single bench manually:

```bash
g++ -O2 -std=c++17 -march=native -pipe -I. -o bench_sparse bench_sparse.cpp
./bench_sparse 1000000 50
```

## Notes

- The `bench_archetype.cpp` file is a placeholder: your ECS doesn't implement archetype storage yet.
- The benches intentionally create a 50% hole pattern (delete every other entity) to simulate fragmentation.
- Each bench prints a single CSV line with: `bench,entities,components,systems,ticks,total_seconds,time_per_tick`.
