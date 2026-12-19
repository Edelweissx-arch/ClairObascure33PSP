/* ============================================================================
 * menu.h — игровое меню. ОБНОВЛЕНО: сохранения и недостающие include.
 *
 * ЧТО ИЗМЕНИЛОСЬ:
 *   Добавлены страницы SAVE и LOAD, 8 пунктов главного меню.
 *   Подключены input_handler.h и dialog.h — без них menu_part2.c не
 *   компилировался (input_state() был необъявлен).
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Заменить прежний файл этим целиком.
 * ==========================================================================*/

#ifndef CO_MENU_H
#define CO_MENU_H

#include "../battle/combatant.h"
#include "../input/input_handler.h"
#include "dialog.h"

#define MENU_MSG_LEN    64
#define MENU_MAIN_ITEMS 8

typedef enum {
    MENU_MAIN = 0,
    MENU_PARTY,
    MENU_ITEMS,
    MENU_SAVE,
    MENU_LOAD,
    MENU_OPTIONS,
    MENU_PAGE_COUNT
} MenuPage;

typedef enum {
    OPT_MUSIC = 0,
    OPT_SFX,
    OPT_MASTER,
    OPT_DIFFICULTY,
    OPT_CONFIRM,
    OPT_COUNT
} MenuOption;

typedef struct {
    int  page;
    int  cursor_main;
    int  cursor_party;
    int  cursor_items;
    int  top_items;
    int  cursor_options;
    int  cursor_slot;
    int  party_index;
    int  msg_timer;
    char msg[MENU_MSG_LEN];
} MenuShared;

extern MenuShared g_menu;
extern Combatant  g_menu_party[PARTY_SLOTS];

void menu_system_init(void);
void menu_message(const char *text);
void menu_scene_enter(void);
void menu_scene_update(void);
void menu_scene_render(void);

#endif