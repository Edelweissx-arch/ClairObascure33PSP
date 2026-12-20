/* ============================================================================
 * story.h — сюжет Phase 1: пролог, Акт I, гибель Густава.
 *
 * СОСТОЯНИЕ ХРАНИТСЯ В GameState (сохраняется вместе с игрой):
 *   gs->hommage_seen  — пролог просмотрен
 *   gs->chapter       — 1 = Акт I (Густав жив), 2 = Акт II (Версо в партии)
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   story_system_init() один раз.
 *   story_on_world_enter(node) при входе в узел.
 *   story_active()/story_update()/story_render() — оверлей поверх мира.
 *   story_party_slot(i) — состав партии для боя.
 * ==========================================================================*/

#ifndef CO_STORY_H
#define CO_STORY_H

#define STORY_PROLOGUE   0
#define STORY_GUSTAVE    1

#define STORY_NODE_ACT1_GATE  7   /* OLD LUMIERE — граница Акта I */

void story_system_init(void);
void story_on_world_enter(int node);
void story_start(int scene);

int  story_active(void);
void story_update(void);
void story_render(void);

int  story_party_slot(int slot);
int  story_gustave_alive(void);
int  story_act(void);
const char *story_act_name(void);

#endif
