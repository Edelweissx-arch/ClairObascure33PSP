/* ============================================================================
 * tilemap.c — данные и логика тайловых карт (часть 1 из 2).
 *
 * ЧТО ДЕЛАЕТ:
 *   Хранит карты, проверяет проходимость, переводит мировые координаты
 *   в экранные и обратно, генерирует демо-хаб "Spring Meadows" 32x32
 *   с тропой, прудом, цветочными полянами и стеной по краю.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Файл кладётся в src/graphics/. Вторая половина — tilemap_part2.c
 *   (генерация текстур тайлов и отрисовка). Оба файла обязательны.
 * ==========================================================================*/

#include <string.h>
#include "tilemap.h"
#include "renderer.h"

static int g_tile_ready = 0;
static unsigned int g_hub_seed = 0x1234ABCDu;

static const char *TILE_NAMES[TILE_COUNT] = {
    "VOID", "GRASS", "STONE", "WATER", "SAND", "WOOD",
    "OCHRE", "INDIGO", "VERMILION", "FLOWER", "PATH", "WALL"
};

static unsigned int hub_rand(void)
{
    unsigned int x = g_hub_seed;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    g_hub_seed = x;
    return x;
}

int tilemap_in_bounds(const TileMap *m, int x, int y)
{
    if (m == NULL) {
        return 0;
    }
    if (x < 0 || y < 0 || x >= m->w || y >= m->h) {
        return 0;
    }
    return 1;
}

void tilemap_init(TileMap *m, int w, int h)
{
    int i;
    if (m == NULL) {
        return;
    }
    if (w < 1) { w = 1; }
    if (h < 1) { h = 1; }
    if (w > TILEMAP_MAX_W) { w = TILEMAP_MAX_W; }
    if (h > TILEMAP_MAX_H) { h = TILEMAP_MAX_H; }
    m->w = w;
    m->h = h;
    m->origin_x = SCREEN_W / 2;
    m->origin_y = 24;
    for (i = 0; i < TILEMAP_MAX_CELLS; i++) {
        m->tiles[i] = (unsigned char)TILE_VOID;
        m->height[i] = 0;
        m->flags[i] = 0;
    }
}

void tilemap_set(TileMap *m, int x, int y, int tile, int height, int flags)
{
    int index;
    if (!tilemap_in_bounds(m, x, y)) {
        return;
    }
    if (tile < 0) { tile = 0; }
    if (tile >= TILE_COUNT) { tile = TILE_COUNT - 1; }
    if (height < 0) { height = 0; }
    if (height > 7) { height = 7; }
    index = y * TILEMAP_MAX_W + x;
    m->tiles[index] = (unsigned char)tile;
    m->height[index] = (unsigned char)height;
    m->flags[index] = (unsigned char)flags;
}

int tilemap_get(const TileMap *m, int x, int y)
{
    if (!tilemap_in_bounds(m, x, y)) {
        return TILE_VOID;
    }
    return (int)m->tiles[y * TILEMAP_MAX_W + x];
}

int tilemap_height_at(const TileMap *m, int x, int y)
{
    if (!tilemap_in_bounds(m, x, y)) {
        return 0;
    }
    return (int)m->height[y * TILEMAP_MAX_W + x];
}

int tilemap_flags_at(const TileMap *m, int x, int y)
{
    if (!tilemap_in_bounds(m, x, y)) {
        return 0;
    }
    return (int)m->flags[y * TILEMAP_MAX_W + x];
}

int tilemap_walkable(const TileMap *m, int x, int y)
{
    int t;
    int f;
    if (!tilemap_in_bounds(m, x, y)) {
        return 0;
    }
    t = tilemap_get(m, x, y);
    f = tilemap_flags_at(m, x, y);
    if (t == TILE_VOID || t == TILE_WATER || t == TILE_WALL) {
        return 0;
    }
    return (f & TILE_FLAG_WALK) ? 1 : 0;
}

