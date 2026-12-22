# JRMS — Zero-STL C++17 Job-Resume Matching & 3-Way Sort Benchmark


<!-- gkh-badges -->
[![CI](https://github.com/Zselyka/jrms-cpp17/actions/workflows/ci.yml/badge.svg)](https://github.com/Zselyka/jrms-cpp17/actions/workflows/ci.yml) [![Release](https://img.shields.io/github/v/release/Zselyka/jrms-cpp17?style=flat-square&color=1F4E79)](https://github.com/Zselyka/jrms-cpp17/releases) [![License: MIT](https://img.shields.io/badge/License-MIT-374151.svg?style=flat-square)](./LICENSE) ![C%2B%2B17](https://img.shields.io/badge/C%2B%2B17-Zero--STL%20%7C%20Rule--of--Five-00599C?style=flat-square) [![Writeup](https://img.shields.io/badge/Case%20Study-khgan.com-1F4E79?style=flat-square)](https://khgan.com/writing/zero-stl-cpp-cache-locality-matching/)

> **Companion Technical Case Study**: [Zero-STL C++17 Cache Locality Benchmark Writeup](https://khgan.com/writing/zero-stl-cpp-cache-locality-matching/) · **Security Policy**: [`SECURITY.md`](./SECURITY.md)

A standalone, zero-STL-container C++17 data structures and matching benchmark comparing memory layouts and algorithmic scaling across three identical-dataset sort configurations plus weighted bigram/unigram resume scoring.

## 3-Way Benchmark Architecture

`jrms` clones the loaded job dataset into three independent hand-written data structures, times each sort with `std::chrono::steady_clock`, and asserts element-for-element parity across all three outputs:

1. **`LinkedList::bubbleSort()` — `O(n²)` Pointer-Chasing Baseline**: Singly linked heap nodes (`tail_` pointer for `O(1)` append) incurring pointer-chasing cache misses.
2. **`Array::bubbleSort()` — `O(n²)` Cache-Locality Baseline**: Contiguous heap-backed array measuring pure spatial cache-locality speedup under identical quadratic complexity.
3. **`Array::mergeSort()` — `O(n log n)` Algorithmic + Cache-Locality Engine**: Iterative bottom-up stable merge sort backed by a manually allocated RAII scratch buffer (zero `std::vector`, zero `std::sort`).

### Reference Baseline (10,000 Jobs × 10,000 Resumes)

| Metric | Contiguous `Array` | Pointer `LinkedList` | Difference |
| :--- | :-: | :-: | :-: |
| Bubble Sort Latency (`O(n²)`) | `739,243 μs` | `1,073,125 μs` | **~31.1% faster** (cache locality) |
| Structural Footprint (`N=10,000`) | `320,000 bytes` | `400,000 bytes` | **-20% memory** |
| `Array::mergeSort()` (`O(n log n)`) | Linearithmic scaling | — | **Orders-of-magnitude faster** at `N >= 1,000` |

## Repository Layout

```text
jrms-cpp17/
├── include/
│   ├── Array.hpp              # Rule-of-Five contiguous array (bubbleSort, mergeSort, clone, linearSearch)
│   ├── LinkedList.hpp         # Rule-of-Five singly linked list with O(1) tail_ pushBack
│   └── Matching.hpp           # Weighted bigram/unigram similarity scorer interface
├── src/
│   ├── Array.cpp              # Dynamic doubling growth + bottom-up zero-STL mergeSort()
│   ├── LinkedList.cpp         # O(1) append, linearSearch, bubbleSort, deep clone
│   ├── Matching.cpp           # Tech-token normalization (c++, c#), bigram/unigram weighting, [0, 100] clamp
│   └── main.cpp               # 3-way identical-dataset benchmark, --json-bench export, Top-N CSV matcher
├── tests/
│   └── test_jrms.cpp          # Self-contained C++17 assertion suite (growth, moves, sort parity, scoring)
├── scripts/
│   ├── generate_dataset.py    # Deterministic seeded synthetic CSV generator (--seed, --jobs, --resumes)
│   └── verify_output.py       # Structural & score-bounds CSV integrity verifier
├── data/
│   ├── sample_jobs.csv        # Sample job descriptions
│   └── sample_resumes.csv     # Sample candidate resumes
├── Dockerfile                 # Multi-stage ARM64-friendly Alpine C++17 build + test gate + minimal runtime
├── Makefile                   # make, make test, make bench, make run, make verify, make clean
└── README.md
```

## Quick Start

```bash
# 1. Build the C++17 binary (-std=c++17 -O2 -Wall -Wextra -Wpedantic)
make

# 2. Run the self-contained C++17 unit test suite
make test

# 3. Run the 3-way benchmark on 1,000 deterministic synthetic records + emit bench_results.json
make bench

# 4. Run full sample matching + verify CSV integrity
make run && make verify
```

### Generating Custom Benchmark Datasets

Generate deterministic `1,000` or `10,000` record datasets locally in under a second:

```bash
python3 scripts/generate_dataset.py --seed 42 --jobs 10000 --resumes 10000 --out-dir data/bench10k
./jrms --jobs data/bench10k/jobs.csv --resumes data/bench10k/resumes.csv --bench-only --json-bench bench_10k.json
```

### CLI Options

| Flag | Description | Default |
| :--- | :--- | :--- |
| `--jobs <path>` | Input jobs CSV file | `data/sample_jobs.csv` |
| `--resumes <path>` | Input resumes CSV file | `data/sample_resumes.csv` |
| `--out <path>` | Output Top-N rankings CSV | `top10_per_job.csv` |
| `--top <n>` | Candidates retained per job (`1..50`) | `10` |
| `--json-bench <path>` | Emit machine-readable JSON 3-way benchmark report | *(disabled)* |
| `--bench-only` | Skip `O(J × R)` matching CSV export after sort benchmark | *(off)* |

#### JSON Benchmark Schema (`--json-bench`)

```json
{
  "jobs": 1000,
  "resumes": 1000,
  "linked_list_bubble_us": 14820,
  "array_bubble_us": 9940,
  "array_merge_us": 310,
  "cache_speedup_pct": 32.93,
  "algo_speedup_x": 47.81,
  "array_bytes": 32000,
  "list_bytes": 40000
}
```

### Multi-Stage Docker Build (ARM64 & AMD64)

```bash
docker build -t jrms-cpp17:latest .
docker run --rm jrms-cpp17:latest
```
