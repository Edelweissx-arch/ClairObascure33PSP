/* ============================================================================
 * scene_manager.c — ядро менеджера сцен. ФИНАЛЬНАЯ ВЕРСИЯ.
 *
 * ЧТО ДЕЛАЕТ:
 *   Таблица сцен, колбэки входа/выхода, переходы с затемнением.
 *   ИСПРАВЛЕНО: запрос смены сцены, пришедший во время осветления,
 *   больше не теряется — он запоминается и выполняется после fade-in.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Заменить прежний файл этим целиком.
 * ==========================================================================*/

#include <string.h>
#include "scene_manager.h"
#include "game_state.h"
#include "../graphics/renderer.h"
#include "../graphics/sprite.h"
#include "../graphics/tilemap.h"

static SceneEntry g_scenes[GS_COUNT];
static int g_current_scene = GS_BOOT;
static int g_trans_mode = 0;
static int g_trans_target = GS_BOOT;
static int g_trans_frames = 16;
static int g_pending = -1;
static int g_ready = 0;

static void scene_invoke(SceneCallback fn)
{
    if (fn != NULL) { fn(); }
}

static void scene_register_internal(int id, const char *name,
                                    SceneCallback enter, SceneCallback exit,
                                    SceneCallback update, SceneCallback render)
{
    if (id < 0 || id >= GS_COUNT) { return; }
    g_scenes[id].id = id;
    g_scenes[id].name = name;
    g_scenes[id].on_enter = enter;
    g_scenes[id].on_exit = exit;
    g_scenes[id].on_update = update;
    g_scenes[id].on_render = render;
    g_scenes[id].registered = 1;
}

void scene_manager_register(int id, const char *name,
                            SceneCallback enter, SceneCallback exit,
                            SceneCallback update, SceneCallback render)
{
    if (id < 0 || id >= GS_COUNT) { return; }
    if (g_scenes[id].registered && g_current_scene == id) {
        scene_invoke(g_scenes[id].on_exit);
    }
    scene_register_internal(id, name, enter, exit, update, render);
    if (g_current_scene == id) {
        scene_invoke(g_scenes[id].on_enter);
    }
}

void scene_manager_init(void)
{
    int i;

    for (i = 0; i < GS_COUNT; i++) {
        g_scenes[i].id = i;
        g_scenes[i].name = game_state_name(i);
        g_scenes[i].on_enter = NULL;
        g_scenes[i].on_exit = NULL;
        g_scenes[i].on_update = NULL;
        g_scenes[i].on_render = NULL;
        g_scenes[i].registered = 0;
    }

    sprite_system_init();
    tilemap_system_init();

    scene_register_internal(GS_BOOT, "BOOT",
                            scene_boot_enter, NULL,
                            scene_boot_update, scene_boot_render);
    scene_register_internal(GS_TITLE, "TITLE",
                            scene_title_enter, NULL,
                            scene_title_update, scene_title_render);
    scene_register_internal(GS_WORLD, "WORLD",
                            scene_world_enter, NULL,
                            scene_world_update, scene_world_render);

    for (i = GS_BATTLE; i < GS_COUNT; i++) {
        scene_register_internal(i, game_state_name(i),
                                scene_status_enter, NULL,
                                scene_status_update, scene_status_render);
    }

    g_current_scene = GS_BOOT;
    g_trans_mode = 0;
    g_trans_target = GS_BOOT;
    g_trans_frames = 16;
    g_pending = -1;
    g_ready = 1;

    game_state_set(GS_BOOT);
    scene_invoke(g_scenes[GS_BOOT].on_enter);
    game_state_fade_in(20);
}

void scene_manager_change(int id)
{
    if (!g_ready) { return; }
    if (id < 0 || id >= GS_COUNT) { return; }
    if (!g_scenes[id].registered) { return; }
    if (id == g_current_scene) { return; }
    scene_invoke(g_scenes[g_current_scene].on_exit);
    g_current_scene = id;
    game_state_set(id);
    scene_invoke(g_scenes[id].on_enter);
}

void scene_manager_transition(int id, int frames)
{
    if (!g_ready) { return; }
    if (id < 0 || id >= GS_COUNT) { return; }
    if (!g_scenes[id].registered) { return; }
    if (frames < 2) { frames = 2; }
    if (g_trans_mode != 0) {
        g_pending = id;
        return;
    }
    g_trans_target = id;
    g_trans_frames = frames;
    g_trans_mode = 1;
    game_state_fade_out(frames);
}

int scene_manager_transitioning(void)
{
    return (g_trans_mode != 0) ? 1 : 0;
}

void scene_manager_update(void)
{
    int requested;

    if (!g_ready) { return; }

    game_state_update();

    requested = game_state_take_request();
    if (requested >= 0 && requested != g_current_scene) {
        if (g_trans_mode == 0) {
            scene_manager_transition(requested, 16);
        } else {
            g_pending = requested;
        }
    }

    if (g_trans_mode == 1) {
        if (game_state_fade_done()) {
            scene_manager_change(g_trans_target);
            game_state_fade_in(g_trans_frames);
            g_trans_mode = 2;
        }
        return;
    }

    if (g_trans_mode == 2) {
        if (game_state_fade_done()) {
            g_trans_mode = 0;
            if (g_pending >= 0 && g_pending != g_current_scene) {
                int target = g_pending;
                g_pending = -1;
                scene_manager_transition(target, 12);
                return;
            }
            g_pending = -1;
        }
    }

    if (g_trans_mode == 0) {
        scene_invoke(g_scenes[g_current_scene].on_update);
    }
}

void scene_manager_render(void)
{
    float fade;
    if (!g_ready) { return; }
    scene_invoke(g_scenes[g_current_scene].on_render);
    fade = game_state_fade_amount();
    if (fade > 0.001f) {
        renderer_fade(fade);
    }
}

int scene_manager_current(void)
{
    return g_current_scene;
}

const char *scene_manager_name(int id)
{
    if (id < 0 || id >= GS_COUNT) { return "UNKNOWN"; }
    if (g_scenes[id].name == NULL) { return "UNKNOWN"; }
    return g_scenes[id].name;
}