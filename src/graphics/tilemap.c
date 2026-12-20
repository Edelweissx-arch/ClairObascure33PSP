/* ============================================================================
 * tilemap.c — ромбы геометрией, без текстур и без швов.
 *
 * ПОЧЕМУ СТАБИЛЬНО:
 *   1. 8 полос по 2 px на тайл (было 16 по 1 px) — GE-лист не переполняется.
 *   2. half = 4*d+2 даёт точную стыковку: ни щелей, ни нахлёстов.
 *   3. Никаких обращений к VRAM-атласу — этот путь на прошивке глючил.
 *   4. Узор от (x,y) тайла, не от экрана -> ничего не «кипит» при скролле.
 *   5. Мягкая светотень (14%/22%) — нет полосатости.
 * ==========================================================================*/

#include <stddef.h>
#include "tilemap.h"
#include "renderer.h"

static const unsigned int TILE_COLORS[TILE_COUNT] = {
    0xFF0A0A10u, 0xFF3E7A4Eu, 0xFF7C746Eu, 0xFF255A80u,
    0xFFC9B79Au, 0xFF8A6236u, 0xFFC9A227u, 0xFF2E4A86u,
    0xFFA8332Fu, 0xFF46875Au, 0xFF6E7F8Cu, 0xFF4A423Cu
};

static const char *TILE_NAMES[TILE_COUNT] = {
    "VOID", "GRASS", "STONE", "WATER", "SAND", "WOOD",
    "OCHRE", "INDIGO", "VERMILION", "FLOWER", "PATH", "WALL"
};

static const char *PROP_NAMES[PROP_COUNT] = {
    "NONE", "TREE", "BUSH", "ROCK", "FLOWERS", "HOUSE",
    "CHEST", "SIGN", "GATE", "REEDS", "STUMP"
};

static const char PROP_TAG[PROP_COUNT] = {
    ' ', 'T', 'B', 'R', 'F', 'H', 'C', '?', 'G', 'W', 'S'
};

static int g_ready = 0;
static int g_markers = 1;

void tilemap_system_init(void) { g_ready = 1; }
int  tilemap_system_ready(void) { return g_ready; }
int  tilemap_markers(void) { return g_markers; }
void tilemap_set_markers(int on) { g_markers = on ? 1 : 0; }

const char *tilemap_tile_name(int tile)
{
    if (tile < 0 || tile >= TILE_COUNT) { return "VOID"; }
    return TILE_NAMES[tile];
}

const char *tilemap_prop_name(int prop)
{
    if (prop < 0 || prop >= PROP_COUNT) { return "NONE"; }
    return PROP_NAMES[prop];
}

static int iround(float v)
{
    return (int)(v >= 0.0f ? v + 0.5f : v - 0.5f);
}

static unsigned int tile_hash(int x, int y)
{
    unsigned int h = (unsigned int)x * 73856093u;
    h ^= (unsigned int)y * 19349663u;
    h ^= h >> 13;
    return h;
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
    for (i = 0; i < TILEMAP_CELLS; i++) {
        map->tiles[i] = TILE_VOID;
        map->flags[i] = 0;
        map->prop[i] = PROP_NONE;
    }
}

void tilemap_set(TileMap *map, int x, int y, int tile, int variant, int flags)
{
    int idx;
    (void)variant;
    if (map == NULL) { return; }
    if (x < 0 || x >= map->w || y < 0 || y >= map->h) { return; }
    idx = y * map->w + x;
    map->tiles[idx] = (unsigned char)tile;
    map->flags[idx] = (unsigned char)flags;
}

int tilemap_get(const TileMap *map, int x, int y)
{
    if (map == NULL) { return TILE_VOID; }
    if (x < 0 || x >= map->w || y < 0 || y >= map->h) { return TILE_VOID; }
    return map->tiles[y * map->w + x];
}

int tilemap_flags_at(const TileMap *map, int x, int y)
{
    if (map == NULL) { return 0; }
    if (x < 0 || x >= map->w || y < 0 || y >= map->h) { return 0; }
    return map->flags[y * map->w + x];
}

int tilemap_walkable(const TileMap *map, int x, int y)
{
    int f, p;
    if (map == NULL) { return 0; }
    if (x < 0 || x >= map->w || y < 0 || y >= map->h) { return 0; }
    p = map->prop[y * map->w + x];
    if (p != PROP_NONE && p != PROP_FLOWERS) { return 0; }
    f = map->flags[y * map->w + x];
    return (f & TILE_FLAG_WALK) ? 1 : 0;
}

