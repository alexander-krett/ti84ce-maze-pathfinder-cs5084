# Justfile for pathfinding project
set shell := ["/bin/sh", "-c"]

default: test

# Run automated tests natively on macOS
test:
    mkdir -p bin
    cc -Wall -Wextra -Werror -pedantic -std=c11 -O2 -Isrc/core -Isrc/host src/core/grid.c src/core/minheap.c src/core/pathfind.c src/core/maze.c src/host/test_main.c -o bin/test_runner
    ./bin/test_runner

# Build and launch the interactive desktop terminal simulator
sim:
    mkdir -p bin
    cc -Wall -Wextra -Werror -pedantic -std=c11 -O2 -Isrc/core -Isrc/host src/core/grid.c src/core/minheap.c src/core/pathfind.c src/core/maze.c src/host/sim_main.c -o bin/pathfind_sim
    ./bin/pathfind_sim

# Alias for sim
run: sim

# Clean build artifacts
clean:
    rm -rf bin
