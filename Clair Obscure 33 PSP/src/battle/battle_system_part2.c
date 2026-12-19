/* ============================================================================
 * battle_system_part2.c — ввод и отрисовка боя (часть 2 из 2). ИСПРАВЛЕНО.
 *
 * ЧТО ДЕЛАЕТ:
 *   Меню команд, выбор цели, список навыков, режим рисования, экраны
 *   победы и поражения. Рисует невронов, чиби-партию, полосы HP/AP/Rupture/
 *   Gradient, таймлайн очереди и окно реакции со сжимающейся полосой.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Заменить прежний файл src/battle/battle_system_part2.c этим целиком.
 * ==========================================================================*/

#include <pspctrl.h>
#include <stdio.h>
#include <string.h>
#include "battle_system.h"
#include "../game/game_state.h"
#include "../input/input_handler.h"
#include "../audio/audio_manager.h"
#include "../graphics/renderer.h"
#include "../graphics/sprite.h"

static void draw_nevron(const Combatant *c, int x, int y)
{
    unsigned int body = c->tint;
    int w = 26 + c->size * 8;
    int h = 30 + c->size * 10;
    unsigned int dark = renderer_mix(body, 0xFF000000u, 120);

    renderer_rect((float)(x + 4), (float)(y + h), (float)(w - 8), 3.0f,
                  0x60000000u);
    renderer_rect((float)x, (float)(y + 10), (float)w, (float)(h - 10), body);
    renderer_rect((float)x, (float)(y + 10), (float)w, 2.0f, dark);
    renderer_rect((float)(x + 3), (float)y, (float)(w - 6), 12.0f, body);
    renderer_rect((float)(x + 5), (float)(y + 4), 3.0f, 3.0f, 0xFF101014u);
    renderer_rect((float)(x + w - 8), (float)(y + 4), 3.0f, 3.0f, 0xFF101014u);
    renderer_rect((float)(x + 2), (float)(y + h - 6), (float)(w - 4), 2.0f,
                  dark);
    if (c->size == 2) {
        renderer_rect((float)(x - 4), (float)(y + 14), 4.0f, 16.0f, dark);
        renderer_rect((float)(x + w), (float)(y + 14), 4.0f, 16.0f, dark);
    }
}

static void draw_bar(int x, int y, int w, int value, int max,
                     unsigned int color)
{
    int fill;
    if (max < 1) { max = 1; }
    if (value < 0) { value = 0; }
    fill = (w * value) / max;
    renderer_rect((float)x, (float)y, (float)w, 4.0f, 0xFF20242Cu);
    renderer_rect((float)x, (float)y, (float)fill, 4.0f, color);
}

static void draw_unit(const Combatant *c, int x, int y, int selected)
{
    if (c->side == CT_ALLY) {
        sprite_draw_character(c->character, DIR_DOWN, 0,
                              (float)x, (float)y, 1.0f, 0,
                              combatant_is_alive(c) ? 0xFFFFFFFFu
                                                    : 0xFF606060u);
    } else {
        draw_nevron(c, x, y);
    }
    draw_bar(x, y + 46, 34, c->hp, c->hp_max, 0xFF3CA85Au);
    if (c->side == CT_ALLY) {
        draw_bar(x, y + 52, 34, c->ap, c->ap_max, 0xFF27A2C9u);
        draw_bar(x, y + 58, 34, c->gradient, 300, 0xFFC9A227u);
    } else if (c->rupture_max > 0) {
        draw_bar(x, y + 52, 34, c->rupture, c->rupture_max, 0xFF6B45C2u);
    }
    renderer_text(x - 2, y - 12, 1,
                  selected ? 0xFFC9A227u : 0xFF8C97A3u, c->name);
    if (selected) {
        renderer_rect((float)(x + 12), (float)(y - 22), 8.0f, 6.0f,
                      0xFFC9A227u);
    }
}

