/* ============================================================================
 * menu.c — логика меню. ОБНОВЛЕНО: сохранение и загрузка.
 *
 * ЧТО ДЕЛАЕТ:
 *   Восемь пунктов главного меню, страницы партии, инвентаря, сохранения,
 *   загрузки и опций. Предметы применяются к партии на привале.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Заменить прежний файл этим целиком. Отрисовка — menu_part2.c.
 * ==========================================================================*/

#include <pspctrl.h>
#include <stdio.h>
#include <string.h>
#include "menu.h"
#include "hud.h"
#include "../game/game_state.h"
#include "../game/scene_manager.h"
#include "../input/input_handler.h"
#include "../audio/audio_manager.h"
#include "../world/merchant.h"
#include "../save/save_system.h"
#include "../graphics/renderer.h"

MenuShared g_menu;
Combatant  g_menu_party[PARTY_SLOTS];

static int g_registered = 0;
static int g_party_level = -1;
static int g_opt_music = 200;
static int g_opt_sfx = 230;
static int g_opt_master = 255;

void menu_message(const char *text)
{
    if (text == NULL) { return; }
    strncpy(g_menu.msg, text, MENU_MSG_LEN - 1);
    g_menu.msg[MENU_MSG_LEN - 1] = '\0';
    g_menu.msg_timer = 120;
}

static void menu_build_party(void)
{
    int level = 3 + game_state_chapter() * 2;
    if (g_party_level == level) { return; }
    g_party_level = level;
    combatant_make_ally(&g_menu_party[0], CHAR_MAELLE, level);
    combatant_make_ally(&g_menu_party[1], CHAR_GUSTAVE, level);
    combatant_make_ally(&g_menu_party[2], CHAR_LUNE, level);
}

void menu_system_init(void)
{
    if (g_registered) { return; }
    memset(&g_menu, 0, sizeof(g_menu));
    menu_build_party();
    scene_manager_register(GS_MENU, "MENU",
                           menu_scene_enter, NULL,
                           menu_scene_update, menu_scene_render);
    g_registered = 1;
}

static void menu_use_item(int item)
{
    Combatant *c;
    int i;
    int any_down = 0;

    if (merchant_inventory_count(item) <= 0) {
        menu_message("YOU HAVE NONE");
        audio_play_sfx(SFX_CANCEL);
        return;
    }
    if (item == 0) {
        for (i = 0; i < PARTY_SLOTS; i++) {
            combatant_heal(&g_menu_party[i], 60);
        }
        merchant_inventory_consume(item, 1);
        menu_message("THE PARTY IS MENDED");
        audio_play_sfx(SFX_HEAL);
    } else if (item == 1) {
        for (i = 0; i < PARTY_SLOTS; i++) {
            combatant_add_ap(&g_menu_party[i], 3);
        }
        merchant_inventory_consume(item, 1);
        menu_message("THE PARTY FEELS READY");
        audio_play_sfx(SFX_CONFIRM);
    } else if (item == 2) {
        for (i = 0; i < PARTY_SLOTS; i++) {
            if (!combatant_is_alive(&g_menu_party[i])) { any_down = 1; }
        }
        if (!any_down) {
            menu_message("NO ONE HAS FALLEN");
            audio_play_sfx(SFX_CANCEL);
            return;
        }
        for (i = 0; i < PARTY_SLOTS; i++) {
            c = &g_menu_party[i];
            if (!combatant_is_alive(c)) {
                c->alive = 1;
                c->status = CS_ALIVE;
                c->hp = c->hp_max / 2;
            }
        }
        merchant_inventory_consume(item, 1);
        menu_message("THE FALLEN RISE AGAIN");
        audio_play_sfx(SFX_LEVELUP);
    } else {
        menu_message("USE IT AT A FORGE");
        audio_play_sfx(SFX_CANCEL);
    }
}

