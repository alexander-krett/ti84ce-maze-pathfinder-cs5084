#include "input_ce.h"

#if defined(__TARGET_84PCE__) || defined(__TI84PCE__) || defined(__eZ80__)
#include <keypadc.h>

#ifndef kb_Yequ
#define kb_Yequ   (1 << 0)
#endif
#ifndef kb_Window
#define kb_Window (1 << 1)
#endif
#ifndef kb_Zoom
#define kb_Zoom   (1 << 2)
#endif
#ifndef kb_Trace
#define kb_Trace  (1 << 3)
#endif
#ifndef kb_Graph
#define kb_Graph  (1 << 4)
#endif
#ifndef kb_2nd
#define kb_2nd    (1 << 5)
#endif
#ifndef kb_Mode
#define kb_Mode   (1 << 6)
#endif
#ifndef kb_Alpha
#define kb_Alpha  (1 << 7)
#endif
#ifndef kb_Enter
#define kb_Enter  (1 << 0)
#endif
#ifndef kb_Clear
#define kb_Clear  (1 << 6)
#endif
#ifndef kb_Down
#define kb_Down   (1 << 0)
#endif
#ifndef kb_Left
#define kb_Left   (1 << 1)
#endif
#ifndef kb_Right
#define kb_Right  (1 << 2)
#endif
#ifndef kb_Up
#define kb_Up     (1 << 3)
#endif

#define REPEAT_DELAY 10
#define REPEAT_RATE  3

static uint8_t prev_data[8];
static uint8_t hold_up;
static uint8_t hold_down;
static uint8_t hold_left;
static uint8_t hold_right;

void input_ce_init(void)
{
    for (int i = 0; i < 8; i++) {
        prev_data[i] = 0;
    }
    hold_up = 0;
    hold_down = 0;
    hold_left = 0;
    hold_right = 0;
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
        *counter = (uint8_t)(REPEAT_DELAY - REPEAT_RATE);
        return true;
    }
    return false;
}

void input_ce_scan(input_events_t *events)
{
    kb_Scan();

    uint8_t d1 = kb_Data[1];
    uint8_t d2 = kb_Data[2];
    uint8_t d6 = kb_Data[6];
    uint8_t d7 = kb_Data[7];

    bool raw_up    = (d7 & kb_Up) != 0;
    bool raw_down  = (d7 & kb_Down) != 0;
    bool raw_left  = (d7 & kb_Left) != 0;
    bool raw_right = (d7 & kb_Right) != 0;

    events->up    = check_repeat(raw_up, &hold_up);
    events->down  = check_repeat(raw_down, &hold_down);
    events->left  = check_repeat(raw_left, &hold_left);
    events->right = check_repeat(raw_right, &hold_right);

    /* Edge-triggered buttons */
    bool cur_2nd   = (d1 & kb_2nd) != 0;
    bool cur_enter = (d6 & kb_Enter) != 0;
    bool prev_2nd  = (prev_data[1] & kb_2nd) != 0;
    bool prev_enter= (prev_data[6] & kb_Enter) != 0;
    events->toggle_wall = ((cur_2nd && !prev_2nd) || (cur_enter && !prev_enter));

    bool cur_alpha = (d2 & kb_Alpha) != 0;
    bool prev_alpha= (prev_data[2] & kb_Alpha) != 0;
    events->move_marker = (cur_alpha && !prev_alpha);

    bool cur_f1 = (d1 & kb_Yequ) != 0;
    bool prev_f1= (prev_data[1] & kb_Yequ) != 0;
    events->cycle_alg = (cur_f1 && !prev_f1);

    bool cur_f2 = (d1 & kb_Window) != 0;
    bool prev_f2= (prev_data[1] & kb_Window) != 0;
    events->cycle_heur = (cur_f2 && !prev_f2);

    bool cur_f3 = (d1 & kb_Zoom) != 0;
    bool prev_f3= (prev_data[1] & kb_Zoom) != 0;
    events->trigger_maze = (cur_f3 && !prev_f3);

    bool cur_f4 = (d1 & kb_Trace) != 0;
    bool prev_f4= (prev_data[1] & kb_Trace) != 0;
    events->toggle_mode = (cur_f4 && !prev_f4);

    bool cur_f5 = (d1 & kb_Graph) != 0;
    bool prev_f5= (prev_data[1] & kb_Graph) != 0;
    events->run_search = (cur_f5 && !prev_f5);

    bool cur_clear = (d6 & kb_Clear) != 0;
    bool prev_clear= (prev_data[6] & kb_Clear) != 0;
    events->clear_search = (cur_clear && !prev_clear);

    bool cur_mode = (d1 & kb_Mode) != 0;
    bool prev_mode= (prev_data[1] & kb_Mode) != 0;
    events->exit_app = (cur_mode && !prev_mode);

    for (int i = 0; i < 8; i++) {
        prev_data[i] = kb_Data[i];
    }
}

#else

void input_ce_init(void)
{
}

void input_ce_scan(input_events_t *events)
{
    (void)events;
}

#endif
