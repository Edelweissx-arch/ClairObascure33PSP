/* ============================================================================
 * menu_part2.c — отрисовка меню. ОБНОВЛЕНО: страницы SAVE и LOAD.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Заменить прежний файл этим целиком. Работает вместе с menu.c.
 * ==========================================================================*/

#include <pspctrl.h>
#include <stdio.h>
#include <string.h>
#include "menu.h"
#include "hud.h"
#include "../game/game_state.h"
#include "../world/merchant.h"
#include "../save/save_system.h"
#include "../audio/audio_manager.h"
#include "../input/input_handler.h"
#include "../graphics/renderer.h"
#include "../graphics/sprite.h"

static const char *DIFF_NAMES[4] = {
    "STORY", "EXPEDITIONER", "EXPERT", "SANSPITIE"
};

static const char *MAIN_ITEMS[MENU_MAIN_ITEMS] = {
    "RESUME EXPEDITION", "PARTY", "ITEMS", "STORY",
    "SAVE", "LOAD", "OPTIONS", "QUIT TO TITLE"
};

static void menu_background(void)
{
    renderer_gradient_v(0.0f, 0.0f, 480.0f, 272.0f, 0xFF22304Au, 0xFF08090Eu);
    renderer_petals_draw();
    renderer_rect(16.0f, 16.0f, 448.0f, 240.0f, 0xE80A0C12u);
    renderer_rect(16.0f, 16.0f, 448.0f, 1.0f, 0xFFC9A227u);
    renderer_rect(16.0f, 255.0f, 448.0f, 1.0f, 0xFFC9A227u);
}

static void menu_render_main(void)
{
    char line[40];
    int minutes;
    int seconds;
    int i;
    int y;
    GameState *gs = game_state_get();

    renderer_text(32, 28, 2, 0xFFC9A227u, "EXPEDITION 33");
    renderer_text(32, 50, 1, 0xFF8C97A3u, "THE JOURNAL OF THE THIRTY-THIRD");

    for (i = 0; i < MENU_MAIN_ITEMS; i++) {
        y = 70 + i * 20;
        if (i == g_menu.cursor_main) {
            renderer_rect(28.0f, (float)(y - 3), 250.0f, 15.0f, 0x5027A2C9u);
            renderer_rect_outline(28.0f, (float)(y - 3), 250.0f, 15.0f,
                                  1.0f, 0xFFC9A227u);
            renderer_text(32, y, 1, 0xFFC9A227u, ">");
        }
        renderer_text(48, y, 1,
                      (i == g_menu.cursor_main) ? 0xFFE8E4D8u : 0xFF8C97A3u,
                      MAIN_ITEMS[i]);
    }

    renderer_text(310, 80, 1, 0xFF8C97A3u, "CHAPTER");
    renderer_text_right(440, 80, 2, 0xFFE8E4D8u, gs->chapter == 1 ? "I" : "II");
    snprintf(line, sizeof(line), "%d", gs->gold);
    renderer_text(310, 112, 1, 0xFF8C97A3u, "GOLD");
    renderer_text_right(440, 112, 2, 0xFFC9A227u, line);
    minutes = (int)(gs->playtime_frames / 3600u);
    seconds = (int)((gs->playtime_frames / 60u) % 60u);
    snprintf(line, sizeof(line), "%02d:%02d", minutes, seconds);
    renderer_text(310, 144, 1, 0xFF8C97A3u, "PLAYTIME");
    renderer_text_right(440, 144, 2, 0xFFE8E4D8u, line);
    renderer_text(310, 176, 1, 0xFF8C97A3u, "RECORD SIZE");
    snprintf(line, sizeof(line), "%u B", save_system_data_size());
    renderer_text_right(440, 176, 1, 0xFF5A6068u, line);

    renderer_text(32, 236, 1, 0xFF5A6068u,
                  "CROSS SELECT   CIRCLE RESUME");
}