void tilemap_prop_set(TileMap *map, int x, int y, int prop)
{
    if (map == NULL) { return; }
    if (x < 0 || x >= map->w || y < 0 || y >= map->h) { return; }
    map->prop[y * map->w + x] = (unsigned char)prop;
}

int tilemap_prop_get(const TileMap *map, int x, int y)
{
    if (map == NULL) { return PROP_NONE; }
    if (x < 0 || x >= map->w || y < 0 || y >= map->h) { return PROP_NONE; }
    return map->prop[y * map->w + x];
}

void tilemap_world_to_screen(const TileMap *map, float wx, float wy,
                             float wz, int *sx, int *sy)
{
    float fx, fy;
    if (map == NULL || sx == NULL || sy == NULL) { return; }
    fx = (wx - wy) * 16.0f + (float)map->origin_x;
    fy = (wx + wy) * 8.0f - wz * 16.0f + (float)map->origin_y;
    *sx = iround(fx);
    *sy = iround(fy);
}

void tilemap_screen_to_world(const TileMap *map, int sx, int sy,
                             float *wx, float *wy)
{
    float fx, fy;
    if (map == NULL || wx == NULL || wy == NULL) { return; }
    fx = (float)(sx - map->origin_x);
    fy = (float)(sy - map->origin_y);
    *wx = (fx / 16.0f + fy / 8.0f) * 0.5f;
    *wy = (fy / 8.0f - fx / 16.0f) * 0.5f;
}

/* --- ромб: 8 полос по 2 px, точная стыковка ------------------------------- */

static void draw_diamond(int tile, int cx, int cy, int tx, int ty)
{
    unsigned int base = TILE_COLORS[tile];
    unsigned int lite = renderer_mix(base, 0xFFFFFFFFu, 14);
    unsigned int dark = renderer_mix(base, 0xFF000000u, 22);
    int top = cy - 8;
    int r, d, half;
    unsigned int c;
    unsigned int h;
    int ox, oy;

    for (r = 0; r < 8; r++) {
        d = (r < 4) ? r : (7 - r);
        half = 4 * d + 2;
        if (r < 2) { c = lite; }
        else if (r > 5) { c = dark; }
        else { c = base; }
        renderer_rect((float)(cx - half), (float)(top + r * 2),
                      (float)(half * 2), 2.0f, c);
    }

    h = tile_hash(tx, ty);

    if (tile == TILE_GRASS || tile == TILE_SAND) {
        if ((h & 3u) == 0u) {
            ox = (int)((h >> 4) & 7u) - 3;
            oy = (int)((h >> 8) & 3u) - 1;
            renderer_rect((float)(cx + ox), (float)(cy + oy), 2.0f, 1.0f,
                          renderer_mix(base, 0xFF000000u, 45));
        }
    }
    if (tile == TILE_FLOWER) {
        unsigned int fc = (h & 1u) ? 0xFFE4C24Au : 0xFFE8E4D8u;
        renderer_rect((float)(cx - 4), (float)(cy - 1), 2.0f, 2.0f, fc);
        renderer_rect((float)(cx + 2), (float)(cy + 1), 2.0f, 2.0f, fc);
    }
    if (tile == TILE_WATER) {
        renderer_rect((float)(cx - 6), (float)(cy - 2), 12.0f, 1.0f,
                      renderer_mix(base, 0xFFFFFFFFu, 40));
        renderer_rect((float)(cx - 3), (float)(cy + 3), 8.0f, 1.0f,
                      renderer_mix(base, 0xFFFFFFFFu, 22));
    }
    if (tile == TILE_PATH) {
        renderer_rect((float)(cx - 3), (float)(cy), 6.0f, 1.0f,
                      renderer_mix(base, 0xFFFFFFFFu, 16));
    }
    if (tile == TILE_WALL) {
        renderer_rect((float)(cx - 15), (float)(cy - 22), 30.0f, 15.0f, base);
        renderer_rect((float)(cx - 15), (float)(cy - 22), 30.0f, 2.0f,
                      renderer_mix(base, 0xFFFFFFFFu, 26));
        renderer_rect((float)(cx - 15), (float)(cy - 9), 30.0f, 2.0f,
                      renderer_mix(base, 0xFF000000u, 40));
        renderer_rect((float)(cx - 15), (float)(cy - 22), 2.0f, 15.0f,
                      renderer_mix(base, 0xFF000000u, 28));
        renderer_rect((float)(cx + 13), (float)(cy - 22), 2.0f, 15.0f,
                      renderer_mix(base, 0xFF000000u, 28));
    }
}

