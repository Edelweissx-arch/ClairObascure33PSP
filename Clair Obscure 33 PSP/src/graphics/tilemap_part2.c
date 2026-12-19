/* ============================================================================
 * tilemap_part2.c — текстуры тайлов и отрисовка карты (часть 2 из 2).
 *
 * ЧТО ДЕЛАЕТ:
 *   Процедурно рисует 12 тайлов-ромбов 32x16 в атлас VRAM 256x256.
 *   Отрисовывает карту в правильном порядке художника (по диагоналям x+y),
 *   с отсеянием невидимых клеток и боковыми стенками для приподнятых тайлов.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Файл кладётся в src/graphics/ рядом с tilemap.c. Оба файла обязательны.
 * ==========================================================================*/

#include <pspgu.h>
#include <string.h>
#include "tilemap.h"
#include "renderer.h"

static unsigned int __attribute__((aligned(16))) g_tile_cell[TILE_W * TILE_H];

typedef struct {
    unsigned int base;
    unsigned int light;
    unsigned int dark;
    int          pattern;   /* 0 ровный, 1 крап, 2 волны, 3 доски, 4 цветы, 5 кирпич */
} TileStyle;

static const TileStyle TILE_STYLE[TILE_COUNT] = {
    { 0xFF000000u, 0xFF000000u, 0xFF000000u, 0 },
    { 0xFF456B3Au, 0xFF5C8A4Au, 0xFF2E4A28u, 1 },
    { 0xFF6B6F78u, 0xFF8C97A3u, 0xFF44484Fu, 1 },
    { 0xFF6B4A1Fu, 0xFF9E7F3Cu, 0xFF3C2A12u, 2 },
    { 0xFF9AB7C9u, 0xFFC9D8E4u, 0xFF6B7F90u, 1 },
    { 0xFF36628Au, 0xFF4A7CA8u, 0xFF24425Eu, 3 },
    { 0xFF27A2C9u, 0xFF4AC9E4u, 0xFF1A6B8Au, 1 },
    { 0xFF6B3B24u, 0xFF9E5A3Cu, 0xFF44241Au, 1 },
    { 0xFF2F33A8u, 0xFF4A50D4u, 0xFF1E2070u, 1 },
    { 0xFF456B3Au, 0xFFC9A227u, 0xFF2E4A28u, 4 },
    { 0xFF7A6A55u, 0xFF9E8C70u, 0xFF50453Au, 1 },
    { 0xFF3A3A42u, 0xFF55555Fu, 0xFF202026u, 5 }
};

static int tile_abs(int v)
{
    return (v < 0) ? -v : v;
}

static unsigned int tile_shade(unsigned int c, int amount)
{
    int r = (int)(c & 0xFFu) + amount;
    int g = (int)((c >> 8) & 0xFFu) + amount;
    int b = (int)((c >> 16) & 0xFFu) + amount;
    return renderer_rgba(r, g, b, 255);
}

static void tile_cell_clear(void)
{
    memset(g_tile_cell, 0, sizeof(g_tile_cell));
}

static void tile_cell_pixel(int x, int y, unsigned int color)
{
    if (x < 0 || y < 0 || x >= TILE_W || y >= TILE_H) {
        return;
    }
    g_tile_cell[y * TILE_W + x] = color;
}

static int tile_inside_diamond(int x, int y)
{
    int dx = tile_abs(2 * x - (TILE_W - 1));
    int dy = tile_abs(2 * y - (TILE_H - 1));
    return (dx + 2 * dy) <= (TILE_W);
}