static void draw_timeline(void)
{
    BattleState *b = battle_state();
    Combatant *c;
    int i;
    int x = 4;

    renderer_rect(0.0f, 0.0f, 480.0f, 22.0f, 0xD0080A10u);
    renderer_rect(0.0f, 21.0f, 480.0f, 1.0f, 0xFFC9A227u);
    renderer_text(4, 7, 1, 0xFF8C97A3u, "TURN");
    for (i = 0; i < b->order_count; i++) {
        c = battle_get(b->order[i]);
        if (c == NULL) { continue; }
        renderer_rect((float)(x + 40 + i * 26), 4.0f, 22.0f, 14.0f,
                      (i == b->order_pos) ? 0xFFC9A227u : 0xFF2A2E38u);
        renderer_text(x + 44 + i * 26, 7, 1,
                      (c->side == CT_ALLY) ? 0xFFE8E4D8u : 0xFFA8332Fu,
                      (c->side == CT_ALLY) ? "A" : "E");
    }
    renderer_text_right(474, 7, 1, 0xFF8C97A3u, battle_phase_name(b->phase));
}

static void draw_commands(void)
{
    BattleState *b = battle_state();
    int i;
    int x;

    renderer_rect(0.0f, 214.0f, 480.0f, 58.0f, 0xE0080A10u);
    renderer_rect(0.0f, 214.0f, 480.0f, 1.0f, 0xFFC9A227u);
    for (i = 0; i < BCMD_COUNT; i++) {
        x = 6 + i * 79;
        if (i == b->command && b->phase == BP_COMMAND) {
            renderer_rect((float)x, 222.0f, 74.0f, 14.0f, 0x6027A2C9u);
            renderer_rect_outline((float)x, 222.0f, 74.0f, 14.0f, 1.0f,
                                  0xFFC9A227u);
        }
        renderer_text(x + 4, 226, 1,
                      (i == b->command) ? 0xFFE8E4D8u : 0xFF8C97A3u,
                      battle_command_name(i));
    }
    renderer_text(6, 244, 1, 0xFF5A6068u,
                  "LEFT RIGHT SELECT   CROSS CONFIRM   CIRCLE BACK");
    if (b->message_timer > 0) {
        renderer_text(6, 258, 1, 0xFFC9A227u, b->message);
    }
}

static void draw_reaction(void)
{
    BattleState *b = battle_state();
    int i;
    int remain = b->react_timer;
    int width;
    const char *label = "CIRCLE";

    if (b->react_kind == REACT_DODGE) { label = "CROSS"; }
    if (b->react_kind == REACT_JUMP) { label = "TRIANGLE"; }

    renderer_rect(90.0f, 96.0f, 300.0f, 74.0f, 0xE010121Au);
    renderer_rect_outline(90.0f, 96.0f, 300.0f, 74.0f, 1.0f, 0xFFC9A227u);
    renderer_text_center(104, 1, 0xFFE8E4D8u, b->react_name);
    renderer_text_center(120, 2, 0xFFC9A227u, label);
    renderer_text_center(140, 1, 0xFF8C97A3u,
                         combatant_reaction_name(b->react_kind));

    width = (280 * remain) / BATTLE_REACTION_WINDOW;
    renderer_rect(100.0f, 154.0f, 280.0f, 6.0f, 0xFF20242Cu);
    renderer_rect(100.0f, 154.0f, (float)width, 6.0f,
                  (remain >= 5 && remain <= 13) ? 0xFF3CA85Au : 0xFFA8332Fu);
    for (i = 0; i < b->react_hits; i++) {
        renderer_rect((float)(100 + i * 16), 164.0f, 12.0f, 4.0f,
                      (i < b->react_index) ? 0xFFC9A227u : 0xFF303038u);
    }
    if (b->result_timer > 0) {
        if (b->last_result == 1) {
            renderer_text_center(84, 1, 0xFF3CA85Au, "PERFECT");
        } else if (b->last_result == 2) {
            renderer_text_center(84, 1, 0xFFC9A227u, "GOOD");
        } else if (b->last_result == 3) {
            renderer_text_center(84, 1, 0xFFA8332Fu, "MISS");
        }
    }
}

