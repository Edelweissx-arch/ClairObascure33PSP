/* ============================================================================
 * quest.h — сквозной 메인-квест. Прогресс хранится в gs->flags[0..15],
 *   поэтому переживает save/load без изменения формата сохранения.
 * ==========================================================================*/

#ifndef CO_QUEST_H
#define CO_QUEST_H

#define MQ_COUNT 16

void quest_reset(void);
int  quest_stage(void);
int  quest_done(void);
int  quest_milestone(int i);
void quest_set(int i);

const char *quest_title(void);
const char *quest_hint(void);
int  quest_required(int node);
int  quest_node_open(int node);

void quest_on_talk(int node, int npc_index);
void quest_on_chest(int node);
void quest_on_boss(int node, int enemy_id);
void quest_on_visit(int node);

void quest_render_tracker(void);

#endif
