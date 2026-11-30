#include "gfx_ce.h"
#include "maze.h"
#include <stdio.h>

#if defined(__TARGET_84PCE__) || defined(__TI84PCE__) || defined(__eZ80__)
#include "font_ce.h"
#include <string.h>
#include <sys/lcd.h>
#include <time.h>

#define COLOR_BG         0
#define COLOR_WALL       1
#define COLOR_EMPTY      2
#define COLOR_START      3
#define COLOR_GOAL       4
#define COLOR_OPEN       5
#define COLOR_CLOSED     6
#define COLOR_PATH       7
#define COLOR_CURSOR     8
#define COLOR_TEXT       9
#define COLOR_HUD_BG    10
#define COLOR_GRID_LINE 11
#define COLOR_BUTTON    12
#define BUTTON_HEIGHT   12
#define BUTTON_COUNT     5

#define LCD_BPP_MASK       (7u << 1)
#define LCD_BPP_8          (3u << 1)
#define LCD_BGR            (1u << 8)
#define LCD_ENDIAN_MASK    (3u << 9)
#define LCD_BASE_LATCHED   (1u << 2)
#define FRAME_SIZE         (SCREEN_WIDTH * SCREEN_HEIGHT)
#define CHAR_ADVANCE       (FONT_WIDTH + 1)

#define RGB1555(r, g, b) (((r) >> 3) << 10 | ((g) >> 3) << 5 | ((b) >> 3))

static const uint16_t ce_palette[] = {
    [COLOR_BG]        = RGB1555(16, 18, 24),
    [COLOR_WALL]      = RGB1555(55, 60, 72),
    [COLOR_EMPTY]     = RGB1555(24, 28, 38),
    [COLOR_START]     = RGB1555(40, 220, 90),
    [COLOR_GOAL]      = RGB1555(235, 55, 55),
    [COLOR_OPEN]      = RGB1555(40, 210, 235),
    [COLOR_CLOSED]    = RGB1555(240, 155, 35),
    [COLOR_PATH]      = RGB1555(255, 235, 50),
    [COLOR_CURSOR]    = RGB1555(255, 255, 255),
    [COLOR_TEXT]      = RGB1555(245, 245, 245),
    [COLOR_HUD_BG]    = RGB1555(32, 36, 48),
    [COLOR_GRID_LINE] = RGB1555(38, 42, 54),
    [COLOR_BUTTON]    = RGB1555(56, 62, 77),
};

static uint16_t saved_palette[sizeof(ce_palette) / sizeof(ce_palette[0])];
static uint24_t saved_control;
static uint24_t saved_base;
static uint8_t *draw_buffer;

typedef struct {
    uint8_t cells[GRID_HEIGHT][GRID_WIDTH];
    point_t start;
    point_t goal;
    point_t cursor;
    bool valid;
} frame_grid_t;

static frame_grid_t frame_grids[2];

_Static_assert(2 * FRAME_SIZE == LCD_SIZE, "two indexed frames must fit in VRAM");
_Static_assert(GRID_WIDTH * CELL_SIZE_PX == SCREEN_WIDTH, "grid fills screen width");
_Static_assert(HUD_TOP_HEIGHT + GRID_HEIGHT * CELL_SIZE_PX + HUD_BOTTOM_HEIGHT ==
               SCREEN_HEIGHT, "grid and HUD fill screen height");

void gfx_ce_init(void)
{
    volatile uint16_t *palette = lcd_Palette;
    saved_control = lcd_Control;
    saved_base = lcd_UpBase;
    for (size_t i = 0; i < sizeof(ce_palette) / sizeof(ce_palette[0]); i++) {
        saved_palette[i] = palette[i];
        palette[i] = ce_palette[i];
    }

    memset(lcd_Ram, COLOR_BG, FRAME_SIZE);
    lcd_UpBase = (uint24_t)lcd_Ram;
    lcd_Control = (saved_control & ~(LCD_BPP_MASK | LCD_ENDIAN_MASK)) |
                  LCD_BPP_8 | LCD_BGR;
    draw_buffer = (uint8_t *)lcd_Ram + FRAME_SIZE;
    frame_grids[0].valid = false;
    frame_grids[1].valid = false;
}

void gfx_ce_cleanup(void)
{
    volatile uint16_t *palette = lcd_Palette;
    lcd_UpBase = saved_base;
    lcd_Control = saved_control;
    for (size_t i = 0; i < sizeof(ce_palette) / sizeof(ce_palette[0]); i++) {
        palette[i] = saved_palette[i];
    }
}

