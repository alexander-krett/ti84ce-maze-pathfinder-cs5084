#include "types.h"
#include "grid.h"
#include "pathfind.h"
#include "maze.h"

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#define WEB_EXPORT EMSCRIPTEN_KEEPALIVE
#else
#define WEB_EXPORT
#endif

static grid_t g_grid;
static pathfind_context_t g_ctx;

static void reset_search_state(void)
{
    g_ctx.status = SEARCH_IDLE;
    g_ctx.stats.nodes_expanded = 0;
    g_ctx.stats.peak_open_set = 0;
    g_ctx.stats.path_length = 0;
    g_ctx.stats.execution_time_us = 0;
    g_ctx.stats.path_found = false;
}

WEB_EXPORT void web_init(void)
{
    grid_init(&g_grid);
    grid_set_size(&g_grid, 31, 19);
    reset_search_state();
}

WEB_EXPORT int32_t web_grid_width(void)
{
    return g_grid.width;
}

WEB_EXPORT int32_t web_grid_height(void)
{
    return g_grid.height;
}

WEB_EXPORT int32_t web_get_grid_stride(void)
{
    return GRID_WIDTH;
}

WEB_EXPORT void web_set_grid_size(int32_t width, int32_t height)
{
    grid_set_size(&g_grid, (int8_t)width, (int8_t)height);
    reset_search_state();
}

WEB_EXPORT const uint8_t *web_get_cells_ptr(void)
{
    return &g_grid.cells[0][0];
}

WEB_EXPORT int32_t web_get_start_x(void)
{
    return g_grid.start.x;
}

WEB_EXPORT int32_t web_get_start_y(void)
{
    return g_grid.start.y;
}

WEB_EXPORT int32_t web_get_goal_x(void)
{
    return g_grid.goal.x;
}

WEB_EXPORT int32_t web_get_goal_y(void)
{
    return g_grid.goal.y;
}

WEB_EXPORT void web_toggle_wall(int32_t x, int32_t y)
{
    if (!grid_in_bounds(&g_grid, (int8_t)x, (int8_t)y)) {
        return;
    }
    if (g_ctx.status != SEARCH_IDLE) {
        grid_clear_search(&g_grid);
        reset_search_state();
    }
    grid_toggle_wall(&g_grid, (int8_t)x, (int8_t)y);
}

WEB_EXPORT void web_set_wall(int32_t x, int32_t y, int32_t is_wall)
{
    if (!grid_in_bounds(&g_grid, (int8_t)x, (int8_t)y)) {
        return;
    }
    if (g_ctx.status != SEARCH_IDLE) {
        grid_clear_search(&g_grid);
        reset_search_state();
    }
    grid_set_cell(&g_grid, (int8_t)x, (int8_t)y, is_wall ? CELL_WALL : CELL_EMPTY);
}

WEB_EXPORT int32_t web_set_start(int32_t x, int32_t y)
{
    if (!grid_in_bounds(&g_grid, (int8_t)x, (int8_t)y)) {
        return 0;
    }
    if (g_ctx.status != SEARCH_IDLE) {
        grid_clear_search(&g_grid);
        reset_search_state();
    }
    return grid_set_start(&g_grid, (int8_t)x, (int8_t)y) ? 1 : 0;
}

WEB_EXPORT int32_t web_set_goal(int32_t x, int32_t y)
{
    if (!grid_in_bounds(&g_grid, (int8_t)x, (int8_t)y)) {
        return 0;
    }
    if (g_ctx.status != SEARCH_IDLE) {
        grid_clear_search(&g_grid);
        reset_search_state();
    }
    return grid_set_goal(&g_grid, (int8_t)x, (int8_t)y) ? 1 : 0;
}

WEB_EXPORT void web_clear_search(void)
{
    grid_clear_search(&g_grid);
    reset_search_state();
}

WEB_EXPORT void web_clear_walls(void)
{
    grid_clear_walls(&g_grid);
    reset_search_state();
}

WEB_EXPORT void web_generate_maze(int32_t maze_type)
{
    if (maze_type < 0 || maze_type >= MAZE_COUNT) {
        return;
    }
    maze_generate(&g_grid, (maze_type_t)maze_type);
    reset_search_state();
}

WEB_EXPORT void web_search_init(int32_t alg, int32_t heur)
{
    if (alg < 0 || alg >= ALG_COUNT) {
        alg = ALG_ASTAR;
    }
    if (heur < 0 || heur >= HEURISTIC_COUNT) {
        heur = HEURISTIC_MANHATTAN;
    }
    pathfind_init(&g_ctx, &g_grid, (algorithm_t)alg, (heuristic_t)heur);
}

WEB_EXPORT int32_t web_search_step(void)
{
    return (int32_t)pathfind_step(&g_ctx, &g_grid);
}

WEB_EXPORT int32_t web_search_solve(void)
{
    return (int32_t)pathfind_solve(&g_ctx, &g_grid);
}

WEB_EXPORT int32_t web_get_status(void)
{
    return (int32_t)g_ctx.status;
}

WEB_EXPORT uint32_t web_get_nodes_expanded(void)
{
    return g_ctx.stats.nodes_expanded;
}

WEB_EXPORT uint32_t web_get_peak_open_set(void)
{
    return g_ctx.stats.peak_open_set;
}

WEB_EXPORT uint32_t web_get_path_length(void)
{
    return g_ctx.stats.path_length;
}

WEB_EXPORT uint32_t web_get_execution_time_us(void)
{
    return g_ctx.stats.execution_time_us;
}

WEB_EXPORT int32_t web_get_path_found(void)
{
    return g_ctx.stats.path_found ? 1 : 0;
}
