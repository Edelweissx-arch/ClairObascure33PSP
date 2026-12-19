/* ============================================================================
 * world_map_part2.c — видимые бродячие невроны в мире.
 *
 * ЧТО ДЕЛАЕТ:
 *   При входе в узел расставляет 3-5 невронов по проходимым тайлам.
 *   Они медленно бродят. Если герой подходит вплотную — начинается бой
 *   с этим шаблоном, и неврон исчезает (позже возрождается в другом месте).
 *   Рисует их цветными фигурами в стиле боевых врагов + мигающая метка.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Файл кладётся в src/world/. Вызывается из world_map.c.
 * ==========================================================================*/

#include <string.h>
#include "world_map.h"
#include "../battle/combatant.h"
#include "../game/game_state.h"
#include "../graphics/renderer.h"

typedef struct {
    int   tid;
    float x;
    float y;
    int   timer;
    int   alive;
    int   respawn;
} WorldFoe;

static WorldFoe g_foe[WORLD_FOE_MAX];

int world_foes_alive_count(void)
{
    int i;
    int n = 0;
    for (i = 0; i < WORLD_FOE_MAX; i++) {
        if (g_foe[i].alive) { n++; }
    }
    return n;
}

static int foe_pick_tile(const TileMap *map, float *ox, float *oy)
{
    int attempt;
    for (attempt = 0; attempt < 40; attempt++) {
        int x = (int)(game_rand() % (unsigned int)map->w);
        int y = (int)(game_rand() % (unsigned int)map->h);
        if (!tilemap_walkable(map, x, y)) { continue; }
        if (x < 4 || y < 4) { continue; }
        *ox = (float)x;
        *oy = (float)y;
        return 1;
    }
    return 0;
}

void world_foes_spawn(const TileMap *map, int node)
{
    const WorldNode *n = world_map_node(node);
    int count = 3 + n->act;
    int i;
    float fx = 0.0f;
    float fy = 0.0f;

    if (count > WORLD_FOE_MAX) { count = WORLD_FOE_MAX; }
    for (i = 0; i < WORLD_FOE_MAX; i++) {
        g_foe[i].alive = 0;
        g_foe[i].respawn = 0;
        g_foe[i].tid = n->enemy_min;
        g_foe[i].x = 0.0f;
        g_foe[i].y = 0.0f;
        g_foe[i].timer = 0;
    }
    for (i = 0; i < count; i++) {
        if (!foe_pick_tile(map, &fx, &fy)) { continue; }
        g_foe[i].tid = n->enemy_min +
            (int)(game_rand() %
                  (unsigned int)(n->enemy_max - n->enemy_min + 1));
        g_foe[i].x = fx;
        g_foe[i].y = fy;
        g_foe[i].timer = 20 + (int)(game_rand() % 60u);
        g_foe[i].alive = 1;
    }
}

void world_foes_update(const TileMap *map, float hero_x, float hero_y,
                       int *battle_template)
{
    int i;
    if (battle_template != NULL) { *battle_template = -1; }

    for (i = 0; i < WORLD_FOE_MAX; i++) {
        WorldFoe *f = &g_foe[i];
        float dx;
        float dy;
        int nx;
        int ny;

        if (!f->alive) {
            if (f->respawn > 0) {
                f->respawn--;
                if (f->respawn == 0) {
                    float fx = 0.0f;
                    float fy = 0.0f;
                    if (foe_pick_tile(map, &fx, &fy)) {
                        f->x = fx;
                        f->y = fy;
                        f->alive = 1;
                        f->timer = 30;
                    }
                }
            }
            continue;
        }

        dx = f->x - hero_x;
        dy = f->y - hero_y;
        if (dx < 0.9f && dx > -0.9f && dy < 0.9f && dy > -0.9f) {
            f->alive = 0;
            f->respawn = 400;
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

static void draw_foe(int tid, int sx, int sy)
{
    const EnemyTemplate *t = combatant_enemy_template(tid);
    unsigned int body = t->tint;
    unsigned int dark = renderer_mix(body, 0xFF000000u, 90);
    int w = 18 + t->size * 6;
    int h = 16 + t->size * 6;
    int blink = (int)((game_state_get()->frame / 20u) % 2u);

    renderer_rect((float)(sx - w / 2), (float)(sy + 10), (float)w, 3.0f,
                  0x60000000u);
    renderer_rect((float)(sx - w / 2), (float)(sy - h + 8), (float)w,
                  (float)h, body);
    renderer_rect((float)(sx - w / 2), (float)(sy - h + 8), (float)w, 2.0f,
                  dark);
    renderer_rect((float)(sx - w / 2 + 3), (float)(sy - h + 2),
                  (float)(w - 6), 7.0f, body);
    renderer_rect((float)(sx - w / 2 + 4), (float)(sy - h + 4), 2.0f, 2.0f,
                  0xFF101014u);
    renderer_rect((float)(sx + w / 2 - 6), (float)(sy - h + 4), 2.0f, 2.0f,
                  0xFF101014u);
    if (blink) {
        renderer_rect((float)(sx - 2), (float)(sy - h - 6), 4.0f, 4.0f,
                      0xFFC9A227u);
    }
}

void world_foes_render(const TileMap *map, int cam_x, int cam_y)
{
    int i;
    int sx;
    int sy;
    for (i = 0; i < WORLD_FOE_MAX; i++) {
        if (!g_foe[i].alive) { continue; }
        tilemap_world_to_screen(map, g_foe[i].x, g_foe[i].y, 0.0f, &sx, &sy);
        sx += cam_x;
        sy += cam_y;
        if (sx < -40 || sx > 520 || sy < -60 || sy > 320) { continue; }
        draw_foe(g_foe[i].tid, sx, sy);
    }
}
