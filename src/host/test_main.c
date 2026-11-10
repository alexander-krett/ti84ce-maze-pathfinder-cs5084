#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <assert.h>

#include "types.h"
#include "grid.h"
#include "minheap.h"
#include "pathfind.h"
#include "maze.h"

static int total_assertions = 0;
static int failed_assertions = 0;

#define TEST_ASSERT(cond, msg) do { \
    total_assertions++; \
    if (!(cond)) { \
        failed_assertions++; \
        fprintf(stderr, "  FAIL: %s (line %d): %s\n", __func__, __LINE__, msg); \
    } \
} while (0)

static void test_minheap_basic_order(void)
{
    min_heap_t heap;
    heap_init(&heap);

    TEST_ASSERT(heap_is_empty(&heap), "Heap should be empty upon init");
    TEST_ASSERT(heap_size(&heap) == 0, "Heap size should be 0");

    uint16_t node_out;
    uint32_t key_out;
    TEST_ASSERT(!heap_pop_min(&heap, &node_out, &key_out), "Popping empty heap should fail");

    /* Insert pseudo-random keys */
    uint32_t keys[20] = {84, 12, 99, 3, 45, 1, 77, 23, 105, 18,
                         50, 6, 88, 33, 19, 72, 4, 61, 9, 30};
    for (uint16_t i = 0; i < 20; i++) {
        bool ok = heap_push(&heap, i, keys[i]);
        TEST_ASSERT(ok, "Pushing element should succeed");
        TEST_ASSERT(heap_contains(&heap, i), "Heap should contain inserted node");
    }

    TEST_ASSERT(heap_size(&heap) == 20, "Heap size should be 20");

    uint32_t prev_key = 0;
    for (uint16_t i = 0; i < 20; i++) {
        bool ok = heap_pop_min(&heap, &node_out, &key_out);
        TEST_ASSERT(ok, "Pop min should succeed");
        TEST_ASSERT(key_out >= prev_key, "Extracted keys must be in non-decreasing order");
        TEST_ASSERT(!heap_contains(&heap, node_out), "Popped node should no longer be in heap");
        prev_key = key_out;
    }

    TEST_ASSERT(heap_is_empty(&heap), "Heap should be empty after extracting all elements");
}

static void test_minheap_decrease_key(void)
{
    min_heap_t heap;
    heap_init(&heap);

    heap_push(&heap, 10, 100);
    heap_push(&heap, 20, 200);
    heap_push(&heap, 30, 300);
    heap_push(&heap, 40, 400);

    /* Decrease key of node 40 from 400 to 50 (should now become root) */
    bool ok = heap_decrease_key(&heap, 40, 50);
    TEST_ASSERT(ok, "Decrease key should succeed for valid node and smaller key");

    /* Attempt invalid decrease key (larger key) */
    bool bad_decrease = heap_decrease_key(&heap, 40, 60);
    TEST_ASSERT(!bad_decrease, "Decrease key with larger key should fail");

    /* Attempt decrease key on non-existent node */
    bool bad_node = heap_decrease_key(&heap, 50, 10);
    TEST_ASSERT(!bad_node, "Decrease key on absent node should fail");

    uint16_t min_node;
    uint32_t min_key;
    heap_pop_min(&heap, &min_node, &min_key);
    TEST_ASSERT(min_node == 40 && min_key == 50, "Node 40 should be extracted first with key 50");

    heap_pop_min(&heap, &min_node, &min_key);
    TEST_ASSERT(min_node == 10 && min_key == 100, "Node 10 should be extracted second with key 100");
}

static void test_minheap_capacity(void)
{
    min_heap_t heap;
    heap_init(&heap);

    for (uint16_t i = 0; i < HEAP_CAPACITY; i++) {
        bool ok = heap_push(&heap, i, (uint32_t)(HEAP_CAPACITY - i));
        TEST_ASSERT(ok, "Push within capacity should succeed");
    }
    TEST_ASSERT(heap_size(&heap) == HEAP_CAPACITY, "Heap size should match HEAP_CAPACITY");

    /* Exceed capacity with invalid node index */
    bool over_push = heap_push(&heap, HEAP_CAPACITY, 1);
    TEST_ASSERT(!over_push, "Push beyond capacity should fail safely");
}

