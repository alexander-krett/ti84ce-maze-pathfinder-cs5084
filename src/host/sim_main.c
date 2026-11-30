#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>
#include <termios.h>
#include <signal.h>
#include <time.h>
#include <sys/time.h>

#include "types.h"
#include "grid.h"
#include "pathfind.h"
#include "maze.h"

static struct termios orig_termios;
static bool term_initialized = false;

static void sleep_ms(long ms)
{
    struct timespec req;
    req.tv_sec = ms / 1000;
    req.tv_nsec = (ms % 1000) * 1000000L;
    nanosleep(&req, NULL);
}

static void reset_terminal(void)
{
    if (term_initialized) {
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios);
        printf("\033[?25h\033[0m\n");
        term_initialized = false;
    }
}

static void handle_signal(int sig)
{
    (void)sig;
    reset_terminal();
    exit(0);
}

static void setup_terminal(void)
{
    if (tcgetattr(STDIN_FILENO, &orig_termios) == -1) {
        return;
    }
    term_initialized = true;
    atexit(reset_terminal);
    signal(SIGINT, handle_signal);
    signal(SIGTERM, handle_signal);

    struct termios raw = orig_termios;
    raw.c_lflag &= ~(ECHO | ICANON);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 1; /* 100ms timeout */
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);

    printf("\033[?25l"); /* Hide cursor */
}

static void render_sim(const grid_t *grid,
                       point_t cursor,
                       const pathfind_context_t *ctx,
                       algorithm_t alg,
                       heuristic_t heur,
                       maze_type_t maze,
                       bool animated_mode)
{
    /* Move to home without clearing whole screen to prevent flicker */
    printf("\033[H");

    /* Top HUD */
    printf("\033[48;5;236m\033[97m\033[1m");
    printf(" Alg: %-10s [%-10s] | Maze: %-12s | Mode: %-4s   \033[0m\n",
           pathfind_algorithm_name(alg),
           (alg == ALG_ASTAR || alg == ALG_GREEDY_BFS) ? pathfind_heuristic_name(heur) : "None",
           maze_type_name(maze),
           animated_mode ? "Anim" : "Inst");

    /* Top border */
    printf("  +");
    for (int8_t x = 0; x < GRID_WIDTH; x++) {
        printf("--");
    }
    printf("+\n");

    /* Grid area */
    for (int8_t y = 0; y < GRID_HEIGHT; y++) {
        printf("  |");
        for (int8_t x = 0; x < GRID_WIDTH; x++) {
            cell_state_t st = grid_get_cell(grid, x, y);
            bool is_cursor = (x == cursor.x && y == cursor.y);

            switch (st) {
            case CELL_START:
                if (is_cursor) {
                    printf("\033[1;92;7mS \033[0m");
                } else {
                    printf("\033[1;92mS \033[0m");
                }
                break;
            case CELL_GOAL:
                if (is_cursor) {
                    printf("\033[1;91;7mG \033[0m");
                } else {
                    printf("\033[1;91mG \033[0m");
                }
                break;
            case CELL_WALL:
                if (is_cursor) {
                    printf("\033[48;5;240m\033[97m[]\033[0m");
                } else {
                    printf("\033[48;5;238m  \033[0m");
                }
                break;
            case CELL_PATH:
                if (is_cursor) {
                    printf("\033[1;93;7m==\033[0m");
                } else {
                    printf("\033[1;93m==\033[0m");
                }
                break;
            case CELL_OPEN:
                if (is_cursor) {
                    printf("\033[36;7m..\033[0m");
                } else {
                    printf("\033[36m .\033[0m");
                }
                break;
            case CELL_CLOSED:
                if (is_cursor) {
                    printf("\033[33;7m**\033[0m");
                } else {
                    printf("\033[33m *\033[0m");
                }
                break;
            case CELL_EMPTY:
            default:
                if (is_cursor) {
                    printf("\033[1;97m[]\033[0m");
                } else {
                    printf("\033[90m .\033[0m");
                }
                break;
            }
        }
        printf("|\n");
    }

    /* Bottom border */
    printf("  +");
    for (int8_t x = 0; x < GRID_WIDTH; x++) {
        printf("--");
    }
    printf("+\n");

    /* Bottom Status */
    printf("\033[48;5;236m\033[97m");
    if (ctx != NULL && (ctx->status == SEARCH_FOUND || ctx->status == SEARCH_EXHAUSTED)) {
        if (ctx->stats.path_found) {
            printf(" Expanded: %-4u | Path: %-4u | Time: %6lu us | Status: FOUND          \033[0m\n",
                   ctx->stats.nodes_expanded,
                   ctx->stats.path_length,
                   (unsigned long)ctx->stats.execution_time_us);
        } else {
            printf(" Expanded: %-4u | Path: None | Time: %6lu us | Status: NO PATH        \033[0m\n",
                   ctx->stats.nodes_expanded,
                   (unsigned long)ctx->stats.execution_time_us);
        }
    } else {
        printf(" Cursor: (%2d,%2d) | Ready to Search                                      \033[0m\n",
               cursor.x, cursor.y);
    }

    /* Legend and Controls */
    printf("\033[90m Controls: [Arrows/wasd] Move | [Space/Enter] Wall | [S/O] Start | [G] Goal\n"
           "           [1/A] Algorithm | [2/H] Heuristic | [3/M] Maze | [4/R] Mode   \n"
           "           [5/X] Run/Clear Search | [C] Clear Overlay | [Q] Quit         \033[0m\n");
    fflush(stdout);
}

