#include "maze.h"
#include <string.h>

#define ROOM_COLS 15
#define ROOM_ROWS 9
#define TOTAL_ROOMS (ROOM_COLS * ROOM_ROWS)

static uint32_t rng_state = 0x12345678;

void maze_set_seed(uint32_t seed)
{
    rng_state = (seed != 0) ? seed : 0x12345678;
}

uint32_t maze_rand(void)
{
    uint32_t x = rng_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng_state = x;
    return x;
}

const char *maze_type_name(maze_type_t type)
{
    switch (type) {
    case MAZE_PRIMS:
        return "Prim's";
    case MAZE_KRUSKALS:
        return "Kruskal's";
    case MAZE_RECURSIVE_DIVISION:
        return "Rec Division";
    case MAZE_CLEAR:
        return "Open Grid";
    default:
        return "Custom";
    }
}

static void fill_grid_walls(grid_t *grid)
{
    for (int8_t y = 0; y < GRID_HEIGHT; y++) {
        for (int8_t x = 0; x < GRID_WIDTH; x++) {
            grid->cells[y][x] = CELL_WALL;
        }
    }
}

static void enclose_borders(grid_t *grid)
{
    for (int8_t x = 0; x < GRID_WIDTH; x++) {
        grid->cells[0][x] = CELL_WALL;
        grid->cells[GRID_HEIGHT - 1][x] = CELL_WALL;
    }
    for (int8_t y = 0; y < GRID_HEIGHT; y++) {
        grid->cells[y][0] = CELL_WALL;
        grid->cells[y][GRID_WIDTH - 1] = CELL_WALL;
    }
}

typedef struct {
    int8_t wall_x;
    int8_t wall_y;
    int8_t room_x;
    int8_t room_y;
} prim_wall_t;

void maze_generate_prims(grid_t *grid)
{
    if (grid == NULL) {
        return;
    }
    fill_grid_walls(grid);

    bool visited[ROOM_ROWS][ROOM_COLS];
    memset(visited, 0, sizeof(visited));

    static prim_wall_t frontier[TOTAL_ROOMS * 4];
    uint16_t frontier_count = 0;

    visited[0][0] = true;
    grid->cells[1][1] = CELL_EMPTY;

    static const int8_t d_col[4] = {0, 0, -1, 1};
    static const int8_t d_row[4] = {-1, 1, 0, 0};

    for (int i = 0; i < 4; i++) {
        int8_t n_col = d_col[i];
        int8_t n_row = d_row[i];
        if (n_col >= 0 && n_col < ROOM_COLS && n_row >= 0 && n_row < ROOM_ROWS) {
            frontier[frontier_count].wall_x = (int8_t)(1 + n_col);
            frontier[frontier_count].wall_y = (int8_t)(1 + n_row);
            frontier[frontier_count].room_x = (int8_t)(1 + 2 * n_col);
            frontier[frontier_count].room_y = (int8_t)(1 + 2 * n_row);
            frontier_count++;
        }
    }

    while (frontier_count > 0) {
        uint16_t pick = (uint16_t)(maze_rand() % frontier_count);
        prim_wall_t pw = frontier[pick];

        frontier[pick] = frontier[frontier_count - 1];
        frontier_count--;

        int8_t r_col = (int8_t)((pw.room_x - 1) / 2);
        int8_t r_row = (int8_t)((pw.room_y - 1) / 2);

        if (!visited[r_row][r_col]) {
            visited[r_row][r_col] = true;
            grid->cells[pw.wall_y][pw.wall_x] = CELL_EMPTY;
            grid->cells[pw.room_y][pw.room_x] = CELL_EMPTY;

            for (int i = 0; i < 4; i++) {
                int8_t adj_col = (int8_t)(r_col + d_col[i]);
                int8_t adj_row = (int8_t)(r_row + d_row[i]);

                if (adj_col >= 0 && adj_col < ROOM_COLS && adj_row >= 0 && adj_row < ROOM_ROWS) {
                    if (!visited[adj_row][adj_col] && frontier_count < (TOTAL_ROOMS * 4)) {
                        frontier[frontier_count].wall_x = (int8_t)(1 + 2 * r_col + d_col[i]);
                        frontier[frontier_count].wall_y = (int8_t)(1 + 2 * r_row + d_row[i]);
                        frontier[frontier_count].room_x = (int8_t)(1 + 2 * adj_col);
                        frontier[frontier_count].room_y = (int8_t)(1 + 2 * adj_row);
                        frontier_count++;
                    }
                }
            }
        }
    }

    grid_set_start(grid, 1, 1);
    grid_set_goal(grid, (int8_t)(1 + 2 * (ROOM_COLS - 1)), (int8_t)(1 + 2 * (ROOM_ROWS - 1)));
    enclose_borders(grid);
}

