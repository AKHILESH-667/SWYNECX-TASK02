# Task 02 – Use STL for Queues (Priority Dispatch of Shipments)

**Program:** Swynex C++ Developer Internship – Curriculum V2, Task 02
**Language / standard:** C++17 (g++ 13, also fine with clang++)
**Data:** `data/practice-data.csv` – **synthetic / fictional** practice data (24 shipments, 5 fields). No real customer data, passwords or keys are used anywhere.

## 1. What this project does
Reads shipments from a CSV file, validates each row, and puts them in **dispatch order**:
**high → medium → low priority**, and **first-come-first-served (FIFO)** among shipments with the same priority.
The sorting is done with **standard STL containers only** – no hand-written sort.

## 2. Queue implementation (the deliverable)
File: `include/shipment_queue.hpp`

| Approach | STL container | How it works | Time |
|---|---|---|---|
| A | `std::priority_queue` | Push all shipments; a custom comparator (`DispatchesAfter`) ranks by priority, then by original row number. Pop gives the best one each time. | O(n log n) |
| B | `std::queue` ×3 | One FIFO queue per priority. Empty the High queue, then Medium, then Low. | O(n) |

Both approaches run on every input and the program **cross-checks** that they return the *same order*. If they ever differ, it stops with exit code 4. This means each approach checks the other.

## 3. Original → output workflow
```
data/practice-data.csv          (original input – never modified)
        │
        ▼
 loadShipments()  ── validate every row ──►  rejected rows listed on screen (stderr) with line number + reason
        │ valid rows
        ▼
 dispatchWithPriorityQueue()   +   dispatchWithQueues()
        └────────── cross-check: same order? ──────────┘
        │
        ▼
output/sorted_shipments.csv     (working output: dispatch_position, original fields, original_row)
```
`original_row` in the output points back to the row number in the input so every change of position can be traced.

## 4. Project structure
```
swynex-task02/
├── include/
│   ├── shipment.hpp          Shipment struct + Priority enum (baseline model)
│   ├── csv_loader.hpp        CSV reading + row validation
│   └── shipment_queue.hpp    ★ Queue implementation (priority_queue + 3x queue)
├── src/main.cpp              Command-line program
├── data/                     practice-data.csv, data-dictionary.csv (original files)
├── output/sorted_shipments.csv   Output for practice-data.csv
├── tests/
│   ├── run_tests.sh          Builds, runs all test cases, writes validation-results.csv
│   ├── inputs/               Synthetic test inputs (labelled TEST-...)
│   ├── logs/                 Console log of every test run (evidence)
│   └── out/                  Output file of every test run (evidence)
├── validation-results.csv    Filled validation-template.csv (10 cases)
├── Makefile
└── README.md
```

## 5. How to reproduce (any Linux / macOS / Windows-WSL with g++)
```bash
make            # build  -> build/shipment_queue
make run        # run on data/practice-data.csv -> output/sorted_shipments.csv
make test       # run all 10 validation cases -> validation-results.csv
```
Manual run: `./build/shipment_queue <input.csv> <output.csv>`
Without make: `g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude src/main.cpp -o shipment_queue`

Exit codes: `0` ok · `1` wrong usage · `2` file missing/empty/wrong header · `3` no valid rows · `4` internal cross-check failed.

## 6. Validation summary (details in `validation-results.csv`)
| ID | Case | Result |
|---|---|---|
| T01 | **Normal** – practice-data.csv, 24 rows; compared to an *independent* `awk`+`sort` oracle | PASS |
| T02 | **Empty input** file | PASS |
| T03 | **Missing** input file | PASS |
| T04 | **Constraint violation** – bad priority, weight > capacity, negative weight, non-numeric weight | PASS |
| T05 | Ties inside same priority keep FIFO order | PASS |
| T06 | Input already in reverse order | PASS |
| T07 | Duplicate `shipment_id` | PASS |
| T08 | Header only, no rows | PASS |
| T09 | Wrong header names | PASS |
| T10 | No command-line arguments | PASS |

Each status is produced by the script from the real observed result (exit code, log text, output order) – nothing is typed in by hand. Evidence files: `tests/logs/Txx.log` and `tests/out/Txx.csv`.

Result for the practice data: 10 high-priority shipments first (SHIPMENT-0004 … 0022), then 6 medium (0008 … 0024), then 8 low (0001 … 0012).

## 7. Inputs, fields and assumptions
| Field | Meaning / rule used |
|---|---|
| `shipment_id` | Text, must be non-empty and unique (kept as text, as the data dictionary says) |
| `zone` | Text, non-empty (practice data uses A, B, C) |
| `weight` | Whole number > 0. The dictionary gives **no unit**, so none is assumed |
| `priority` | `low`, `medium` or `high` (not case-sensitive) |
| `vehicle_capacity` | Whole number > 0, same unit as weight |

Assumptions (documented constraints):
1. A shipment with `weight > vehicle_capacity` cannot be carried, so the row is **rejected**.
2. Invalid rows are **never silently replaced or guessed** – they are rejected and reported with line number and reason.
3. Task 01's output was not supplied, so a small baseline `Shipment` model was rebuilt from the practice data (as the Learning Guide allows).
4. `zone` and `vehicle_capacity` are loaded and validated but do not affect ordering in this task; only `priority` (then input order) does.

## 8. Limitations
- The CSV reader splits on commas only – quoted fields containing commas are not supported (not needed for this data).
- Only whole-number weights/capacities are accepted.
- The sort is done fully in memory; fine for thousands of rows, not designed for huge files.
- Test inputs are tiny synthetic files, not performance tests.

## 9. Tools
C++17, STL (`std::priority_queue`, `std::queue`, `std::array`, `std::vector`, `std::set`), GNU Make, Bash, awk/sort (only for the independent test oracle).