int main(void)
{
    grid_t grid;
    grid_init(&grid);

    point_t cursor = {16, 10};
    algorithm_t current_alg = ALG_ASTAR;
    heuristic_t current_heur = HEURISTIC_MANHATTAN;
    maze_type_t current_maze = MAZE_KRUSKALS;

    bool animated_mode = true;
    bool search_active = false;

    pathfind_context_t ctx;
    ctx.status = SEARCH_IDLE;
    ctx.stats.nodes_expanded = 0;
    ctx.stats.peak_open_set = 0;
    ctx.stats.path_length = 0;
    ctx.stats.execution_time_us = 0;
    ctx.stats.path_found = false;

    setup_terminal();
    printf("\033[2J"); /* Initial clear */

    bool running = true;
    while (running) {
        char ch = 0;
        int n = (int)read(STDIN_FILENO, &ch, 1);

        if (n > 0) {
            if (ch == '\033') {
                /* Escape sequence */
                char seq[3];
                if (read(STDIN_FILENO, &seq[0], 1) > 0 && read(STDIN_FILENO, &seq[1], 1) > 0) {
                    if (seq[0] == '[') {
                        switch (seq[1]) {
                        case 'A': /* Up */
                            if (cursor.y > 0) cursor.y--;
                            break;
                        case 'B': /* Down */
                            if (cursor.y < GRID_HEIGHT - 1) cursor.y++;
                            break;
                        case 'C': /* Right */
                            if (cursor.x < GRID_WIDTH - 1) cursor.x++;
                            break;
                        case 'D': /* Left */
                            if (cursor.x > 0) cursor.x--;
                            break;
                        }
                    }
                } else {
                    /* Standalone escape -> quit */
                    running = false;
                }
            } else {
                switch (ch) {
                case 'w':
                case 'W':
                    if (cursor.y > 0) cursor.y--;
                    break;
                case 's':
                    if (cursor.y < GRID_HEIGHT - 1) cursor.y++;
                    break;
                case 'a':
                    if (cursor.x > 0) cursor.x--;
                    break;
                case 'd':
                case 'D':
                    if (cursor.x < GRID_WIDTH - 1) cursor.x++;
                    break;
                case 'S':
                case 'o':
                case 'O':
                    grid_set_start(&grid, cursor.x, cursor.y);
                    break;
                case 'A':
                    current_alg = (algorithm_t)((current_alg + 1) % ALG_COUNT);
                    break;
                case 'g':
                case 'G':
                    grid_set_goal(&grid, cursor.x, cursor.y);
                    break;
                case ' ':
                case '\n':
                case '\r':
                    grid_toggle_wall(&grid, cursor.x, cursor.y);
                    break;
                case '1':
                    current_alg = (algorithm_t)((current_alg + 1) % ALG_COUNT);
                    break;
                case '2':
                case 'h':
                case 'H':
                    current_heur = (heuristic_t)((current_heur + 1) % HEURISTIC_COUNT);
                    break;
                case '3':
                case 'm':
                case 'M':
                    maze_generate(&grid, current_maze);
                    current_maze = (maze_type_t)((current_maze + 1) % MAZE_COUNT);
                    search_active = false;
                    ctx.status = SEARCH_IDLE;
                    break;
                case '4':
                case 'r':
                case 'R':
                    animated_mode = !animated_mode;
                    break;
                case '5':
                case 'x':
                case 'X':
                    if (ctx.status == SEARCH_FOUND || ctx.status == SEARCH_EXHAUSTED) {
                        grid_clear_search(&grid);
                        ctx.status = SEARCH_IDLE;
                        search_active = false;
                    } else {
                        pathfind_init(&ctx, &grid, current_alg, current_heur);
                        if (animated_mode) {
                            search_active = true;
                        } else {
                            pathfind_solve(&ctx, &grid);
                            search_active = false;
                        }
                    }
                    break;
                case 'c':
                    grid_clear_search(&grid);
                    ctx.status = SEARCH_IDLE;
                    search_active = false;
                    break;
                case 'C':
                    grid_clear_walls(&grid);
                    ctx.status = SEARCH_IDLE;
                    search_active = false;
                    break;
                case 'q':
                case 'Q':
                    running = false;
                    break;
                }
            }
        }

        if (search_active) {
            for (int s = 0; s < 2; s++) {
                search_status_t st = pathfind_step(&ctx, &grid);
                if (st != SEARCH_IN_PROGRESS) {
                    search_active = false;
                    break;
                }
            }
            sleep_ms(15); /* ~60 FPS animation pacing */
        }

        render_sim(&grid, cursor, &ctx, current_alg, current_heur, current_maze, animated_mode);
        sleep_ms(16); /* Frame throttle */
    }

    reset_terminal();
    return 0;
}