void battle_render(void)
{
    BattleState *b = battle_state();
    Combatant *c;
    int i;
    int x;
    int y;
    char line[64];

    renderer_gradient_v(0.0f, 0.0f, 480.0f, 272.0f,
                        b->is_boss ? 0xFF2A1430u : 0xFF1B2A4Au, 0xFF06070Au);
    renderer_petals_draw();
    draw_timeline();

    for (i = 0; i < b->enemy_count; i++) {
        c = &b->enemy[i];
        x = 20 + i * 62;
        y = 44 + (i % 2) * 12;
        draw_unit(c, x, y, b->current == BATTLE_ENEMY_OFFSET + i);
        if (b->phase == BP_TARGET && b->target == BATTLE_ENEMY_OFFSET + i) {
            renderer_rect_outline((float)(x - 4), (float)(y - 4),
                                  44.0f, 60.0f, 2.0f, 0xFFFFFFFFu);
        }
    }
    for (i = 0; i < b->party_count; i++) {
        c = &b->party[i];
        draw_unit(c, 300 + i * 56, 140, b->current == i);
    }

    if (b->phase == BP_PAINT) {
        battle_grid_render(b->cursor_x, b->cursor_y, b->pigment, 1);
    }
    if (b->phase == BP_SKILL) {
        c = battle_current();
        renderer_rect(200.0f, 60.0f, 260.0f, 92.0f, 0xE010121Au);
        renderer_rect_outline(200.0f, 60.0f, 260.0f, 92.0f, 1.0f, 0xFFC9A227u);
        if (c != NULL) {
            for (i = 0; i < COMBATANT_SKILLS; i++) {
                const SkillDef *sd = combatant_skill(c->skill_id[i]);
                snprintf(line, sizeof(line), "%-17s AP%d", sd->name, sd->cost);
                renderer_text(208, 68 + i * 20, 1,
                              (i == b->skill_slot) ? 0xFFC9A227u : 0xFF8C97A3u,
                              line);
            }
        }
    }
    if (b->phase == BP_ENEMY_TELEGRAPH || b->phase == BP_REACTION) {
        draw_reaction();
    }
    if (b->phase == BP_GRADIENT) {
        renderer_flash(0xFFC9A227u, 0.35f);
        renderer_text_center(120, 3, 0xFFE8E4D8u, "DEGRADE");
    }
    if (b->phase == BP_VICTORY || b->phase == BP_DEFEAT) {
        renderer_rect(80.0f, 90.0f, 320.0f, 90.0f, 0xE810121Au);
        renderer_rect_outline(80.0f, 90.0f, 320.0f, 90.0f, 1.0f, 0xFFC9A227u);
        renderer_text_center(102, 2,
                             (b->phase == BP_VICTORY) ? 0xFF3CA85Au
                                                      : 0xFFA8332Fu,
                             (b->phase == BP_VICTORY) ? "VICTORY" : "ERASED");
        snprintf(line, sizeof(line), "EXP %d   GOLD %d",
                 b->exp_reward, b->gold_reward);
        renderer_text_center(132, 1, 0xFFE8E4D8u, line);
        renderer_text_center(156, 1, 0xFF8C97A3u, "CROSS: CONTINUE");
    }
    draw_commands();
}

static void battle_cycle_target(int dir)
{
    BattleState *b = battle_state();
    int i;
    int idx;
    for (i = 0; i < ENEMY_SLOTS; i++) {
        idx = b->target + dir;
        if (idx < BATTLE_ENEMY_OFFSET) {
            idx = BATTLE_ENEMY_OFFSET + b->enemy_count - 1;
        }
        if (idx >= BATTLE_ENEMY_OFFSET + b->enemy_count) {
            idx = BATTLE_ENEMY_OFFSET;
        }
        b->target = idx;
        if (combatant_is_alive(battle_get(idx))) { return; }
    }
}

