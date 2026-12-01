# TI-84 Plus CE Pathfinding Sandbox

[![CI](https://github.com/alexander-krett/ti84ce-maze-pathfinder-cs5084/actions/workflows/ci.yml/badge.svg)](https://github.com/alexander-krett/ti84ce-maze-pathfinder-cs5084/actions/workflows/ci.yml)
[![Pages](https://github.com/alexander-krett/ti84ce-maze-pathfinder-cs5084/actions/workflows/pages.yml/badge.svg)](https://alexander-krett.github.io/ti84ce-maze-pathfinder-cs5084/)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)

Maze generation and pathfinding visualization for the TI-84 Plus CE, built around a portable C11 algorithmic core, native desktop tests, an interactive terminal simulator, a WebAssembly browser demo, a native eZ80 C edition (`PATHFIND.8xp`), and a standalone TI-BASIC edition (`PATHBAS.8xp`).

- **Live Browser Sandbox:** [alexander-krett.github.io/ti84ce-maze-pathfinder-cs5084](https://alexander-krett.github.io/ti84ce-maze-pathfinder-cs5084/) (runs `src/core/` compiled to WebAssembly)

## Features

- **Search algorithms:** A\*, Dijkstra, Greedy Best-First Search, and Breadth-First Search (BFS).
- **Integer-scaled heuristics:** Manhattan, Euclidean, Chebyshev, and Octile metrics (for A\* and Greedy Best-First).
- **Maze generators:** Prim's, Kruskal's, and Recursive Division with repeatable seeding on a 32x20 grid (`10 px` cells on the 320x240 LCD).
- **Interactive sandbox & benchmarks:** Toggle walls, reposition start/goal markers, switch between animated stepping and instant solve, and inspect nodes expanded, peak open-set size, path length, and elapsed time.

## Downloads & Releases

Prebuilt packages are published on the [GitHub Releases](https://github.com/alexander-krett/ti84ce-maze-pathfinder-cs5084/releases) page:

- **`PATHFIND.8xp`** - Native eZ80 C edition (requires an OS that can launch native eZ80 programs, verified on OS 5.4.0.0034).
- **`PATHBAS.8xp`** - Standalone editable TI-BASIC edition for stock TI-84 Plus CE OS.
- **`ti84ce-pathfind-<version>-calculator.zip`** - Combined calculator transfer bundle with both `.8xp` files and documentation.
- **`ti84ce-pathfind-<version>-sim-linux-x86_64.tar.gz`** / **`ti84ce-pathfind-<version>-sim-macos-universal.tar.gz`** - Prebuilt desktop terminal simulator binaries (`./pathfind_sim`). On macOS browser downloads, clear Gatekeeper quarantine once before running: `xattr -d com.apple.quarantine pathfind_sim && ./pathfind_sim`.

To publish a new release from `main`, open **Actions -> Release -> Run workflow** in GitHub, enter a SemVer tag (for example `v1.0.0`), and start the run. The workflow verifies native tests, TI-BASIC packaging, and the CE C Toolchain v15.0 build before assembling and publishing the release assets.

## Commands

| Command | Result |
| --- | --- |
| `make`, `make ce`, or `make install-files` | Build and package the calculator program in `dist/ti84-plus-ce/`. |
| `make build` | Build `bin/PATHFIND.8xp` without packaging it. |
| `make test` | Run the native C tests. |
| `make test-ce` | Run the standalone C program in CEmu on OS 5.4.0.0034. |
| `make sim` | Launch the terminal simulator. Press `Q` to quit. |
| `make basic` | Package the standalone TI-BASIC program as `dist/ti-basic/PATHBAS.8xp`. |
| `make test-basic` | Run the TI-BASIC search and maze fixtures in CEmu. |
| `make clean` | Remove `bin/`, `obj/`, and `dist/`. |
| `make help` | List common commands. |

## Calculator build and installation

Install CE C Toolchain v15.0, make `cedev-config` available on `PATH`, and run `make`. Use TI Connect CE to transfer only `dist/ti84-plus-ce/PATHFIND.8xp` to calculator **RAM**. On OS 5.4.0.0034, press **PRGM**, select **PATHFIND**, and press **ENTER** twice. Press **MODE** in the program to return to TI-OS. The C edition requires an OS that can launch native eZ80 programs.

Both calculator editions use the five keys under the display for **ALG**, **HEUR**, **MAZE**, **SPEED**, and **RUN**. The last tab changes to **CANCEL** during an animated search and **RESET** after it finishes. See [TI-BASIC setup and controls](docs/ti-basic.md) for the TI-BASIC edition.

## Desktop verification

`make test` and `make sim` require Make and a native C compiler (`clang` or `gcc`). The tests check the portable maze, min-heap, and search algorithms. To run the calculator executable on the desktop, see how to [dump your own calculator ROM and run CEmu](docs/cemu.md#dump-your-calculator-rom).

## Files and generated output

- `src/core/` holds the portable maze, search, grid, and heap code.
- `src/ce/` holds the calculator display, input, and main loop.
- `src/host/` holds the native tests and terminal simulator.
- `src/basic/` holds the TI-BASIC source (`PATHBAS.tibasic`).
- `scripts/` holds CEmu setup, ROM assembly, TI-BASIC packaging, and test tools.
- `bin/` holds the calculator and native binaries. `obj/` holds calculator build intermediates. `dist/` holds the calculator transfer files.
- `cemu/` holds the local emulator, assembled ROM, and test results. Calculator exports go in `cemu/rom/`. Git ignores the local files, and `make clean` preserves them.

## Disclaimer

This project is strictly for educational purposes. All C11 and TI-BASIC source code in this repository is original work; no proprietary Texas Instruments calculator OS or ROM code is included in this repository or its releases. TI-84 Plus CE is a trademark of Texas Instruments, and this project is not affiliated with or endorsed by Texas Instruments.
