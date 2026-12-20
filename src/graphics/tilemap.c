/* ============================================================================
 * tilemap.c — атлас ромбов + объектов, отрисовка одним квадом на элемент.
 *
 * КЛЮЧ К СТАБИЛЬНОЙ КАРТИНКЕ:
 *   1. Один квад на тайл вместо 16 полос -> GE-лист не переполняется.
 *   2. Все координаты целые, вариант тайла считается от (x,y) карты.
 *   3. Порядок по диагоналям x+y, без теней и обводок у земли.
 * ==========================================================================*/

#include <stddef.h>
#include <string.h>
#include "tilemap.h"
#include "renderer.h"

#define TILE_COLS   8
#define PROP_COLS   5
#define WALL_CELL   10
#define BADGE_BASE  11
#define BADGE_SIZE  14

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

/* 3x5 глифы для бейджей: T B R F H C ? G W S */
static const unsigned char BADGE_GLYPH[10][5] = {
    {7,2,2,2,2}, {6,5,6,5,6}, {6,5,6,5,5}, {7,4,6,4,4}, {5,5,7,5,5},
    {3,4,4,4,3}, {6,1,2,0,2}, {3,4,5,5,3}, {5,5,5,7,5}, {3,4,2,1,6}
};

static int g_ready = 0;
static int g_markers = 1;
static unsigned int g_tile_cell[TILE_W * TILE_H];
static unsigned int g_prop_cell[PROP_CELL * PROP_CELL];