static bool present_frame(void)
{
    uint32_t start = (uint32_t)clock();
    /* Publish the VRAM writes before handing the buffer to the LCD. */
    __asm__ volatile ("" ::: "memory");
    lcd_UpBase = (uint24_t)draw_buffer;
    /* A latch observed after the base write belongs to the new frame. */
    lcd_IntAcknowledge = LCD_BASE_LATCHED;
    while (!(lcd_IntStatus & LCD_BASE_LATCHED)) {
        if ((uint32_t)clock() - start >= CLOCKS_PER_SEC / 10) {
            return false;
        }
    }

    if (draw_buffer == lcd_Ram) {
        draw_buffer += FRAME_SIZE;
    } else {
        draw_buffer = lcd_Ram;
    }
    return true;
}

static void fill_rect(int x, int y, int width, int height, uint8_t color)
{
    uint8_t *row = draw_buffer + y * SCREEN_WIDTH + x;
    for (int dy = 0; dy < height; dy++) {
        memset(row + dy * SCREEN_WIDTH, color, width);
    }
}

static void outline_rect(int x, int y, int width, int height, uint8_t color)
{
    fill_rect(x, y, width, 1, color);
    fill_rect(x, y + height - 1, width, 1, color);
    fill_rect(x, y + 1, 1, height - 2, color);
    fill_rect(x + width - 1, y + 1, 1, height - 2, color);
}

static int text_width(const char *text)
{
    return *text ? strlen(text) * CHAR_ADVANCE - 1 : 0;
}

static void draw_text(const char *text, int x, int y, uint8_t color)
{
    for (; *text && x <= SCREEN_WIDTH - FONT_WIDTH; text++, x += CHAR_ADVANCE) {
        unsigned char ch = *text;
        if (ch < FONT_FIRST || ch > FONT_LAST) {
            ch = '?';
        }

        const uint8_t *glyph = font_rows[ch - FONT_FIRST];
        uint8_t *row = draw_buffer + y * SCREEN_WIDTH + x;
        for (int dy = 0; dy < FONT_HEIGHT; dy++, row += SCREEN_WIDTH) {
            uint8_t mask = 1u << (FONT_WIDTH - 1);
            for (int dx = 0; dx < FONT_WIDTH; dx++, mask >>= 1) {
                if (glyph[dy] & mask) {
                    row[dx] = color;
                }
            }
        }
    }
}

static uint8_t cell_to_color(cell_state_t state)
{
    switch (state) {
    case CELL_WALL:
        return COLOR_WALL;
    case CELL_START:
        return COLOR_START;
    case CELL_GOAL:
        return COLOR_GOAL;
    case CELL_OPEN:
        return COLOR_OPEN;
    case CELL_CLOSED:
        return COLOR_CLOSED;
    case CELL_PATH:
        return COLOR_PATH;
    case CELL_EMPTY:
    default:
        return COLOR_EMPTY;
    }
}

static bool moved_on_row(point_t previous, point_t current, int8_t y)
{
    return (previous.y == y || current.y == y) &&
           (previous.x != current.x || previous.y != current.y);
}

static void draw_grid(const grid_t *grid, point_t cursor)
{
    frame_grid_t *frame = &frame_grids[draw_buffer != lcd_Ram];
    static uint8_t interior[SCREEN_WIDTH];

    for (int8_t y = 0; y < GRID_HEIGHT; y++) {
        const uint8_t *cells = grid->cells[y];
        uint8_t *previous = frame->cells[y];
        /* Markers and the cursor are stored separately from the cells. */
        if (frame->valid && !moved_on_row(frame->cursor, cursor, y) &&
            !moved_on_row(frame->start, grid->start, y) &&
            !moved_on_row(frame->goal, grid->goal, y) &&
            memcmp(cells, previous, sizeof(frame->cells[y])) == 0) {
            continue;
        }
        memcpy(previous, cells, sizeof(frame->cells[y]));

        uint8_t *band = draw_buffer + (HUD_TOP_HEIGHT + y * CELL_SIZE_PX) * SCREEN_WIDTH;
        memset(band, COLOR_GRID_LINE, SCREEN_WIDTH);
        memset(band + (CELL_SIZE_PX - 1) * SCREEN_WIDTH, COLOR_GRID_LINE, SCREEN_WIDTH);

        for (int8_t x = 0; x < GRID_WIDTH; x++) {
            uint8_t *cell = interior + x * CELL_SIZE_PX;
            cell[0] = COLOR_GRID_LINE;
            uint8_t color = cell_to_color(grid_get_cell(grid, x, y));
            memset(cell + 1, color, CELL_SIZE_PX - 2);
            cell[CELL_SIZE_PX - 1] = COLOR_GRID_LINE;
        }
        for (int row = 1; row < CELL_SIZE_PX - 1; row++) {
            memcpy(band + row * SCREEN_WIDTH, interior, SCREEN_WIDTH);
        }
    }
    frame->start = grid->start;
    frame->goal = grid->goal;
    frame->cursor = cursor;
    frame->valid = true;
}

