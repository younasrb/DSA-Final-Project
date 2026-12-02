# Hajj Crowd Management & Safety System (C++ DSA Project)

An individual Data Structures & Algorithms project in C++17. It loads **950 records** from 5 relational CSV files (800 pilgrims, 30 locations, 55 paths, 5 hospitals, 60 incidents) and offers two interfaces on the same engine:

- an interactive, colour-coded **console Operations Control Center**, and
- a **web Control Center** (map, dashboards, charts) served by a small built-in HTTP server — no extra software needed.

Features: congestion-aware evacuation routing, crowd-surge rerouting, medical triage + ambulance dispatch, operator Undo, audit logging and exportable TXT/CSV reports.

## Project Structure

- `data/` — CSV datasets
- `scripts/generate_data.py` — reproducible dataset generator
- `include/`, `src/` — all C++ code (every core data structure is hand-written, no `std::priority_queue` / `std::sort` in the algorithms)
- `web/index.html` — web Control Center (talks to the built-in server through `/api/*`)
- `reports/` — auto-generated reports (`safety_report.txt`, `high_risk_pilgrims.csv`, `operations_audit.log`)
- `build.bat` (Windows) and `Makefile` (Linux/macOS) — build scripts

## Data Structures & Where They Are Used

| Data Structure | Files | Real Feature |
| :--- | :--- | :--- |
| Dynamic array (`std::vector`) | `CSVLoader.cpp` | Master pilgrim storage, sorting-benchmark copies |
| Doubly linked list | `ZoneLinkedList.cpp` | Active pilgrim roster per zone (O(1) tail insert, pointer unlink) |
| Stack (linked list) | `CustomStack.h` | Operator **Undo** (block, congestion, surge) and Dijkstra path reversal |
| Circular queue | `GateQueue.cpp` | Strict FIFO gate admission with capacity + duplicate checks |
| Binary min-heap | `MedicalTriageHeap.cpp`, `HajjGraph.cpp` | Medical triage (severity, then age) and Dijkstra priority queue |
| Hash table (chaining) | `PilgrimHashTable.cpp` | O(1) average lookup by pilgrim ID and passport number |
| AVL tree | `PilgrimAVLTree.cpp` | Balanced age index, O(log n + k) range queries |
| Weighted graph (adjacency list) | `HajjGraph.cpp` | Dijkstra evacuation / ambulance routing, BFS reachability, surge rerouting |
| Sorting & searching | `Algorithms.cpp` | Insertion, Merge, Quick, Heap sort (chrono benchmark), binary + linear search |

## Build & Run

**Windows (MinGW g++):**
```powershell
.\build.bat
.\hajj_system.exe              # console menu
.\hajj_system.exe --web        # web Control Center -> open http://localhost:8080
.\hajj_system.exe --web 9000   # use another port
.\hajj_system.exe --verify     # automated self-test
```

**Linux / macOS:**
```bash
make            # build
make run        # console menu
make web        # web Control Center -> open http://localhost:8080
make verify     # automated self-test
```

Always run from the project root folder (the program reads `data/`, `web/` and writes `reports/` relative to it).
The web server listens on `127.0.0.1` only (localhost), because the API has no login.

## What was fixed / improved in this version

**Broken or missing**
- The web Control Center had a full UI and JSON API code but **no HTTP server and was not part of the build**, so it could never run. Added `WebServer.cpp` (`--web` mode) and added the API file to `build.bat`.
- `README` described a program that did not match the code; rewritten.

**Bugs**
- **Quick Sort** used the last element as pivot, which made it ~30x slower on already-sorted data (19 ms vs 0.5 ms for n = 800) and risked stack overflow on big inputs. Now median-of-three pivot with recursion on the smaller half.
- **CSV loader** crashed with an uncaught `std::stoi` exception on any bad number and broke on names containing commas. Now supports quoted fields, validates rows (ranges, negative weights, ID limits) and skips bad rows with a warning.
- A **failed dispatch silently lost the patient** (incident was removed from the heap even when no hospital was reachable). The incident now stays `PENDING`.
- Dispatched incidents are now marked `DISPATCHED`; **heatstroke cases are routed to hospitals that have a heatstroke unit**.
- The same pilgrim could be put in the gate queue twice, or queued for the zone they are already in; both are rejected now. Gate admission only counts real transfers.
- Gate enqueue / admit in the web API always answered "ok"; they now report real errors and capacity holds.
- Crowd-surge demo used hard-coded zone IDs; it now finds a real route that passes through the surged zone, for any zone.
- JSON output did not escape control characters; web UI inserted names / free text with `innerHTML` (XSS) — everything is HTML-escaped now.
- Corridor viewer header said `Base(m)` for a value in minutes; effective-cost column formatting fixed.
- `initialize()` now resets all state (heap, queue, undo stack, log).

**Quality**
- Console menu and web API share one implementation of dispatch and surge (no duplicated logic).
- `--help`, unknown-option handling, port validation.
- `--verify` now also checks all four sorting algorithms on edge cases (empty, 1, 2, random, sorted, reverse, 3 sort keys), duplicate-queue guard, heatstroke routing, failed-dispatch safety and JSON escaping (12 checks total).
- Tested with AddressSanitizer/UBSan (no errors) and every web endpoint, including malformed/oversized requests.
