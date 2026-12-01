#include "grid.h"

void grid_init(grid_t *grid)
{
    if (grid == NULL) {
        return;
    }
    grid->width = GRID_DEFAULT_WIDTH;
    grid->height = GRID_DEFAULT_HEIGHT;
    grid->start.x = 2;
    grid->start.y = 10;
    grid->goal.x = 29;
    grid->goal.y = 10;

    for (int8_t y = 0; y < GRID_HEIGHT; y++) {
        for (int8_t x = 0; x < GRID_WIDTH; x++) {
            grid->cells[y][x] = CELL_EMPTY;
        }
    }
}

void grid_set_size(grid_t *grid, int8_t width, int8_t height)
{
    if (grid == NULL) {
        return;
    }
    if (width < 8) {
        width = 8;
    } else if (width > GRID_WIDTH) {
        width = GRID_WIDTH;
    }
    if (height < 8) {
        height = 8;
    } else if (height > GRID_HEIGHT) {
        height = GRID_HEIGHT;
    }

    grid->width = width;
    grid->height = height;
    grid_clear_all(grid);

    grid->start.x = 1;
    grid->start.y = (int8_t)(height / 2);
    grid->goal.x = (int8_t)(width - 2);
    grid->goal.y = (int8_t)(height / 2);
    if (width == GRID_DEFAULT_WIDTH && height == GRID_DEFAULT_HEIGHT) {
        grid->start.x = 2;
        grid->start.y = 10;
        grid->goal.x = 29;
        grid->goal.y = 10;
    }
}

void grid_clear_all(grid_t *grid)
{
    if (grid == NULL) {
        return;
    }
    for (int8_t y = 0; y < grid->height; y++) {
        for (int8_t x = 0; x < grid->width; x++) {
            grid->cells[y][x] = CELL_EMPTY;
        }
    }
}

void grid_clear_walls(grid_t *grid)
{
    grid_clear_all(grid);
}

void grid_clear_search(grid_t *grid)
{
    if (grid == NULL) {
        return;
    }
    for (int8_t y = 0; y < grid->height; y++) {
        for (int8_t x = 0; x < grid->width; x++) {
            uint8_t state = grid->cells[y][x];
            if (state == CELL_OPEN || state == CELL_CLOSED || state == CELL_PATH) {
                grid->cells[y][x] = CELL_EMPTY;
            }
        }
    }
}

bool grid_is_valid(int8_t x, int8_t y)
{
    return (x >= 0 && x < GRID_WIDTH && y >= 0 && y < GRID_HEIGHT);
}

bool grid_in_bounds(const grid_t *grid, int8_t x, int8_t y)
{
    if (grid == NULL) {
        return false;
    }
    return (x >= 0 && x < grid->width && y >= 0 && y < grid->height);
}

bool grid_is_passable(const grid_t *grid, int8_t x, int8_t y)
{
    if (!grid_in_bounds(grid, x, y)) {
        return false;
    }
    return (grid->cells[y][x] != CELL_WALL);
}

cell_state_t grid_get_cell(const grid_t *grid, int8_t x, int8_t y)
{
    if (!grid_in_bounds(grid, x, y)) {
        return CELL_WALL;
    }
    if (x == grid->start.x && y == grid->start.y) {
        return CELL_START;
    }
    if (x == grid->goal.x && y == grid->goal.y) {
        return CELL_GOAL;
    }
    return (cell_state_t)grid->cells[y][x];
}

void grid_set_cell(grid_t *grid, int8_t x, int8_t y, cell_state_t state)
{
    if (!grid_in_bounds(grid, x, y)) {
        return;
    }
    if (x == grid->start.x && y == grid->start.y) {
        return;
    }
    if (x == grid->goal.x && y == grid->goal.y) {
        return;
    }
    grid->cells[y][x] = (uint8_t)state;
}

void grid_toggle_wall(grid_t *grid, int8_t x, int8_t y)
{
    if (!grid_in_bounds(grid, x, y)) {
        return;
    }
    if (x == grid->start.x && y == grid->start.y) {
        return;
    }
    if (x == grid->goal.x && y == grid->goal.y) {
        return;
    }

    if (grid->cells[y][x] == CELL_WALL) {
        grid->cells[y][x] = CELL_EMPTY;
    } else {
        grid->cells[y][x] = CELL_WALL;
    }
}

bool grid_set_start(grid_t *grid, int8_t x, int8_t y)
{
    if (!grid_in_bounds(grid, x, y)) {
        return false;
    }
    if (x == grid->goal.x && y == grid->goal.y) {
        return false;
    }

    grid->start.x = x;
    grid->start.y = y;
    grid->cells[y][x] = CELL_EMPTY;
    return true;
}

bool grid_set_goal(grid_t *grid, int8_t x, int8_t y)
{
    if (!grid_in_bounds(grid, x, y)) {
        return false;
    }
    if (x == grid->start.x && y == grid->start.y) {
        return false;
    }

    grid->goal.x = x;
    grid->goal.y = y;
    grid->cells[y][x] = CELL_EMPTY;
    return true;
}

uint8_t grid_get_neighbors(const grid_t *grid, int8_t x, int8_t y, point_t neighbors[4])
{
    if (neighbors == NULL) {
        return 0;
    }
    static const int8_t dx[4] = {0, 0, -1, 1};
    static const int8_t dy[4] = {-1, 1, 0, 0};
    uint8_t count = 0;

    for (int i = 0; i < 4; i++) {
        int8_t nx = x + dx[i];
        int8_t ny = y + dy[i];
        bool ok = (grid != NULL) ? grid_in_bounds(grid, nx, ny) : grid_is_valid(nx, ny);
        if (ok) {
            neighbors[count].x = nx;
            neighbors[count].y = ny;
            count++;
        }
    }
    return count;
}

uint16_t grid_point_to_index(int8_t x, int8_t y)
{
    return (uint16_t)((uint16_t)y * GRID_WIDTH + (uint16_t)x);
}

point_t grid_index_to_point(uint16_t index)
{
    point_t p;
    p.x = (int8_t)(index % GRID_WIDTH);
    p.y = (int8_t)(index / GRID_WIDTH);
    return p;
}
