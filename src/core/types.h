#ifndef PATHFIND_TYPES_H
#define PATHFIND_TYPES_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#if !defined(__TARGET_84PCE__) && !defined(__TI84PCE__) && !defined(__eZ80__)
typedef uint32_t uint24_t;
typedef int32_t  int24_t;
#define UINT24_MAX UINT32_MAX
#define INT24_MAX  INT32_MAX
#define INT24_MIN  INT32_MIN
#endif

#define GRID_DEFAULT_WIDTH  32
#define GRID_DEFAULT_HEIGHT 19

#ifdef __EMSCRIPTEN__
#define GRID_WIDTH  63
#define GRID_HEIGHT 39
#else
#define GRID_WIDTH  GRID_DEFAULT_WIDTH
#define GRID_HEIGHT GRID_DEFAULT_HEIGHT
#endif
#define GRID_NUM_CELLS (GRID_WIDTH * GRID_HEIGHT)

#define CELL_SIZE_PX 10
#define SCREEN_WIDTH  320
#define SCREEN_HEIGHT 240
#define HUD_TOP_HEIGHT    18
#define HUD_BOTTOM_HEIGHT 32

#define STEP_COST 10
#define COST_INFINITY 0x7FFFFFFFUL

typedef enum {
    CELL_EMPTY  = 0,
    CELL_WALL   = 1,
    CELL_START  = 2,
    CELL_GOAL   = 3,
    CELL_OPEN   = 4,
    CELL_CLOSED = 5,
    CELL_PATH   = 6
} cell_state_t;

typedef enum {
    ALG_ASTAR = 0,
    ALG_DIJKSTRA,
    ALG_GREEDY_BFS,
    ALG_BFS,
    ALG_DFS,
    ALG_COUNT
} algorithm_t;

typedef enum {
    HEURISTIC_MANHATTAN = 0,
    HEURISTIC_EUCLIDEAN,
    HEURISTIC_CHEBYSHEV,
    HEURISTIC_OCTILE,
    HEURISTIC_COUNT
} heuristic_t;

typedef enum {
    MAZE_PRIMS = 0,
    MAZE_KRUSKALS,
    MAZE_RECURSIVE_DIVISION,
    MAZE_CLEAR,
    MAZE_COUNT
} maze_type_t;

typedef enum {
    SEARCH_IDLE = 0,
    SEARCH_IN_PROGRESS,
    SEARCH_FOUND,
    SEARCH_EXHAUSTED
} search_status_t;

typedef struct {
    int8_t x;
    int8_t y;
} point_t;

typedef struct {
    uint16_t nodes_expanded;
    uint16_t peak_open_set;
    uint16_t path_length;
    uint32_t execution_time_us;
    bool path_found;
} search_stats_t;

#endif /* PATHFIND_TYPES_H */
