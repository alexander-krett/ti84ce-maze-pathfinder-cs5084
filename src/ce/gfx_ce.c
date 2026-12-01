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

static const uint16_t ce_palette_symbols[] = {
    [COLOR_BG]        = RGB1555(16, 18, 24),
    [COLOR_WALL]      = RGB1555(70, 77, 94),
    [COLOR_EMPTY]     = RGB1555(20, 23, 32),
    [COLOR_START]     = RGB1555(0, 158, 115),
    [COLOR_GOAL]      = RGB1555(213, 94, 0),
    [COLOR_OPEN]      = RGB1555(86, 180, 233),
    [COLOR_CLOSED]    = RGB1555(230, 159, 0),
    [COLOR_PATH]      = RGB1555(240, 228, 66),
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
static bool last_symbols_mode = false;
static bool last_show_help = false;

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
    last_symbols_mode = false;
    last_show_help = false;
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

static void draw_symbol_pixels(uint8_t *top_left, cell_state_t state)
{
    static const uint8_t sym_start[8] = {0x00, 0x3C, 0x42, 0x30, 0x0C, 0x42, 0x3C, 0x00};
    static const uint8_t sym_goal[8]  = {0x00, 0x3C, 0x40, 0x4E, 0x42, 0x42, 0x3C, 0x00};
    static const uint8_t sym_open[8]  = {0x00, 0x3C, 0x42, 0x42, 0x42, 0x42, 0x3C, 0x00};
    static const uint8_t sym_closed[8]= {0x00, 0x42, 0x24, 0x18, 0x18, 0x24, 0x42, 0x00};
    static const uint8_t sym_path[8]  = {0x00, 0x18, 0x3C, 0x7E, 0x7E, 0x3C, 0x18, 0x00};
    static const uint8_t sym_wall[8]  = {0x88, 0x44, 0x22, 0x11, 0x88, 0x44, 0x22, 0x11};

    const uint8_t *rows = NULL;
    uint8_t ink = COLOR_BG;

    switch (state) {
    case CELL_START:
        rows = sym_start;
        ink = COLOR_TEXT;
        break;
    case CELL_GOAL:
        rows = sym_goal;
        ink = COLOR_TEXT;
        break;
    case CELL_WALL:
        rows = sym_wall;
        ink = COLOR_BG;
        break;
    case CELL_OPEN:
        rows = sym_open;
        ink = COLOR_BG;
        break;
    case CELL_CLOSED:
        rows = sym_closed;
        ink = COLOR_BG;
        break;
    case CELL_PATH:
        rows = sym_path;
        ink = COLOR_BG;
        break;
    default:
        return;
    }

    for (int row = 0; row < 8; row++) {
        uint8_t bits = rows[row];
        uint8_t *dst = top_left + row * SCREEN_WIDTH;
        for (int col = 0; col < 8; col++) {
            if (bits & (0x80u >> col)) {
                dst[col] = ink;
            }
        }
    }
}

static void draw_cell_symbol(uint8_t *band, int x, cell_state_t state)
{
    draw_symbol_pixels(band + SCREEN_WIDTH + x * CELL_SIZE_PX + 1, state);
}

static void draw_grid(const grid_t *grid, point_t cursor, bool symbols_mode)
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
        if (symbols_mode) {
            for (int8_t x = 0; x < GRID_WIDTH; x++) {
                draw_cell_symbol(band, x, grid_get_cell(grid, x, y));
            }
        }
    }
    frame->start = grid->start;
    frame->goal = grid->goal;
    frame->cursor = cursor;
    frame->valid = true;
}

static const char *speed_label(search_speed_t speed)
{
    switch (speed) {
    case SPEED_INSTANT: return "Inst";
    case SPEED_NORMAL:  return "Norm";
    case SPEED_SLOW:    return "Slow";
    case SPEED_CRAWL:   return "Crawl";
    default:            return "Inst";
    }
}

