/* ============================================================================
 * tilemap.c — изометрическая карта мира (часть 1 из 2).
 *
 * ИСПРАВЛЕНО ПОЛНОСТЬЮ:
 *   1. Ромб рисуется СПЛОШНЫМИ строками (half = 16 - 2*|dy| + 1), а не
 *      полосами с зазорами. Соседние тайлы перекрываются на 1 px, поэтому
 *      вертикальные жёлтые полосы-шовы исчезают.
 *   2. Полная перерисовка всех видимых тайлов каждый кадр.
 *   3. Убрана горизонтальная обводка, которая давала артефакты.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Файл кладётся в src/graphics/. Вторая половина — tilemap_part2.c
 *   (там tilemap_generate_hub и загрузка атласа в VRAM).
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
    map->origin_x = 0;
    map->origin_y = 0;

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

/* Сплошной ромб 32x16 с перекрытием краёв на 1 px.
 * half = 16 - 2*|dy| + 1  ->  строки примыкают без швов. */
static void draw_diamond(int tile_id, int sx, int sy)
{
    unsigned int base;
    unsigned int dark;
    unsigned int lite;
    int dy;
    int ady;
    int half;
    unsigned int c;
    int i;
    int h;
    int n;
    float y;

    if (tile_id < 0 || tile_id >= TILE_COUNT) { return; }
    base = TILE_COLORS[tile_id];
    dark = renderer_mix(base, 0xFF000000u, 55);
    lite = renderer_mix(base, 0xFFFFFFFFu, 30);

    /* тень */
    renderer_rect((float)(sx - 14), (float)(sy + 6), 28.0f, 3.0f, 0x50000000u);

    /* тело ромба: 15 сплошных строк */
    for (dy = -7; dy <= 7; dy++) {
        ady = (dy < 0) ? -dy : dy;
        half = 16 - ady * 2 + 1;
        if (half < 1) { half = 1; }
        if (ady <= 2) {
            c = lite;
        } else if (ady >= 5) {
            c = dark;
        } else {
            c = base;
        }
        renderer_rect((float)(sx - half), (float)(sy + dy),
                      (float)(half * 2), 1.0f, c);
    }

    /* стена: надстройка вверх */
    if (tile_id == TILE_WALL) {
        h = 12;
        for (i = 0; i < h; i++) {
            y = (float)(sy - 8 - i);
            renderer_rect((float)(sx - 14), y, 28.0f, 1.0f,
                          (i > h - 3) ? lite : base);
        }
        renderer_rect((float)(sx - 14), (float)(sy - 8 - h), 28.0f, 1.0f,
                      lite);
    }

    /* цветы: точки-акценты */
    if (tile_id == TILE_FLOWER) {
        n = ((sx * 7 + sy * 13) & 3);
        if (n == 0) {
            renderer_rect((float)(sx - 2), (float)(sy - 1), 4.0f, 2.0f,
                          0xFFC9A227u);
        } else if (n == 1) {
            renderer_rect((float)(sx + 1), (float)(sy + 1), 3.0f, 2.0f,
                          0xFFA8332Fu);
        } else if (n == 2) {
            renderer_rect((float)(sx - 4), (float)(sy + 1), 3.0f, 2.0f,
                          0xFFE8E4D8u);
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
    int total;

    if (map == NULL) { return; }

    /* Рисуем в порядке строк y — это даёт корректное перекрытие
     * (дальние тайлы ниже по экрану рисуются позже и перекрывают). */
    total = map->w * map->h;
    (void)total;
    for (y = 0; y < map->h; y++) {
        for (x = 0; x < map->w; x++) {
            tile = map->tiles[y * map->w + x];
            if (tile == TILE_VOID) { continue; }
            tilemap_world_to_screen(map, (float)x, (float)y, 0.0f, &sx, &sy);
            sx += cam_x;
            sy += cam_y;
            if (sx < -32 || sx > 512 || sy < -32 || sy > 304) { continue; }
            draw_diamond(tile, sx, sy);
        }
    }
}
