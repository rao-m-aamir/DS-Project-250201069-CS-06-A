# MarginPulse — Retail Profit Margin & Pricing Decision Engine

**Course:** 209111 — Data Structures (Fall 2026)  
**Institution:** Institute of Space Technology (IST), Department of Computing  
**Instructor:** Hashim Ayub  
**Student:** Muhammad Aamir Saifi (`250201069`), Section `CS-06-A`

---

## Problem Statement
MarginPulse ingests 100,000 global retail sales records from a flat CSV ledger and benchmarks three from-scratch C++17 data structures under identical workloads (exact Order ID lookup, profit-range filtering, profit updates, deletions + re-insertions, and memory usage).

All three stores have the same public functions (`insert`, `findByOrderId`, `findByProfitRange`, `updateProfit`, `removeByOrderId`, `getSize`, `getMemoryBytes`) and use no STL containers at all. Records live in raw arrays and nodes managed with `new`/`delete`, and query results are copied into arrays passed in by the caller.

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
│   ├── SalesRecord.h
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
├── gui/
│   ├── Dashboard.cpp
│   ├── Widgets.h
│   └── Widgets.cpp
├── tests/
│   └── test_stores.cpp
├── data/
│   └── 100000 Sales Records.csv
├── data_scripts/
│   └── README.md
├── benchmarks/
│   └── results.csv
├── report/
│   └── MarginPulse-Report.pdf
├── Makefile
├── build.bat
├── build_gui.bat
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
build\marginpulse.exe --benchmark
```

### GUI Dashboard (raylib)
```bat
build_gui.bat
build\dashboard.exe
```
`build_gui.bat` downloads raylib 6.2 into `third_party/raylib` the first time (the download is checked against the official SHA-256) and builds `build\dashboard.exe`. It opens the full dataset from `data/` on start. To load another CSV, drag it onto the window or type its path on the Overview page.

The dashboard has four pages:
- **Overview:** dataset loading, size, memory and insert time of each structure, and a time-complexity table.
- **Search & Edit:** find, update or delete an order, run profit-range and top-K queries, and compare the time each structure takes.
- **Structures:** the top 5 levels of the AVL tree, a map of every hash table slot (empty, occupied, tombstone) and the dynamic array's capacity.
- **Benchmarks:** charts of `benchmarks/results.csv`, and a button that reruns the benchmark in the background.

`build\dashboard.exe --screenshots` saves a picture of each page to `report/screenshots/` (not tracked in git).


---

## Benchmark Summary (N = 100,000)
Workload: bulk CSV load + 4,000 exact ID lookups (2k hits, 2k misses) + 2,000 profit-range queries + 2,000 profit updates + 2,000 delete/re-insert pairs.

| Data Structure | N | Load (ms) | Lookup (ms) | Range (ms) | Update (ms) | Delete (ms) | Peak RAM (MB) |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `DynamicArray` | 100,000 | 589.88 | 2,492.59 | 2,683.31 | 622.64 | 902.16 | 18.92 |
| `AVLTree` | 100,000 | 1,014.94 | 23,645.12 | 408.15 | 7,995.53 | 5,744.26 | 17.18 |
| `HashTable` | 100,000 | 493.64 | 0.20 | 9,114.71 | 0.18 | 1.24 | 37.92 |

Full results for `N = 10k, 25k, 50k, 100k` are saved in [benchmarks/results.csv](benchmarks/results.csv), and charted on the dashboard's Benchmarks page.

---

## Key Takeaways
- **Best overall for this mixed workload:** `DynamicArray`, with the lowest total time for all 10,000 operations at every N (`6.70 s` at 100k, against `9.12 s` for `HashTable` and `37.79 s` for `AVLTree`). It never wins a single operation but is never the worst.
- **Worst overall:** `AVLTree`. It is keyed by profit, so the 8,000 operations that look up an Order ID have to search the whole tree.
- **Best for exact `orderId` lookup, update and delete:** `HashTableStore` (`0.20 ms` lookup, `0.18 ms` update, `1.24 ms` delete at 100k), at the cost of about 2x memory (`37.92 MB`) for load-factor slack.
- **Best for profit-range queries and Top-K:** `AVLTreeStore` (`408.15 ms` for 2,000 range queries at 100k, 6.6x faster than `DynamicArray` and 22x faster than `HashTable`), with the lowest memory (`17.18 MB`).
- **Why `AVLTree` ID lookup is slower than `DynamicArray` although both are O(N):** the array scans contiguous memory (cache-friendly), while the tree follows scattered heap pointers (`23,645 ms` vs `2,493 ms`).

---

## Dataset Source
- Kaggle — *100,000 Sales Records* (`okhiriadaveoseghale/100000-sales-records`). The full file is included as `data/100000 Sales Records.csv`. See `data_scripts/README.md` for the columns used.
