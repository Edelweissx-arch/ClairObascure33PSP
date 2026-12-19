/* ============================================================================
 * world_map.h — карта мира из хабов и узлов.
 *
 * ЧТО ТУТ:
 *   12 узлов-локаций с связями, таблицами врагов, боссами, торговцами и
 *   жестралами. Состояние исследования: карта, герой, камера, шаги.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   world_map_init() один раз при старте.
 *   world_map_enter/update/render() вызываются сценой GS_WORLD.
 *   SELECT открывает карту переходов, CROSS говорит с NPC и торговцами.
 * ==========================================================================*/

#ifndef CO_WORLD_MAP_H
#define CO_WORLD_MAP_H

#include "../graphics/tilemap.h"
#include "../graphics/sprite.h"

#define WORLD_NODE_COUNT   12
#define WORLD_LINKS_MAX    4
#define WORLD_MSG_LEN      72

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

#endif