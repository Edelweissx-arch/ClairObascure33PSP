/* ============================================================================
 * scene_manager_part2.c — встроенные сцены (часть 2 из 2). ОБНОВЛЕНО.
 *
 * ЧТО ИЗМЕНИЛОСЬ:
 *   Поднимаются все модули этапа 7: меню, диалоги и HUD.
 *   Сцена мира рисует поверх себя кампанию и уведомления.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Заменить прежний файл этим целиком.
 * ==========================================================================*/

#include <pspkernel.h>
#include <pspctrl.h>
#include <stdio.h>
#include <string.h>
#include "scene_manager.h"
#include "game_state.h"
#include "../graphics/renderer.h"
#include "../world/world_map.h"
#include "../audio/audio_manager.h"
#include "../ui/menu.h"
#include "../ui/dialog.h"
#include "../ui/hud.h"

static unsigned int g_prev_buttons = 0;
static unsigned int g_pressed = 0;
static int g_boot_timer = 0;
static int g_title_index = 0;
static int g_palette = 0;
static int g_modules_up = 0;

static const unsigned int TITLE_ACCENT[3] = {
    0xFF27A2C9u, 0xFF2F45A8u, 0xFF3CB39Eu
};
static const char *TITLE_ITEMS[3] = {
    "ENTER THE CANVAS", "ENGINE STATUS", "QUIT GAME"
};

static void scenes_read_input(void)
{
    SceCtrlData pad;
    sceCtrlReadBufferPositive(&pad, 1);
    g_pressed = pad.Buttons & ~g_prev_buttons;
    g_prev_buttons = pad.Buttons;
}

static void scenes_boot_modules(void)
{
    if (g_modules_up) { return; }
    hud_system_init();
    dialog_system_init();
    menu_system_init();
    world_map_init();
    g_modules_up = 1;
}

void scene_boot_enter(void)
{
    g_boot_timer = 0;
    renderer_petals_reset();
    scenes_boot_modules();
}

void scene_boot_update(void)
{
    scenes_read_input();
    renderer_petals_update();
    g_boot_timer++;
    if (g_boot_timer > 150 || (g_pressed & PSP_CTRL_CROSS)) {
        scene_manager_transition(GS_TITLE, 20);
    }
}

void scene_boot_render(void)
{
    int glow = g_boot_timer;
    if (glow > 100) { glow = 100; }
    renderer_gradient_v(0.0f, 0.0f, 480.0f, 272.0f, 0xFF0E0A14u, 0xFF050508u);
    renderer_petals_draw();
    renderer_rect(140.0f, 132.0f, 200.0f, 1.0f,
                  renderer_rgba(201, 162, 39, (glow * 255) / 100));
    renderer_text_center(104, 2, renderer_rgba(232, 228, 216, (glow * 255) / 100),
                         "SANDFALL TRIBUTE");
    renderer_text_center(146, 1,
                         renderer_rgba(140, 140, 150, (glow * 255) / 100),
                         "A FAN DEMAKE FOR PLAYSTATION PORTABLE");
    renderer_text_center(232, 1, 0xFF5A6068u, "LOADING CANVAS");
}

void scene_title_enter(void)
{
    g_title_index = 0;
    renderer_petals_reset();
    audio_play_music(MUSIC_TITLE);
}

void scene_title_update(void)
{
    scenes_read_input();
    renderer_petals_update();

    if (g_pressed & PSP_CTRL_UP) {
        g_title_index = (g_title_index + 2) % 3;
        audio_play_sfx(SFX_CURSOR);
    }
    if (g_pressed & PSP_CTRL_DOWN) {
        g_title_index = (g_title_index + 1) % 3;
        audio_play_sfx(SFX_CURSOR);
    }
    if (g_pressed & PSP_CTRL_TRIANGLE) {
        g_palette = (g_palette + 1) % 3;
    }
    if (g_pressed & PSP_CTRL_CROSS) {
        audio_play_sfx(SFX_CONFIRM);
        if (g_title_index == 0) {
            game_state_reset_campaign();
            game_state_set_chapter(1);
            scene_manager_transition(GS_WORLD, 20);
        } else if (g_title_index == 1) {
            scene_manager_transition(GS_MENU, 16);
        } else {
            sceKernelExitGame();
        }
    }
    if (g_pressed & PSP_CTRL_CIRCLE) { sceKernelExitGame(); }
}

