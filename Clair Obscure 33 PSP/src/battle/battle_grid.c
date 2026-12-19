/* ============================================================================
 * battle_grid.c — реализация сетки рисования 8x6.
 *
 * ЧТО ДЕЛАЕТ:
 *   Хранит 48 клеток, красит их за Chroma, стирает, уменьшает срок жизни
 *   каждый ход, ищет линии из трёх одинаковых пигментов (бонус Coup de Pinceau).
 *   Рисует сетку прямоугольниками через renderer с курсором и счётчиком Chroma.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Файл кладётся в src/battle/. Зависит от renderer.h.
 *   Отрисовку вызывать внутри кадра, после поля боя.
 * ==========================================================================*/

#include <string.h>
#include "battle_grid.h"
#include "../graphics/renderer.h"

static GridCell g_cells[GRID_CELLS];
static int g_chroma = 2;

static const char *PIGMENT_NAMES[PIG_COUNT] = {
    "ERASER", "OCHRE", "INDIGO", "VERMILION"
};

static const unsigned int PIGMENT_COLORS[PIG_COUNT] = {
    0xFF404048u, 0xFF27A2C9u, 0xFF6B3B24u, 0xFF2F33A8u
};

static int grid_index(int x, int y)
{
    if (x < 0 || y < 0 || x >= GRID_W || y >= GRID_H) {
        return -1;
    }
    return y * GRID_W + x;
}

void battle_grid_clear(void)
{
    memset(g_cells, 0, sizeof(g_cells));
}

void battle_grid_init(void)
{
    battle_grid_clear();
    g_chroma = 2;
}

int battle_grid_chroma(void)
{
    return g_chroma;
}

void battle_grid_gain(int amount)
{
    if (amount < 0) { amount = 0; }
    g_chroma += amount;
    if (g_chroma > GRID_CHROMA_MAX) {
        g_chroma = GRID_CHROMA_MAX;
    }
}

int battle_grid_spend(int amount)
{
    if (amount < 0) { amount = 0; }
    if (g_chroma < amount) {
        return 0;
    }
    g_chroma -= amount;
    return 1;
}

int battle_grid_paint(int x, int y, int pigment, int owner)
{
    int i = grid_index(x, y);
    int cost;
    if (i < 0) { return 0; }
    if (pigment < PIG_OCHRE || pigment >= PIG_COUNT) { return 0; }
    cost = (pigment == PIG_VERMILION) ? 2 : 1;
    if (!battle_grid_spend(cost)) {
        return 0;
    }
    g_cells[i].pigment = (unsigned char)pigment;
    g_cells[i].owner = (unsigned char)owner;
    g_cells[i].turns = 3;
    g_cells[i].intensity = 1;
    if (battle_grid_line(x, y, pigment)) {
        g_cells[i].intensity = 2;
        battle_grid_gain(1);
    }
    return 1;
}

int battle_grid_erase(int x, int y)
{
    int i = grid_index(x, y);
    if (i < 0) { return 0; }
    if (g_cells[i].pigment == PIG_NONE) { return 0; }
    if (!battle_grid_spend(1)) { return 0; }
    g_cells[i].pigment = PIG_NONE;
    g_cells[i].owner = GRID_OWNER_ALLY;
    g_cells[i].turns = 0;
    g_cells[i].intensity = 0;
    return 1;
}

void battle_grid_tick(void)
{
    int i;
    for (i = 0; i < GRID_CELLS; i++) {
        if (g_cells[i].pigment == PIG_NONE) {
            continue;
        }
        if (g_cells[i].turns > 0) {
            g_cells[i].turns--;
        }
        if (g_cells[i].turns == 0) {
            g_cells[i].pigment = PIG_NONE;
            g_cells[i].intensity = 0;
        }
    }
}

int battle_grid_pigment(int x, int y)
{
    int i = grid_index(x, y);
    if (i < 0) { return PIG_NONE; }
    return (int)g_cells[i].pigment;
}

int battle_grid_owner(int x, int y)
{
    int i = grid_index(x, y);
    if (i < 0) { return GRID_OWNER_ALLY; }
    return (int)g_cells[i].owner;
}

int battle_grid_turns(int x, int y)
{
    int i = grid_index(x, y);
    if (i < 0) { return 0; }
    return (int)g_cells[i].turns;
}

int battle_grid_count(int pigment, int owner)
{
    int i;
    int n = 0;
    for (i = 0; i < GRID_CELLS; i++) {
        if (g_cells[i].pigment == (unsigned char)pigment &&
            g_cells[i].owner == (unsigned char)owner) {
            n += (int)g_cells[i].intensity;
        }
    }
    return n;
}

