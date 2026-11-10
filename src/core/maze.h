#ifndef PATHFIND_MAZE_H
#define PATHFIND_MAZE_H

#include "types.h"
#include "grid.h"

void maze_set_seed(uint32_t seed);
uint32_t maze_rand(void);

void maze_generate(grid_t *grid, maze_type_t type);
void maze_generate_prims(grid_t *grid);
void maze_generate_kruskals(grid_t *grid);
void maze_generate_recursive_division(grid_t *grid);
void maze_generate_clear(grid_t *grid);

const char *maze_type_name(maze_type_t type);

#endif /* PATHFIND_MAZE_H */