static void menu_render_party(void)
{
    Combatant *c = &g_menu_party[g_menu.party_index];
    char line[80];
    int i;
    int x;
    int y;

    renderer_text(32, 32, 2, 0xFFC9A227u, "PARTY");
    for (i = 0; i < PARTY_SLOTS; i++) {
        x = 32 + i * 140;
        if (i == g_menu.party_index) {
            renderer_rect((float)(x - 4), 56.0f, 132.0f, 18.0f, 0x5027A2C9u);
        }
        renderer_text(x, 62, 1,
                      (i == g_menu.party_index) ? 0xFFE8E4D8u : 0xFF8C97A3u,
                      g_menu_party[i].name);
    }

    sprite_draw_character(c->character, DIR_DOWN, 0, 40.0f, 84.0f,
                          2.0f, 0, 0xFFFFFFFFu);

    y = 90;
    snprintf(line, sizeof(line), "LEVEL   %d", c->level);
    renderer_text(130, y, 1, 0xFFE8E4D8u, line);
    snprintf(line, sizeof(line), "HP      %d / %d", c->hp, c->hp_max);
    renderer_text(130, y + 16, 1, 0xFFE8E4D8u, line);
    snprintf(line, sizeof(line), "AP      %d / %d", c->ap, c->ap_max);
    renderer_text(130, y + 32, 1, 0xFFE8E4D8u, line);
    snprintf(line, sizeof(line), "MIGHT   %d", c->might);
    renderer_text(130, y + 48, 1, 0xFFE8E4D8u, line);
    snprintf(line, sizeof(line), "DEFENSE %d", c->defense);
    renderer_text(130, y + 64, 1, 0xFFE8E4D8u, line);
    snprintf(line, sizeof(line), "AGILITY %d", c->agility);
    renderer_text(130, y + 80, 1, 0xFFE8E4D8u, line);

    renderer_text(300, 84, 1, 0xFF8C97A3u, "SKILLS");
    for (i = 0; i < COMBATANT_SKILLS; i++) {
        const SkillDef *sd = combatant_skill(c->skill_id[i]);
        snprintf(line, sizeof(line), "%-17s AP%d", sd->name, sd->cost);
        renderer_text(300, 100 + i * 16, 1, 0xFFE8E4D8u, line);
    }
    renderer_text(32, 236, 1, 0xFF5A6068u, "LEFT RIGHT HERO   CIRCLE BACK");
}

static void menu_render_items(void)
{
    char line[80];
    int i;
    int item;
    int y;

    renderer_text(32, 32, 2, 0xFFC9A227u, "ITEMS");
    renderer_text_right(440, 36, 1, 0xFF8C97A3u, "CROSS: USE AT CAMP");

    for (i = 0; i < SHOP_LIST_VISIBLE; i++) {
        item = g_menu.top_items + i;
        if (item >= SHOP_ITEM_COUNT) { break; }
        y = 60 + i * 20;
        if (item == g_menu.cursor_items) {
            renderer_rect(28.0f, (float)(y - 4), 424.0f, 16.0f, 0x5027A2C9u);
            renderer_rect_outline(28.0f, (float)(y - 4), 424.0f, 16.0f,
                                  1.0f, 0xFFC9A227u);
        }
        snprintf(line, sizeof(line), "%-19s x%-2d", merchant_item_name(item),
                 merchant_inventory_count(item));
        renderer_text(32, y, 1,
                      (item == g_menu.cursor_items) ? 0xFFE8E4D8u
                                                    : 0xFF8C97A3u, line);
    }

    renderer_rect(32.0f, 208.0f, 416.0f, 18.0f, 0xFF181C24u);
    renderer_text(40, 212, 1, 0xFFC9A227u,
                  merchant_item_desc(g_menu.cursor_items));
    renderer_text(32, 236, 1, 0xFF5A6068u, "UP DOWN SELECT   CIRCLE BACK");
}