static void menu_update_main(void)
{
    if (input_repeat(PSP_CTRL_UP)) {
        g_menu.cursor_main = (g_menu.cursor_main + MENU_MAIN_ITEMS - 1) %
                             MENU_MAIN_ITEMS;
        audio_play_sfx(SFX_CURSOR);
    }
    if (input_repeat(PSP_CTRL_DOWN)) {
        g_menu.cursor_main = (g_menu.cursor_main + 1) % MENU_MAIN_ITEMS;
        audio_play_sfx(SFX_CURSOR);
    }
    if (input_pressed(PSP_CTRL_CROSS)) {
        audio_play_sfx(SFX_CONFIRM);
        switch (g_menu.cursor_main) {
            case 0: game_state_request(GS_WORLD); break;
            case 1: g_menu.page = MENU_PARTY; g_menu.party_index = 0; break;
            case 2: g_menu.page = MENU_ITEMS; g_menu.cursor_items = 0;
                    g_menu.top_items = 0; break;
            case 3: dialog_begin(0, GS_MENU); break;
            case 4: g_menu.page = MENU_SAVE;
                    g_menu.cursor_slot = save_system_last_slot();
                    save_system_refresh(); break;
            case 5: g_menu.page = MENU_LOAD;
                    g_menu.cursor_slot = save_system_last_slot();
                    save_system_refresh(); break;
            case 6: g_menu.page = MENU_OPTIONS;
                    g_menu.cursor_options = 0; break;
            default: game_state_request(GS_TITLE); break;
        }
    }
    if (input_pressed(PSP_CTRL_CIRCLE)) {
        audio_play_sfx(SFX_CANCEL);
        game_state_request(GS_WORLD);
    }
}

static void menu_update_party(void)
{
    if (input_repeat(PSP_CTRL_LEFT)) {
        g_menu.party_index = (g_menu.party_index + PARTY_SLOTS - 1) %
                             PARTY_SLOTS;
        audio_play_sfx(SFX_CURSOR);
    }
    if (input_repeat(PSP_CTRL_RIGHT)) {
        g_menu.party_index = (g_menu.party_index + 1) % PARTY_SLOTS;
        audio_play_sfx(SFX_CURSOR);
    }
    if (input_pressed(PSP_CTRL_CIRCLE)) {
        g_menu.page = MENU_MAIN;
        audio_play_sfx(SFX_CANCEL);
    }
}

static void menu_update_items(void)
{
    if (input_repeat(PSP_CTRL_UP)) {
        g_menu.cursor_items = (g_menu.cursor_items + SHOP_ITEM_COUNT - 1) %
                              SHOP_ITEM_COUNT;
        audio_play_sfx(SFX_CURSOR);
    }
    if (input_repeat(PSP_CTRL_DOWN)) {
        g_menu.cursor_items = (g_menu.cursor_items + 1) % SHOP_ITEM_COUNT;
        audio_play_sfx(SFX_CURSOR);
    }
    if (g_menu.cursor_items < g_menu.top_items) {
        g_menu.top_items = g_menu.cursor_items;
    }
    if (g_menu.cursor_items >= g_menu.top_items + SHOP_LIST_VISIBLE) {
        g_menu.top_items = g_menu.cursor_items - SHOP_LIST_VISIBLE + 1;
    }
    if (input_pressed(PSP_CTRL_CROSS)) { menu_use_item(g_menu.cursor_items); }
    if (input_pressed(PSP_CTRL_CIRCLE)) {
        g_menu.page = MENU_MAIN;
        audio_play_sfx(SFX_CANCEL);
    }
}

static void menu_update_slot(int loading)
{
    if (input_repeat(PSP_CTRL_UP)) {
        g_menu.cursor_slot = (g_menu.cursor_slot + SAVE_SLOT_COUNT - 1) %
                             SAVE_SLOT_COUNT;
        audio_play_sfx(SFX_CURSOR);
    }
    if (input_repeat(PSP_CTRL_DOWN)) {
        g_menu.cursor_slot = (g_menu.cursor_slot + 1) % SAVE_SLOT_COUNT;
        audio_play_sfx(SFX_CURSOR);
    }
    if (input_pressed(PSP_CTRL_CROSS)) {
        if (loading) {
            if (save_system_load(g_menu.cursor_slot)) {
                g_party_level = -1;
                menu_build_party();
                menu_message(save_system_status());
                game_state_request(GS_WORLD);
            } else {
                menu_message(save_system_status());
            }
        } else {
            menu_message(save_system_save(g_menu.cursor_slot)
                         ? "EXPEDITION RECORDED" : "WRITE FAILED");
        }
    }
    if (input_pressed(PSP_CTRL_SQUARE)) {
        save_system_delete(g_menu.cursor_slot);
        menu_message(save_system_status());
    }
    if (input_pressed(PSP_CTRL_CIRCLE)) {
        g_menu.page = MENU_MAIN;
        audio_play_sfx(SFX_CANCEL);
    }
}

