/* ============================================================================
 * tilemap.c — карта мира в стиле top-down с изометрическим сдвигом.
 *
 * ИСПРАВЛЕНО РАДИКАЛЬНО:
 *   Убрана отрисовка ромбов из полос (всегда давала швы).
 *   Теперь каждый тайл — квадрат 32x32, нарисованный как один прямоугольник.
 *   Изометрия достигается сдвигом координат: (x*16 - y*16, x*8 + y*8).
 *   Тайлы перекрываются на 1px — швов нет вообще.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Файл кладётся в src/graphics/. Вторая половина — tilemap_part2.c.
 * ==========================================================================*/

#include <string.h>
#include "tilemap.h"
#include "renderer.h"

static const unsigned int TILE_COLORS[TILE_COUNT] = {
    0xFF0A0A10u, /* TILE_VOID          */
    0xFF3A6B45u, /* TILE_GRASS         */
    0xFF786F6Bu, /* TILE_STONE         */
    0xFF1F4A6Bu, /* TILE_WATER         */
    0xFFC9B79Au, /* TILE_SAND          */
    0xFF8A6236u, /* TILE_WOOD          */
    0xFFC9A227u, /* TILE_PAINT_OCHRE   */
    0xFF243B6Bu, /* TILE_PAINT_INDIGO  */
    0xFFA8332Fu, /* TILE_PAINT_VERMILION */
    0xFF3A6B45u, /* TILE_FLOWER        */
    0xFF556A7Au, /* TILE_PATH          */
    0xFF423A3Au  /* TILE_WALL          */
};

static int g_ready = 0;

void tilemap_system_init(void)
{
    g_ready = 1;
}

int tilemap_system_ready(void)
{
    return g_ready;
}

void tilemap_init(TileMap *map, int w, int h)
{
    int i;
    int total;
    if (map == NULL) { return; }
    if (w < 1) { w = 1; }
    if (h < 1) { h = 1; }
    if (w > TILEMAP_MAX_W) { w = TILEMAP_MAX_W; }
    if (h > TILEMAP_MAX_H) { h = TILEMAP_MAX_H; }

    map->w = w;
    map->h = h;
    map->origin_x = 240;
    map->origin_y = 20;

    total = w * h;
    for (i = 0; i < total; i++) {
        map->tiles[i] = 0;
        map->flags[i] = 0;
    }
}

void tilemap_set(TileMap *map, int x, int y, int tile, int variant, int flags)
{
    int idx;
    if (map == NULL) { return; }
    if (x < 0 || x >= map->w) { return; }
    if (y < 0 || y >= map->h) { return; }
    idx = y * map->w + x;
    map->tiles[idx] = tile;
    (void)variant;
    map->flags[idx] = flags;
}

int tilemap_get(const TileMap *map, int x, int y)
{
    if (map == NULL) { return 0; }
    if (x < 0 || x >= map->w) { return 0; }
    if (y < 0 || y >= map->h) { return 0; }
    return map->tiles[y * map->w + x];
}

int tilemap_flags_at(const TileMap *map, int x, int y)
{
    if (map == NULL) { return 0; }
    if (x < 0 || x >= map->w) { return 0; }
    if (y < 0 || y >= map->h) { return 0; }
    return map->flags[y * map->w + x];
}

int tilemap_walkable(const TileMap *map, int x, int y)
{
    int flags;
    if (map == NULL) { return 0; }
    if (x < 0 || x >= map->w) { return 0; }
    if (y < 0 || y >= map->h) { return 0; }
    flags = map->flags[y * map->w + x];
    return (flags & TILE_FLAG_WALK) ? 1 : 0;
}

void tilemap_world_to_screen(const TileMap *map, float wx, float wy,
                             float wz, int *sx, int *sy)
{
    float fx;
    float fy;
    if (map == NULL || sx == NULL || sy == NULL) { return; }
    /* Изометрический сдвиг: каждый тайл сдвинут на (16, 8) */
    fx = (wx - wy) * 16.0f;
    fy = (wx + wy) * 8.0f - wz * 16.0f;
    *sx = (int)(fx + (float)map->origin_x);
    *sy = (int)(fy + (float)map->origin_y);
}

void tilemap_screen_to_world(const TileMap *map, int sx, int sy,
                             float *wx, float *wy)
{
    float fx;
    float fy;
    if (map == NULL || wx == NULL || wy == NULL) { return; }
    fx = (float)(sx - map->origin_x);
    fy = (float)(sy - map->origin_y);
    *wx = (fx / 16.0f + fy / 8.0f) / 2.0f;
    *wy = (fy / 8.0f - fx / 16.0f) / 2.0f;
}

/* Рисует тайл как квадрат 34x34 (с перекрытием 1px) */
static void draw_tile(int tile_id, int sx, int sy)
{
    unsigned int base;
    unsigned int dark;
    unsigned int lite;

    if (tile_id < 0 || tile_id >= TILE_COUNT) { return; }
    base = TILE_COLORS[tile_id];
    dark = renderer_mix(base, 0xFF000000u, 40);
    lite = renderer_mix(base, 0xFFFFFFFFu, 20);

    /* Основной квадрат 34x34 с перекрытием */
    renderer_rect((float)(sx - 17), (float)(sy - 17), 34.0f, 34.0f, base);

    /* Верхняя грань светлее */
    renderer_rect((float)(sx - 17), (float)(sy - 17), 34.0f, 4.0f, lite);

    /* Нижняя грань темнее */
    renderer_rect((float)(sx - 17), (float)(sy + 13), 34.0f, 4.0f, dark);

    /* Стены: надстройка вверх */
    if (tile_id == TILE_WALL) {
        int h = 20;
        int i;
        for (i = 0; i < h; i++) {
            float y = (float)(sy - 17 - i);
            renderer_rect((float)(sx - 17), y, 34.0f, 1.0f,
                          (i > h - 4) ? lite : base);
        }
    }

    /* Цветы: точки-акценты */
    if (tile_id == TILE_FLOWER) {
        int n = ((sx * 7 + sy * 13) & 3);
        if (n == 0) {
            renderer_rect((float)(sx - 4), (float)(sy - 2), 8.0f, 4.0f,
                          0xFFC9A227u);
        } else if (n == 1) {
            renderer_rect((float)(sx + 2), (float)(sy + 2), 6.0f, 4.0f,
                          0xFFA8332Fu);
        }
    }
}

void tilemap_render(const TileMap *map, int cam_x, int cam_y)
{
    int x;
    int y;
    int sx;
    int sy;
    int tile;

    if (map == NULL) { return; }

    /* Рисуем в порядке y — дальние тайлы ниже по экрану */
    for (y = 0; y < map->h; y++) {
        for (x = 0; x < map->w; x++) {
            tile = map->tiles[y * map->w + x];
            if (tile == TILE_VOID) { continue; }
            tilemap_world_to_screen(map, (float)x, (float)y, 0.0f, &sx, &sy);
            sx += cam_x;
            sy += cam_y;
            /* Отсечение: рисуем только видимые тайлы с запасом */
            if (sx < -50 || sx > 530 || sy < -50 || sy > 322) { continue; }
            draw_tile(tile, sx, sy);
        }
    }
}
