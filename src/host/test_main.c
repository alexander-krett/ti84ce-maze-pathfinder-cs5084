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

static void test_minheap_push_duplicate(void)
{
    min_heap_t heap;
    heap_init(&heap);

    heap_push(&heap, 5, 100);
    bool ok_higher = heap_push(&heap, 5, 150);
    TEST_ASSERT(!ok_higher, "Pushing existing node with higher key must return false");
    TEST_ASSERT(heap_size(&heap) == 1, "Heap size should remain 1");

    bool ok_lower = heap_push(&heap, 5, 40);
    TEST_ASSERT(ok_lower, "Pushing existing node with lower key must decrease key and return true");
    TEST_ASSERT(heap_size(&heap) == 1, "Heap size should remain 1");

    uint16_t node;
    uint32_t key;
    heap_pop_min(&heap, &node, &key);
    TEST_ASSERT(node == 5 && key == 40, "Node 5 should have updated key 40");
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

    /* Decreasing key of existing node in full heap must succeed */
    bool decrease_in_full = heap_push(&heap, 0, 0);
    TEST_ASSERT(decrease_in_full, "Decreasing key of existing node in full heap must succeed");
    TEST_ASSERT(heap_size(&heap) == HEAP_CAPACITY, "Heap size must remain at capacity");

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

    /* Out of bounds checks */
    TEST_ASSERT(!grid_is_valid(-1, 0), "Negative x should be invalid");
    TEST_ASSERT(!grid_is_valid(0, -1), "Negative y should be invalid");
    TEST_ASSERT(!grid_is_valid(GRID_WIDTH, 0), "x >= GRID_WIDTH should be invalid");
    TEST_ASSERT(!grid_is_valid(0, GRID_HEIGHT), "y >= GRID_HEIGHT should be invalid");

    /* Start and goal boundary guards */
    TEST_ASSERT(!grid_set_start(&grid, grid.goal.x, grid.goal.y), "Setting start on goal should fail");
    TEST_ASSERT(!grid_set_goal(&grid, grid.start.x, grid.start.y), "Setting goal on start should fail");
    TEST_ASSERT(!grid_set_start(&grid, -1, 5), "Setting start out of bounds should fail");
    TEST_ASSERT(!grid_set_goal(&grid, 5, GRID_HEIGHT), "Setting goal out of bounds should fail");

    /* Wall toggle on start or goal should have no effect */
    grid_toggle_wall(&grid, grid.start.x, grid.start.y);
    TEST_ASSERT(grid_get_cell(&grid, grid.start.x, grid.start.y) == CELL_START, "Start cell must not become a wall");
    grid_toggle_wall(&grid, grid.goal.x, grid.goal.y);
    TEST_ASSERT(grid_get_cell(&grid, grid.goal.x, grid.goal.y) == CELL_GOAL, "Goal cell must not become a wall");
}