static unsigned int texel(unsigned int c)
{
    return (c & 0xFF00FF00u) | ((c & 0x00FF0000u) >> 16) |
           ((c & 0x000000FFu) << 16);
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

/* --- построение ячейки тайла ---------------------------------------------- */

static void tput(int x, int y, unsigned int c)
{
    if (x < 0 || x >= TILE_W || y < 0 || y >= TILE_H) { return; }
    g_tile_cell[y * TILE_W + x] = texel(c);
}

static void tspan(int y, int x0, int w, unsigned int c)
{
    int i;
    for (i = 0; i < w; i++) { tput(x0 + i, y, c); }
}

static void build_tile_cell(int tile, int variant)
{
    unsigned int base = TILE_COLORS[tile];
    unsigned int lite = renderer_mix(base, 0xFFFFFFFFu, 26);
    unsigned int dark = renderer_mix(base, 0xFF000000u, 42);
    unsigned int h;
    int r, d, half;
    unsigned int c;
    int ox, oy;
    int col, row, index;

    memset(g_tile_cell, 0, sizeof(g_tile_cell));

    for (r = 0; r < TILE_H; r++) {
        d = (r < 8) ? r : (15 - r);
        half = 2 * d + 1;
        if (r < 5) { c = lite; }
        else if (r > 10) { c = dark; }
        else { c = base; }
        tspan(r, 16 - half, half * 2, c);
    }

    h = (unsigned int)(variant * 2654435761u) ^ (unsigned int)(tile * 40503u);

    if (tile == TILE_GRASS || tile == TILE_SAND || tile == TILE_FLOWER) {
        if (variant > 0) {
            ox = (int)(h % 9u) - 4;
            oy = (int)((h >> 4) % 5u) - 2;
            tspan(8 + oy, 16 + ox, 2, renderer_mix(base, 0xFF000000u, 70));
        }
    }
    if (tile == TILE_FLOWER) {
        unsigned int fc = (variant & 1) ? 0xFFE4C24Au : 0xFFE8E4D8u;
        tspan(7, 13, 2, fc); tspan(8, 13, 2, fc);
        tspan(9, 18, 2, fc); tspan(10, 18, 2, fc);
    }
    if (tile == TILE_WATER) {
        tspan(6, 10, 12, renderer_mix(base, 0xFFFFFFFFu, 55));
        tspan(10, 12, 8, renderer_mix(base, 0xFFFFFFFFu, 32));
    }
    if (tile == TILE_PATH) {
        tspan(8, 14, 4, renderer_mix(base, 0xFFFFFFFFu, 18));
    }
    if (tile == TILE_PAINT_OCHRE || tile == TILE_PAINT_INDIGO ||
        tile == TILE_PAINT_VERMILION) {
        tspan(7, 14, 4, renderer_mix(base, 0xFFFFFFFFu, 70));
        tspan(8, 14, 4, renderer_mix(base, 0xFFFFFFFFu, 70));
    }

    index = tile * TILE_VARIANTS + variant;
    col = index % TILE_COLS;
    row = index / TILE_COLS;
    renderer_upload_image(VRAM_TILE_OFFSET, TILE_ATLAS_W,
                          col * TILE_W, row * TILE_H,
                          TILE_W, TILE_H, g_tile_cell);
}

/* --- построение ячейки объекта -------------------------------------------- */

static void pput(int x, int y, unsigned int c)
{
    if (x < 0 || x >= PROP_CELL || y < 0 || y >= PROP_CELL) { return; }
    g_prop_cell[y * PROP_CELL + x] = texel(c);
}

static void pr(int x, int y, int w, int h, unsigned int c)
{
    int i, j;
    for (j = 0; j < h; j++) {
        for (i = 0; i < w; i++) { pput(x + i, y + j, c); }
    }
}

static void upload_prop_index(int index)
{
    int col = index % PROP_COLS;
    int row = index / PROP_COLS;
    renderer_upload_image(VRAM_FX_OFFSET, FX_ATLAS_W,
                          col * PROP_CELL, row * PROP_CELL,
                          PROP_CELL, PROP_CELL, g_prop_cell);
}

static void build_prop_cell(int prop)
{
    unsigned int ink = 0xFF0C0E14u;
    int cx = 24;
    int cy = 40;

    memset(g_prop_cell, 0, sizeof(g_prop_cell));

    switch (prop) {
        case PROP_TREE:
            pr(cx - 3, cy - 12, 6, 14, ink);
            pr(cx - 2, cy - 11, 4, 12, 0xFF6B4A2Au);
            pr(cx - 12, cy - 30, 24, 12, ink);
            pr(cx - 11, cy - 29, 22, 10, 0xFF2E6B3Fu);
            pr(cx - 8, cy - 37, 16, 9, ink);
            pr(cx - 7, cy - 36, 14, 7, 0xFF3E8A52u);
            pr(cx - 4, cy - 42, 8, 6, 0xFF4FA363u);
            break;
        case PROP_BUSH:
            pr(cx - 10, cy - 12, 20, 13, ink);
            pr(cx - 9, cy - 11, 18, 11, 0xFF2E6B3Fu);
            pr(cx - 6, cy - 16, 12, 6, 0xFF3E8A52u);
            break;
        case PROP_ROCK:
            pr(cx - 9, cy - 11, 18, 12, ink);
            pr(cx - 8, cy - 10, 16, 10, 0xFF7C746Eu);
            pr(cx - 5, cy - 15, 10, 6, 0xFF948C84u);
            pr(cx - 8, cy - 2, 16, 2, 0xFF55504Cu);
            break;
        case PROP_FLOWERS:
            pr(cx - 6, cy - 5, 3, 3, 0xFFE4C24Au);
            pr(cx + 1, cy - 8, 3, 3, 0xFFD2483Fu);
            pr(cx + 4, cy - 2, 3, 3, 0xFFE8E4D8u);
            break;
        case PROP_HOUSE:
            pr(cx - 16, cy - 28, 32, 30, ink);
            pr(cx - 15, cy - 27, 30, 28, 0xFFB9A98Cu);
            pr(cx - 18, cy - 36, 36, 10, ink);
            pr(cx - 17, cy - 35, 34, 8, 0xFFA8332Fu);
            pr(cx - 4, cy - 14, 8, 15, 0xFF4A3A28u);
            pr(cx - 12, cy - 22, 6, 6, 0xFF3CB3E4u);
            pr(cx + 6, cy - 22, 6, 6, 0xFF3CB3E4u);
            break;
        case PROP_CHEST:
            pr(cx - 9, cy - 12, 18, 13, ink);
            pr(cx - 8, cy - 11, 16, 11, 0xFF8A6236u);
            pr(cx - 8, cy - 11, 16, 3, 0xFFC9A227u);
            pr(cx - 1, cy - 7, 2, 4, 0xFFC9A227u);
            break;
        case PROP_SIGN:
            pr(cx - 1, cy - 14, 2, 15, 0xFF6B4A2Au);
            pr(cx - 9, cy - 24, 18, 11, ink);
            pr(cx - 8, cy - 23, 16, 9, 0xFFB9A98Cu);
            pr(cx - 5, cy - 20, 10, 1, 0xFF4A3A28u);
            pr(cx - 5, cy - 17, 7, 1, 0xFF4A3A28u);
            break;
        case PROP_GATE:
            pr(cx - 13, cy - 30, 5, 31, ink);
            pr(cx + 8, cy - 30, 5, 31, ink);
            pr(cx - 12, cy - 29, 3, 29, 0xFF6E7F8Cu);
            pr(cx + 9, cy - 29, 3, 29, 0xFF6E7F8Cu);
            pr(cx - 13, cy - 34, 26, 6, ink);
            pr(cx - 12, cy - 33, 24, 4, 0xFF2FA39Au);
            break;
        case PROP_REEDS:
            pr(cx - 6, cy - 16, 2, 17, 0xFF3E8A52u);
            pr(cx - 1, cy - 21, 2, 22, 0xFF4FA363u);
            pr(cx + 4, cy - 14, 2, 15, 0xFF3E8A52u);
            break;
        case PROP_STUMP:
            pr(cx - 7, cy - 9, 14, 10, ink);
            pr(cx - 6, cy - 8, 12, 8, 0xFF6B4A2Au);
            pr(cx - 6, cy - 8, 12, 2, 0xFFA07C4Eu);
            break;
        default:
            break;
    }
    upload_prop_index(prop - 1);
}

static void build_wall_cell(void)
{
    unsigned int base = TILE_COLORS[TILE_WALL];
    int cx = 24;
    int cy = 40;

    memset(g_prop_cell, 0, sizeof(g_prop_cell));
    pr(cx - 15, cy - 22, 30, 15, base);
    pr(cx - 15, cy - 22, 30, 2, renderer_mix(base, 0xFFFFFFFFu, 30));
    pr(cx - 15, cy - 9, 30, 2, renderer_mix(base, 0xFF000000u, 45));
    pr(cx - 15, cy - 22, 2, 15, renderer_mix(base, 0xFF000000u, 30));
    pr(cx + 13, cy - 22, 2, 15, renderer_mix(base, 0xFF000000u, 30));
    upload_prop_index(WALL_CELL);
}

static void build_badge_cell(int prop)
{
    const unsigned char *g = BADGE_GLYPH[prop - 1];
    int r, c;

    memset(g_prop_cell, 0, sizeof(g_prop_cell));
    pr(0, 0, BADGE_SIZE, BADGE_SIZE, 0xFF0C0E14u);
    pr(1, 1, BADGE_SIZE - 2, BADGE_SIZE - 2, 0xFF1B2A4Au);
    pr(1, 1, BADGE_SIZE - 2, 1, 0xFFC9A227u);
    pr(1, BADGE_SIZE - 2, BADGE_SIZE - 2, 1, 0xFFC9A227u);
    pr(1, 1, 1, BADGE_SIZE - 2, 0xFFC9A227u);
    pr(BADGE_SIZE - 2, 1, 1, BADGE_SIZE - 2, 0xFFC9A227u);
    for (r = 0; r < 5; r++) {
        for (c = 0; c < 3; c++) {
            if (g[r] & (4 >> c)) {
                pr(4 + c * 2, 2 + r * 2, 2, 2, 0xFFE4C24Au);
            }
        }
    }
    upload_prop_index(BADGE_BASE + prop - 1);
}

/* --- публичное ------------------------------------------------------------- */

void tilemap_system_init(void)
{
    int t, v, p;
    if (g_ready) { return; }
    if (!renderer_is_ready()) { return; }
    for (t = 0; t < TILE_COUNT; t++) {
        for (v = 0; v < TILE_VARIANTS; v++) { build_tile_cell(t, v); }
    }
    for (p = 1; p < PROP_COUNT; p++) {
        build_prop_cell(p);
        build_badge_cell(p);
    }
    build_wall_cell();
    g_ready = 1;
}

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

void tilemap_upload_tile_cell(int tile, int variant, const unsigned int *rgba)
{
    int index, col, row, i;
    if (rgba == NULL) { return; }
    if (tile < 0 || tile >= TILE_COUNT) { return; }
    if (variant < 0 || variant >= TILE_VARIANTS) { return; }
    for (i = 0; i < TILE_W * TILE_H; i++) { g_tile_cell[i] = texel(rgba[i]); }
    index = tile * TILE_VARIANTS + variant;
    col = index % TILE_COLS;
    row = index / TILE_COLS;
    renderer_upload_image(VRAM_TILE_OFFSET, TILE_ATLAS_W,
                          col * TILE_W, row * TILE_H,
                          TILE_W, TILE_H, g_tile_cell);
}

void tilemap_upload_prop_cell(int prop, const unsigned int *rgba)
{
    int i;
    if (rgba == NULL) { return; }
    if (prop < 1 || prop >= PROP_COUNT) { return; }
    for (i = 0; i < PROP_CELL * PROP_CELL; i++) {
        g_prop_cell[i] = texel(rgba[i]);
    }
    upload_prop_index(prop - 1);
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
    int f;
    int p;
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

static void cell_uv(int index, int cols, int size, int w, int h,
                    float *u0, float *v0, float *u1, float *v1)
{
    int col = index % cols;
    int row = index / cols;
    *u0 = (float)(col * size);
    *v0 = (float)(row * size);
    *u1 = *u0 + (float)w;
    *v1 = *v0 + (float)h;
}

static int badge_wanted(int prop)
{
    return (prop == PROP_HOUSE || prop == PROP_CHEST ||
            prop == PROP_SIGN || prop == PROP_GATE) ? 1 : 0;
}

void tilemap_render(const TileMap *map, int cam_x, int cam_y)
{
    int sum, x, y, sx, sy, tile, prop, maxsum, variant;
    float u0, v0, u1, v1;

    if (map == NULL || !g_ready) { return; }
    maxsum = (map->w - 1) + (map->h - 1);

    renderer_texture_begin(VRAM_TILE_OFFSET, TILE_ATLAS_W, TILE_ATLAS_H);
    for (sum = 0; sum <= maxsum; sum++) {
        for (x = 0; x < map->w; x++) {
            y = sum - x;
            if (y < 0 || y >= map->h) { continue; }
            tile = map->tiles[y * map->w + x];
            if (tile == TILE_VOID) { continue; }
            tilemap_world_to_screen(map, (float)x, (float)y, 0.0f, &sx, &sy);
            sx += cam_x;
            sy += cam_y;
            if (sx < -40 || sx > 520 || sy < -48 || sy > 320) { continue; }
            variant = (int)((tile_hash(x, y) >> 8) & 3u);
            cell_uv(tile * TILE_VARIANTS + variant, TILE_COLS, TILE_W,
                    TILE_W, TILE_H, &u0, &v0, &u1, &v1);
            renderer_textured_rect((float)(sx - 16), (float)(sy - 8),
                                   32.0f, 16.0f, u0, v0, u1, v1,
                                   0xFFFFFFFFu, 0);
        }
    }
    renderer_texture_end();

    renderer_texture_begin(VRAM_FX_OFFSET, FX_ATLAS_W, FX_ATLAS_H);
    for (sum = 0; sum <= maxsum; sum++) {
        for (x = 0; x < map->w; x++) {
            y = sum - x;
            if (y < 0 || y >= map->h) { continue; }
            tile = map->tiles[y * map->w + x];
            prop = map->prop[y * map->w + x];
            if (tile != TILE_WALL && prop == PROP_NONE) { continue; }
            tilemap_world_to_screen(map, (float)x, (float)y, 0.0f, &sx, &sy);
            sx += cam_x;
            sy += cam_y;
            if (sx < -60 || sx > 540 || sy < -90 || sy > 340) { continue; }

            if (tile == TILE_WALL) {
                cell_uv(WALL_CELL, PROP_COLS, PROP_CELL, PROP_CELL, PROP_CELL,
                        &u0, &v0, &u1, &v1);
                renderer_textured_rect((float)(sx - 24), (float)(sy - 40),
                                       48.0f, 48.0f, u0, v0, u1, v1,
                                       0xFFFFFFFFu, 0);
            }
            if (prop != PROP_NONE) {
                cell_uv(prop - 1, PROP_COLS, PROP_CELL, PROP_CELL, PROP_CELL,
                        &u0, &v0, &u1, &v1);
                renderer_textured_rect((float)(sx - 24), (float)(sy - 40),
                                       48.0f, 48.0f, u0, v0, u1, v1,
                                       0xFFFFFFFFu, 0);
                if (g_markers && badge_wanted(prop)) {
                    cell_uv(BADGE_BASE + prop - 1, PROP_COLS, PROP_CELL,
                            BADGE_SIZE, BADGE_SIZE, &u0, &v0, &u1, &v1);
                    renderer_textured_rect((float)(sx + 8), (float)(sy - 30),
                                           14.0f, 14.0f, u0, v0, u1, v1,
                                           0xFFFFFFFFu, 0);
                }
            }
        }
    }
    renderer_texture_end();
}
