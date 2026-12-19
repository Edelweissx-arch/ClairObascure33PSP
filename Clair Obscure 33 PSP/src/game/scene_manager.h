/* ============================================================================
 * scene_manager.h — интерфейс менеджера сцен.
 *
 * ЧТО ТУТ:
 *   Таблица сцен. Каждая сцена — это четыре回调-функции: вход, выход,
 *   обновление логики, отрисовка. Модули поздних этапов (мир, бой, диалог)
 *   регистрируют свои сцены через scene_manager_register() и полностью
 *   заменяют встроенные.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   main.c вызывает scene_manager_init(), затем каждый кадр
 *   scene_manager_update() и scene_manager_render().
 * ==========================================================================*/

#ifndef CO_SCENE_MANAGER_H
#define CO_SCENE_MANAGER_H

#include "game_state.h"

typedef void (*SceneCallback)(void);

typedef struct {
    int           id;
    const char   *name;
    SceneCallback on_enter;
    SceneCallback on_exit;
    SceneCallback on_update;
    SceneCallback on_render;
    int           registered;
} SceneEntry;

void        scene_manager_init(void);
void        scene_manager_register(int id, const char *name,
                                   SceneCallback enter, SceneCallback exit,
                                   SceneCallback update, SceneCallback render);
void        scene_manager_change(int id);
void        scene_manager_transition(int id, int frames);
void        scene_manager_update(void);
void        scene_manager_render(void);
int         scene_manager_current(void);
const char *scene_manager_name(int id);
int         scene_manager_transitioning(void);

/* Встроенные сцены. Реализованы в scene_manager_part2.c. */
void scene_boot_enter(void);
void scene_boot_update(void);
void scene_boot_render(void);

void scene_title_enter(void);
void scene_title_update(void);
void scene_title_render(void);

void scene_world_enter(void);
void scene_world_update(void);
void scene_world_render(void);

void scene_status_enter(void);
void scene_status_update(void);
void scene_status_render(void);

#endif