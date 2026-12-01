#include "pathfind.h"
#include "benchmark.h"
#include <stdlib.h>

static uint32_t isqrt(uint32_t n)
{
    uint32_t root = 0;
    uint32_t bit = 1UL << 30;

    while (bit > n) {
        bit >>= 2;
    }
    while (bit != 0) {
        if (n >= root + bit) {
            n -= root + bit;
            root = (root >> 1) + bit;
        } else {
            root >>= 1;
        }
        bit >>= 2;
    }
    return root;
}

uint32_t pathfind_compute_heuristic(heuristic_t heur, point_t a, point_t b)
{
    int32_t dx = (int32_t)abs(a.x - b.x);
    int32_t dy = (int32_t)abs(a.y - b.y);

    switch (heur) {
    case HEURISTIC_MANHATTAN:
        return (uint32_t)(dx + dy) * STEP_COST;

    case HEURISTIC_EUCLIDEAN: {
        uint32_t dist_sq = (uint32_t)(dx * dx + dy * dy);
        /* Scale by 100 before root to yield 10 * sqrt(dist_sq) */
        return isqrt(dist_sq * 100UL);
    }

    case HEURISTIC_CHEBYSHEV: {
        uint32_t max_d = (dx > dy) ? (uint32_t)dx : (uint32_t)dy;
        return max_d * STEP_COST;
    }

    case HEURISTIC_OCTILE: {
        uint32_t max_d = (dx > dy) ? (uint32_t)dx : (uint32_t)dy;
        uint32_t min_d = (dx > dy) ? (uint32_t)dy : (uint32_t)dx;
        return max_d * STEP_COST + min_d * 4UL;
    }

    default:
        return 0;
    }
}

const char *pathfind_algorithm_name(algorithm_t alg)
{
    switch (alg) {
    case ALG_ASTAR:
        return "A*";
    case ALG_DIJKSTRA:
        return "Dijkstra";
    case ALG_GREEDY_BFS:
        return "Greedy BFS";
    case ALG_BFS:
        return "BFS";
    case ALG_DFS:
        return "DFS";
    default:
        return "Unknown";
    }
}

const char *pathfind_heuristic_name(heuristic_t heur)
{
    switch (heur) {
    case HEURISTIC_MANHATTAN:
        return "Manhattan";
    case HEURISTIC_EUCLIDEAN:
        return "Euclidean";
    case HEURISTIC_CHEBYSHEV:
        return "Chebyshev";
    case HEURISTIC_OCTILE:
        return "Octile";
    default:
        return "None";
    }
}

void pathfind_init(pathfind_context_t *ctx, grid_t *grid, algorithm_t alg, heuristic_t heur)
{
    if (ctx == NULL || grid == NULL) {
        return;
    }
    ctx->algorithm = alg;
    ctx->heuristic = heur;
    ctx->start_idx = grid_point_to_index(grid->start.x, grid->start.y);
    ctx->goal_idx = grid_point_to_index(grid->goal.x, grid->goal.y);

    ctx->stats.nodes_expanded = 0;
    ctx->stats.peak_open_set = 0;
    ctx->stats.path_length = 0;
    ctx->stats.execution_time_us = 0;
    ctx->stats.path_found = false;
    ctx->status = SEARCH_IN_PROGRESS;
    ctx->bfs_seq = 0;

    grid_clear_search(grid);

    for (uint16_t i = 0; i < GRID_NUM_CELLS; i++) {
        ctx->g_score[i] = COST_INFINITY;
        ctx->f_score[i] = COST_INFINITY;
        ctx->parent[i] = -1;
        ctx->in_closed[i] = false;
    }

    heap_init(&ctx->open_set);

    ctx->g_score[ctx->start_idx] = 0;

    uint32_t initial_h = pathfind_compute_heuristic(heur, grid->start, grid->goal);
    uint32_t initial_f = 0;

    if (alg == ALG_ASTAR || alg == ALG_GREEDY_BFS) {
        initial_f = initial_h;
    }

    ctx->f_score[ctx->start_idx] = initial_f;
    heap_push(&ctx->open_set, ctx->start_idx, initial_f);
    ctx->stats.peak_open_set = 1;
}

