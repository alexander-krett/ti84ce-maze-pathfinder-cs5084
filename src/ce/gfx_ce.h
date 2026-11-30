#ifndef PATHFIND_GFX_CE_H
#define PATHFIND_GFX_CE_H

#include "types.h"
#include "grid.h"
#include "pathfind.h"

void gfx_ce_init(void);
void gfx_ce_cleanup(void);

/* Returns false if the LCD does not latch the completed frame. */
bool gfx_ce_render(const grid_t *grid,
                   point_t cursor,
                   const pathfind_context_t *ctx,
                   algorithm_t alg,
                   heuristic_t heur,
                   maze_type_t maze,
                   bool animated_mode,
                   uint8_t marker_mode);

#endif /* PATHFIND_GFX_CE_H */
