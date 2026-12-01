# TI-84 Plus CE Pathfinding Sandbox Wiki

Welcome to the documentation hub for the **TI-84 Plus CE Pathfinding Sandbox** (`ti84ce-maze-pathfinder-cs5084`). This project implements interactive maze generation and graph pathfinding across three targets sharing one design:

1. **`PATHFIND.8xp` (C / eZ80 Edition)** — Native TI-84 Plus CE executable built with CE C Toolchain v15.0, rendering directly to dual 320x240 VRAM buffers with hardware keypad matrix scanning.
2. **`PATHBAS.8xp` (TI-BASIC Edition)** — Standalone, editable TI-BASIC program tokenized by `scripts/build_basic.py` for stock TI-84 Plus CE OS.
3. **WebAssembly Browser Sandbox** — Portable C11 core compiled with Emscripten to run interactively in the browser at [alexander-krett.github.io/ti84ce-maze-pathfinder-cs5084](https://alexander-krett.github.io/ti84ce-maze-pathfinder-cs5084/) or locally via `make serve`.

---

## Architecture

The codebase separates portable algorithmic logic from calculator hardware and web bindings:

| Directory | Responsibility |
| --- | --- |
| `src/core/` | Portable C11 grid (`32x19`), binary min-heap (`minheap.c`), search engine (`pathfind.c`), maze generators (`maze.c`), and timing abstraction (`benchmark.h`). |
| `src/ce/` | TI-84 Plus CE backend: dual-buffered 320x240 LCD graphics (`gfx_ce.c`), bitmap font (`font_ce.h`), memory-mapped keypad scanning (`input_ce.c`), and main loop (`main.c`). |
| `src/host/` | Native desktop unit test suite (`test_main.c`). |
| `src/basic/` | Plain-text TI-BASIC source (`PATHBAS.tibasic`) compiled into an editable `.8xp`. |
| `src/web/` & `web/` | WebAssembly C bindings (`web_api.c`) and browser canvas UI (`index.html`, `style.css`, `app.js`). |
| `scripts/` | TI-BASIC tokenizer (`build_basic.py`). |
| `docs/` | Wiki pages (`Home.md` and the [TI-BASIC guide](ti-basic)). |

### Embedded & eZ80 Design Choices

- **Zero floating-point math in search loops:** Heuristics and step costs use integer arithmetic (`STEP_COST = 10` per grid move in `src/core/types.h`).
- **Static allocation:** Search state (`pathfind_context_t`) uses fixed-size arrays sized for `GRID_NUM_CELLS` (`608` cells on a `32x19` grid) and is declared `static` in `src/ce/main.c` to stay within calculator stack limits.
- **Explicit integer widths:** Core types use `<stdint.h>` (`uint8_t`, `uint16_t`, `uint24_t`, `int24_t`) suited to the 24-bit eZ80 architecture.

---

## Algorithms, Heuristics, and Mazes

### Search Algorithms (`algorithm_t`)
- **A\*** (`ALG_ASTAR`) — Optimal weighted search using `f = g + h`.
- **Dijkstra** (`ALG_DIJKSTRA`) — Uniform-cost optimal search (`h = 0`).
- **Greedy Best-First** (`ALG_GREEDY_BFS`) — Fast heuristic-driven search (`f = h`).
- **Breadth-First Search** (`ALG_BFS`) — Unweighted level-order shortest-path search.
- **Depth-First Search** (`ALG_DFS`) — LIFO branch-first traversal (fast, not guaranteed optimal).

### Heuristics (`heuristic_t`, used by A\* and Greedy Best-First)
- **Manhattan**
- **Euclidean**
- **Chebyshev**
- **Octile**

### Maze Generators (`maze_type_t`)
- **Prim's** (`MAZE_PRIMS`)
- **Kruskal's** (`MAZE_KRUSKALS`)
- **Recursive Division** (`MAZE_RECURSIVE_DIVISION`)
- **Open Grid / Clear** (`MAZE_CLEAR`)

Every search tracks **nodes expanded**, **peak open-set size**, **path length**, and **elapsed execution time**.

---

## Controls

### Calculator Editions (`PATHFIND.8xp` & `PATHBAS.8xp`)

| Key | Action |
| --- | --- |
| **Arrow keys** | Move cursor (or move Start/Goal when marker mode is active) |
| **2nd** or **Enter** | Toggle wall at cursor |
| **Alpha** | Cycle cursor mode: Wall editing -> Move Start -> Move Goal |
| **Y= (F1) / ALG** | Cycle search algorithm (A\*, Dijkstra, Greedy Best-First, BFS, DFS) |
| **Window (F2) / HEUR** | Cycle heuristic (used by A\* and Greedy Best-First) |
| **Zoom (F3) / MAZE** | Cycle and generate maze |
| **Trace (F4) / VIEW** | Toggle search animation speed / view mode |
| **Graph (F5) / RUN** | Start search, cancel while animating, or reset finished search |
| **Clear** | Clear active/finished search overlay; if idle, clear all walls |
| **Mode** | Cleanly restore hardware/display state and return to TI-OS |

---

## Building from Source

### Prerequisites
- **Native host tests:** `make`, `clang` (or `gcc`), Python 3
- **Calculator C build:** [CE C Toolchain v15.0](https://github.com/CE-Programming/toolchain/releases/tag/v15.0) (`cedev-config` on `PATH`)
- **Local browser sandbox:** [Emscripten SDK](https://emscripten.org/) (`emcc` on `PATH`)

### Common Commands

```sh
make test          # Build and run native C unit tests
make               # Build and stage dist/ti84-plus-ce/PATHFIND.8xp
make basic         # Package dist/ti-basic/PATHBAS.8xp
make web           # Compile WebAssembly sandbox into dist/web/
make serve         # Build WebAssembly sandbox and open in local browser
make clean         # Remove bin/, obj/, and dist/
```

---

## CI, Pages, Wiki, and Releases

- **Continuous Integration (`.github/workflows/ci.yml`):** Automatically runs on every push and PR to `main`, verifying host unit tests, TI-BASIC packaging (`PATHBAS.8xp`), and the CE C Toolchain v15.0 build (`PATHFIND.8xp`).
- **GitHub Pages (`.github/workflows/pages.yml`):** Compiles `src/core/` and `src/web/web_api.c` with Emscripten on pushes to `main` and deploys the WebAssembly sandbox (`dist/web/`) to GitHub Pages.
- **GitHub Wiki (`.github/workflows/wiki.yml`):** Automatically publishes `docs/*.md` to the repository Wiki on pushes to `main`.
- **Manual Releases (`.github/workflows/release.yml`):** Triggered from **Actions -> Release -> Run workflow** on `main` with a SemVer tag (for example `v1.0.0`). It runs all verification gates and publishes:
  - `PATHFIND.8xp`
  - `PATHBAS.8xp`
  - `ti84ce-pathfind-<version>-calculator.zip`