void tilemap_world_to_screen(const TileMap *m, float wx, float wy, float wz,
                             int *sx, int *sy)
{
    int ox = (m != NULL) ? m->origin_x : SCREEN_W / 2;
    int oy = (m != NULL) ? m->origin_y : 24;
    float fx = (wx - wy) * (float)(TILE_W / 2);
    float fy = (wx + wy) * (float)(TILE_H / 2) - wz * (float)TILE_Z_STEP;
    if (sx != NULL) { *sx = ox + (int)fx; }
    if (sy != NULL) { *sy = oy + (int)fy; }
}

void tilemap_screen_to_world(const TileMap *m, int sx, int sy,
                             float *wx, float *wy)
{
    int ox = (m != NULL) ? m->origin_x : SCREEN_W / 2;
    int oy = (m != NULL) ? m->origin_y : 24;
    float a = (float)(sx - ox) / (float)(TILE_W / 2);
    float b = (float)(sy - oy) / (float)(TILE_H / 2);
    if (wx != NULL) { *wx = (a + b) * 0.5f; }
    if (wy != NULL) { *wy = (b - a) * 0.5f; }
}

const char *tilemap_tile_name(int tile)
{
    if (tile < 0 || tile >= TILE_COUNT) {
        return "UNKNOWN";
    }
    return TILE_NAMES[tile];
}

void tilemap_generate_hub(TileMap *m, int variant)
{
    int x, y;
    int tile;
    int flags;
    int height;
    int cx = 16;
    int cy = 16;
    int dx;
    int dy;

    if (m == NULL) {
        return;
    }
    g_hub_seed = 0x1234ABCDu + (unsigned int)variant * 7919u;
    tilemap_init(m, 32, 32);

    for (y = 0; y < 32; y++) {
        for (x = 0; x < 32; x++) {
            tile = TILE_GRASS;
            flags = TILE_FLAG_WALK | TILE_FLAG_ENCOUNTER;
            height = 0;

            if (x == 0 || y == 0 || x == 31 || y == 31) {
                tile = TILE_WALL;
                flags = 0;
                height = 2;
            } else if (x == 16 || y == 16) {
                tile = TILE_PATH;
                flags = TILE_FLAG_WALK;
            } else {
                dx = x - cx;
                dy = y - cy;
                if (dx * dx + dy * dy < 12 && x > 20 && y < 12) {
                    tile = TILE_WATER;
                    flags = 0;
                } else if (hub_rand() % 11u == 0u) {
                    tile = TILE_FLOWER;
                } else if (hub_rand() % 17u == 0u) {
                    tile = TILE_STONE;
                    height = 1;
                } else if (hub_rand() % 23u == 0u) {
                    tile = TILE_SAND;
                }
            }
            tilemap_set(m, x, y, tile, height, flags);
        }
    }

    /* Деревянная площадка Гестралов и три секретных тайла. */
    for (y = 5; y < 9; y++) {
        for (x = 5; x < 10; x++) {
            tilemap_set(m, x, y, TILE_WOOD, 0, TILE_FLAG_WALK);
        }
    }
    tilemap_set(m, 7, 7, TILE_PAINT_OCHRE, 0, TILE_FLAG_WALK | TILE_FLAG_TRIGGER);
    tilemap_set(m, 24, 24, TILE_PAINT_INDIGO, 0, TILE_FLAG_WALK | TILE_FLAG_SECRET);
    tilemap_set(m, 6, 26, TILE_PAINT_VERMILION, 0, TILE_FLAG_WALK | TILE_FLAG_SECRET);
    tilemap_set(m, 8, 8, TILE_GRASS, 0, TILE_FLAG_WALK);
}

void tilemap_system_init(void)
{
    if (g_tile_ready) {
        return;
    }
    if (!renderer_is_ready()) {
        renderer_init();
    }
    tilemap_generate_atlas();
    g_tile_ready = 1;
}

int tilemap_system_ready(void)
{
    return g_tile_ready;
}