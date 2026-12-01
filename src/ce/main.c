#include "types.h"
#include "grid.h"
#include "pathfind.h"
#include "maze.h"
#include "gfx_ce.h"
#include "input_ce.h"

#if defined(__TARGET_84PCE__) || defined(__TI84PCE__) || defined(__eZ80__)

int main(void)
{
    grid_t grid;
    grid_init(&grid);

    point_t cursor;
    cursor.x = 16;
    cursor.y = 9;

    algorithm_t current_alg = ALG_ASTAR;
    heuristic_t current_heur = HEURISTIC_MANHATTAN;
    maze_type_t current_maze = MAZE_KRUSKALS;
    maze_generate(&grid, current_maze);

    search_speed_t search_speed = SPEED_INSTANT;
    bool search_active = false;
    bool symbols_mode = true;
    bool show_help = false;
    uint8_t step_cooldown = 0;
    uint8_t marker_mode = 0; /* 0: normal, 1: moving start, 2: moving goal */

    /* The search arrays exceed the calculator stack. */
    static pathfind_context_t ctx;
    ctx.status = SEARCH_IDLE;
    ctx.stats.nodes_expanded = 0;
    ctx.stats.peak_open_set = 0;
    ctx.stats.path_length = 0;
    ctx.stats.execution_time_us = 0;
    ctx.stats.path_found = false;

    gfx_ce_init();
    input_ce_init();

    input_events_t events;

    while (true) {
        if (!input_ce_scan(&events)) {
            break;
        }

        if (show_help) {
            if (events.any_key) {
                show_help = false;
            }
            if (!gfx_ce_render(&grid, cursor, &ctx, current_alg, current_heur,
                               current_maze, search_speed, marker_mode,
                               symbols_mode, show_help)) {
                break;
            }
            continue;
        }

        if (events.exit_app) {
            break;
        }

        if (events.up && cursor.y > 0) {
            cursor.y--;
        }
        if (events.down && cursor.y < GRID_HEIGHT - 1) {
            cursor.y++;
        }
        if (events.left && cursor.x > 0) {
            cursor.x--;
        }
        if (events.right && cursor.x < GRID_WIDTH - 1) {
            cursor.x++;
        }

        if (marker_mode == 1) {
            grid_set_start(&grid, cursor.x, cursor.y);
        } else if (marker_mode == 2) {
            grid_set_goal(&grid, cursor.x, cursor.y);
        }

        if (events.toggle_wall && marker_mode == 0) {
            grid_toggle_wall(&grid, cursor.x, cursor.y);
        }

        if (events.move_marker) {
            marker_mode = (uint8_t)((marker_mode + 1) % 3);
            if (marker_mode == 1) {
                cursor = grid.start;
            } else if (marker_mode == 2) {
                cursor = grid.goal;
            }
        }

        if (events.cycle_alg) {
            current_alg = (algorithm_t)((current_alg + 1) % ALG_COUNT);
        }

        if (events.cycle_heur) {
            current_heur = (heuristic_t)((current_heur + 1) % HEURISTIC_COUNT);
        }

        if (events.trigger_maze) {
            current_maze = (maze_type_t)((current_maze + 1) % MAZE_COUNT);
            maze_generate(&grid, current_maze);
            search_active = false;
            ctx.status = SEARCH_IDLE;
        }

        if (events.toggle_mode) {
            search_speed = (search_speed_t)((search_speed + 1) % SPEED_COUNT);
            step_cooldown = 0;
            if (search_active && search_speed == SPEED_INSTANT) {
                pathfind_solve(&ctx, &grid);
                search_active = false;
            }
        }

        if (events.toggle_style) {
            symbols_mode = !symbols_mode;
        }

        if (events.toggle_help) {
            show_help = true;
        }

        if (events.run_search) {
            if (ctx.status != SEARCH_IDLE) {
                grid_clear_search(&grid);
                ctx.status = SEARCH_IDLE;
                search_active = false;
            } else {
                pathfind_init(&ctx, &grid, current_alg, current_heur);
                if (search_speed == SPEED_INSTANT) {
                    pathfind_solve(&ctx, &grid);
                    search_active = false;
                } else {
                    search_active = true;
                    step_cooldown = 0;
                }
            }
        }

        if (events.clear_search) {
            if (search_active || ctx.status != SEARCH_IDLE) {
                grid_clear_search(&grid);
                ctx.status = SEARCH_IDLE;
                search_active = false;
            } else {
                grid_clear_walls(&grid);
                current_maze = MAZE_CLEAR;
            }
        }

        if (search_active) {
            if (step_cooldown > 0) {
                step_cooldown--;
            } else {
                search_status_t st = pathfind_step(&ctx, &grid);
                if (st != SEARCH_IN_PROGRESS) {
                    search_active = false;
                } else if (search_speed == SPEED_NORMAL) {
                    step_cooldown = 1;
                } else if (search_speed == SPEED_SLOW) {
                    step_cooldown = 4;
                } else {
                    step_cooldown = 11;
                }
            }
        }

        if (!gfx_ce_render(&grid, cursor, &ctx, current_alg, current_heur,
                           current_maze, search_speed, marker_mode,
                           symbols_mode, show_help)) {
            break;
        }
    }

    input_ce_cleanup();
    gfx_ce_cleanup();
    return 0;
}

#else

int main(void)
{
    return 0;
}

#endif
