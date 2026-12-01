#ifndef PATHFIND_INPUT_CE_H
#define PATHFIND_INPUT_CE_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    bool up;
    bool down;
    bool left;
    bool right;
    bool toggle_wall;
    bool move_marker;
    bool cycle_alg;
    bool cycle_heur;
    bool trigger_maze;
    bool toggle_mode;
    bool toggle_style;
    bool toggle_help;
    bool run_search;
    bool clear_search;
    bool exit_app;
    bool any_key;
} input_events_t;

void input_ce_init(void);
void input_ce_cleanup(void);
/* Returns false if the keypad scan times out. */
bool input_ce_scan(input_events_t *events);

#endif /* PATHFIND_INPUT_CE_H */