void battle_handle_input(void)
{
    BattleState *b = battle_state();
    Combatant *c = battle_current();

    if (b->phase == BP_VICTORY || b->phase == BP_DEFEAT) {
        if (input_pressed(PSP_CTRL_CROSS) || input_pressed(PSP_CTRL_CIRCLE)) {
            b->active = 0;
            game_state_request((b->phase == BP_VICTORY) ? GS_WORLD
                                                        : GS_TITLE);
        }
        return;
    }
    if (b->phase == BP_COMMAND) {
        if (input_repeat(PSP_CTRL_LEFT)) {
            b->command = (b->command + BCMD_COUNT - 1) % BCMD_COUNT;
            audio_play_sfx(SFX_CURSOR);
        }
        if (input_repeat(PSP_CTRL_RIGHT)) {
            b->command = (b->command + 1) % BCMD_COUNT;
            audio_play_sfx(SFX_CURSOR);
        }
        if (input_pressed(PSP_CTRL_CROSS)) {
            audio_play_sfx(SFX_CONFIRM);
            b->pending_skill = -1;
            battle_player_command(b->command);
        }
        return;
    }
    if (b->phase == BP_TARGET) {
        if (input_repeat(PSP_CTRL_LEFT)) { battle_cycle_target(-1); }
        if (input_repeat(PSP_CTRL_RIGHT)) { battle_cycle_target(1); }
        if (input_pressed(PSP_CTRL_CROSS)) {
            if (b->pending_skill >= 0) {
                battle_execute_skill(b->pending_skill, b->target);
                b->pending_skill = -1;
            } else {
                battle_execute_attack(b->target);
            }
        }
        if (input_pressed(PSP_CTRL_CIRCLE)) {
            b->pending_skill = -1;
            b->phase = BP_COMMAND;
        }
        return;
    }
    if (b->phase == BP_SKILL) {
        if (input_repeat(PSP_CTRL_UP)) {
            b->skill_slot = (b->skill_slot + COMBATANT_SKILLS - 1) %
                            COMBATANT_SKILLS;
        }
        if (input_repeat(PSP_CTRL_DOWN)) {
            b->skill_slot = (b->skill_slot + 1) % COMBATANT_SKILLS;
        }
        if (input_pressed(PSP_CTRL_CROSS) && c != NULL) {
            const SkillDef *sd = combatant_skill(c->skill_id[b->skill_slot]);
            if (c->ap < sd->cost) {
                battle_message("NOT ENOUGH AP");
                audio_play_sfx(SFX_CANCEL);
            } else if (sd->kind == 1 || sd->kind == 2) {
                battle_execute_skill(b->skill_slot, 0);
            } else {
                b->pending_skill = b->skill_slot;
                b->target = BATTLE_ENEMY_OFFSET;
                battle_cycle_target(1);
                b->phase = BP_TARGET;
            }
        }
        if (input_pressed(PSP_CTRL_CIRCLE)) { b->phase = BP_COMMAND; }
        return;
    }
    if (b->phase == BP_PAINT) {
        if (input_repeat(PSP_CTRL_LEFT) && b->cursor_x > 0) { b->cursor_x--; }
        if (input_repeat(PSP_CTRL_RIGHT) && b->cursor_x < GRID_W - 1) {
            b->cursor_x++;
        }
        if (input_repeat(PSP_CTRL_UP) && b->cursor_y > 0) { b->cursor_y--; }
        if (input_repeat(PSP_CTRL_DOWN) && b->cursor_y < GRID_H - 1) {
            b->cursor_y++;
        }
        if (input_pressed(PSP_CTRL_RTRIGGER)) {
            b->pigment = PIG_OCHRE + (b->pigment % 3);
        }
        if (input_pressed(PSP_CTRL_CROSS)) {
            int owner = (b->cursor_y < 3) ? GRID_OWNER_ENEMY : GRID_OWNER_ALLY;
            if (battle_grid_paint(b->cursor_x, b->cursor_y, b->pigment,
                                  owner)) {
                audio_play_sfx(SFX_PAINT);
                battle_message("PIGMENT APPLIED");
            } else {
                audio_play_sfx(SFX_CANCEL);
                battle_message("NOT ENOUGH CHROMA");
            }
        }
        if (input_pressed(PSP_CTRL_SQUARE)) {
            if (battle_grid_erase(b->cursor_x, b->cursor_y)) {
                audio_play_sfx(SFX_CANCEL);
            }
        }
        if (input_pressed(PSP_CTRL_CIRCLE)) { b->phase = BP_COMMAND; }
        if (input_pressed(PSP_CTRL_START)) {
            b->phase = BP_RESOLVE;
            b->timer = 20;
        }
    }
}

void battle_scene_enter(void)
{
    battle_state()->pending_skill = -1;
    audio_play_music(battle_state()->is_boss ? MUSIC_BOSS : MUSIC_BATTLE);
    renderer_petals_reset();
    input_clear();
}

void battle_scene_update(void)
{
    renderer_petals_update();
    battle_system_update();
}

void battle_scene_render(void)
{
    battle_render();
}