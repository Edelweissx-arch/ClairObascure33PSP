/* ============================================================================
 * battle_system_part3.c — реакция и главный цикл боя (часть 3 из 3).
 *
 * ИСПРАВЛЕНО: удалены BP_PAINT и все вызовы battle_grid_* — механика
 *   рисования вырезана из проекта. Добавлены числа урона по партии и
 *   числа урона Riposte.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Файл кладётся в src/battle/. Обязательны battle_system.c и part2.
 * ==========================================================================*/

#include <pspctrl.h>
#include <stddef.h>
#include <string.h>
#include "battle_system.h"
#include "../game/game_state.h"
#include "../input/input_handler.h"
#include "../audio/audio_manager.h"

static int battle_first_alive_ally(void)
{
    BattleState *b = battle_state();
    int i;
    for (i = 0; i < b->party_count; i++) {
        if (combatant_is_alive(&b->party[i])) { return i; }
    }
    return 0;
}

void battle_begin_enemy_attack(void)
{
    BattleState *b = battle_state();
    Combatant *foe = battle_current();
    const CombatAttack *atk;
    int index;

    if (foe == NULL) {
        battle_next_turn();
        return;
    }
    index = (int)(game_rand() % 2u);
    atk = combatant_attack(foe, index);
    if (atk == NULL) {
        battle_next_turn();
        return;
    }
    b->react_kind = atk->kind;
    b->react_hits = atk->hits;
    if (b->react_hits < 1) { b->react_hits = 1; }
    if (b->react_hits > COMBAT_ATTACK_HITS) {
        b->react_hits = COMBAT_ATTACK_HITS;
    }
    b->react_index = 0;
    b->react_timer = 0;
    b->react_gap = 14;
    b->react_perfect = 0;
    b->react_good = 0;
    b->react_miss = 0;
    b->react_damage = 0;
    b->react_power = atk->power + foe->might / 3;
    b->react_target = battle_first_alive_ally();
    b->react_enemy = b->current;
    strncpy(b->react_name, atk->name, 23);
    b->react_name[23] = '\0';
    b->phase = BP_ENEMY_TELEGRAPH;
    b->timer = BATTLE_TELEGRAPH;
    battle_message(atk->name);
}

static void battle_finish_reaction(void)
{
    BattleState *b = battle_state();
    Combatant *victim = battle_get(b->react_target);
    Combatant *foe = battle_get(b->react_enemy);
    int riposte;
    int dealt;
    int ei;
    int i;

    if (victim != NULL && b->react_damage > 0) {
        dealt = combatant_damage(victim, b->react_damage);
        combatant_add_gradient(victim, 5);
        if (dealt > 0) {
            battle_spawn_number(300.0f + (float)b->react_target * 56.0f,
                                120.0f, dealt, 0xFFFF4040u);
        }
    }

    if (b->react_hits > 0 && b->react_perfect == b->react_hits && foe != NULL) {
        riposte = (victim != NULL) ? (victim->might * 2 + 12) : 20;
        dealt = combatant_damage(foe, riposte);
        combatant_add_rupture(foe, 25);
        if (victim != NULL) {
            combatant_add_ap(victim, 2);
            combatant_add_gradient(victim, 14);
        }
        audio_play_sfx(SFX_PERFECT);
        battle_message("RIPOSTE");
        ei = b->react_enemy - BATTLE_ENEMY_OFFSET;
        if (ei < 0) { ei = 0; }
        battle_spawn_number(20.0f + (float)ei * 62.0f,
                            20.0f + (float)((ei % 2) * 12),
                            dealt, 0xFFFFD040u);
    } else if (b->react_miss > 0) {
        audio_play_sfx(SFX_HIT);
        battle_message("THE BLADE LANDS");
    } else {
        battle_message("GUARDED");
    }

    for (i = 0; i < b->party_count; i++) {
        combatant_clear_guard(&b->party[i]);
    }
    b->phase = BP_ENEMY_RESOLVE;
    b->timer = 30;
}

