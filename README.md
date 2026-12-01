# TI-84 Plus CE Pathfinding Sandbox

[![CI](https://github.com/alexander-krett/ti84ce-maze-pathfinder-cs5084/actions/workflows/ci.yml/badge.svg)](https://github.com/alexander-krett/ti84ce-maze-pathfinder-cs5084/actions/workflows/ci.yml)
[![Pages](https://github.com/alexander-krett/ti84ce-maze-pathfinder-cs5084/actions/workflows/pages.yml/badge.svg)](https://alexander-krett.github.io/ti84ce-maze-pathfinder-cs5084/)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)

Maze generation and pathfinding visualization for the TI-84 Plus CE, built around a portable C11 algorithmic core, native desktop tests, a WebAssembly browser demo, a native eZ80 C edition (`PATHFIND.8xp`), and a standalone TI-BASIC edition (`PATHBAS.8xp`).

- **Live Browser Sandbox:** [alexander-krett.github.io/ti84ce-maze-pathfinder-cs5084](https://alexander-krett.github.io/ti84ce-maze-pathfinder-cs5084/) (runs `src/core/` compiled to WebAssembly)

## Features

- **Search algorithms:** A\*, Dijkstra, Greedy Best-First Search, Breadth-First Search (BFS), and Depth-First Search (DFS).
- **Integer-scaled heuristics:** Manhattan, Euclidean, Chebyshev, and Octile metrics (for A\* and Greedy Best-First).
- **Maze generators:** Prim's, Kruskal's, and Recursive Division with repeatable seeding (`10 px` cells on the 320x240 LCD).
- **Interactive sandbox & benchmarks:** Toggle walls, reposition start/goal markers, switch between animated stepping and instant solve, and inspect nodes expanded, peak open-set size, path length, and elapsed time.

## Downloads & Releases

Prebuilt packages are published on the [GitHub Releases](https://github.com/alexander-krett/ti84ce-maze-pathfinder-cs5084/releases) page:

- **`PATHFIND.8xp`** - Native eZ80 C edition (requires an OS that can launch native eZ80 programs, verified on OS 5.4.0.0034).
- **`PATHBAS.8xp`** - Standalone editable TI-BASIC edition for stock TI-84 Plus CE OS.
- **`ti84ce-pathfind-<version>-calculator.zip`** - Combined calculator transfer bundle with both `.8xp` files and documentation.

To publish a new release from `main`, open **Actions -> Release -> Run workflow** in GitHub, enter a SemVer tag (for example `v1.0.0`), and start the run. The workflow verifies native tests, TI-BASIC packaging, and the CE C Toolchain v15.0 build before assembling and publishing the release assets.

## Commands

| Command | Result |
| --- | --- |
| `make`, `make ce`, or `make install-files` | Build and package the calculator program in `dist/ti84-plus-ce/`. |
| `make build` | Build `bin/PATHFIND.8xp` without packaging it. |
| `make test` | Run the native C tests. |
| `make basic` | Package the standalone TI-BASIC program as `dist/ti-basic/PATHBAS.8xp`. |
| `make web` | Build the WebAssembly browser sandbox in `dist/web/` (requires `emcc`). |
| `make serve` | Build the WebAssembly sandbox and open it in your local browser. |
| `make clean` | Remove `bin/`, `obj/`, and `dist/`. |
| `make help` | List common commands. |

## How It Works

The project shares one portable C11 core (`src/core/`) across all targets:

- **Core engine (`src/core/`):** Implements the grid, binary min-heap, maze generators (Prim's, Kruskal's, Recursive Division), and search algorithms using integer-scaled heuristics and fixed-size static buffers suited to the 24-bit eZ80.
- **TI-84 Plus CE C edition (`src/ce/` -> `PATHFIND.8xp`):** Renders to dual 320x240 LCD VRAM buffers and scans the hardware keypad matrix.
- **TI-BASIC edition (`src/basic/` + `scripts/build_basic.py` -> `PATHBAS.8xp`):** Standalone tokenized TI-BASIC program for stock TI-84 Plus CE OS.
- **WebAssembly sandbox (`src/web/` + `web/`):** Compiles `src/core/` with Emscripten so the exact same C algorithms run interactively in the browser.
- **Native host tests (`src/host/`):** Verifies maze connectivity, min-heap invariants, and path optimality on the desktop.

## Getting Started

```sh
git clone https://github.com/alexander-krett/ti84ce-maze-pathfinder-cs5084.git
cd ti84ce-maze-pathfinder-cs5084
make test   # Build and run native C unit tests (requires make + clang/gcc)
```

- **Local web sandbox:** Install the [Emscripten SDK](https://emscripten.org/) (`emcc` on `PATH`) and run `make serve`.
- **Calculator C build (`PATHFIND.8xp`):** Install CE C Toolchain v15.0 (`cedev-config` on `PATH`), run `make`, and transfer `dist/ti84-plus-ce/PATHFIND.8xp` to calculator **RAM** with TI Connect CE. Launch via **PRGM -> PATHFIND** (press **MODE** to exit).
- **Controls:** Use the five keys under the display for **ALG**, **HEUR**, **MAZE**, **SPEED**, and **RUN** (**CANCEL** while animating, **RESET** after completion). See [TI-BASIC setup and controls](docs/ti-basic.md) for the TI-BASIC edition.

## Disclaimer

This project is strictly for educational purposes. All C11 and TI-BASIC source code in this repository is original work; no proprietary Texas Instruments calculator OS or ROM code is included in this repository or its releases. TI-84 Plus CE is a trademark of Texas Instruments, and this project is not affiliated with or endorsed by Texas Instruments.