typedef struct {
    int8_t wall_x;
    int8_t wall_y;
    uint8_t room1;
    uint8_t room2;
} kruskal_edge_t;

static uint8_t dsu_find(uint8_t parent[], uint8_t i)
{
    while (i != parent[i]) {
        parent[i] = parent[parent[i]];
        i = parent[i];
    }
    return i;
}

static void dsu_union(uint8_t parent[], uint8_t rank[], uint8_t root1, uint8_t root2)
{
    if (rank[root1] < rank[root2]) {
        parent[root1] = root2;
    } else if (rank[root1] > rank[root2]) {
        parent[root2] = root1;
    } else {
        parent[root2] = root1;
        rank[root1]++;
    }
}

void maze_generate_kruskals(grid_t *grid)
{
    if (grid == NULL) {
        return;
    }
    fill_grid_walls(grid);

    for (int8_t r = 0; r < ROOM_ROWS; r++) {
        for (int8_t c = 0; c < ROOM_COLS; c++) {
            grid->cells[1 + 2 * r][1 + 2 * c] = CELL_EMPTY;
        }
    }

    uint8_t parent[TOTAL_ROOMS];
    uint8_t rank[TOTAL_ROOMS];
    for (uint8_t i = 0; i < TOTAL_ROOMS; i++) {
        parent[i] = i;
        rank[i] = 0;
    }

    static kruskal_edge_t edges[(ROOM_COLS - 1) * ROOM_ROWS + ROOM_COLS * (ROOM_ROWS - 1)];
    uint16_t num_edges = 0;

    for (int8_t r = 0; r < ROOM_ROWS; r++) {
        for (int8_t c = 0; c < ROOM_COLS - 1; c++) {
            edges[num_edges].wall_x = (int8_t)(2 + 2 * c);
            edges[num_edges].wall_y = (int8_t)(1 + 2 * r);
            edges[num_edges].room1 = (uint8_t)(r * ROOM_COLS + c);
            edges[num_edges].room2 = (uint8_t)(r * ROOM_COLS + (c + 1));
            num_edges++;
        }
    }

    for (int8_t r = 0; r < ROOM_ROWS - 1; r++) {
        for (int8_t c = 0; c < ROOM_COLS; c++) {
            edges[num_edges].wall_x = (int8_t)(1 + 2 * c);
            edges[num_edges].wall_y = (int8_t)(2 + 2 * r);
            edges[num_edges].room1 = (uint8_t)(r * ROOM_COLS + c);
            edges[num_edges].room2 = (uint8_t)((r + 1) * ROOM_COLS + c);
            num_edges++;
        }
    }

    for (uint16_t i = num_edges - 1; i > 0; i--) {
        uint16_t j = (uint16_t)(maze_rand() % (i + 1));
        kruskal_edge_t tmp = edges[i];
        edges[i] = edges[j];
        edges[j] = tmp;
    }

    for (uint16_t i = 0; i < num_edges; i++) {
        uint8_t root1 = dsu_find(parent, edges[i].room1);
        uint8_t root2 = dsu_find(parent, edges[i].room2);

        if (root1 != root2) {
            dsu_union(parent, rank, root1, root2);
            grid->cells[edges[i].wall_y][edges[i].wall_x] = CELL_EMPTY;
        }
    }

    grid_set_start(grid, 1, 1);
    grid_set_goal(grid, (int8_t)(1 + 2 * (ROOM_COLS - 1)), (int8_t)(1 + 2 * (ROOM_ROWS - 1)));
    enclose_borders(grid);
}

