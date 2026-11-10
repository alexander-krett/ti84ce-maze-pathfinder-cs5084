#ifndef PATHFIND_PATHFIND_H
#define PATHFIND_PATHFIND_H

#include "types.h"
#include "grid.h"
#include "minheap.h"

typedef struct {
    uint32_t g_score[GRID_NUM_CELLS];
    uint32_t f_score[GRID_NUM_CELLS];
    int16_t parent[GRID_NUM_CELLS];
    bool in_closed[GRID_NUM_CELLS];
    min_heap_t open_set;
    algorithm_t algorithm;
    heuristic_t heuristic;
    search_stats_t stats;
    search_status_t status;
    uint32_t bfs_seq;
    uint16_t start_idx;
    uint16_t goal_idx;
} pathfind_context_t;

void pathfind_init(pathfind_context_t *ctx, grid_t *grid, algorithm_t alg, heuristic_t heur);
search_status_t pathfind_step(pathfind_context_t *ctx, grid_t *grid);
search_status_t pathfind_solve(pathfind_context_t *ctx, grid_t *grid);

uint32_t pathfind_compute_heuristic(heuristic_t heur, point_t a, point_t b);
const char *pathfind_algorithm_name(algorithm_t alg);
const char *pathfind_heuristic_name(heuristic_t heur);

#endif /* PATHFIND_PATHFIND_H */
