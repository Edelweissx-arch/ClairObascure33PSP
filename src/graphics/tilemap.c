/* ============================================================================
 * tilemap.c — изометрическая карта мира (часть 1 из 2).
 *
 * ИСПРАВЛЕНО КРИТИЧНО:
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

static const TileDef TILES[TILE_COUNT] = {
    { "VOID",      0xFF0A0A10u, 0xFF0A0A10u, 0, 0 },
    { "GRASS",     0xFF3A6B45u, 0xFF2A5A35u, 1, 1 },
    { "STONE",     0xFF786F6Bu, 0xFF585F6Bu, 1, 1 },
    { "WATER",     0xFF1F4A6Bu, 0xFF0F3A5Bu, 2, 0 },
    { "SAND",      0xFFC9B79Au, 0xFFA9977Au, 1, 1 },
    { "WOOD",      0xFF8A6236u, 0xFF6A4216u, 3, 1 },
    { "OCHRE",     0xFFC9A227u, 0xFFA98207u, 1, 1 },
    { "INDIGO",    0xFF243B6Bu, 0xFF041B4Bu, 1, 1 },
    { "VERMILION", 0xFFA8332Fu, 0xFF88130Fu, 1, 1 },
    { "FLOWER",    0xFF3A6B45u, 0xFF2A5A35u, 4, 1 },
    { "PATH",      0xFF556A7Au, 0xFF354A5Au, 1, 1 },
    { "WALL",      0xFF423A3Au, 0xFF221A1Au, 5, 0 }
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
    if (w > TILE_MAX_W) { w = TILE_MAX_W; }
    if (h > TILE_MAX_H) { h = TILE_MAX_H; }

    map->w = w;
    map->h = h;
    map->origin_x = 0;
    map->origin_y = 0;

    for (i = 0; i < w * h; i++) {
        map->tiles[i] = 0;
        map->variants[i] = 0;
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
    map->variants[idx] = variant;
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

static void draw_tile(int tile_id, int variant, int sx, int sy)
{
    const TileDef *t;
    unsigned int base;
    unsigned int dark;
    int i;
    int n;

    if (tile_id < 0 || tile_id >= TILE_COUNT) { return; }
    t = &TILES[tile_id];
    base = t->base;
    dark = t->dark;

    if (t->kind == 0) { return; }

    /* Тень под тайлом */
    renderer_rect((float)(sx - 15), (float)(sy + 4), 30.0f, 4.0f, 0x40000000u);

    /* Основной ромб */
    for (i = 0; i < 8; i++) {
        float y = (float)(sy - 7 + i);
        float w = (float)(30 - i * 2);
        float x = (float)(sx - 15 + i);
        renderer_rect(x, y, w, 1.0f, base);
    }

    /* Верхняя грань (светлее) */
    for (i = 0; i < 4; i++) {
        float y = (float)(sy - 7 + i);
        float w = (float)(30 - i * 2);
        float x = (float)(sx - 15 + i);
        renderer_rect(x, y, w, 1.0f, renderer_mix(base, 0xFFFFFFFFu, 30));
    }

    /* Нижняя грань (темнее) */
    for (i = 4; i < 8; i++) {
        float y = (float)(sy - 7 + i);
        float w = (float)(30 - i * 2);
        float x = (float)(sx - 15 + i);
        renderer_rect(x, y, w, 1.0f, dark);
    }

    /* Варианты: камни, цветы, узоры */
    if (t->kind >= 3 && variant > 0) {
        n = variant % 4;
        if (n == 1) {
            renderer_rect((float)(sx - 4), (float)(sy - 2), 8.0f, 4.0f,
                          renderer_mix(base, 0xFFFFFFFFu, 50));
        } else if (n == 2) {
            renderer_rect((float)(sx - 6), (float)(sy - 1), 4.0f, 2.0f, dark);
            renderer_rect((float)(sx + 2), (float)(sy + 1), 4.0f, 2.0f, dark);
        } else if (n == 3) {
            renderer_rect((float)(sx - 2), (float)(sy - 3), 4.0f, 6.0f,
                          renderer_mix(base, 0xFFFFFFFFu, 40));
        }
    }

    /* Стены: дополнительная высота */
    if (t->kind == 5) {
        int h = 8 + variant * 2;
        for (i = 0; i < h; i++) {
            float y = (float)(sy - 7 - i);
            float w = 30.0f;
            float x = (float)(sx - 15);
            renderer_rect(x, y, w, 1.0f, base);
        }
        renderer_rect((float)(sx - 15), (float)(sy - 7 - h), 30.0f, 2.0f,
                      renderer_mix(base, 0xFFFFFFFFu, 40));
    }
}

void tilemap_render(const TileMap *map, int cam_x, int cam_y)
{
    int x;
    int y;
    int sx;
    int sy;
    int tile;
    int variant;

    if (map == NULL) { return; }

    /* ПОЛНАЯ ПЕРЕРИСОВКА: рисуем все тайлы видимой области каждый кадр.
     * Никаких кэшей "изменённых" — это гарантирует отсутствие артефактов. */
    for (y = 0; y < map->h; y++) {
        for (x = 0; x < map->w; x++) {
            tile = map->tiles[y * map->w + x];
            variant = map->variants[y * map->w + x];

            tilemap_world_to_screen(map, (float)x, (float)y, 0.0f, &sx, &sy);
            sx += cam_x;
            sy += cam_y;

            /* Отсечение невидимых тайлов */
            if (sx < -32 || sx > 512 || sy < -32 || sy > 304) { continue; }

            draw_tile(tile, variant, sx, sy);
        }
    }
}