static void draw_help_overlay(algorithm_t alg,
                              heuristic_t heur,
                              maze_type_t maze,
                              bool symbols_mode)
{
    static const char *const alg_lines[ALG_COUNT][2] = {
        { "Balances g(n) + h(n) for shortest path", "with fewer expanded nodes than Dijkstra." },
        { "Expands lowest cost g(n) without a", "heuristic. Optimal on uniform grids." },
        { "Follows heuristic h(n) only. Fast in", "open space, but not guaranteed optimal." },
        { "Explores layer by layer via FIFO queue.", "Optimal for unweighted 4-way grids." },
        { "Explores deepest branch first (LIFO).", "Finds a path quickly; not optimal." }
    };
    static const char *const heur_lines[HEURISTIC_COUNT] = {
        "Manhattan: |dx|+|dy|, exact for 4-way.",
        "Euclidean: straight-line distance.",
        "Chebyshev: max(|dx|,|dy|), admissible.",
        "Octile: 8-way estimate (non-admissible)."
    };
    static const char *const maze_lines[MAZE_COUNT][2] = {
        { "Prim's: grows spanning tree outward,", "creating many short dead ends." },
        { "Kruskal's: merges disjoint sets across", "shuffled walls for balanced branches." },
        { "Rec Division: splits rooms with single", "passages and long straight corridors." },
        { "Open Grid: clears all interior walls", "for custom obstacle placement." }
    };

    fill_rect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, COLOR_BG);
    fill_rect(0, 0, SCREEN_WIDTH, 18, COLOR_HUD_BG);
    draw_text("PATHFIND INFO & CONTROLS", 6, 5, COLOR_TEXT);

    int y = 22;
    char line[64];
    snprintf(line, sizeof(line), "ALG: %s", pathfind_algorithm_name(alg));
    draw_text(line, 6, y, COLOR_OPEN);
    y += 10;
    draw_text(alg_lines[alg][0], 6, y, COLOR_TEXT);
    y += 9;
    draw_text(alg_lines[alg][1], 6, y, COLOR_TEXT);
    y += 10;

    if (alg == ALG_ASTAR || alg == ALG_GREEDY_BFS) {
        draw_text(heur_lines[heur], 6, y, COLOR_PATH);
        y += 10;
    }

    snprintf(line, sizeof(line), "MAZE: %s", maze_type_name(maze));
    draw_text(line, 6, y, COLOR_START);
    y += 10;
    draw_text(maze_lines[maze][0], 6, y, COLOR_TEXT);
    y += 9;
    draw_text(maze_lines[maze][1], 6, y, COLOR_TEXT);
    y += 11;

    static const struct {
        cell_state_t state;
        const char *label;
    } legend_items[6] = {
        { CELL_START,  "Start" },
        { CELL_GOAL,   "Goal" },
        { CELL_WALL,   "Wall" },
        { CELL_OPEN,   "Open" },
        { CELL_CLOSED, "Closed" },
        { CELL_PATH,   "Path" }
    };
    draw_text("LEGEND", 6, y, COLOR_CLOSED);
    y += 10;
    for (int i = 0; i < 6; i++) {
        int sx = 6 + (i % 3) * 104;
        int sy = y + (i / 3) * 11;
        fill_rect(sx, sy, 8, 8, cell_to_color(legend_items[i].state));
        if (symbols_mode) {
            draw_symbol_pixels(draw_buffer + sy * SCREEN_WIDTH + sx,
                               legend_items[i].state);
        }
        draw_text(legend_items[i].label, sx + 12, sy + 1, COLOR_TEXT);
    }
    y += 24;

    draw_text("CONTROLS", 6, y, COLOR_CLOSED);
    y += 10;
    draw_text("Arrows: Move  2nd/Enter: Wall", 6, y, COLOR_TEXT);
    y += 9;
    draw_text("Alpha: Marker  Clear: Reset", 6, y, COLOR_TEXT);
    y += 9;
    draw_text("Y=/Win/Zoom/Trace/Graph: F1-F5", 6, y, COLOR_TEXT);
    y += 9;
    draw_text("DEL: Symbols  PRGM: Info  Mode: Exit", 6, y, COLOR_TEXT);
    y += 11;

    snprintf(line, sizeof(line), "Style: %s",
             symbols_mode ? "Color + Symbols" : "Color Only");
    draw_text(line, 6, y, COLOR_OPEN);

    fill_rect(0, SCREEN_HEIGHT - 18, SCREEN_WIDTH, 18, COLOR_HUD_BG);
    draw_text("Press any key to return", 6, SCREEN_HEIGHT - 13, COLOR_TEXT);
}

static void draw_buttons(search_status_t status)
{
    static const char *const labels[] = {"ALG", "HEUR", "MAZE", "SPEED"};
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
                   search_speed_t speed,
                   uint8_t marker_mode,
                   bool symbols_mode,
                   bool show_help)
{
    if (symbols_mode != last_symbols_mode) {
        volatile uint16_t *palette = lcd_Palette;
        const uint16_t *src = symbols_mode ? ce_palette_symbols : ce_palette;
        for (size_t i = 0; i < sizeof(ce_palette) / sizeof(ce_palette[0]); i++) {
            palette[i] = src[i];
        }
        frame_grids[0].valid = false;
        frame_grids[1].valid = false;
        last_symbols_mode = symbols_mode;
    }

    if (show_help) {
        draw_help_overlay(alg, heur, maze, symbols_mode);
        frame_grids[0].valid = false;
        frame_grids[1].valid = false;
        last_show_help = true;
        return present_frame();
    }

    if (last_show_help) {
        frame_grids[0].valid = false;
        frame_grids[1].valid = false;
        last_show_help = false;
    }

    fill_rect(0, 0, SCREEN_WIDTH, HUD_TOP_HEIGHT, COLOR_HUD_BG);

    char top_buf[64];
    snprintf(top_buf, sizeof(top_buf), "%s [%s] | %s | %s",
             pathfind_algorithm_name(alg),
             (alg == ALG_ASTAR || alg == ALG_GREEDY_BFS) ? pathfind_heuristic_name(heur) : "-",
             maze_type_name(maze),
             speed_label(speed));
    draw_text(top_buf, 4, 5, COLOR_TEXT);

    draw_grid(grid, cursor, symbols_mode);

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

    draw_text(bot_buf, 4, SCREEN_HEIGHT - HUD_BOTTOM_HEIGHT + 2, COLOR_TEXT);
    draw_text("Press [PRGM] for Help, Legend & Algorithm Info",
              4, SCREEN_HEIGHT - HUD_BOTTOM_HEIGHT + 11, COLOR_OPEN);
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
                   search_speed_t speed,
                   uint8_t marker_mode,
                   bool symbols_mode,
                   bool show_help)
{
    (void)grid;
    (void)cursor;
    (void)ctx;
    (void)alg;
    (void)heur;
    (void)maze;
    (void)speed;
    (void)marker_mode;
    (void)symbols_mode;
    (void)show_help;
    return true;
}

#endif
