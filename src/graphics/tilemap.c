/* ============================================================================
 * tilemap.c — изометрическая карта мира (часть 1 из 2).
 *
 * ИСПРАВЛЕНО:
 *   Полная перерисовка всех видимых тайлов каждый кадр. Убрана оптимизация
 *   "только изменённые", которая оставляла артефакты при движении камеры.
 *   Теперь каждый кадр гарантированно рисует всю видимую область с нуля.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Файл кладётся в src/graphics/. Вторая половина — tilemap_part2.c.
 * ==========================================================================*/

#include <string.h>
#include "tilemap.h"
#include "renderer.h"

static const unsigned int TILE_COLORS[TILE_COUNT] = {
    0xFF0A0A10u, /* TILE_VOID */
    0xFF3A6B45u, /* TILE_GRASS */
    0xFF786F6Bu, /* TILE_STONE */
    0xFF1F4A6Bu, /* TILE_WATER */
    0xFFC9B79Au, /* TILE_SAND */
    0xFF8A6236u, /* TILE_WOOD */
    0xFFC9A227u, /* TILE_PAINT_OCHRE */
    0xFF243B6Bu, /* TILE_PAINT_INDIGO */
    0xFFA8332Fu, /* TILE_PAINT_VERMILION */
    0xFF3A6B45u, /* TILE_FLOWER */
    0xFF556A7Au, /* TILE_PATH */
    0xFF423A3Au  /* TILE_WALL */
};

void tilemap_system_init(void)
{
    /* Статические данные, инициализация не требуется. */
}

void tilemap_init(TileMap *map, int w, int h)
{
    int i;
    if (map == NULL) { return; }
    if (w < 1) { w = 1; }
    if (h < 1) { h = 1; }
    if (w > TILEMAP_MAX_W) { w = TILEMAP_MAX_W; }
    if (h > TILEMAP_MAX_H) { h = TILEMAP_MAX_H; }

    map->w = w;
    map->h = h;
    map->origin_x = 0;
    map->origin_y = 0;

    for (i = 0; i < w * h; i++) {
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

static void draw_diamond(int tile_id, int sx, int sy)
{
    unsigned int base;
    unsigned int dark;
    unsigned int lite;
    int i;

    if (tile_id < 0 || tile_id >= TILE_COUNT) { return; }
    base = TILE_COLORS[tile_id];
    dark = renderer_mix(base, 0xFF000000u, 50);
    lite = renderer_mix(base, 0xFFFFFFFFu, 25);

    /* Тень под тайлом */
    renderer_rect((float)(sx - 15), (float)(sy + 4), 30.0f, 4.0f, 0x40000000u);

    /* Ромб: 8 горизонтальных полос, верх светлее, низ темнее */
    for (i = 0; i < 8; i++) {
        float y = (float)(sy - 7 + i);
        float w = (float)(30 - i * 2);
        float x = (float)(sx - 15 + i);
        unsigned int c;
        if (i < 3) { c = lite; }
        else if (i < 6) { c = base; }
        else { c = dark; }
        renderer_rect(x, y, w, 1.0f, c);
    }

    /* Обводка сверху и снизу */
    renderer_rect((float)(sx - 15), (float)(sy - 7), 30.0f, 1.0f, dark);
    renderer_rect((float)(sx - 15), (float)(sy + 7), 30.0f, 1.0f, dark);

    /* Стены: дополнительная высота */
    if (tile_id == TILE_WALL) {
        int h = 12;
        for (i = 0; i < h; i++) {
            float y = (float)(sy - 7 - i);
            renderer_rect((float)(sx - 15), y, 30.0f, 1.0f, base);
        }
        renderer_rect((float)(sx - 15), (float)(sy - 7 - h), 30.0f, 2.0f, lite);
    }

    /* Цветы: жёлтые точки */
    if (tile_id == TILE_FLOWER) {
        int n = ((sx * 7 + sy * 13) & 3);
        if (n == 0) {
            renderer_rect((float)(sx - 2), (float)(sy - 1), 4.0f, 2.0f,
                          0xFFC9A227u);
        } else if (n == 1) {
            renderer_rect((float)(sx + 1), (float)(sy + 1), 3.0f, 2.0f,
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

    /* ПОЛНАЯ ПЕРЕРИСОВКА: каждый кадр рисуем все видимые тайлы.
     * Никаких кэшей "изменённых" — это гарантирует отсутствие артефактов
     * при движении камеры. */
    for (y = 0; y < map->h; y++) {
        for (x = 0; x < map->w; x++) {
            tile = map->tiles[y * map->w + x];
            tilemap_world_to_screen(map, (float)x, (float)y, 0.0f, &sx, &sy);
            sx += cam_x;
            sy += cam_y;
            if (sx < -32 || sx > 512 || sy < -32 || sy > 304) { continue; }
            draw_diamond(tile, sx, sy);
        }
    }
}
