#include "input_ce.h"

#if defined(__TARGET_84PCE__) || defined(__TI84PCE__) || defined(__eZ80__)
#include <time.h>

#define KEYPAD_CONTROL (*(volatile uint8_t *)0xF50000)
#define KEYPAD_ROWS    ((const volatile uint16_t *)0xF50010)
#define SCAN_MODE_MASK 3u
#define SCAN_SINGLE    2u

#define KEY_GRAPH  (1u << 0)
#define KEY_TRACE  (1u << 1)
#define KEY_ZOOM   (1u << 2)
#define KEY_WINDOW (1u << 3)
#define KEY_YEQU   (1u << 4)
#define KEY_2ND    (1u << 5)
#define KEY_MODE   (1u << 6)
#define KEY_DEL    (1u << 7)

#define KEY_ALPHA  (1u << 7)

#define KEY_PRGM   (1u << 6)

#define KEY_ENTER  (1u << 0)
#define KEY_CLEAR  (1u << 6)

#define KEY_DOWN   (1u << 0)
#define KEY_LEFT   (1u << 1)
#define KEY_RIGHT  (1u << 2)
#define KEY_UP     (1u << 3)

#define REPEAT_DELAY 10
#define REPEAT_RATE  3

static uint8_t saved_control;
static uint8_t prev_d1;
static uint8_t prev_d2;
static uint8_t prev_d3;
static uint8_t prev_d4;
static uint8_t prev_d5;
static uint8_t prev_d6;
static uint8_t prev_d7;
static uint8_t hold_up;
static uint8_t hold_down;
static uint8_t hold_left;
static uint8_t hold_right;

void input_ce_init(void)
{
    saved_control = KEYPAD_CONTROL;
    prev_d1 = 0;
    prev_d2 = 0;
    prev_d3 = 0;
    prev_d4 = 0;
    prev_d5 = 0;
    /* The Enter key can still be held when TI-OS launches the program. */
    prev_d6 = KEY_ENTER;
    prev_d7 = 0;
    hold_up = 0;
    hold_down = 0;
    hold_left = 0;
    hold_right = 0;
}

void input_ce_cleanup(void)
{
    KEYPAD_CONTROL = saved_control;
}

static bool check_repeat(bool is_down, uint8_t *counter)
{
    if (!is_down) {
        *counter = 0;
        return false;
    }
    if (*counter == 0) {
        *counter = 1;
        return true;
    }
    (*counter)++;
    if (*counter >= REPEAT_DELAY) {
        *counter = REPEAT_DELAY - REPEAT_RATE;
        return true;
    }
    return false;
}

bool input_ce_scan(input_events_t *events)
{
    uint32_t start = (uint32_t)clock();
    KEYPAD_CONTROL = (saved_control & ~SCAN_MODE_MASK) | SCAN_SINGLE;
    while (KEYPAD_CONTROL & SCAN_MODE_MASK) {
        if ((uint32_t)clock() - start >= CLOCKS_PER_SEC / 20) {
            return false;
        }
    }

    uint8_t d1 = (uint8_t)KEYPAD_ROWS[1];
    uint8_t d2 = (uint8_t)KEYPAD_ROWS[2];
    uint8_t d3 = (uint8_t)KEYPAD_ROWS[3];
    uint8_t d4 = (uint8_t)KEYPAD_ROWS[4];
    uint8_t d5 = (uint8_t)KEYPAD_ROWS[5];
    uint8_t d6 = (uint8_t)KEYPAD_ROWS[6];
    uint8_t d7 = (uint8_t)KEYPAD_ROWS[7];

    events->up    = check_repeat(d7 & KEY_UP, &hold_up);
    events->down  = check_repeat(d7 & KEY_DOWN, &hold_down);
    events->left  = check_repeat(d7 & KEY_LEFT, &hold_left);
    events->right = check_repeat(d7 & KEY_RIGHT, &hold_right);

    uint8_t pressed_d1 = d1 & ~prev_d1;
    uint8_t pressed_d2 = d2 & ~prev_d2;
    uint8_t pressed_d3 = d3 & ~prev_d3;
    uint8_t pressed_d4 = d4 & ~prev_d4;
    uint8_t pressed_d5 = d5 & ~prev_d5;
    uint8_t pressed_d6 = d6 & ~prev_d6;
    uint8_t pressed_d7 = d7 & ~prev_d7;

    events->toggle_wall = (pressed_d1 & KEY_2ND) || (pressed_d6 & KEY_ENTER);
    events->move_marker = (pressed_d2 & KEY_ALPHA) != 0;
    events->cycle_alg = (pressed_d1 & KEY_YEQU) != 0;
    events->cycle_heur = (pressed_d1 & KEY_WINDOW) != 0;
    events->trigger_maze = (pressed_d1 & KEY_ZOOM) != 0;
    events->toggle_mode = (pressed_d1 & KEY_TRACE) != 0;
    events->toggle_style = (pressed_d1 & KEY_DEL) != 0;
    events->toggle_help = (pressed_d4 & KEY_PRGM) != 0;
    events->run_search = (pressed_d1 & KEY_GRAPH) != 0;
    events->clear_search = (pressed_d6 & KEY_CLEAR) != 0;
    events->exit_app = (pressed_d1 & KEY_MODE) != 0;
    events->any_key = (pressed_d1 | pressed_d2 | pressed_d3 | pressed_d4 |
                       pressed_d5 | pressed_d6 | pressed_d7) != 0;

    prev_d1 = d1;
    prev_d2 = d2;
    prev_d3 = d3;
    prev_d4 = d4;
    prev_d5 = d5;
    prev_d6 = d6;
    prev_d7 = d7;
    return true;
}

#else

void input_ce_init(void) {}
void input_ce_cleanup(void) {}

bool input_ce_scan(input_events_t *events)
{
    *events = (input_events_t){0};
    return true;
}

#endif
