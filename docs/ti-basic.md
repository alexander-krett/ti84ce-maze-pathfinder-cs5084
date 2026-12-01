# PATHBAS on stock TI-84 Plus CE OS 5.4

Run `make basic` to package the editable program
`dist/ti-basic/PATHBAS.8xp`. The build needs Python 3. Open the file in
TI Connect CE's Program Editor to inspect or edit it, or use Calculator Explorer
to transfer it to RAM. On the calculator, press **PRGM**, select **PATHBAS**,
and press **ENTER** twice. The single file contains the entire program.

Edit `src/basic/PATHBAS.tibasic` to change the repo version. In this plain-text
source, `@` marks the calculator's custom-list prefix, `->` is the store
arrow, and lines starting with `#` are source comments. The build translates
these to calculator tokens and omits the comments.

## Controls

| Key | Action |
| --- | --- |
| Arrow keys | Move the magenta cursor. |
| 2nd or Enter | Toggle the current wall in edit mode. |
| Alpha | Cycle through wall editing, moving the green start, and moving the red goal. |
| Y= (F1), ALG | Cycle through A*, Dijkstra, Greedy Best-First, and BFS. |
| Window (F2), HEUR | Cycle through Manhattan, Euclidean, Chebyshev, and Octile. A* and Greedy use the selection. |
| Zoom (F3), MAZE | Generate the maze named on the screen and advance to the next generator. |
| Trace (F4), SPEED | Cycle through instant (`INST`), animated (`ANIM`, 8 steps per draw), and slow (`SLOW`, 1 step per draw) searches. |
| Graph (F5), RUN | Start search, cancel in progress, or clear the finished result. |
| Clear | Clear the search. With no search showing, clear all walls. |
| Mode | Exit to the home screen. |

Walls are black and corridors are white. Cyan marks the frontier, orange
marks expanded cells, and yellow marks the path. The result gives nodes
expanded, peak frontier size, moves, and elapsed whole seconds. Animated
timing includes the updates drawn during the search. Result-only timing ends
before painting the result. Prim's, Kruskal's, and Recursive Division use a repeatable seed on launch, and PATHBAS boots with Kruskal's maze loaded.

PATHBAS uses the calculator's letter variables and custom lists `PBG`,
`PBC`, `PBP`, `PBH`, `PBV`, `PBJ`, `PBD`, `PBT`, and `PBL` for scratch
data. It changes the graph window and display settings and turns off
functions and stat plots. Mode removes the scratch lists on normal exit.

## Verification

Run `make test` for the C reference. With the
[stock 5.4.0.0034 CEmu environment](cemu.md) set up, run `make test-basic`.
It runs each search and heuristic on the same detour, checks blocked and
coincident endpoints, and checks generated maze boundaries and connectivity.

For the hardware check, transfer only PATHBAS, launch it from PRGM, and use
F3 to cycle through all four maze choices. Try moving both markers, toggling
a wall, and running searches in both views. Record generation and search
times on the 32x20 grid, and check that CANCEL responds during animation.
