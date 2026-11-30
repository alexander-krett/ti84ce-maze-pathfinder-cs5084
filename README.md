# TI-84 Plus CE Pathfinding Sandbox

Maze generation and pathfinding visualization for the TI-84 Plus CE, with a
portable C core, native tests, and a desktop terminal simulator.

## Commands

| Command | Result |
| --- | --- |
| `make`, `make ce`, or `make install-files` | Build and package the calculator program in `dist/ti84-plus-ce/`. |
| `make build` | Build `bin/PATHFIND.8xp` without packaging it. |
| `make test` | Run the native C tests. |
| `make test-ce` | Run the standalone C program in CEmu on OS 5.4.0.0034. |
| `make sim` | Launch the terminal simulator. Press `Q` to quit. |
| `make basic` | Package the standalone TI-BASIC edition as `dist/ti-basic/PATHBAS.8xp`. |
| `make test-basic` | Run the TI-BASIC search and maze fixtures in CEmu. |
| `make clean` | Remove `bin/`, `obj/`, and `dist/`. |
| `make help` | List common commands. |

## Calculator build and installation

Install CE C Toolchain v15.0, make `cedev-config` available on PATH, and run
`make`. Use TI Connect CE to transfer only `dist/ti84-plus-ce/PATHFIND.8xp`
to calculator RAM. On OS 5.4.0.0034, press **PRGM**, select **PATHFIND**, and
press **ENTER** twice. Press **MODE** in the program to return to TI-OS.
The C edition requires an OS that can launch native eZ80 programs.

Both calculator editions use the five keys under the display for **ALG**,
**HEUR**, **MAZE**, **VIEW**, and **RUN**. The last tab changes to **CANCEL**
during an animated search and **RESET** after it finishes. See the
[TI-BASIC setup and controls](docs/ti-basic.md) for the TI-BASIC edition.

## Desktop verification

`make test` and `make sim` require Make and a native C compiler. The tests
check the portable maze and search algorithms. To run the calculator executable
on the desktop, see how to [dump your own calculator ROM and run CEmu](docs/cemu.md#dump-your-calculator-rom).

## Files and generated output

- `src/core/` holds the portable maze, search, grid, and heap code.
- `src/ce/` holds the calculator display, input, and main loop.
- `src/host/` holds the native tests and terminal simulator.
- `scripts/` holds CEmu setup, ROM assembly, and test tools.
- `bin/` holds the calculator and native binaries. `obj/` holds calculator
  build intermediates. `dist/` holds the calculator transfer files.
- `cemu/` holds the local emulator, assembled ROM, and test results. Calculator
  exports go in `cemu/rom/`. Git ignores the local files, and `make clean`
  preserves them.
