# MarginPulse — Retail Profit Margin & Pricing Decision Engine

**Course:** 209111 — Data Structures (Fall 2026)  
**Institution:** Institute of Space Technology (IST), Department of Computing  
**Instructor:** Hashim Ayub  
**Student:** Muhammad Aamir Saifi (`250201069`), Section `CS-06-A`

---

## Problem Statement
MarginPulse ingests 100,000 global retail sales records from a flat CSV ledger and benchmarks three from-scratch C++17 data structures under identical workloads (exact Order ID lookup, profit-range filtering, profit updates, deletions + re-insertions, and memory usage).

All three stores implement a single abstract interface (`IDataStore`) without using STL associative or linked containers (`std::map`, `std::unordered_map`, `std::list`). `std::vector` is used only for CSV parsing buffers and returning query result lists.

---

## Data Structures Implemented
| Structure | File | Key / Mechanics |
| :--- | :--- | :--- |
| `DynamicArrayStore` | `src/DynamicArrayStore.cpp` | Raw heap-allocated `SalesRecord*` buffer, doubles capacity on overflow, swap-with-last deletion |
| `AVLTreeStore` | `src/AVLTreeStore.cpp` | Self-balancing binary tree keyed by `(totalProfit, orderId)` composite key, LL/LR/RR/RL rotations, delete+re-insert on profit updates, pruned range traversal, `getTopK` |
| `HashTableStore` | `src/HashTableStore.cpp` | Open-addressed slot array keyed by `orderId`, linear probing, `EMPTY`/`OCCUPIED`/`DELETED` tombstones, rehashing at load > `0.70` (doubles if occupied > `0.55`, otherwise purges tombstones in place) |

---

## Project Structure
```text
DS-Project-250201069-CS-06-A/
├── include/
│   ├── IDataStore.h
│   ├── CSVLoader.h
│   ├── DynamicArrayStore.h
│   ├── AVLTreeStore.h
│   ├── HashTableStore.h
│   └── Benchmark.h
├── src/
│   ├── main.cpp
│   ├── CSVLoader.cpp
│   ├── DynamicArrayStore.cpp
│   ├── AVLTreeStore.cpp
│   ├── HashTableStore.cpp
│   └── Benchmark.cpp
├── tests/
│   └── test_stores.cpp
├── data_scripts/
│   ├── README.md
│   └── sample_100_rows.csv
├── benchmarks/
│   ├── results.csv
│   └── plot_results.py
├── report/
│   ├── plots/
│   ├── build_report.py
│   └── MarginPulse_Report.pdf
├── Makefile
├── build.bat
└── README.md
```

---

## Build & Run

### Option 1: Windows (MSVC Build Tools)
```bat
build.bat
build\marginpulse.exe
```

### Option 2: GCC / MinGW / Linux
```bash
make
./build/marginpulse
```

### Run Unit Tests
```bash
make test
```

### Run Automated 10k–100k Benchmark Suite
```powershell
build\marginpulse.exe --benchmark "C:\path\to\100000 Sales Records.csv" benchmarks\results.csv
python benchmarks\plot_results.py
```

---

## Benchmark Summary (N = 100,000)
Workload: bulk CSV load + 4,000 exact ID lookups (2k hits, 2k misses) + 2,000 profit-range queries + 2,000 profit updates + 2,000 delete/re-insert pairs.

| Data Structure | N | Load (ms) | Lookup (ms) | Range (ms) | Update (ms) | Delete (ms) | Peak RAM (MB) |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `DynamicArray` | 100,000 | 377.10 | 1,113.16 | 1,745.86 | 405.15 | 584.65 | 18.92 |
| `AVLTree` | 100,000 | 543.82 | 14,403.69 | 252.30 | 2,077.72 | 2,107.55 | 17.18 |
| `HashTable` | 100,000 | 229.10 | 0.15 | 4,608.80 | 0.06 | 0.24 | 37.92 |

Full results for `N = 10k, 25k, 50k, 100k` are saved in [benchmarks/results.csv](benchmarks/results.csv), with charts in `report/plots/` and analysis in `report/MarginPulse_Report.pdf`.

---

## Key Takeaways
- **Best for exact `orderId` lookup, update, and delete:** `HashTableStore` (`0.15 ms` lookup, `0.06 ms` update, `0.24 ms` delete at 100k records), at the cost of `~2x` memory (`37.92 MB`) for load-factor slack.
- **Best for profit-range queries and Top-K rankings:** `AVLTreeStore` (`252.30 ms` for 2,000 range queries at 100k — `6.9x` faster than `DynamicArray` and `18.3x` faster than `HashTable`), with lowest tracked RAM at 100k (`17.18 MB`, exact allocation with no power-of-2 slack).
- **Why `AVLTree` exact ID lookup is slower than `DynamicArray` even though both are O(N):** `DynamicArray` scans contiguous memory (cache-friendly), while `AVLTree` chases scattered heap pointers (`14,403.69 ms` vs `1,113.16 ms`).

---

## Dataset Source
- Kaggle — *100,000 Sales Records* (`okhiriadaveoseghale/100000-sales-records`). See `data_scripts/README.md` for download instructions and `data_scripts/sample_100_rows.csv` for quick testing.
