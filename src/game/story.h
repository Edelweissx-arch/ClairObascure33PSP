/* ============================================================================
 * story.h — катсцены: гоммаж Софи, отплытие, гибель Густава, финал.
 * ==========================================================================*/

#ifndef CO_STORY_H
#define CO_STORY_H

#define STORY_SOPHIE   0
#define STORY_DEPART   1
#define STORY_GUSTAVE  2
#define STORY_ENDING   3

void story_system_init(void);
void story_start(int scene);
int  story_active(void);
void story_update(void);
void story_render(void);

int  story_party_slot(int slot);
int  story_gustave_alive(void);
int  story_act(void);
const char *story_act_name(void);

#endif