static void menu_adjust_option(int dir)
{
    GameState *gs = game_state_get();
    int step = 16;

    switch (g_menu.cursor_options) {
        case OPT_MUSIC:
            g_opt_music = math_clamp_range(g_opt_music + dir * step);
            audio_set_music_volume(g_opt_music);
            hud_notify("MUSIC VOLUME", 60);
            break;
        case OPT_SFX:
            g_opt_sfx += dir * step;
            if (g_opt_sfx < 0) { g_opt_sfx = 0; }
            if (g_opt_sfx > 255) { g_opt_sfx = 255; }
            audio_set_sfx_volume(g_opt_sfx);
            hud_notify("EFFECT VOLUME", 60);
            break;
        case OPT_MASTER:
            g_opt_master += dir * step;
            if (g_opt_master < 0) { g_opt_master = 0; }
            if (g_opt_master > 255) { g_opt_master = 255; }
            audio_set_master_volume(g_opt_master);
            hud_notify("MASTER VOLUME", 60);
            break;
        case OPT_DIFFICULTY:
            gs->difficulty += dir;
            if (gs->difficulty < 0) { gs->difficulty = 0; }
            if (gs->difficulty > 3) { gs->difficulty = 3; }
            hud_notify("DIFFICULTY CHANGED", 60);
            break;
        default:
            input_set_confirm_circle(!input_state()->confirm_circle);
            hud_notify("CONFIRM BUTTON SET", 60);
            break;
    }
}

static void menu_update_options(void)
{
    if (input_repeat(PSP_CTRL_UP)) {
        g_menu.cursor_options = (g_menu.cursor_options + OPT_COUNT - 1) %
                                OPT_COUNT;
        audio_play_sfx(SFX_CURSOR);
    }
    if (input_repeat(PSP_CTRL_DOWN)) {
        g_menu.cursor_options = (g_menu.cursor_options + 1) % OPT_COUNT;
        audio_play_sfx(SFX_CURSOR);
    }
    if (input_repeat(PSP_CTRL_LEFT)) { menu_adjust_option(-1); }
    if (input_repeat(PSP_CTRL_RIGHT)) { menu_adjust_option(1); }
    if (input_pressed(PSP_CTRL_CROSS) || input_pressed(PSP_CTRL_CIRCLE)) {
        g_menu.page = MENU_MAIN;
        audio_play_sfx(SFX_CANCEL);
    }
}

void menu_scene_enter(void)
{
    g_menu.page = MENU_MAIN;
    g_menu.cursor_main = 0;
    g_menu.cursor_items = 0;
    g_menu.top_items = 0;
    g_menu.cursor_options = 0;
    g_menu.cursor_slot = 0;
    g_menu.party_index = 0;
    g_menu.msg[0] = '\0';
    g_menu.msg_timer = 0;
    menu_build_party();
    renderer_petals_reset();
    audio_play_music(MUSIC_LUMIERE);
    input_clear();
}

void menu_scene_update(void)
{
    renderer_petals_update();
    hud_update();
    if (g_menu.msg_timer > 0) { g_menu.msg_timer--; }

    switch (g_menu.page) {
        case MENU_MAIN:    menu_update_main();          break;
        case MENU_PARTY:   menu_update_party();         break;
        case MENU_ITEMS:   menu_update_items();         break;
        case MENU_SAVE:    menu_update_slot(0);         break;
        case MENU_LOAD:    menu_update_slot(1);         break;
        case MENU_OPTIONS: menu_update_options();       break;
        default: g_menu.page = MENU_MAIN; break;
    }
}