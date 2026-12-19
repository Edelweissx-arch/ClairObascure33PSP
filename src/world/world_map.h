/* ============================================================================
 * world_map.h — карта мира из хабов и узлов.
 *
 * ЧТО ТУТ:
 *   12 узлов, связи, таблицы врагов и боссов, состояние исследования.
 *   ДОБАВЛЕНО: видимые бродячие невроны (world_foes_*) и их отрисовка.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   world_map_init() один раз. enter/update/render вызывает сцена GS_WORLD.
 * ==========================================================================*/

#ifndef CO_WORLD_MAP_H
#define CO_WORLD_MAP_H

#include "../graphics/tilemap.h"
#include "../graphics/sprite.h"

#define WORLD_NODE_COUNT   12
#define WORLD_LINKS_MAX    4
#define WORLD_MSG_LEN      72
#define WORLD_FOE_MAX      6

typedef struct {
    const char  *name;
    int          act;
    int          variant;
    int          links[WORLD_LINKS_MAX];
    int          link_count;
    int          enemy_min;
    int          enemy_max;
    int          boss;
    int          has_merchant;
    int          has_gestral;
    unsigned int sky_top;
    unsigned int sky_bottom;
} WorldNode;

void world_map_init(void);
void world_map_enter(void);
void world_map_update(void);
void world_map_render(void);

void world_map_travel(int node);
int  world_map_current_node(void);
const WorldNode *world_map_node(int index);
const char *world_map_node_name(int index);
void world_map_message(const char *text);
void world_map_start_battle(int boss);
int  world_map_travel_open(void);
float world_map_hero_x(void);
float world_map_hero_y(void);

/* Видимые враги в мире. Реализовано в world_map_part2.c. */
void world_foes_spawn(const TileMap *map, int node);
void world_foes_update(const TileMap *map, float hero_x, float hero_y,
                       int *battle_template);
void world_foes_render(const TileMap *map, int cam_x, int cam_y);
int  world_foes_alive_count(void);

#endif