static void test_grid_indexing_and_neighbors(void)
{
    grid_t grid;
    grid_init(&grid);

    for (int8_t y = 0; y < GRID_HEIGHT; y++) {
        for (int8_t x = 0; x < GRID_WIDTH; x++) {
            uint16_t idx = grid_point_to_index(x, y);
            point_t p = grid_index_to_point(idx);
            TEST_ASSERT(p.x == x && p.y == y, "Grid point to index round trip must match");
        }
    }

    point_t neighbors[4];

    /* Corner cell (0, 0) has 2 neighbors */
    uint8_t count = grid_get_neighbors(&grid, 0, 0, neighbors);
    TEST_ASSERT(count == 2, "Corner cell should have 2 neighbors");

    /* Edge cell (5, 0) has 3 neighbors */
    count = grid_get_neighbors(&grid, 5, 0, neighbors);
    TEST_ASSERT(count == 3, "Edge cell should have 3 neighbors");

    /* Interior cell (5, 5) has 4 neighbors */
    count = grid_get_neighbors(&grid, 5, 5, neighbors);
    TEST_ASSERT(count == 4, "Interior cell should have 4 neighbors");
}

static void test_maze_boundary_and_connectivity(void)
{
    grid_t grid;
    pathfind_context_t ctx;

    /* Prim's maze test across 50 seeds */
    for (uint32_t seed = 1; seed <= 50; seed++) {
        maze_set_seed(seed);
        maze_generate_prims(&grid);

        /* Check borders */
        for (int8_t x = 0; x < GRID_WIDTH; x++) {
            TEST_ASSERT(grid.cells[0][x] == CELL_WALL, "Prim's top border must be solid wall");
            TEST_ASSERT(grid.cells[GRID_HEIGHT - 1][x] == CELL_WALL, "Prim's bottom border must be solid wall");
        }
        for (int8_t y = 0; y < GRID_HEIGHT; y++) {
            TEST_ASSERT(grid.cells[y][0] == CELL_WALL, "Prim's left border must be solid wall");
            TEST_ASSERT(grid.cells[y][GRID_WIDTH - 1] == CELL_WALL, "Prim's right border must be solid wall");
        }

        /* Check start and goal connectivity */
        pathfind_init(&ctx, &grid, ALG_ASTAR, HEURISTIC_MANHATTAN);
        search_status_t status = pathfind_solve(&ctx, &grid);
        TEST_ASSERT(status == SEARCH_FOUND, "Prim's maze must connect start to goal in 100% of runs");
        TEST_ASSERT(ctx.stats.path_found, "Stats path_found must be true");
        TEST_ASSERT(ctx.stats.path_length > 0, "Path length must be positive");
    }

    /* Kruskal's maze test across 50 seeds */
    for (uint32_t seed = 101; seed <= 150; seed++) {
        maze_set_seed(seed);
        maze_generate_kruskals(&grid);

        for (int8_t x = 0; x < GRID_WIDTH; x++) {
            TEST_ASSERT(grid.cells[0][x] == CELL_WALL, "Kruskal's top border must be solid wall");
            TEST_ASSERT(grid.cells[GRID_HEIGHT - 1][x] == CELL_WALL, "Kruskal's bottom border must be solid wall");
        }
        for (int8_t y = 0; y < GRID_HEIGHT; y++) {
            TEST_ASSERT(grid.cells[y][0] == CELL_WALL, "Kruskal's left border must be solid wall");
            TEST_ASSERT(grid.cells[y][GRID_WIDTH - 1] == CELL_WALL, "Kruskal's right border must be solid wall");
        }

        pathfind_init(&ctx, &grid, ALG_ASTAR, HEURISTIC_MANHATTAN);
        search_status_t status = pathfind_solve(&ctx, &grid);
        TEST_ASSERT(status == SEARCH_FOUND, "Kruskal's maze must connect start to goal in 100% of runs");
        TEST_ASSERT(ctx.stats.path_found, "Stats path_found must be true");
    }

    /* Recursive Division maze test across 50 seeds */
    for (uint32_t seed = 201; seed <= 250; seed++) {
        maze_set_seed(seed);
        maze_generate_recursive_division(&grid);

        for (int8_t x = 0; x < GRID_WIDTH; x++) {
            TEST_ASSERT(grid.cells[0][x] == CELL_WALL, "RecDiv top border must be solid wall");
            TEST_ASSERT(grid.cells[GRID_HEIGHT - 1][x] == CELL_WALL, "RecDiv bottom border must be solid wall");
        }
        for (int8_t y = 0; y < GRID_HEIGHT; y++) {
            TEST_ASSERT(grid.cells[y][0] == CELL_WALL, "RecDiv left border must be solid wall");
            TEST_ASSERT(grid.cells[y][GRID_WIDTH - 1] == CELL_WALL, "RecDiv right border must be solid wall");
        }

        pathfind_init(&ctx, &grid, ALG_ASTAR, HEURISTIC_MANHATTAN);
        search_status_t status = pathfind_solve(&ctx, &grid);
        TEST_ASSERT(status == SEARCH_FOUND, "RecDiv maze must connect start to goal in 100% of runs");
        TEST_ASSERT(ctx.stats.path_found, "Stats path_found must be true");
    }
}