static void menu_render_slots(int loading)
{
    char line[80];
    int i;
    int y;

    renderer_text(32, 32, 2, 0xFFC9A227u, loading ? "LOAD RECORD"
                                                  : "SAVE RECORD");
    renderer_text(32, 56, 1, 0xFF8C97A3u,
                  "MEMORY STICK  /  PSP SAVEDATA  /  3 SLOTS");

    for (i = 0; i < SAVE_SLOT_COUNT; i++) {
        y = 84 + i * 34;
        if (i == g_menu.cursor_slot) {
            renderer_rect(28.0f, (float)(y - 6), 424.0f, 28.0f, 0x5027A2C9u);
            renderer_rect_outline(28.0f, (float)(y - 6), 424.0f, 28.0f,
                                  1.0f, 0xFFC9A227u);
        }
        snprintf(line, sizeof(line), "SLOT %d", i + 1);
        renderer_text(36, y, 1, 0xFFC9A227u, line);
        renderer_text(120, y, 1,
                      save_system_exists(i) ? 0xFFE8E4D8u : 0xFF5A6068u,
                      save_system_slot_label(i));
        renderer_text_right(444, y, 1,
                            save_system_exists(i) ? 0xFF3CA85Au : 0xFF5A6068u,
                            save_system_exists(i) ? "USED" : "FREE");
    }

    renderer_text(32, 200, 1, 0xFF8C97A3u, save_system_status());
    renderer_text(32, 236, 1, 0xFF5A6068u,
                  loading ? "CROSS LOAD   SQUARE ERASE   CIRCLE BACK"
                          : "CROSS SAVE   SQUARE ERASE   CIRCLE BACK");
}

static void menu_render_options(void)
{
    char value[24];
    int y;
    int i;

    renderer_text(32, 32, 2, 0xFFC9A227u, "OPTIONS");
    for (i = 0; i < OPT_COUNT; i++) {
        y = 70 + i * 24;
        if (i == g_menu.cursor_options) {
            renderer_rect(28.0f, (float)(y - 4), 424.0f, 16.0f, 0x5027A2C9u);
            renderer_rect_outline(28.0f, (float)(y - 4), 424.0f, 16.0f,
                                  1.0f, 0xFFC9A227u);
        }
        switch (i) {
            case OPT_MUSIC:
                renderer_text(32, y, 1, 0xFFE8E4D8u, "MUSIC VOLUME");
                snprintf(value, sizeof(value), "%d / 255", audio_music_volume());
                break;
            case OPT_SFX:
                renderer_text(32, y, 1, 0xFFE8E4D8u, "EFFECT VOLUME");
                snprintf(value, sizeof(value), "%d / 255", audio_sfx_volume());
                break;
            case OPT_MASTER:
                renderer_text(32, y, 1, 0xFFE8E4D8u, "MASTER VOLUME");
                snprintf(value, sizeof(value), "%d / 255", audio_master_volume());
                break;
            case OPT_DIFFICULTY:
                renderer_text(32, y, 1, 0xFFE8E4D8u, "DIFFICULTY");
                snprintf(value, sizeof(value), "%s",
                         DIFF_NAMES[game_state_get()->difficulty]);
                break;
            default:
                renderer_text(32, y, 1, 0xFFE8E4D8u, "CONFIRM BUTTON");
                snprintf(value, sizeof(value), "%s",
                         input_state()->confirm_circle ? "CIRCLE" : "CROSS");
                break;
        }
        renderer_text_right(440, y, 1, 0xFFC9A227u, value);
    }
    renderer_text(32, 236, 1, 0xFF5A6068u,
                  "LEFT RIGHT CHANGE   CROSS APPLY   CIRCLE BACK");
}

void menu_scene_render(void)
{
    menu_background();
    switch (g_menu.page) {
        case MENU_MAIN:    menu_render_main();        break;
        case MENU_PARTY:   menu_render_party();       break;
        case MENU_ITEMS:   menu_render_items();       break;
        case MENU_SAVE:    menu_render_slots(0);      break;
        case MENU_LOAD:    menu_render_slots(1);      break;
        case MENU_OPTIONS: menu_render_options();     break;
        default: break;
    }
    if (g_menu.msg_timer > 0 && g_menu.msg[0] != '\0') {
        renderer_rect(120.0f, 128.0f, 240.0f, 18.0f, 0xE010121Au);
        renderer_text_center(133, 1, 0xFFC9A227u, g_menu.msg);
    }
    hud_render_notifications();
}