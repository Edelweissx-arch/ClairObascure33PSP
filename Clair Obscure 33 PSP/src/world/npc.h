/* ============================================================================
 * npc.h — NPC, диалоги и квесты жестралов.
 *
 * ЧТО ТУТ:
 *   Таблица NPC по узлам, таблица диалогов (по 4 строки), три квеста
 *   жестралов с предметами-целями и наградами. Состояние разговора
 *   с эффектом печатной машинки.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   npc_system_init() один раз. npc_find_near() ищет NPC рядом с героем.
 *   npc_start(index) открывает разговор, npc_update/npc_render ведут его.
 * ==========================================================================*/

#ifndef CO_NPC_H
#define CO_NPC_H

#include "../graphics/tilemap.h"

#define NPC_COUNT        14
#define NPC_DIALOG_COUNT 10
#define NPC_DIALOG_LINES 4
#define NPC_LINE_LEN     100
#define NPC_QUEST_COUNT  3

#define NPC_ROLE_CITIZEN       0
#define NPC_ROLE_GESTRAL       1
#define NPC_ROLE_EXPEDITIONER  2
#define NPC_ROLE_GRANDIS       3

typedef struct {
    int         node;
    int         x;
    int         y;
    const char *name;
    int         role;
    int         dialog;
    int         quest;
    int         character;
} NpcDef;

typedef struct {
    const char *name;
    int         item;
    int         reward;
    const char *hint;
} NpcQuest;

void npc_system_init(void);
int  npc_find_near(int node, int x, int y);
const char *npc_name(int index);
const char *npc_role_name(int role);
int  npc_role(int index);

void npc_start(int index);
int  npc_conversation_active(void);
void npc_update(void);
void npc_render(void);
void npc_render_world(const TileMap *map, int node, int cam_x, int cam_y);

int  npc_quest_state(int quest);
void npc_quest_accept(int quest);
int  npc_quest_try_complete(int quest);
const char *npc_quest_name(int quest);
const char *npc_quest_hint(int quest);

#endif