#ifndef PATHFIND_GFX_CE_H
#define PATHFIND_GFX_CE_H

#include "types.h"
#include "grid.h"
#include "pathfind.h"

typedef enum {
    SPEED_INSTANT = 0,
    SPEED_NORMAL,
    SPEED_SLOW,
    SPEED_CRAWL,
    SPEED_COUNT
} search_speed_t;

void gfx_ce_init(void);
void gfx_ce_cleanup(void);

/* Returns false if the LCD does not latch the completed frame. */
bool gfx_ce_render(const grid_t *grid,
                   point_t cursor,
                   const pathfind_context_t *ctx,
                   algorithm_t alg,
                   heuristic_t heur,
                   maze_type_t maze,
                   search_speed_t speed,
                   uint8_t marker_mode,
                   bool symbols_mode,
                   bool show_help);

#endif /* PATHFIND_GFX_CE_H */
