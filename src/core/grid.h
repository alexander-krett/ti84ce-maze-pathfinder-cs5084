#ifndef PATHFIND_GRID_H
#define PATHFIND_GRID_H

#include "types.h"

typedef struct {
    uint8_t cells[GRID_HEIGHT][GRID_WIDTH];
    int8_t width;
    int8_t height;
    point_t start;
    point_t goal;
} grid_t;

void grid_init(grid_t *grid);
void grid_set_size(grid_t *grid, int8_t width, int8_t height);
void grid_clear_all(grid_t *grid);
void grid_clear_walls(grid_t *grid);
void grid_clear_search(grid_t *grid);

bool grid_is_valid(int8_t x, int8_t y);
bool grid_in_bounds(const grid_t *grid, int8_t x, int8_t y);
bool grid_is_passable(const grid_t *grid, int8_t x, int8_t y);

cell_state_t grid_get_cell(const grid_t *grid, int8_t x, int8_t y);
void grid_set_cell(grid_t *grid, int8_t x, int8_t y, cell_state_t state);
void grid_toggle_wall(grid_t *grid, int8_t x, int8_t y);

bool grid_set_start(grid_t *grid, int8_t x, int8_t y);
bool grid_set_goal(grid_t *grid, int8_t x, int8_t y);

uint8_t grid_get_neighbors(const grid_t *grid, int8_t x, int8_t y, point_t neighbors[4]);

uint16_t grid_point_to_index(int8_t x, int8_t y);
point_t grid_index_to_point(uint16_t index);

#endif /* PATHFIND_GRID_H */