static void test_pathfinding_optimality_dijkstra_vs_astar(void)
{
    grid_t grid;
    pathfind_context_t ctx_dijkstra;
    pathfind_context_t ctx_astar;

    int tested_solvable_cases = 0;

    for (uint32_t seed = 300; seed < 350; seed++) {
        grid_init(&grid);
        maze_set_seed(seed);

        /* Generate random obstacles with ~20% density */
        for (int8_t y = 1; y < GRID_HEIGHT - 1; y++) {
            for (int8_t x = 1; x < GRID_WIDTH - 1; x++) {
                if ((x == grid.start.x && y == grid.start.y) ||
                    (x == grid.goal.x && y == grid.goal.y)) {
                    continue;
                }
                if ((maze_rand() % 100) < 20) {
                    grid_set_cell(&grid, x, y, CELL_WALL);
                }
            }
        }

        /* Solve with Dijkstra */
        pathfind_init(&ctx_dijkstra, &grid, ALG_DIJKSTRA, HEURISTIC_MANHATTAN);
        pathfind_solve(&ctx_dijkstra, &grid);

        /* Solve with A* Manhattan on the identical obstacles */
        pathfind_init(&ctx_astar, &grid, ALG_ASTAR, HEURISTIC_MANHATTAN);
        pathfind_solve(&ctx_astar, &grid);

        TEST_ASSERT(ctx_dijkstra.stats.path_found == ctx_astar.stats.path_found,
                    "Dijkstra and A* must agree on whether a path exists");

        if (ctx_dijkstra.stats.path_found) {
            tested_solvable_cases++;
            TEST_ASSERT(ctx_astar.stats.path_length == ctx_dijkstra.stats.path_length,
                        "A* with Manhattan heuristic must produce the exact same optimal path length as Dijkstra");
            TEST_ASSERT(ctx_astar.stats.nodes_expanded <= ctx_dijkstra.stats.nodes_expanded,
                        "A* must expand fewer or equal nodes compared to Dijkstra");

            /* Verify path contiguity */
            int16_t curr = ctx_astar.goal_idx;
            uint16_t steps = 0;
            while (curr != ctx_astar.start_idx && curr != -1 && steps < GRID_NUM_CELLS) {
                int16_t parent = ctx_astar.parent[curr];
                TEST_ASSERT(parent != -1, "Every cell along path must have a valid predecessor");

                point_t p1 = grid_index_to_point((uint16_t)curr);
                point_t p2 = grid_index_to_point((uint16_t)parent);
                int dist = abs(p1.x - p2.x) + abs(p1.y - p2.y);
                TEST_ASSERT(dist == 1, "Consecutive path cells must be orthogonal adjacent neighbors");

                curr = parent;
                steps++;
            }
            TEST_ASSERT(curr == ctx_astar.start_idx, "Backtracking must terminate at start node");
            TEST_ASSERT(steps == ctx_astar.stats.path_length, "Backtracked steps must match path_length");
        }
    }

    TEST_ASSERT(tested_solvable_cases > 20, "At least 20 random grids should be solvable");
}

static void test_heuristics_admissibility(void)
{
    point_t goal = {20, 15};

    for (int8_t y = 0; y < GRID_HEIGHT; y++) {
        for (int8_t x = 0; x < GRID_WIDTH; x++) {
            point_t p = {x, y};
            uint32_t true_manhattan = (uint32_t)(abs(p.x - goal.x) + abs(p.y - goal.y)) * STEP_COST;

            uint32_t h_manhattan = pathfind_compute_heuristic(HEURISTIC_MANHATTAN, p, goal);
            uint32_t h_euclidean = pathfind_compute_heuristic(HEURISTIC_EUCLIDEAN, p, goal);
            uint32_t h_chebyshev = pathfind_compute_heuristic(HEURISTIC_CHEBYSHEV, p, goal);

            TEST_ASSERT(h_manhattan == true_manhattan, "Manhattan heuristic must equal exact grid distance");
            TEST_ASSERT(h_euclidean <= true_manhattan, "Euclidean heuristic must be admissible (<= true distance)");
            TEST_ASSERT(h_chebyshev <= true_manhattan, "Chebyshev heuristic must be admissible (<= true distance)");
        }
    }
}