static void battle_next_hit(int gap)
{
    BattleState *b = battle_state();
    b->react_index++;
    if (b->react_index >= b->react_hits) {
        battle_finish_reaction();
        return;
    }
    if (gap < 6) { gap = 6; }
    if (gap > 30) { gap = 30; }
    b->react_gap = gap;
}

void battle_update_reaction(void)
{
    BattleState *b = battle_state();
    unsigned int correct = battle_reaction_mask(b->react_kind);
    unsigned int any = PSP_CTRL_CIRCLE | PSP_CTRL_CROSS | PSP_CTRL_TRIANGLE;
    int pressed_correct = input_pressed(correct);
    int pressed_any = input_pressed(any);
    int remaining;
    const CombatAttack *atk;
    Combatant *foe;
    int gap;

    if (b->react_gap > 0) {
        b->react_gap--;
        if (b->react_gap == 0) {
            b->react_timer = BATTLE_REACTION_WINDOW;
            b->last_result = 0;
        }
        return;
    }
    if (b->react_timer <= 0) { return; }

    remaining = b->react_timer;

    if (pressed_any) {
        if (pressed_correct && remaining >= 5 && remaining <= 13) {
            b->react_perfect++;
            b->last_result = 1;
            audio_play_sfx_pitch(SFX_PARRY, b->react_perfect - 1);
        } else if (pressed_correct) {
            b->react_good++;
            b->react_damage += (b->react_power * 40) / 100;
            b->last_result = 2;
            audio_play_sfx(SFX_PARRY);
        } else {
            b->react_miss++;
            b->react_damage += b->react_power;
            b->last_result = 3;
            audio_play_sfx(SFX_MISS);
        }
        b->result_timer = 20;
        b->react_timer = 0;

        gap = 12;
        foe = battle_get(b->react_enemy);
        if (foe != NULL) {
            atk = combatant_attack(foe, 0);
            if (atk != NULL && atk->hits == b->react_hits &&
                b->react_index > 0) {
                gap = atk->gap[b->react_index - 1];
            }
        }
        battle_next_hit(gap);
        return;
    }

    b->react_timer--;
    if (b->react_timer == 0) {
        b->react_miss++;
        b->react_damage += b->react_power;
        b->last_result = 3;
        b->result_timer = 20;
        audio_play_sfx(SFX_MISS);
        battle_next_hit(12);
    }
}

void battle_system_update(void)
{
    BattleState *b = battle_state();
    Combatant *c;

    if (!b->active) { return; }
    if (b->message_timer > 0) { b->message_timer--; }
    if (b->result_timer > 0) { b->result_timer--; }

    switch (b->phase) {
        case BP_INTRO:
            if (b->timer > 0) { b->timer--; }
            if (b->timer == 0) {
                battle_build_order();
                b->phase = BP_TURN_START;
            }
            break;

        case BP_TURN_START:
            if (b->order_count <= 0) { battle_build_order(); }
            if (b->order_pos >= b->order_count) {
                battle_next_turn();
                break;
            }
            b->current = b->order[b->order_pos];
            c = battle_current();
            if (c == NULL || !combatant_is_alive(c)) {
                battle_next_turn();
                break;
            }
            if (c->side == CT_ENEMY) {
                battle_begin_enemy_attack();
            } else {
                combatant_clear_guard(c);
                b->command = BCMD_ATTACK;
                b->phase = BP_COMMAND;
            }
            break;

        case BP_COMMAND:
        case BP_TARGET:
        case BP_SKILL:
            battle_handle_input();
            break;

        case BP_RESOLVE:
        case BP_ENEMY_RESOLVE:
        case BP_GRADIENT:
            if (b->timer > 0) { b->timer--; }
            if (b->timer == 0) {
                if (!battle_check_end()) { battle_next_turn(); }
            }
            break;

        case BP_ENEMY_TELEGRAPH:
            if (b->timer > 0) { b->timer--; }
            if (b->timer == 0) { b->phase = BP_REACTION; }
            break;

        case BP_REACTION:
            battle_update_reaction();
            break;

        case BP_VICTORY:
        case BP_DEFEAT:
            battle_handle_input();
            break;

        default:
            b->phase = BP_TURN_START;
            break;
    }
}