static void test_maze_boundary_and_connectivity(void)
{
    grid_t grid;
    grid_init(&grid);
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

    /* Open Grid / MAZE_CLEAR test across 50 seeds */
    for (uint32_t seed = 251; seed <= 300; seed++) {
        maze_set_seed(seed);
        maze_generate(&grid, MAZE_CLEAR);

        for (int8_t y = 0; y < GRID_HEIGHT; y++) {
            for (int8_t x = 0; x < GRID_WIDTH; x++) {
                cell_state_t st = grid_get_cell(&grid, x, y);
                if (x == grid.start.x && y == grid.start.y) {
                    TEST_ASSERT(st == CELL_START, "Start cell must remain start");
                } else if (x == grid.goal.x && y == grid.goal.y) {
                    TEST_ASSERT(st == CELL_GOAL, "Goal cell must remain goal");
                } else {
                    TEST_ASSERT(st == CELL_EMPTY, "Cleared maze cells must be empty");
                }
            }
        }

        pathfind_init(&ctx, &grid, ALG_ASTAR, HEURISTIC_MANHATTAN);
        search_status_t status = pathfind_solve(&ctx, &grid);
        TEST_ASSERT(status == SEARCH_FOUND, "Cleared grid must connect start to goal");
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

        /* Solve with BFS */
        pathfind_context_t ctx_bfs;
        pathfind_init(&ctx_bfs, &grid, ALG_BFS, HEURISTIC_MANHATTAN);
        pathfind_solve(&ctx_bfs, &grid);

        /* Solve with A* Manhattan on the identical obstacles */
        pathfind_init(&ctx_astar, &grid, ALG_ASTAR, HEURISTIC_MANHATTAN);
        pathfind_solve(&ctx_astar, &grid);

        /* Solve with A* Euclidean */
        pathfind_context_t ctx_astar_eucl;
        pathfind_init(&ctx_astar_eucl, &grid, ALG_ASTAR, HEURISTIC_EUCLIDEAN);
        pathfind_solve(&ctx_astar_eucl, &grid);

        /* Solve with A* Chebyshev */
        pathfind_context_t ctx_astar_cheb;
        pathfind_init(&ctx_astar_cheb, &grid, ALG_ASTAR, HEURISTIC_CHEBYSHEV);
        pathfind_solve(&ctx_astar_cheb, &grid);

        /* Solve with A* Octile */
        pathfind_context_t ctx_astar_octile;
        pathfind_init(&ctx_astar_octile, &grid, ALG_ASTAR, HEURISTIC_OCTILE);
        pathfind_solve(&ctx_astar_octile, &grid);

        TEST_ASSERT(ctx_dijkstra.stats.path_found == ctx_astar.stats.path_found,
                    "Dijkstra and A* must agree on whether a path exists");
        TEST_ASSERT(ctx_bfs.stats.path_found == ctx_dijkstra.stats.path_found,
                    "BFS and Dijkstra must agree on whether a path exists");

        if (ctx_dijkstra.stats.path_found) {
            tested_solvable_cases++;
            TEST_ASSERT(ctx_astar.stats.path_length == ctx_dijkstra.stats.path_length,
                        "A* with Manhattan heuristic must produce the exact same optimal path length as Dijkstra");
            TEST_ASSERT(ctx_bfs.stats.path_length == ctx_dijkstra.stats.path_length,
                        "BFS must produce the exact same optimal path length as Dijkstra");
            TEST_ASSERT(ctx_astar_eucl.stats.path_length == ctx_dijkstra.stats.path_length,
                        "A* Euclidean must produce optimal path length");
            TEST_ASSERT(ctx_astar_cheb.stats.path_length == ctx_dijkstra.stats.path_length,
                        "A* Chebyshev must produce optimal path length");
            TEST_ASSERT(ctx_astar_octile.stats.path_length == ctx_dijkstra.stats.path_length,
                        "A* Octile must produce optimal path length");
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
            uint32_t h_octile = pathfind_compute_heuristic(HEURISTIC_OCTILE, p, goal);

            TEST_ASSERT(h_manhattan == true_manhattan, "Manhattan heuristic must equal exact grid distance");
            TEST_ASSERT(h_euclidean <= true_manhattan, "Euclidean heuristic must be admissible (<= true distance)");
            TEST_ASSERT(h_chebyshev <= true_manhattan, "Chebyshev heuristic must be admissible (<= true distance)");
            TEST_ASSERT(h_octile <= true_manhattan, "Octile heuristic must be admissible (<= true distance)");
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

    algorithm_t algorithms[5] = {ALG_ASTAR, ALG_DIJKSTRA, ALG_GREEDY_BFS, ALG_BFS, ALG_DFS};
    for (int i = 0; i < 5; i++) {
        pathfind_init(&ctx, &grid, algorithms[i], HEURISTIC_MANHATTAN);
        search_status_t status = pathfind_solve(&ctx, &grid);

        TEST_ASSERT(status == SEARCH_EXHAUSTED, "Search must report exhausted when goal is blocked");
        TEST_ASSERT(!ctx.stats.path_found, "Path found must be false when goal is blocked");
        TEST_ASSERT(ctx.stats.path_length == 0, "Path length must be 0 when goal is blocked");
    }
}

static void test_step_by_step_execution(void)
{
    grid_t grid;
    grid_init(&grid);

    pathfind_context_t ctx;
    pathfind_init(&ctx, &grid, ALG_ASTAR, HEURISTIC_MANHATTAN);

    TEST_ASSERT(ctx.status == SEARCH_IN_PROGRESS, "Initial status must be SEARCH_IN_PROGRESS");
    TEST_ASSERT(ctx.stats.nodes_expanded == 0, "Initial nodes expanded must be 0");
    TEST_ASSERT(heap_size(&ctx.open_set) == 1, "Initial open set size must be 1");

    search_status_t st = SEARCH_IN_PROGRESS;
    uint32_t step_count = 0;
    while (st == SEARCH_IN_PROGRESS && step_count < GRID_NUM_CELLS) {
        st = pathfind_step(&ctx, &grid);
        step_count++;
    }

    TEST_ASSERT(st == SEARCH_FOUND, "Step-by-step execution must find the goal on empty grid");
    TEST_ASSERT(ctx.stats.path_found, "Stats path_found must be true");
    TEST_ASSERT(ctx.stats.nodes_expanded == step_count, "Nodes expanded must equal step count");
    TEST_ASSERT(ctx.stats.path_length > 0, "Path length must be positive");
}

static void test_bfs_fifo_order(void)
{
    grid_t grid;
    grid_init(&grid);
    grid_set_start(&grid, 10, 10);
    grid_set_goal(&grid, 25, 10);

    pathfind_context_t ctx;
    pathfind_init(&ctx, &grid, ALG_BFS, HEURISTIC_MANHATTAN);

    search_status_t st = pathfind_step(&ctx, &grid);
    TEST_ASSERT(st == SEARCH_IN_PROGRESS, "First BFS step must succeed");
    TEST_ASSERT(ctx.stats.nodes_expanded == 1, "Start node expanded");
    TEST_ASSERT(heap_size(&ctx.open_set) == 4, "Start should have 4 neighbors");

    uint32_t prev_key = 0;
    for (int i = 0; i < 4; i++) {
        uint16_t node;
        uint32_t key;
        bool ok = heap_pop_min(&ctx.open_set, &node, &key);
        TEST_ASSERT(ok, "Pop depth 1 neighbor");
        TEST_ASSERT(key > prev_key, "BFS sequence keys must be strictly increasing");
        prev_key = key;
    }
}

static void test_start_equals_goal(void)
{
    grid_t grid;
    grid_init(&grid);

    pathfind_context_t ctx;
    pathfind_init(&ctx, &grid, ALG_ASTAR, HEURISTIC_MANHATTAN);
    ctx.goal_idx = ctx.start_idx;

    search_status_t st = pathfind_solve(&ctx, &grid);
    TEST_ASSERT(st == SEARCH_FOUND, "When start equals goal, search must find goal immediately");
    TEST_ASSERT(ctx.stats.path_found, "Path found must be true");
    TEST_ASSERT(ctx.stats.path_length == 0, "Path length must be 0 when start equals goal");
}

static void test_null_safety(void)
{
    grid_init(NULL);
    grid_clear_all(NULL);
    grid_clear_walls(NULL);
    grid_clear_search(NULL);
    TEST_ASSERT(!grid_is_passable(NULL, 0, 0), "grid_is_passable with NULL grid should return false");
    TEST_ASSERT(grid_get_cell(NULL, 0, 0) == CELL_WALL, "grid_get_cell with NULL grid should return CELL_WALL");
    grid_set_cell(NULL, 0, 0, CELL_WALL);
    grid_toggle_wall(NULL, 0, 0);
    TEST_ASSERT(!grid_set_start(NULL, 0, 0), "grid_set_start with NULL grid should return false");
    TEST_ASSERT(!grid_set_goal(NULL, 0, 0), "grid_set_goal with NULL grid should return false");
    point_t nbs[4];
    TEST_ASSERT(grid_get_neighbors(NULL, 0, 0, NULL) == 0, "grid_get_neighbors with NULL should return 0");
    TEST_ASSERT(grid_get_neighbors(NULL, 0, 0, nbs) == 2, "grid_get_neighbors valid on NULL grid struct");

    heap_init(NULL);
    TEST_ASSERT(!heap_push(NULL, 0, 0), "heap_push on NULL heap should fail");
    TEST_ASSERT(!heap_pop_min(NULL, NULL, NULL), "heap_pop_min on NULL heap should fail");
    TEST_ASSERT(!heap_decrease_key(NULL, 0, 0), "heap_decrease_key on NULL heap should fail");
    TEST_ASSERT(!heap_contains(NULL, 0), "heap_contains on NULL heap should return false");
    TEST_ASSERT(heap_is_empty(NULL), "heap_is_empty on NULL heap should return true");
    TEST_ASSERT(heap_size(NULL) == 0, "heap_size on NULL heap should return 0");

    grid_t grid;
    grid_init(&grid);
    pathfind_context_t ctx;
    pathfind_init(NULL, &grid, ALG_ASTAR, HEURISTIC_MANHATTAN);
    pathfind_init(&ctx, NULL, ALG_ASTAR, HEURISTIC_MANHATTAN);
    TEST_ASSERT(pathfind_step(NULL, &grid) == SEARCH_EXHAUSTED, "pathfind_step on NULL ctx should return SEARCH_EXHAUSTED");
    TEST_ASSERT(pathfind_step(&ctx, NULL) == SEARCH_EXHAUSTED, "pathfind_step on NULL grid should return SEARCH_EXHAUSTED");
    TEST_ASSERT(pathfind_solve(NULL, &grid) == SEARCH_EXHAUSTED, "pathfind_solve on NULL ctx should return SEARCH_EXHAUSTED");
    TEST_ASSERT(pathfind_solve(&ctx, NULL) == SEARCH_EXHAUSTED, "pathfind_solve on NULL grid should return SEARCH_EXHAUSTED");

    maze_generate(NULL, MAZE_PRIMS);
    maze_generate_prims(NULL);
    maze_generate_kruskals(NULL);
    maze_generate_recursive_division(NULL);
    maze_generate_clear(NULL);
}

static void test_dfs_lifo_and_validity(void)
{
    grid_t grid;
    grid_init(&grid);
    grid_set_start(&grid, 10, 10);
    grid_set_goal(&grid, 25, 10);

    pathfind_context_t ctx;
    pathfind_init(&ctx, &grid, ALG_DFS, HEURISTIC_MANHATTAN);

    search_status_t st = pathfind_step(&ctx, &grid);
    TEST_ASSERT(st == SEARCH_IN_PROGRESS, "First DFS step must succeed");
    TEST_ASSERT(heap_size(&ctx.open_set) == 4, "Start should have 4 neighbors");

    uint32_t prev_key = 0;
    for (int i = 0; i < 4; i++) {
        uint16_t node;
        uint32_t key;
        bool ok = heap_pop_min(&ctx.open_set, &node, &key);
        TEST_ASSERT(ok, "Pop DFS neighbor");
        TEST_ASSERT(key > prev_key, "Last-pushed DFS neighbor (smallest key) must pop first");
        prev_key = key;
    }

    maze_generate(&grid, MAZE_KRUSKALS);
    pathfind_init(&ctx, &grid, ALG_DFS, HEURISTIC_MANHATTAN);
    st = pathfind_solve(&ctx, &grid);
    TEST_ASSERT(st == SEARCH_FOUND, "DFS must find a path on connected Kruskal maze");
    TEST_ASSERT(ctx.stats.path_found, "DFS path_found must be true");
    TEST_ASSERT(ctx.stats.path_length > 0, "DFS path_length must be positive");
}

int main(void)
{
    printf("============================================================\n");
    printf("TI-84 Plus CE Pathfinding & Search Engine - Test Suite\n");
    printf("============================================================\n");

    test_minheap_basic_order();
    test_minheap_decrease_key();
    test_minheap_push_duplicate();
    test_minheap_capacity();
    test_grid_indexing_and_neighbors();
    test_maze_boundary_and_connectivity();
    test_pathfinding_optimality_dijkstra_vs_astar();
    test_heuristics_admissibility();
    test_greedy_bfs_characteristics();
    test_wall_trap_unreachable_goal();
    test_step_by_step_execution();
    test_bfs_fifo_order();
    test_dfs_lifo_and_validity();
    test_start_equals_goal();
    test_null_safety();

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