static void test_greedy_bfs_characteristics(void)
{
    grid_t grid;
    grid_init(&grid);

    /* Test on empty grid: Greedy BFS moves directly towards goal */
    pathfind_context_t ctx_dijkstra;
    pathfind_context_t ctx_astar;
    pathfind_context_t ctx_greedy;

    pathfind_init(&ctx_dijkstra, &grid, ALG_DIJKSTRA, HEURISTIC_MANHATTAN);
    pathfind_solve(&ctx_dijkstra, &grid);

    pathfind_init(&ctx_astar, &grid, ALG_ASTAR, HEURISTIC_MANHATTAN);
    pathfind_solve(&ctx_astar, &grid);

    pathfind_init(&ctx_greedy, &grid, ALG_GREEDY_BFS, HEURISTIC_MANHATTAN);
    pathfind_solve(&ctx_greedy, &grid);

    TEST_ASSERT(ctx_greedy.stats.path_found, "Greedy BFS must find path on open grid");
    TEST_ASSERT(ctx_greedy.stats.nodes_expanded <= ctx_astar.stats.nodes_expanded,
                "Greedy BFS expands fewer or equal nodes than A* on open grid");
    TEST_ASSERT(ctx_astar.stats.nodes_expanded < ctx_dijkstra.stats.nodes_expanded,
                "A* must expand strictly fewer nodes than Dijkstra on open grid");

    /* Test concave trap obstacle where Greedy BFS may take a suboptimal detour */
    grid_init(&grid);
    grid_set_start(&grid, 5, 10);
    grid_set_goal(&grid, 25, 10);

    /* Build a U-shaped wall facing left */
    for (int8_t y = 6; y <= 14; y++) {
        grid_set_cell(&grid, 18, y, CELL_WALL);
    }
    for (int8_t x = 12; x <= 18; x++) {
        grid_set_cell(&grid, x, 6, CELL_WALL);
        grid_set_cell(&grid, x, 14, CELL_WALL);
    }

    pathfind_init(&ctx_astar, &grid, ALG_ASTAR, HEURISTIC_MANHATTAN);
    pathfind_solve(&ctx_astar, &grid);

    pathfind_init(&ctx_greedy, &grid, ALG_GREEDY_BFS, HEURISTIC_MANHATTAN);
    pathfind_solve(&ctx_greedy, &grid);

    TEST_ASSERT(ctx_astar.stats.path_found, "A* must solve concave trap");
    TEST_ASSERT(ctx_greedy.stats.path_found, "Greedy BFS must solve concave trap");
    TEST_ASSERT(ctx_astar.stats.path_length <= ctx_greedy.stats.path_length,
                "A* path length must be less than or equal to Greedy BFS path length");
}

static void test_wall_trap_unreachable_goal(void)
{
    grid_t grid;
    grid_init(&grid);

    /* Enclose goal completely */
    int8_t gx = grid.goal.x;
    int8_t gy = grid.goal.y;
    grid_set_cell(&grid, (int8_t)(gx - 1), gy, CELL_WALL);
    grid_set_cell(&grid, (int8_t)(gx + 1), gy, CELL_WALL);
    grid_set_cell(&grid, gx, (int8_t)(gy - 1), CELL_WALL);
    grid_set_cell(&grid, gx, (int8_t)(gy + 1), CELL_WALL);

    pathfind_context_t ctx;

    algorithm_t algorithms[4] = {ALG_ASTAR, ALG_DIJKSTRA, ALG_GREEDY_BFS, ALG_BFS};
    for (int i = 0; i < 4; i++) {
        pathfind_init(&ctx, &grid, algorithms[i], HEURISTIC_MANHATTAN);
        search_status_t status = pathfind_solve(&ctx, &grid);

        TEST_ASSERT(status == SEARCH_EXHAUSTED, "Search must report exhausted when goal is blocked");
        TEST_ASSERT(!ctx.stats.path_found, "Path found must be false when goal is blocked");
        TEST_ASSERT(ctx.stats.path_length == 0, "Path length must be 0 when goal is blocked");
    }
}

int main(void)
{
    printf("============================================================\n");
    printf("TI-84 Plus CE Pathfinding & Search Engine - Test Suite\n");
    printf("============================================================\n");

    test_minheap_basic_order();
    test_minheap_decrease_key();
    test_minheap_capacity();
    test_grid_indexing_and_neighbors();
    test_maze_boundary_and_connectivity();
    test_pathfinding_optimality_dijkstra_vs_astar();
    test_heuristics_admissibility();
    test_greedy_bfs_characteristics();
    test_wall_trap_unreachable_goal();

    printf("\nTest Results:\n");
    printf("  Total assertions checked : %d\n", total_assertions);
    printf("  Failures                 : %d\n", failed_assertions);

    if (failed_assertions == 0) {
        printf("  ALL TESTS PASSED SUCCESSFULLY.\n");
        printf("============================================================\n");
        return 0;
    } else {
        printf("  SOME TESTS FAILED.\n");
        printf("============================================================\n");
        return 1;
    }
}
