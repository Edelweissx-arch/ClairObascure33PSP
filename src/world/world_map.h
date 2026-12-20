/* ============================================================================
 * world_map.h — 42 локации, биомы, фон за картой, сессия игры.
 * ==========================================================================*/

#ifndef CO_WORLD_MAP_H
#define CO_WORLD_MAP_H

#include "../graphics/tilemap.h"
#include "../graphics/sprite.h"

#define WORLD_NODE_COUNT   42
#define WORLD_LINKS_MAX    4
#define WORLD_MSG_LEN      72
#define WORLD_FOE_MAX      6

enum {
    BIO_CITY = 0, BIO_MEADOW, BIO_WATER, BIO_SANCTUARY, BIO_VILLAGE,
    BIO_CLIFF, BIO_NEST, BIO_FIELD, BIO_FOREST, BIO_CAVE, BIO_REEF,
    BIO_ASH, BIO_RUIN, BIO_SNOW, BIO_MONOLITH, BIO_COUNT
};

typedef struct {
    const char  *name;
    int          act;
    int          biome;
    int          links[WORLD_LINKS_MAX];
    int          link_count;
    int          enemy_min;
    int          enemy_max;
    int          boss;
    int          has_merchant;
    int          has_gestral;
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
void world_map_new_game(void);

void world_foes_spawn(const TileMap *map, int node);
void world_foes_update(const TileMap *map, float hx, float hy, int *battle_tid);
void world_foes_render(const TileMap *map, int cam_x, int cam_y);
int  world_foes_alive_count(void);

#endif