/* --- объекты -------------------------------------------------------------- */

static void draw_prop(int prop, int cx, int cy)
{
    unsigned int ink = 0xFF0C0E14u;

    switch (prop) {
        case PROP_TREE:
            renderer_rect((float)(cx - 3), (float)(cy - 12), 6.0f, 14.0f, ink);
            renderer_rect((float)(cx - 2), (float)(cy - 11), 4.0f, 12.0f,
                          0xFF6B4A2Au);
            renderer_rect((float)(cx - 12), (float)(cy - 30), 24.0f, 12.0f, ink);
            renderer_rect((float)(cx - 11), (float)(cy - 29), 22.0f, 10.0f,
                          0xFF2E6B3Fu);
            renderer_rect((float)(cx - 8), (float)(cy - 37), 16.0f, 9.0f, ink);
            renderer_rect((float)(cx - 7), (float)(cy - 36), 14.0f, 7.0f,
                          0xFF3E8A52u);
            renderer_rect((float)(cx - 4), (float)(cy - 42), 8.0f, 6.0f,
                          0xFF4FA363u);
            break;
        case PROP_BUSH:
            renderer_rect((float)(cx - 10), (float)(cy - 12), 20.0f, 13.0f, ink);
            renderer_rect((float)(cx - 9), (float)(cy - 11), 18.0f, 11.0f,
                          0xFF2E6B3Fu);
            renderer_rect((float)(cx - 6), (float)(cy - 16), 12.0f, 6.0f,
                          0xFF3E8A52u);
            break;
        case PROP_ROCK:
            renderer_rect((float)(cx - 9), (float)(cy - 11), 18.0f, 12.0f, ink);
            renderer_rect((float)(cx - 8), (float)(cy - 10), 16.0f, 10.0f,
                          0xFF7C746Eu);
            renderer_rect((float)(cx - 5), (float)(cy - 15), 10.0f, 6.0f,
                          0xFF948C84u);
            renderer_rect((float)(cx - 8), (float)(cy - 2), 16.0f, 2.0f,
                          0xFF55504Cu);
            break;
        case PROP_FLOWERS:
            renderer_rect((float)(cx - 6), (float)(cy - 5), 3.0f, 3.0f,
                          0xFFE4C24Au);
            renderer_rect((float)(cx + 1), (float)(cy - 8), 3.0f, 3.0f,
                          0xFFD2483Fu);
            renderer_rect((float)(cx + 4), (float)(cy - 2), 3.0f, 3.0f,
                          0xFFE8E4D8u);
            break;
        case PROP_HOUSE:
            renderer_rect((float)(cx - 16), (float)(cy - 28), 32.0f, 30.0f, ink);
            renderer_rect((float)(cx - 15), (float)(cy - 27), 30.0f, 28.0f,
                          0xFFB9A98Cu);
            renderer_rect((float)(cx - 18), (float)(cy - 36), 36.0f, 10.0f, ink);
            renderer_rect((float)(cx - 17), (float)(cy - 35), 34.0f, 8.0f,
                          0xFFA8332Fu);
            renderer_rect((float)(cx - 4), (float)(cy - 14), 8.0f, 15.0f,
                          0xFF4A3A28u);
            renderer_rect((float)(cx - 12), (float)(cy - 22), 6.0f, 6.0f,
                          0xFF3CB3E4u);
            renderer_rect((float)(cx + 6), (float)(cy - 22), 6.0f, 6.0f,
                          0xFF3CB3E4u);
            break;
        case PROP_CHEST:
            renderer_rect((float)(cx - 9), (float)(cy - 12), 18.0f, 13.0f, ink);
            renderer_rect((float)(cx - 8), (float)(cy - 11), 16.0f, 11.0f,
                          0xFF8A6236u);
            renderer_rect((float)(cx - 8), (float)(cy - 11), 16.0f, 3.0f,
                          0xFFC9A227u);
            renderer_rect((float)(cx - 1), (float)(cy - 7), 2.0f, 4.0f,
                          0xFFC9A227u);
            break;
        case PROP_SIGN:
            renderer_rect((float)(cx - 1), (float)(cy - 14), 2.0f, 15.0f,
                          0xFF6B4A2Au);
            renderer_rect((float)(cx - 9), (float)(cy - 24), 18.0f, 11.0f, ink);
            renderer_rect((float)(cx - 8), (float)(cy - 23), 16.0f, 9.0f,
                          0xFFB9A98Cu);
            renderer_rect((float)(cx - 5), (float)(cy - 20), 10.0f, 1.0f,
                          0xFF4A3A28u);
            renderer_rect((float)(cx - 5), (float)(cy - 17), 7.0f, 1.0f,
                          0xFF4A3A28u);
            break;
        case PROP_GATE:
            renderer_rect((float)(cx - 13), (float)(cy - 30), 5.0f, 31.0f, ink);
            renderer_rect((float)(cx + 8), (float)(cy - 30), 5.0f, 31.0f, ink);
            renderer_rect((float)(cx - 12), (float)(cy - 29), 3.0f, 29.0f,
                          0xFF6E7F8Cu);
            renderer_rect((float)(cx + 9), (float)(cy - 29), 3.0f, 29.0f,
                          0xFF6E7F8Cu);
            renderer_rect((float)(cx - 13), (float)(cy - 34), 26.0f, 6.0f, ink);
            renderer_rect((float)(cx - 12), (float)(cy - 33), 24.0f, 4.0f,
                          0xFF2FA39Au);
            break;
        case PROP_REEDS:
            renderer_rect((float)(cx - 6), (float)(cy - 16), 2.0f, 17.0f,
                          0xFF3E8A52u);
            renderer_rect((float)(cx - 1), (float)(cy - 21), 2.0f, 22.0f,
                          0xFF4FA363u);
            renderer_rect((float)(cx + 4), (float)(cy - 14), 2.0f, 15.0f,
                          0xFF3E8A52u);
            break;
        case PROP_STUMP:
            renderer_rect((float)(cx - 7), (float)(cy - 9), 14.0f, 10.0f, ink);
            renderer_rect((float)(cx - 6), (float)(cy - 8), 12.0f, 8.0f,
                          0xFF6B4A2Au);
            renderer_rect((float)(cx - 6), (float)(cy - 8), 12.0f, 2.0f,
                          0xFFA07C4Eu);
            break;
        default:
            break;
    }
}