static void tile_generate_cell(int id)
{
    const TileStyle *s;
    int x, y;
    unsigned int color;
    int noise;

    tile_cell_clear();
    if (id <= TILE_VOID || id >= TILE_COUNT) {
        return;
    }
    s = &TILE_STYLE[id];

    if (id == TILE_WALL) {
        for (y = 0; y < TILE_H; y++) {
            for (x = 0; x < TILE_W; x++) {
                color = (y < 3) ? s->light : s->base;
                if ((y % 5) == 4) {
                    color = s->dark;
                }
                if (((x + (y / 5) * 8) % 16) == 0) {
                    color = s->dark;
                }
                tile_cell_pixel(x, y, color);
            }
        }
        return;
    }

    for (y = 0; y < TILE_H; y++) {
        for (x = 0; x < TILE_W; x++) {
            if (!tile_inside_diamond(x, y)) {
                continue;
            }
            color = s->base;
            noise = ((x * 7 + y * 13) % 5);

            switch (s->pattern) {
                case 1:
                    if (noise == 0) { color = s->light; }
                    if (noise == 4) { color = s->dark; }
                    break;
                case 2:
                    if (((x + y * 2) % 8) < 2) { color = s->light; }
                    break;
                case 3:
                    if ((y % 5) == 0) { color = s->dark; }
                    if ((x % 16) == 0) { color = s->dark; }
                    break;
                case 4:
                    if (noise == 0) { color = s->light; }
                    if ((x % 11) == 3 && (y % 7) == 2) { color = 0xFF2F33A8u; }
                    break;
                default:
                    break;
            }

            if (!tile_inside_diamond(x - 1, y) ||
                !tile_inside_diamond(x + 1, y) ||
                !tile_inside_diamond(x, y - 1) ||
                !tile_inside_diamond(x, y + 1)) {
                color = tile_shade(color, -32);
            }
            if (y < 3) {
                color = tile_shade(color, 14);
            }
            tile_cell_pixel(x, y, color);
        }
    }
}

void tilemap_generate_atlas(void)
{
    int id;
    int col;
    int row;
    for (id = 0; id < TILE_COUNT; id++) {
        tile_generate_cell(id);
        col = id % TILE_ATLAS_COLS;
        row = id / TILE_ATLAS_COLS;
        renderer_upload_image(VRAM_TILE_OFFSET, TILE_ATLAS_W,
                              col * TILE_W, row * TILE_H,
                              TILE_W, TILE_H, g_tile_cell);
    }
}

void tilemap_draw_tile(int tile, int sx, int sy, int height, unsigned int tint)
{
    int col;
    int row;
    float u0, v0, u1, v1;
    int wall_col;
    int wall_row;
    float wu0, wv0, wu1, wv1;
    int raise;

    if (tile < 0 || tile >= TILE_COUNT) {
        return;
    }
    if (height < 0) { height = 0; }
    if (height > 7) { height = 7; }
    raise = height * TILE_Z_STEP;

    col = tile % TILE_ATLAS_COLS;
    row = tile / TILE_ATLAS_COLS;
    u0 = (float)(col * TILE_W);
    v0 = (float)(row * TILE_H);
    u1 = u0 + (float)TILE_W;
    v1 = v0 + (float)TILE_H;

    if (raise > 0) {
        wall_col = TILE_WALL % TILE_ATLAS_COLS;
        wall_row = TILE_WALL / TILE_ATLAS_COLS;
        wu0 = (float)(wall_col * TILE_W);
        wv0 = (float)(wall_row * TILE_H);
        wu1 = wu0 + (float)TILE_W;
        wv1 = wv0 + (float)TILE_H;
        renderer_textured_rect((float)(sx - TILE_W / 2), (float)(sy + 6),
                               (float)TILE_W, (float)(raise + 6),
                               wu0, wv0, wu1, wv1, 0xFFB0B0B0u, 0);
    }

    renderer_textured_rect((float)(sx - TILE_W / 2), (float)(sy - raise),
                           (float)TILE_W, (float)TILE_H,
                           u0, v0, u1, v1, tint, 0);
}

void tilemap_render(const TileMap *m, int cam_x, int cam_y)
{
    int sum;
    int x;
    int y;
    int sx;
    int sy;
    int tile;
    int height;
    int max_sum;

    if (m == NULL) {
        return;
    }
    if (!tilemap_system_ready()) {
        return;
    }

    renderer_texture_begin(VRAM_TILE_OFFSET, TILE_ATLAS_W, TILE_ATLAS_H);

    max_sum = (m->w - 1) + (m->h - 1);
    for (sum = 0; sum <= max_sum; sum++) {
        for (x = 0; x < m->w; x++) {
            y = sum - x;
            if (y < 0 || y >= m->h) {
                continue;
            }
            tile = (int)m->tiles[y * TILEMAP_MAX_W + x];
            if (tile == TILE_VOID) {
                continue;
            }
            height = (int)m->height[y * TILEMAP_MAX_W + x];
            sx = m->origin_x + (x - y) * (TILE_W / 2) + cam_x;
            sy = m->origin_y + (x + y) * (TILE_H / 2) + cam_y;

            if (sx < -TILE_W || sx > SCREEN_W + TILE_W) {
                continue;
            }
            if (sy < -TILE_H * 8 || sy > SCREEN_H + TILE_H * 4) {
                continue;
            }
            tilemap_draw_tile(tile, sx, sy, height, 0xFFFFFFFFu);
        }
    }

    renderer_texture_end();
}