#include "gfx_ce.h"
#include "maze.h"
#include <stdio.h>

#if defined(__TARGET_84PCE__) || defined(__TI84PCE__) || defined(__eZ80__)
#include <graphx.h>

#define COLOR_BG         0
#define COLOR_WALL       1
#define COLOR_EMPTY      2
#define COLOR_START      3
#define COLOR_GOAL       4
#define COLOR_OPEN       5
#define COLOR_CLOSED     6
#define COLOR_PATH       7
#define COLOR_CURSOR     8
#define COLOR_TEXT       9
#define COLOR_HUD_BG    10
#define COLOR_GRID_LINE 11

static uint16_t ce_palette[16];

void gfx_ce_init(void)
{
    ce_palette[0]  = gfx_RGBTo1555(16, 18, 24);   /* 0: Background */
    ce_palette[1]  = gfx_RGBTo1555(55, 60, 72);   /* 1: Wall (Charcoal) */
    ce_palette[2]  = gfx_RGBTo1555(24, 28, 38);   /* 2: Empty cell */
    ce_palette[3]  = gfx_RGBTo1555(40, 220, 90);  /* 3: Start (Green) */
    ce_palette[4]  = gfx_RGBTo1555(235, 55, 55);  /* 4: Goal (Red) */
    ce_palette[5]  = gfx_RGBTo1555(40, 210, 235); /* 5: Open Set (Cyan) */
    ce_palette[6]  = gfx_RGBTo1555(240, 155, 35); /* 6: Closed Set (Amber) */
    ce_palette[7]  = gfx_RGBTo1555(255, 235, 50); /* 7: Path (Yellow) */
    ce_palette[8]  = gfx_RGBTo1555(255, 255, 255);/* 8: Cursor */
    ce_palette[9]  = gfx_RGBTo1555(245, 245, 245);/* 9: Text */
    ce_palette[10] = gfx_RGBTo1555(32, 36, 48);   /* 10: HUD BG */
    ce_palette[11] = gfx_RGBTo1555(38, 42, 54);   /* 11: Grid line */

    gfx_Begin();
    gfx_SetDrawBuffer();
    gfx_SetPalette(ce_palette, sizeof(ce_palette), 0);
    gfx_SetTransparentColor(0);
}

void gfx_ce_cleanup(void)
{
    gfx_End();
}

static uint8_t cell_to_color(cell_state_t state)
{
    switch (state) {
    case CELL_WALL:
        return COLOR_WALL;
    case CELL_START:
        return COLOR_START;
    case CELL_GOAL:
        return COLOR_GOAL;
    case CELL_OPEN:
        return COLOR_OPEN;
    case CELL_CLOSED:
        return COLOR_CLOSED;
    case CELL_PATH:
        return COLOR_PATH;
    case CELL_EMPTY:
    default:
        return COLOR_EMPTY;
    }
}

void gfx_ce_render(const grid_t *grid,
                   point_t cursor,
                   const pathfind_context_t *ctx,
                   algorithm_t alg,
                   heuristic_t heur,
                   maze_type_t maze,
                   bool animated_mode,
                   uint8_t marker_mode)
{
    /* Top HUD */
    gfx_SetColor(COLOR_HUD_BG);
    gfx_FillRectangle(0, 0, SCREEN_WIDTH, HUD_TOP_HEIGHT);

    gfx_SetTextFGColor(COLOR_TEXT);
    gfx_SetTextBGColor(COLOR_HUD_BG);
    gfx_SetTextTransparentColor(COLOR_HUD_BG);

    char top_buf[64];
    snprintf(top_buf, sizeof(top_buf), "%s [%s] | %s | %s",
             pathfind_algorithm_name(alg),
             (alg == ALG_ASTAR || alg == ALG_GREEDY_BFS) ? pathfind_heuristic_name(heur) : "-",
             maze_type_name(maze),
             animated_mode ? "Anim" : "Inst");
    gfx_PrintStringXY(top_buf, 4, 5);

    /* Grid area */
    for (int8_t y = 0; y < GRID_HEIGHT; y++) {
        for (int8_t x = 0; x < GRID_WIDTH; x++) {
            cell_state_t state = grid_get_cell(grid, x, y);
            uint8_t c = cell_to_color(state);

            int px = x * CELL_SIZE_PX;
            int py = HUD_TOP_HEIGHT + y * CELL_SIZE_PX;

            gfx_SetColor(c);
            gfx_FillRectangle(px, py, CELL_SIZE_PX, CELL_SIZE_PX);

            gfx_SetColor(COLOR_GRID_LINE);
            gfx_Rectangle(px, py, CELL_SIZE_PX, CELL_SIZE_PX);
        }
    }

    /* Cursor */
    int cur_px = cursor.x * CELL_SIZE_PX;
    int cur_py = HUD_TOP_HEIGHT + cursor.y * CELL_SIZE_PX;
    uint8_t cur_col = COLOR_CURSOR;
    if (marker_mode == 1) {
        cur_col = COLOR_START;
    } else if (marker_mode == 2) {
        cur_col = COLOR_GOAL;
    }
    gfx_SetColor(cur_col);
    gfx_Rectangle(cur_px, cur_py, CELL_SIZE_PX, CELL_SIZE_PX);
    gfx_Rectangle(cur_px + 1, cur_py + 1, CELL_SIZE_PX - 2, CELL_SIZE_PX - 2);

    /* Bottom Status HUD */
    gfx_SetColor(COLOR_HUD_BG);
    gfx_FillRectangle(0, SCREEN_HEIGHT - HUD_BOTTOM_HEIGHT, SCREEN_WIDTH, HUD_BOTTOM_HEIGHT);

    char bot_buf[64];
    if (ctx != NULL && (ctx->status == SEARCH_FOUND || ctx->status == SEARCH_EXHAUSTED)) {
        if (ctx->stats.path_found) {
            snprintf(bot_buf, sizeof(bot_buf), "Exp:%u | Len:%u | %luus | [F1-F5]",
                     ctx->stats.nodes_expanded,
                     ctx->stats.path_length,
                     (unsigned long)ctx->stats.execution_time_us);
        } else {
            snprintf(bot_buf, sizeof(bot_buf), "Exp:%u | No Path | %luus | [F1-F5]",
                     ctx->stats.nodes_expanded,
                     (unsigned long)ctx->stats.execution_time_us);
        }
    } else {
        snprintf(bot_buf, sizeof(bot_buf), "Ready | Cur:(%d,%d) | 2nd:Wall [F1-F5]",
                 cursor.x, cursor.y);
    }

    gfx_SetTextFGColor(COLOR_TEXT);
    gfx_SetTextBGColor(COLOR_HUD_BG);
    gfx_PrintStringXY(bot_buf, 4, SCREEN_HEIGHT - HUD_BOTTOM_HEIGHT + 6);

    gfx_BlitBuffer();
}

#else

void gfx_ce_init(void) {}
void gfx_ce_cleanup(void) {}
void gfx_ce_render(const grid_t *grid,
                   point_t cursor,
                   const pathfind_context_t *ctx,
                   algorithm_t alg,
                   heuristic_t heur,
                   maze_type_t maze,
                   bool animated_mode,
                   uint8_t marker_mode)
{
    (void)grid;
    (void)cursor;
    (void)ctx;
    (void)alg;
    (void)heur;
    (void)maze;
    (void)animated_mode;
    (void)marker_mode;
}

#endif