int battle_grid_line(int x, int y, int pigment)
{
    int run = 1;
    int i;
    for (i = x - 1; i >= 0; i--) {
        if (battle_grid_pigment(i, y) != pigment) { break; }
        run++;
    }
    for (i = x + 1; i < GRID_W; i++) {
        if (battle_grid_pigment(i, y) != pigment) { break; }
        run++;
    }
    return (run >= 3) ? 1 : 0;
}

void battle_grid_cell_center(int x, int y, int *sx, int *sy)
{
    if (sx != NULL) {
        *sx = GRID_ORIGIN_X + x * GRID_CELL_W + GRID_CELL_W / 2;
    }
    if (sy != NULL) {
        *sy = GRID_ORIGIN_Y + y * GRID_CELL_H + GRID_CELL_H / 2;
    }
}

const char *battle_grid_pigment_name(int pigment)
{
    if (pigment < 0 || pigment >= PIG_COUNT) {
        return "ERASER";
    }
    return PIGMENT_NAMES[pigment];
}

unsigned int battle_grid_pigment_color(int pigment)
{
    if (pigment < 0 || pigment >= PIG_COUNT) {
        return PIGMENT_COLORS[0];
    }
    return PIGMENT_COLORS[pigment];
}

void battle_grid_render(int cursor_x, int cursor_y, int pigment, int active)
{
    int x;
    int y;
    int i;
    int sx;
    int sy;
    int p;
    unsigned int color;
    char label[24];

    renderer_rect((float)(GRID_ORIGIN_X - 4), (float)(GRID_ORIGIN_Y - 18),
                  (float)(GRID_W * GRID_CELL_W + 8),
                  (float)(GRID_H * GRID_CELL_H + 26), 0xE00A0C12u);
    renderer_rect((float)(GRID_ORIGIN_X - 4), (float)(GRID_ORIGIN_Y - 18),
                  (float)(GRID_W * GRID_CELL_W + 8), 1.0f, 0xFFC9A227u);

    renderer_text(GRID_ORIGIN_X, GRID_ORIGIN_Y - 14, 1, 0xFFC9A227u,
                  "LA TOILE  8 X 6");
    for (i = 0; i < GRID_CHROMA_MAX; i++) {
        color = (i < g_chroma) ? 0xFFC9A227u : 0xFF303038u;
        renderer_rect((float)(GRID_ORIGIN_X + 120 + i * 10),
                      (float)(GRID_ORIGIN_Y - 13), 7.0f, 7.0f, color);
    }

    for (y = 0; y < GRID_H; y++) {
        for (x = 0; x < GRID_W; x++) {
            sx = GRID_ORIGIN_X + x * GRID_CELL_W;
            sy = GRID_ORIGIN_Y + y * GRID_CELL_H;
            p = battle_grid_pigment(x, y);
            color = (p == PIG_NONE) ? 0xFF181C24u
                                    : battle_grid_pigment_color(p);
            renderer_rect((float)sx, (float)sy,
                          (float)(GRID_CELL_W - 1), (float)(GRID_CELL_H - 1),
                          color);
            renderer_rect_outline((float)sx, (float)sy,
                                  (float)(GRID_CELL_W - 1),
                                  (float)(GRID_CELL_H - 1), 1.0f, 0xFF2A2E38u);
            if (p != PIG_NONE) {
                label[0] = (char)('0' + battle_grid_turns(x, y));
                label[1] = '\0';
                renderer_text(sx + 2, sy + 4, 1, 0xFFE8E4D8u, label);
            }
        }
    }

    renderer_rect((float)GRID_ORIGIN_X,
                  (float)(GRID_ORIGIN_Y + 3 * GRID_CELL_H - 1),
                  (float)(GRID_W * GRID_CELL_W), 1.0f, 0xFF8C97A3u);
    renderer_text(GRID_ORIGIN_X - 40, GRID_ORIGIN_Y + 8, 1,
                  0xFF8C97A3u, "ENEMY");
    renderer_text(GRID_ORIGIN_X - 40, GRID_ORIGIN_Y + 56, 1,
                  0xFF8C97A3u, "ALLY");

    if (active) {
        sx = GRID_ORIGIN_X + cursor_x * GRID_CELL_W;
        sy = GRID_ORIGIN_Y + cursor_y * GRID_CELL_H;
        renderer_rect_outline((float)(sx - 1), (float)(sy - 1),
                              (float)(GRID_CELL_W + 1),
                              (float)(GRID_CELL_H + 1), 2.0f, 0xFFFFFFFFu);
        renderer_text(GRID_ORIGIN_X, GRID_ORIGIN_Y + GRID_H * GRID_CELL_H + 4,
                      1, battle_grid_pigment_color(pigment),
                      battle_grid_pigment_name(pigment));
        renderer_text(GRID_ORIGIN_X + 96,
                      GRID_ORIGIN_Y + GRID_H * GRID_CELL_H + 4, 1,
                      0xFF8C97A3u, "CROSS PAINT  SQ ERASE  R NEXT");
    }
}