static void draw_buttons(search_status_t status)
{
    static const char *const labels[] = {"ALG", "HEUR", "MAZE", "VIEW"};
    const char *action = "RUN";
    if (status == SEARCH_IN_PROGRESS) {
        action = "CANCEL";
    } else if (status != SEARCH_IDLE) {
        action = "RESET";
    }

    const uint8_t width = SCREEN_WIDTH / BUTTON_COUNT;
    const uint8_t y = SCREEN_HEIGHT - BUTTON_HEIGHT;
    for (uint8_t i = 0; i < BUTTON_COUNT; ++i) {
        bool is_action = i == BUTTON_COUNT - 1;
        const char *label = is_action ? action : labels[i];
        uint8_t background = is_action ? COLOR_TEXT : COLOR_BUTTON;
        uint16_t x = i * width;
        fill_rect(x, y, width - 1, BUTTON_HEIGHT, background);
        draw_text(label, x + (width - text_width(label)) / 2, y + 2,
                  is_action ? COLOR_HUD_BG : COLOR_TEXT);
    }
}

bool gfx_ce_render(const grid_t *grid,
                   point_t cursor,
                   const pathfind_context_t *ctx,
                   algorithm_t alg,
                   heuristic_t heur,
                   maze_type_t maze,
                   bool animated_mode,
                   uint8_t marker_mode)
{
    fill_rect(0, 0, SCREEN_WIDTH, HUD_TOP_HEIGHT, COLOR_HUD_BG);

    char top_buf[64];
    snprintf(top_buf, sizeof(top_buf), "%s [%s] | %s | %s",
             pathfind_algorithm_name(alg),
             (alg == ALG_ASTAR || alg == ALG_GREEDY_BFS) ? pathfind_heuristic_name(heur) : "-",
             maze_type_name(maze),
             animated_mode ? "Anim" : "Inst");
    draw_text(top_buf, 4, 5, COLOR_TEXT);

    draw_grid(grid, cursor);

    /* Cursor */
    int cur_px = cursor.x * CELL_SIZE_PX;
    int cur_py = HUD_TOP_HEIGHT + cursor.y * CELL_SIZE_PX;
    uint8_t cur_col = COLOR_CURSOR;
    if (marker_mode == 1) {
        cur_col = COLOR_START;
    } else if (marker_mode == 2) {
        cur_col = COLOR_GOAL;
    }
    outline_rect(cur_px, cur_py, CELL_SIZE_PX, CELL_SIZE_PX, cur_col);
    outline_rect(cur_px + 1, cur_py + 1, CELL_SIZE_PX - 2, CELL_SIZE_PX - 2, cur_col);

    fill_rect(0, SCREEN_HEIGHT - HUD_BOTTOM_HEIGHT,
              SCREEN_WIDTH, HUD_BOTTOM_HEIGHT, COLOR_HUD_BG);

    char bot_buf[64];
    search_status_t status = ctx != NULL ? ctx->status : SEARCH_IDLE;
    if (status == SEARCH_FOUND || status == SEARCH_EXHAUSTED) {
        if (ctx->stats.path_found) {
            snprintf(bot_buf, sizeof(bot_buf), "Exp:%u | Len:%u | %luus",
                     ctx->stats.nodes_expanded,
                     ctx->stats.path_length,
                     (unsigned long)ctx->stats.execution_time_us);
        } else {
            snprintf(bot_buf, sizeof(bot_buf), "Exp:%u | No Path | %luus",
                     ctx->stats.nodes_expanded,
                     (unsigned long)ctx->stats.execution_time_us);
        }
    } else if (status == SEARCH_IN_PROGRESS) {
        snprintf(bot_buf, sizeof(bot_buf), "Searching | Exp:%u", ctx->stats.nodes_expanded);
    } else {
        snprintf(bot_buf, sizeof(bot_buf), "Ready | (%d,%d) | 2nd Wall | Alpha Marker",
                 cursor.x, cursor.y);
    }

    draw_text(bot_buf, 4, SCREEN_HEIGHT - HUD_BOTTOM_HEIGHT + 1, COLOR_TEXT);
    draw_buttons(status);

    return present_frame();
}

#else

void gfx_ce_init(void) {}
void gfx_ce_cleanup(void) {}
bool gfx_ce_render(const grid_t *grid,
                   point_t cursor,
                   const pathfind_context_t *ctx,
                   algorithm_t alg,
                   heuristic_t heur,
                   maze_type_t maze,
                   bool animated_mode,
                   uint8_t marker_mode)
{
    (void)grid;
    (void)cursor;
    (void)ctx;
    (void)alg;
    (void)heur;
    (void)maze;
    (void)animated_mode;
    (void)marker_mode;
    return true;
}

#endif
