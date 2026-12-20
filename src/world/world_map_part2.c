/* ============================================================================
 * world_map_part2.c — видимые невроны: крупный силуэт, метка, указатели.
 * ==========================================================================*/

#include <stddef.h>
#include "world_map.h"
#include "../battle/combatant.h"
#include "../game/game_state.h"
#include "../graphics/renderer.h"

typedef struct {
    int   tid;
    float x, y;
    int   timer;
    int   alive;
    int   respawn;
    int   phase;
} WorldFoe;

static WorldFoe g_foe[WORLD_FOE_MAX];

static const int FB_DX[10] = { 8, -8, 0, 0, 8, -8, 8, -8, 12, 0 };
static const int FB_DY[10] = { 0, 0, 8, -8, 8, -8, -8, 8, 0, 12 };

int world_foes_alive_count(void)
{
    int i, n = 0;
    for (i = 0; i < WORLD_FOE_MAX; i++) { if (g_foe[i].alive) { n++; } }
    return n;
}

static int foe_far(float x, float y, int min_dist)
{
    int i;
    float dx, dy;
    for (i = 0; i < WORLD_FOE_MAX; i++) {
        if (!g_foe[i].alive) { continue; }
        dx = g_foe[i].x - x;
        dy = g_foe[i].y - y;
        if (dx < 0) { dx = -dx; }
        if (dy < 0) { dy = -dy; }
        if (dx < (float)min_dist && dy < (float)min_dist) { return 0; }
    }
    return 1;
}

static int foe_pick(const TileMap *map, float hx, float hy,
                    float *ox, float *oy)
{
    int attempt, k, x, y;
    float dx, dy;

    for (attempt = 0; attempt < 200; attempt++) {
        x = (int)(game_rand() % (unsigned int)map->w);
        y = (int)(game_rand() % (unsigned int)map->h);
        if (!tilemap_walkable(map, x, y)) { continue; }
        dx = (float)x - hx;
        dy = (float)y - hy;
        if (dx < 0) { dx = -dx; }
        if (dy < 0) { dy = -dy; }
        if (dx < 5.0f || dy < 5.0f) { continue; }
        if (!foe_far((float)x, (float)y, 3)) { continue; }
        *ox = (float)x;
        *oy = (float)y;
        return 1;
    }
    for (k = 0; k < 10; k++) {
        x = (int)hx + FB_DX[k];
        y = (int)hy + FB_DY[k];
        if (x < 1 || y < 1 || x >= map->w - 1 || y >= map->h - 1) { continue; }
        if (!tilemap_walkable(map, x, y)) { continue; }
        if (!foe_far((float)x, (float)y, 1)) { continue; }
        *ox = (float)x;
        *oy = (float)y;
        return 1;
    }
    return 0;
}

void world_foes_spawn(const TileMap *map, int node)
{
    const WorldNode *n = world_map_node(node);
    int count = (n->act >= 2) ? 4 : 3;
    int i;
    float fx = 0.0f, fy = 0.0f;

    if (count > WORLD_FOE_MAX) { count = WORLD_FOE_MAX; }
    for (i = 0; i < WORLD_FOE_MAX; i++) {
        g_foe[i].alive = 0;
        g_foe[i].respawn = 0;
        g_foe[i].tid = n->enemy_min;
        g_foe[i].x = 0.0f;
        g_foe[i].y = 0.0f;
        g_foe[i].timer = 0;
        g_foe[i].phase = i * 9;
    }
    for (i = 0; i < count; i++) {
        if (!foe_pick(map, 8.0f, 8.0f, &fx, &fy)) { continue; }
        g_foe[i].tid = n->enemy_min +
            (int)(game_rand() %
                  (unsigned int)(n->enemy_max - n->enemy_min + 1));
        g_foe[i].x = fx;
        g_foe[i].y = fy;
        g_foe[i].timer = 25 + (int)(game_rand() % 70u);
        g_foe[i].alive = 1;
    }
}