static int badge_wanted(int prop)
{
    return (prop == PROP_HOUSE || prop == PROP_CHEST ||
            prop == PROP_SIGN || prop == PROP_GATE) ? 1 : 0;
}

static void draw_badge(int prop, int cx, int cy)
{
    char tag[2];
    int bx = cx + 10;
    int by = cy - 30;

    tag[0] = PROP_TAG[prop];
    tag[1] = '\0';
    renderer_rect((float)(bx - 1), (float)(by - 1), 11.0f, 11.0f, 0xFF0C0E14u);
    renderer_rect((float)bx, (float)by, 9.0f, 9.0f, 0xFF1B2A4Au);
    renderer_rect_outline((float)bx, (float)by, 9.0f, 9.0f, 1.0f, 0xFFC9A227u);
    renderer_text(bx + 1, by + 1, 1, 0xFFE4C24Au, tag);
}

/* --- карта ---------------------------------------------------------------- */

void tilemap_render(const TileMap *map, int cam_x, int cam_y)
{
    int sum, x, y, sx, sy, tile, prop, maxsum;

    if (map == NULL) { return; }
    maxsum = (map->w - 1) + (map->h - 1);

    for (sum = 0; sum <= maxsum; sum++) {
        for (x = 0; x < map->w; x++) {
            y = sum - x;
            if (y < 0 || y >= map->h) { continue; }
            tile = map->tiles[y * map->w + x];
            if (tile == TILE_VOID) { continue; }
            tilemap_world_to_screen(map, (float)x, (float)y, 0.0f, &sx, &sy);
            sx += cam_x;
            sy += cam_y;
            if (sx < -34 || sx > 514 || sy < -40 || sy > 312) { continue; }
            draw_diamond(tile, sx, sy, x, y);
        }
    }

    for (sum = 0; sum <= maxsum; sum++) {
        for (x = 0; x < map->w; x++) {
            y = sum - x;
            if (y < 0 || y >= map->h) { continue; }
            prop = map->prop[y * map->w + x];
            if (prop == PROP_NONE) { continue; }
            tilemap_world_to_screen(map, (float)x, (float)y, 0.0f, &sx, &sy);
            sx += cam_x;
            sy += cam_y;
            if (sx < -50 || sx > 530 || sy < -60 || sy > 330) { continue; }
            draw_prop(prop, sx, sy);
            if (g_markers && badge_wanted(prop)) { draw_badge(prop, sx, sy); }
        }
    }
}