search_status_t pathfind_step(pathfind_context_t *ctx, grid_t *grid)
{
    if (ctx == NULL || grid == NULL) {
        return SEARCH_EXHAUSTED;
    }

    if (ctx->status != SEARCH_IN_PROGRESS) {
        return ctx->status;
    }

    if (heap_is_empty(&ctx->open_set)) {
        ctx->status = SEARCH_EXHAUSTED;
        ctx->stats.path_found = false;
        return SEARCH_EXHAUSTED;
    }

    uint16_t curr_idx = 0;
    uint32_t curr_f = 0;
    heap_pop_min(&ctx->open_set, &curr_idx, &curr_f);

    ctx->in_closed[curr_idx] = true;
    ctx->stats.nodes_expanded++;

    point_t curr_pt = grid_index_to_point(curr_idx);

    if (curr_idx == ctx->goal_idx) {
        if (curr_idx == ctx->start_idx) {
            ctx->stats.path_length = 0;
            ctx->stats.path_found = true;
            ctx->status = SEARCH_FOUND;
            return SEARCH_FOUND;
        }

        int16_t p = ctx->parent[curr_idx];
        uint16_t length = 0;

        while (p != -1 && (uint16_t)p != ctx->start_idx) {
            point_t pt = grid_index_to_point((uint16_t)p);
            grid_set_cell(grid, pt.x, pt.y, CELL_PATH);
            p = ctx->parent[p];
            length++;
        }

        ctx->stats.path_length = length + 1;
        ctx->stats.path_found = true;
        ctx->status = SEARCH_FOUND;
        return SEARCH_FOUND;
    }

    if (curr_idx != ctx->start_idx) {
        grid_set_cell(grid, curr_pt.x, curr_pt.y, CELL_CLOSED);
    }

    point_t neighbors[4];
    uint8_t count = grid_get_neighbors(grid, curr_pt.x, curr_pt.y, neighbors);

    for (uint8_t i = 0; i < count; i++) {
        int8_t nx = neighbors[i].x;
        int8_t ny = neighbors[i].y;

        if (!grid_is_passable(grid, nx, ny)) {
            continue;
        }

        uint16_t nb_idx = grid_point_to_index(nx, ny);
        if (ctx->in_closed[nb_idx]) {
            continue;
        }

        uint32_t tentative_g = ctx->g_score[curr_idx] + STEP_COST;

        if (tentative_g < ctx->g_score[nb_idx]) {
            ctx->parent[nb_idx] = (int16_t)curr_idx;
            ctx->g_score[nb_idx] = tentative_g;

            uint32_t h = pathfind_compute_heuristic(ctx->heuristic, neighbors[i], grid->goal);
            uint32_t f;

            switch (ctx->algorithm) {
            case ALG_ASTAR:
                f = tentative_g + h;
                break;
            case ALG_GREEDY_BFS:
                f = h;
                break;
            case ALG_BFS:
                f = ++ctx->bfs_seq;
                break;
            case ALG_DFS:
                f = UINT32_MAX - (++ctx->bfs_seq);
                break;
            case ALG_DIJKSTRA:
            default:
                f = tentative_g;
                break;
            }

            ctx->f_score[nb_idx] = f;

            if (heap_contains(&ctx->open_set, nb_idx)) {
                heap_decrease_key(&ctx->open_set, nb_idx, f);
            } else {
                heap_push(&ctx->open_set, nb_idx, f);
                if (nb_idx != ctx->start_idx && nb_idx != ctx->goal_idx) {
                    grid_set_cell(grid, nx, ny, CELL_OPEN);
                }
                if (ctx->open_set.size > ctx->stats.peak_open_set) {
                    ctx->stats.peak_open_set = ctx->open_set.size;
                }
            }
        }
    }

    return SEARCH_IN_PROGRESS;
}

search_status_t pathfind_solve(pathfind_context_t *ctx, grid_t *grid)
{
    if (ctx == NULL || grid == NULL) {
        return SEARCH_EXHAUSTED;
    }

    uint32_t t_start = 0;
    benchmark_timer_start(&t_start);

    while (pathfind_step(ctx, grid) == SEARCH_IN_PROGRESS) {
    }

    ctx->stats.execution_time_us = benchmark_timer_stop_us(t_start);
    return ctx->status;
}