void world_foes_update(const TileMap *map, float hero_x, float hero_y,
                       int *battle_template)
{
    int i, nx, ny;
    float dx, dy, fx, fy;

    if (battle_template != NULL) { *battle_template = -1; }

    for (i = 0; i < WORLD_FOE_MAX; i++) {
        WorldFoe *f = &g_foe[i];

        if (!f->alive) {
            if (f->respawn > 0) {
                f->respawn--;
                if (f->respawn == 0 &&
                    foe_pick(map, hero_x, hero_y, &fx, &fy)) {
                    f->x = fx;
                    f->y = fy;
                    f->alive = 1;
                    f->timer = 30;
                }
            }
            continue;
        }

        dx = f->x - hero_x;
        dy = f->y - hero_y;
        if (dx < 0.9f && dx > -0.9f && dy < 0.9f && dy > -0.9f) {
            f->alive = 0;
            f->respawn = 420;
            if (battle_template != NULL) { *battle_template = f->tid; }
            return;
        }

        f->timer--;
        if (f->timer <= 0) {
            f->timer = 25 + (int)(game_rand() % 70u);
            switch (game_rand() % 4u) {
                case 0: nx = (int)f->x + 1; ny = (int)f->y; break;
                case 1: nx = (int)f->x - 1; ny = (int)f->y; break;
                case 2: nx = (int)f->x; ny = (int)f->y + 1; break;
                default: nx = (int)f->x; ny = (int)f->y - 1; break;
            }
            if (tilemap_walkable(map, nx, ny)) {
                f->x = (float)nx;
                f->y = (float)ny;
            }
        }
    }
}

static void draw_foe(int tid, int sx, int sy, int phase)
{
    const EnemyTemplate *t = combatant_enemy_template(tid);
    unsigned int body = t->tint;
    unsigned int dark = renderer_mix(body, 0xFF000000u, 95);
    unsigned int lite = renderer_mix(body, 0xFFFFFFFFu, 40);
    int bob = (int)(((game_state_get()->frame + (unsigned int)phase) / 24u) % 2u);
    int w = 22 + t->size * 8;
    int h = 20 + t->size * 8;
    int x0 = sx - w / 2;
    int y0 = sy - h + 6 - bob;

    renderer_rect((float)(x0 - 1), (float)(sy + 4), (float)(w + 2), 3.0f,
                  0x70000000u);
    renderer_rect((float)(x0 - 2), (float)(y0 - 2), (float)(w + 4),
                  (float)(h + 4), 0xFF0C0E14u);
    renderer_rect((float)x0, (float)y0, (float)w, (float)h, body);
    renderer_rect((float)x0, (float)y0, (float)w, 2.0f, lite);
    renderer_rect((float)x0, (float)(y0 + h - 3), (float)w, 3.0f, dark);

    renderer_rect((float)(x0 + 2), (float)(y0 - 10), (float)(w - 4), 9.0f,
                  0xFF0C0E14u);
    renderer_rect((float)(x0 + 3), (float)(y0 - 9), (float)(w - 6), 7.0f, body);
    renderer_rect((float)(x0 + 4), (float)(y0 - 8), 4.0f, 4.0f, 0xFFE8E4D8u);
    renderer_rect((float)(x0 + w - 8), (float)(y0 - 8), 4.0f, 4.0f,
                  0xFFE8E4D8u);
    renderer_rect((float)(x0 + 5), (float)(y0 - 7), 2.0f, 2.0f, 0xFF101014u);
    renderer_rect((float)(x0 + w - 7), (float)(y0 - 7), 2.0f, 2.0f,
                  0xFF101014u);

    renderer_rect((float)(sx - 4), (float)(y0 - 20), 8.0f, 8.0f, 0xFF0C0E14u);
    renderer_rect((float)(sx - 3), (float)(y0 - 19), 6.0f, 6.0f, 0xFFD2483Fu);
}

static void draw_edge(int sx, int sy)
{
    int ex = sx, ey = sy;
    if (ex < 26) { ex = 26; }
    if (ex > 454) { ex = 454; }
    if (ey < 32) { ey = 32; }
    if (ey > 208) { ey = 208; }
    renderer_rect((float)(ex - 5), (float)(ey - 5), 10.0f, 10.0f, 0xFF0C0E14u);
    renderer_rect((float)(ex - 3), (float)(ey - 4), 6.0f, 8.0f, 0xFFD2483Fu);
    renderer_rect((float)(ex - 4), (float)(ey - 3), 8.0f, 6.0f, 0xFFD2483Fu);
}

void world_foes_render(const TileMap *map, int cam_x, int cam_y)
{
    int i, sx, sy;
    for (i = 0; i < WORLD_FOE_MAX; i++) {
        if (!g_foe[i].alive) { continue; }
        tilemap_world_to_screen(map, g_foe[i].x, g_foe[i].y, 0.0f, &sx, &sy);
        sx += cam_x;
        sy += cam_y;
        if (sx < -40 || sx > 520 || sy < -60 || sy > 320) {
            draw_edge(sx, sy);
            continue;
        }
        draw_foe(g_foe[i].tid, sx, sy, g_foe[i].phase);
    }
}