void scene_title_render(void)
{
    unsigned int accent = TITLE_ACCENT[g_palette];
    int i;
    int y;

    renderer_gradient_v(0.0f, 0.0f, 480.0f, 272.0f, 0xFF1B2A4Au, 0xFF08090Eu);
    renderer_petals_draw();
    renderer_rect(0.0f, 92.0f, 480.0f, 1.0f, accent);
    renderer_text_center(48, 3, accent, "CLAIR OBSCUR");
    renderer_text_center(80, 2, 0xFFE4E4D8u, "EXPEDITION 33");
    renderer_rect(0.0f, 104.0f, 480.0f, 1.0f, accent);
    renderer_text_center(114, 1, 0xFF6B7280u, "PSP DEMAKE - CHIBI PIXEL ART");

    for (i = 0; i < 3; i++) {
        y = 150 + i * 20;
        if (i == g_title_index) {
            renderer_rect(150.0f, (float)(y - 4), 180.0f, 16.0f, 0x4027A2C9u);
            renderer_text(140, y, 1, accent, ">");
            renderer_text_center(y, 1, 0xFFE8E4D8u, TITLE_ITEMS[i]);
        } else {
            renderer_text_center(y, 1, 0xFF8C97A3u, TITLE_ITEMS[i]);
        }
    }
    renderer_text_center(226, 1, 0xFF5A6068u,
                         "D-PAD SELECT   CROSS OK   TRIANGLE PALETTE");
    renderer_text(8, 256, 1, 0xFF5A6068u, "BUILD 0.7");
    renderer_text_right(472, 256, 1, 0xFF5A6068u,
                        audio_music_name(audio_current_music()));
}

void scene_world_enter(void)
{
    world_map_enter();
}

void scene_world_update(void)
{
    world_map_update();
    hud_update();
}

void scene_world_render(void)
{
    world_map_render();
    hud_render_campaign();
    hud_render_notifications();
}

void scene_status_enter(void)
{
    renderer_petals_reset();
}

void scene_status_update(void)
{
    scenes_read_input();
    renderer_petals_update();
    if ((g_pressed & PSP_CTRL_CIRCLE) || (g_pressed & PSP_CTRL_START)) {
        scene_manager_transition(GS_TITLE, 16);
    }
}

void scene_status_render(void)
{
    GameState *gs = game_state_get();
    char line[80];
    int minutes = (int)(gs->playtime_frames / 3600u);
    int seconds = (int)((gs->playtime_frames / 60u) % 60u);

    renderer_gradient_v(0.0f, 0.0f, 480.0f, 272.0f, 0xFF14161Cu, 0xFF06070Au);
    renderer_petals_draw();
    renderer_rect(20.0f, 24.0f, 440.0f, 224.0f, 0xE0080A10u);
    renderer_rect(20.0f, 24.0f, 440.0f, 1.0f, 0xFFC9A227u);
    renderer_rect(20.0f, 247.0f, 440.0f, 1.0f, 0xFFC9A227u);
    renderer_text(36, 36, 2, 0xFFC9A227u, "ENGINE STATUS");

    snprintf(line, sizeof(line), "STATE    : %s", game_state_name(gs->current));
    renderer_text(36, 70, 1, 0xFFE8E4D8u, line);
    renderer_text(36, 86, 1, 0xFFE8E4D8u, "DISPLAY  : 480X272 / GU / 16BIT");
    renderer_text(36, 102, 1, 0xFFE8E4D8u, "UI       : MENU + DIALOG + HUD");
    snprintf(line, sizeof(line), "FRAME    : %u", gs->frame);
    renderer_text(36, 118, 1, 0xFFE8E4D8u, line);
    snprintf(line, sizeof(line), "PLAYTIME : %02d:%02d", minutes, seconds);
    renderer_text(36, 134, 1, 0xFFE8E4D8u, line);
    snprintf(line, sizeof(line), "CHAPTER  : %d   GOLD: %d",
             gs->chapter, gs->gold);
    renderer_text(36, 150, 1, 0xFFE8E4D8u, line);
    renderer_text(36, 176, 1, 0xFF8C97A3u, "BATTLE   : ACTIVE TIME + PARRY");
    renderer_text(36, 192, 1, 0xFF8C97A3u, "NPC      : 14 SPEAKERS / 3 QUESTS");
    renderer_text(36, 208, 1, 0xFF8C97A3u, "SHOP     : 14 ITEMS / 4 MERCHANTS");
    renderer_text(36, 228, 1, 0xFFC9A227u, "CIRCLE: BACK TO TITLE");
}