/* ============================================================================
 * npc.h — 30 NPC в 42 локациях, 16 наборов реплик, 3 квеста жестралов.
 * ==========================================================================*/

#ifndef CO_NPC_H
#define CO_NPC_H

#include "../graphics/tilemap.h"

#define NPC_COUNT         30
#define NPC_DIALOG_COUNT  16
#define NPC_DIALOG_LINES  4
#define NPC_LINE_LEN      128
#define NPC_QUEST_COUNT   3

#define NPC_ROLE_CITIZEN      0
#define NPC_ROLE_GESTRAL      1
#define NPC_ROLE_EXPEDITIONER 2
#define NPC_ROLE_GRANDIS      3

typedef struct {
    int node, x, y;
    const char *name;
    int role, dialog, quest, character;
} NpcDef;

typedef struct {
    const char *name;
    int item, reward;
    const char *hint;
} NpcQuest;

void npc_system_init(void);
int  npc_find_near(int node, int x, int y);
const char *npc_name(int index);
int  npc_role(int index);
const char *npc_role_name(int role);

int  npc_quest_state(int quest);
void npc_quest_accept(int quest);
int  npc_quest_try_complete(int quest);
const char *npc_quest_name(int quest);
const char *npc_quest_hint(int quest);

void npc_start(int index);
int  npc_conversation_active(void);
void npc_update(void);
void npc_render(void);
void npc_render_world(const TileMap *map, int node, int cam_x, int cam_y);

#endif
