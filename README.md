# Financial Data Pipeline (C++20)

A **production‑style demo** that simulates a financial data processing pipeline with two modes:

1. **Baseline:** single‑threaded, frequent allocations (per‑chunk), no pooling.
2. **Optimized:** multi‑threaded workers, batched processing, and a reusable **buffer pool** to reduce allocations.

It prints throughput and runtime for both modes so you can compare.

> This is a synthetic workload designed to be easily portable and benchmarkable. Numbers will differ by machine,
> dataset size, and compiler flags. On a modern 8+ core CPU, the **optimized** mode should be notably faster and
> allocate far fewer buffers than baseline.

---

## Build

### With CMake (Recommended)

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

The binary will be at `build/financial_pipeline` (Linux/macOS) or `build/Release/financial_pipeline.exe` (Windows).

### Quick Compile (no CMake)

```bash
# GCC / Clang
g++ -std=c++20 -O3 -march=native -pthread -o financial_pipeline src/main.cpp

# MSVC (Developer Prompt)
cl /std:c++20 /O2 /EHsc src\main.cpp
```

---

## Run

```bash
# Run both baseline and optimized with defaults
./build/financial_pipeline

# Control the workload
./build/financial_pipeline --records 2000000 --chunk 16384 --threads 8 --symbols 200

# Only baseline or optimized
./build/financial_pipeline --baseline
./build/financial_pipeline --optimized
```

### Arguments

- `--records <N>`: total synthetic records to generate (default: 1,000,000)
- `--chunk <N>`: records per chunk/batch (default: 8192)
- `--threads <N>`: worker threads for optimized mode (default: hardware concurrency)
- `--symbols <K>`: unique symbols in synthetic universe (default: 128)
- `--baseline` / `--optimized`: run only one mode

---

## What it does

- **Generates synthetic trade records** (timestamp, symbol, price, qty, side) without per‑record dynamic strings.
- **Baseline**: processes sequentially, creating a new chunk vector each time (more allocations).
- **Optimized**: uses a **BlockingQueue** to feed **N worker threads**. Each worker reuses chunk buffers from a
  **BufferPool** (memory pooling). It performs per‑record computation (e.g., notional) and aggregates per‑symbol totals.
- At the end, it prints timing, estimated allocations avoided, and throughput (records/sec).

---

## Extending to “real life”

- Replace the synthetic generator with a CSV/file reader that fills a chunk from an input source.
- Add enrichment steps (FX conversion, reference data lookups), validations, filtering, and write to downstream sinks.
- Swap `std::unordered_map` with something like robin‑hood hashing for better cache behavior.
- Pin workers to NUMA nodes or use `std::pmr` for advanced allocator strategies.

---

## License

MIT


---

## Use with CSV input

Provide a CSV with columns `ts,symbol,price,qty,side` (header names flexible; aliases accepted). Example:

```csv
ts,symbol,price,qty,side
1710000000000,S0001,101.25,200,B
1710000000100,S0002,98.70,150,S
```

Run with input:
```bash
./build/financial_pipeline --input sample_data/trades_small.csv
# Combine with other options
./build/financial_pipeline --input path/to/your.csv --chunk 16384 --threads 8
```

When `--input` is supplied, the producer reads the CSV in batches into reusable buffers.
