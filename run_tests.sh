#!/bin/sh
set -e

mkdir -p bin
cc -Wall -Wextra -Werror -pedantic -std=c11 -O2 -Isrc/core -Isrc/host \
   src/core/grid.c src/core/minheap.c src/core/pathfind.c src/core/maze.c src/host/test_main.c \
   -o bin/test_runner

exec ./bin/test_runner "$@"