static void divide_recursive(grid_t *grid, int8_t x1, int8_t y1, int8_t x2, int8_t y2)
{
    if ((x2 - x1) < 2 || (y2 - y1) < 2) {
        return;
    }

    bool horizontal;
    if ((x2 - x1) > (y2 - y1)) {
        horizontal = false;
    } else if ((y2 - y1) > (x2 - x1)) {
        horizontal = true;
    } else {
        horizontal = ((maze_rand() % 2) == 0);
    }

    if (horizontal) {
        int8_t num_cuts = (int8_t)((y2 - y1) / 2);
        int8_t wy = (int8_t)(y1 + 1 + 2 * (maze_rand() % (uint32_t)num_cuts));

        for (int8_t x = (int8_t)(x1 - 1); x <= (int8_t)(x2 + 1); x++) {
            grid->cells[wy][x] = CELL_WALL;
        }

        int8_t num_holes = (int8_t)(((x2 - x1) / 2) + 1);
        int8_t hx = (int8_t)(x1 + 2 * (maze_rand() % (uint32_t)num_holes));
        grid->cells[wy][hx] = CELL_EMPTY;

        divide_recursive(grid, x1, y1, x2, (int8_t)(wy - 1));
        divide_recursive(grid, x1, (int8_t)(wy + 1), x2, y2);
    } else {
        int8_t num_cuts = (int8_t)((x2 - x1) / 2);
        int8_t wx = (int8_t)(x1 + 1 + 2 * (maze_rand() % (uint32_t)num_cuts));

        for (int8_t y = (int8_t)(y1 - 1); y <= (int8_t)(y2 + 1); y++) {
            grid->cells[y][wx] = CELL_WALL;
        }

        int8_t num_holes = (int8_t)(((y2 - y1) / 2) + 1);
        int8_t hy = (int8_t)(y1 + 2 * (maze_rand() % (uint32_t)num_holes));
        grid->cells[hy][wx] = CELL_EMPTY;

        divide_recursive(grid, x1, y1, (int8_t)(wx - 1), y2);
        divide_recursive(grid, (int8_t)(wx + 1), y1, x2, y2);
    }
}

void maze_generate_recursive_division(grid_t *grid)
{
    if (grid == NULL) {
        return;
    }
    grid_clear_all(grid);
    enclose_borders(grid);

    for (int8_t y = 0; y < GRID_HEIGHT; y++) {
        grid->cells[y][30] = CELL_WALL;
    }
    for (int8_t x = 0; x < GRID_WIDTH; x++) {
        grid->cells[18][x] = CELL_WALL;
    }

    divide_recursive(grid, 1, 1, (int8_t)(1 + 2 * (ROOM_COLS - 1)), (int8_t)(1 + 2 * (ROOM_ROWS - 1)));

    grid_set_start(grid, 1, 1);
    grid_set_goal(grid, (int8_t)(1 + 2 * (ROOM_COLS - 1)), (int8_t)(1 + 2 * (ROOM_ROWS - 1)));
    enclose_borders(grid);
}

void maze_generate_clear(grid_t *grid)
{
    if (grid == NULL) {
        return;
    }
    grid_clear_walls(grid);
}

void maze_generate(grid_t *grid, maze_type_t type)
{
    if (grid == NULL) {
        return;
    }
    switch (type) {
    case MAZE_PRIMS:
        maze_generate_prims(grid);
        break;
    case MAZE_KRUSKALS:
        maze_generate_kruskals(grid);
        break;
    case MAZE_RECURSIVE_DIVISION:
        maze_generate_recursive_division(grid);
        break;
    case MAZE_CLEAR:
        maze_generate_clear(grid);
        break;
    default:
        maze_generate_prims(grid);
        break;
    }
}
