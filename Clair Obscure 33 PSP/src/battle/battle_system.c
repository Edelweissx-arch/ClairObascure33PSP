/* ============================================================================
 * battle_system.c — ядро боя (часть 1 из 2).
 *
 * ЧТО ДЕЛАЕТ:
 *   Собирает партию и врагов, строит очередь ходов по скорости, ведёт фазы,
 *   исполняет команды игрока (атака, навык, рисование, стойка, Gradient,
 *   побег), считает урон, ведёт реактивную защиту с окном 18 кадров,
 *   начисляет награды и завершает бой.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Файл кладётся в src/battle/. Вторая половина — battle_system_part2.c
 *   (ввод и отрисовка). Оба файла обязательны.
 * ==========================================================================*/

#include <pspctrl.h>
#include <stdio.h>
#include <string.h>
#include "battle_system.h"
#include "../game/game_state.h"
#include "../game/scene_manager.h"
#include "../input/input_handler.h"
#include "../audio/audio_manager.h"

static BattleState g_battle;
static int g_registered = 0;

static const char *COMMAND_NAMES[BCMD_COUNT] = {
    "ATTACK", "SKILL", "PAINT", "GUARD", "GRADIENT", "FLEE"
};

static const char *PHASE_NAMES[] = {
    "NONE", "INTRO", "TURN", "COMMAND", "TARGET", "SKILL", "PAINT",
    "RESOLVE", "TELEGRAPH", "REACTION", "ENEMY", "GRADIENT",
    "VICTORY", "DEFEAT"
};

void battle_message(const char *text)
{
    if (text == NULL) { return; }
    strncpy(g_battle.message, text, BATTLE_MSG_LEN - 1);
    g_battle.message[BATTLE_MSG_LEN - 1] = '\0';
    g_battle.message_timer = 110;
}

BattleState *battle_state(void)
{
    return &g_battle;
}

int battle_system_active(void)
{
    return g_battle.active;
}

Combatant *battle_get(int index)
{
    if (index >= 0 && index < PARTY_SLOTS) {
        if (index < g_battle.party_count) { return &g_battle.party[index]; }
        return NULL;
    }
    if (index >= BATTLE_ENEMY_OFFSET &&
        index < BATTLE_ENEMY_OFFSET + ENEMY_SLOTS) {
        int e = index - BATTLE_ENEMY_OFFSET;
        if (e < g_battle.enemy_count) { return &g_battle.enemy[e]; }
        return NULL;
    }
    return NULL;
}

Combatant *battle_current(void)
{
    return battle_get(g_battle.current);
}

const char *battle_command_name(int command)
{
    if (command < 0 || command >= BCMD_COUNT) { return "ATTACK"; }
    return COMMAND_NAMES[command];
}

const char *battle_phase_name(int phase)
{
    if (phase < 0 || phase > BP_DEFEAT) { return "NONE"; }
    return PHASE_NAMES[phase];
}

unsigned int battle_reaction_mask(int kind)
{
    if (kind == REACT_DODGE) { return PSP_CTRL_CROSS; }
    if (kind == REACT_JUMP) { return PSP_CTRL_TRIANGLE; }
    return PSP_CTRL_CIRCLE;
}

void battle_system_init(void)
{
    if (g_registered) { return; }
    combatant_system_init();
    memset(&g_battle, 0, sizeof(g_battle));
    scene_manager_register(GS_BATTLE, "BATTLE",
                           battle_scene_enter, NULL,
                           battle_scene_update, battle_scene_render);
    g_registered = 1;
}

void battle_system_start(int encounter_id, int is_boss)
{
    int i;
    int level;
    int count;

    battle_system_init();
    memset(&g_battle, 0, sizeof(g_battle));
    battle_grid_init();

    g_battle.active = 1;
    g_battle.phase = BP_INTRO;
    g_battle.timer = 50;
    g_battle.round = 1;
    g_battle.is_boss = is_boss ? 1 : 0;
    g_battle.encounter_id = encounter_id;
    g_battle.command = BCMD_ATTACK;
    g_battle.pigment = PIG_OCHRE;
    g_battle.cursor_x = 0;
    g_battle.cursor_y = 3;

    level = 3 + game_state_chapter() * 2;
    if (level < 1) { level = 1; }

    g_battle.party_count = PARTY_SLOTS;
    combatant_make_ally(&g_battle.party[0], CHAR_MAELLE, level);
    combatant_make_ally(&g_battle.party[1], CHAR_GUSTAVE, level);
    combatant_make_ally(&g_battle.party[2], CHAR_LUNE, level);

    if (is_boss) {
        count = 1;
    } else {
        count = 1 + (int)(game_rand() % 3u);
    }
    if (count > ENEMY_SLOTS) { count = ENEMY_SLOTS; }
    g_battle.enemy_count = count;

    for (i = 0; i < count; i++) {
        int id = is_boss ? (ENEMY_TEMPLATE_COUNT - 1)
                         : (int)(game_rand() % (ENEMY_TEMPLATE_COUNT - 2));
        combatant_make_enemy(&g_battle.enemy[i], id, level);
    }

    g_battle.exp_reward = 30 * count + (is_boss ? 220 : 0);
    g_battle.gold_reward = 24 * count + (is_boss ? 180 : 0);
    battle_message(is_boss ? "A DUELLIST BLOCKS THE PATH"
                           : "NEVRONS EMERGE FROM THE PAINT");
    game_state_request(GS_BATTLE);
}

void battle_build_order(void)
{
    int i;
    int j;
    int n = 0;
    int tmp;
    Combatant *a;
    Combatant *b;

    for (i = 0; i < g_battle.party_count; i++) {
        if (combatant_is_alive(&g_battle.party[i])) {
            g_battle.order[n++] = i;
        }
    }
    for (i = 0; i < g_battle.enemy_count; i++) {
        if (combatant_is_alive(&g_battle.enemy[i])) {
            g_battle.order[n++] = BATTLE_ENEMY_OFFSET + i;
        }
    }
    for (i = 0; i < n; i++) {
        for (j = i + 1; j < n; j++) {
            a = battle_get(g_battle.order[i]);
            b = battle_get(g_battle.order[j]);
            if (a == NULL || b == NULL) { continue; }
            if (b->agility > a->agility) {
                tmp = g_battle.order[i];
                g_battle.order[i] = g_battle.order[j];
                g_battle.order[j] = tmp;
            }
        }
    }
    g_battle.order_count = n;
    g_battle.order_pos = 0;
}

int battle_check_end(void)
{
    int i;
    int allies = 0;
    int foes = 0;

    for (i = 0; i < g_battle.party_count; i++) {
        if (combatant_is_alive(&g_battle.party[i])) { allies++; }
    }
    for (i = 0; i < g_battle.enemy_count; i++) {
        if (combatant_is_alive(&g_battle.enemy[i])) { foes++; }
    }
    if (foes == 0) {
        g_battle.phase = BP_VICTORY;
        g_battle.timer = 0;
        game_state_add_gold(g_battle.gold_reward);
        audio_play_sfx(SFX_VICTORY);
        battle_message("THE CANVAS FALLS SILENT");
        return 1;
    }
    if (allies == 0) {
        g_battle.phase = BP_DEFEAT;
        g_battle.timer = 0;
        audio_play_sfx(SFX_DEFEAT);
        battle_message("THE EXPEDITION IS ERASED");
        return 1;
    }
    return 0;
}

void battle_apply_grid(void)
{
    int ochre = battle_grid_count(PIG_OCHRE, GRID_OWNER_ALLY);
    int indigo = battle_grid_count(PIG_INDIGO, GRID_OWNER_ENEMY);
    int verm = battle_grid_count(PIG_VERMILION, GRID_OWNER_ENEMY);
    int i;

    if (ochre > 0) {
        for (i = 0; i < g_battle.party_count; i++) {
            combatant_heal(&g_battle.party[i], ochre * 3);
        }
    }
    for (i = 0; i < g_battle.enemy_count; i++) {
        if (!combatant_is_alive(&g_battle.enemy[i])) { continue; }
        if (indigo > 0) {
            combatant_add_rupture(&g_battle.enemy[i], indigo * 4);
            g_battle.enemy[i].mark = 2;
        }
        if (verm > 0) {
            g_battle.enemy[i].burn = 2;
            combatant_damage(&g_battle.enemy[i], verm * 3);
        }
    }
    battle_grid_tick();
    battle_grid_gain(1);
}

void battle_next_turn(void)
{
    int i;
    g_battle.order_pos++;
    if (g_battle.order_pos >= g_battle.order_count) {
        g_battle.round++;
        battle_apply_grid();
        for (i = 0; i < g_battle.party_count; i++) {
            combatant_tick_status(&g_battle.party[i]);
        }
        for (i = 0; i < g_battle.enemy_count; i++) {
            combatant_tick_status(&g_battle.enemy[i]);
        }
        if (battle_check_end()) { return; }
        battle_build_order();
    }
    g_battle.phase = BP_TURN_START;
}

static int battle_first_alive_enemy(void)
{
    int i;
    for (i = 0; i < g_battle.enemy_count; i++) {
        if (combatant_is_alive(&g_battle.enemy[i])) {
            return BATTLE_ENEMY_OFFSET + i;
        }
    }
    return BATTLE_ENEMY_OFFSET;
}

static int battle_first_alive_ally(void)
{
    int i;
    for (i = 0; i < g_battle.party_count; i++) {
        if (combatant_is_alive(&g_battle.party[i])) { return i; }
    }
    return 0;
}

void battle_execute_attack(int target)
{
    Combatant *self = battle_current();
    Combatant *foe = battle_get(target);
    int damage;

    if (self == NULL || foe == NULL) { return; }
    damage = self->might + 6 - foe->defense / 2;
    if (self->power > 0) { damage = (damage * 140) / 100; }
    if (damage < 1) { damage = 1; }
    combatant_damage(foe, damage);
    combatant_add_rupture(foe, 8);
    combatant_add_ap(self, 1);
    combatant_add_gradient(self, 6);
    battle_grid_gain(1);
    audio_play_sfx(SFX_HIT);
    battle_message("STRIKE");
    g_battle.phase = BP_RESOLVE;
    g_battle.timer = 26;
}

void battle_execute_skill(int skill_slot, int target)
{
    Combatant *self = battle_current();
    Combatant *foe;
    const SkillDef *sd;
    int i;
    int damage;
    int hits;

    if (self == NULL) { return; }
    if (skill_slot < 0 || skill_slot >= COMBATANT_SKILLS) { return; }
    sd = combatant_skill(self->skill_id[skill_slot]);
    if (self->ap < sd->cost) {
        battle_message("NOT ENOUGH AP");
        return;
    }
    combatant_add_ap(self, -sd->cost);

    if (sd->kind == 1) {
        for (i = 0; i < g_battle.party_count; i++) {
            combatant_heal(&g_battle.party[i], sd->power);
        }
        audio_play_sfx(SFX_HEAL);
        battle_message(sd->name);
    } else if (sd->kind == 2) {
        self->shell = 3;
        self->power = 3;
        audio_play_sfx(SFX_CONFIRM);
        battle_message(sd->name);
    } else {
        foe = battle_get(target);
        if (foe == NULL) { foe = battle_get(battle_first_alive_enemy()); }
        if (foe == NULL) { return; }
        hits = (sd->kind == 3) ? sd->hits : 1;
        for (i = 0; i < hits; i++) {
            damage = sd->power + self->might / 3 - foe->defense / 3;
            if (self->power > 0) { damage = (damage * 140) / 100; }
            if (damage < 1) { damage = 1; }
            combatant_damage(foe, damage);
            combatant_add_rupture(foe, 5);
        }
        combatant_add_gradient(self, 10 + hits * 2);
        audio_play_sfx(SFX_PAINT);
        battle_message(sd->name);
    }
    g_battle.phase = BP_RESOLVE;
    g_battle.timer = 30;
}

void battle_execute_gradient(int target)
{
    Combatant *self = battle_current();
    Combatant *foe = battle_get(target);
    int tier;
    int damage;

    if (self == NULL || foe == NULL) { return; }
    tier = self->gradient / 100;
    if (tier < 1) {
        battle_message("GRADIENT NOT READY");
        return;
    }
    if (tier > 3) { tier = 3; }
    self->gradient -= tier * 100;
    damage = (self->might * 2 + 30) * tier;
    combatant_damage(foe, damage);
    combatant_add_rupture(foe, 30 * tier);
    audio_play_sfx(SFX_PERFECT);
    battle_message("DEGRADE RELEASED");
    g_battle.phase = BP_GRADIENT;
    g_battle.timer = 50;
}

void battle_player_command(int command)
{
    Combatant *self = battle_current();
    if (self == NULL) { return; }

    if (command == BCMD_ATTACK) {
        g_battle.target = battle_first_alive_enemy();
        g_battle.phase = BP_TARGET;
    } else if (command == BCMD_SKILL) {
        g_battle.skill_slot = 0;
        g_battle.phase = BP_SKILL;
    } else if (command == BCMD_PAINT) {
        g_battle.phase = BP_PAINT;
    } else if (command == BCMD_GUARD) {
        self->guard = 1;
        self->shell = 2;
        combatant_add_ap(self, 2);
        battle_grid_gain(1);
        audio_play_sfx(SFX_CONFIRM);
        battle_message("GUARD RAISED");
        g_battle.phase = BP_RESOLVE;
        g_battle.timer = 22;
    } else if (command == BCMD_GRADIENT) {
        battle_execute_gradient(battle_first_alive_enemy());
    } else if (command == BCMD_FLEE) {
        if (g_battle.is_boss) {
            battle_message("NO ESCAPE FROM A DUELLIST");
            return;
        }
        if (game_rand_range(0, 2) > 0) {
            battle_message("THE EXPEDITION WITHDRAWS");
            g_battle.active = 0;
            game_state_request(GS_WORLD);
        } else {
            battle_message("THE PAINT HOLDS YOU");
            g_battle.phase = BP_RESOLVE;
            g_battle.timer = 22;
        }
    }
}

void battle_begin_enemy_attack(void)
{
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
    g_battle.react_kind = atk->kind;
    g_battle.react_hits = atk->hits;
    if (g_battle.react_hits < 1) { g_battle.react_hits = 1; }
    if (g_battle.react_hits > COMBAT_ATTACK_HITS) {
        g_battle.react_hits = COMBAT_ATTACK_HITS;
    }
    g_battle.react_index = 0;
    g_battle.react_timer = 0;
    g_battle.react_gap = 14;
    g_battle.react_perfect = 0;
    g_battle.react_good = 0;
    g_battle.react_miss = 0;
    g_battle.react_damage = 0;
    g_battle.react_power = atk->power + foe->might / 3;
    g_battle.react_target = battle_first_alive_ally();
    g_battle.react_enemy = g_battle.current;
    strncpy(g_battle.react_name, atk->name, 23);
    g_battle.react_name[23] = '\0';
    g_battle.phase = BP_ENEMY_TELEGRAPH;
    g_battle.timer = BATTLE_TELEGRAPH;
    battle_message(atk->name);
}

static void battle_finish_reaction(void)
{
    Combatant *victim = battle_get(g_battle.react_target);
    Combatant *foe = battle_get(g_battle.react_enemy);
    int i;

    if (victim != NULL && g_battle.react_damage > 0) {
        combatant_damage(victim, g_battle.react_damage);
        combatant_add_gradient(victim, 5);
    }
    if (g_battle.react_perfect == g_battle.react_hits && foe != NULL) {
        int riposte = (victim != NULL) ? (victim->might * 2 + 12) : 20;
        combatant_damage(foe, riposte);
        combatant_add_rupture(foe, 25);
        if (victim != NULL) {
            combatant_add_ap(victim, 2);
            combatant_add_gradient(victim, 14);
        }
        battle_grid_gain(2);
        audio_play_sfx(SFX_PERFECT);
        battle_message("RIPOSTE");
    } else if (g_battle.react_miss > 0) {
        audio_play_sfx(SFX_HIT);
        battle_message("THE BLADE LANDS");
    } else {
        battle_message("GUARDED");
    }
    for (i = 0; i < g_battle.party_count; i++) {
        combatant_clear_guard(&g_battle.party[i]);
    }
    g_battle.phase = BP_ENEMY_RESOLVE;
    g_battle.timer = 30;
}

void battle_update_reaction(void)
{
    unsigned int correct = battle_reaction_mask(g_battle.react_kind);
    unsigned int any = PSP_CTRL_CIRCLE | PSP_CTRL_CROSS | PSP_CTRL_TRIANGLE;
    int pressed_correct = input_pressed(correct);
    int pressed_any = input_pressed(any);
    int remaining;

    if (g_battle.react_gap > 0) {
        g_battle.react_gap--;
        if (g_battle.react_gap == 0) {
            g_battle.react_timer = BATTLE_REACTION_WINDOW;
            g_battle.last_result = 0;
        }
        return;
    }
    if (g_battle.react_timer <= 0) {
        return;
    }

    remaining = g_battle.react_timer;
    if (pressed_any) {
        if (pressed_correct && remaining >= 5 && remaining <= 13) {
            g_battle.react_perfect++;
            g_battle.last_result = 1;
            audio_play_sfx_pitch(SFX_PARRY, g_battle.react_perfect - 1);
            battle_grid_gain(1);
        } else if (pressed_correct) {
            g_battle.react_good++;
            g_battle.react_damage += (g_battle.react_power * 40) / 100;
            g_battle.last_result = 2;
            audio_play_sfx(SFX_PARRY);
        } else {
            g_battle.react_miss++;
            g_battle.react_damage += g_battle.react_power;
            g_battle.last_result = 3;
            audio_play_sfx(SFX_MISS);
        }
        g_battle.result_timer = 20;
        g_battle.react_timer = 0;
        g_battle.react_index++;
        if (g_battle.react_index >= g_battle.react_hits) {
            battle_finish_reaction();
        } else {
            const CombatAttack *atk = NULL;
            Combatant *foe = battle_get(g_battle.react_enemy);
            int gap = 12;
            if (foe != NULL) {
                atk = combatant_attack(foe, 0);
                if (atk != NULL && atk->hits == g_battle.react_hits) {
                    gap = atk->gap[g_battle.react_index - 1];
                }
            }
            if (gap < 6) { gap = 6; }
            if (gap > 30) { gap = 30; }
            g_battle.react_gap = gap;
        }
        return;
    }

    g_battle.react_timer--;
    if (g_battle.react_timer == 0) {
        g_battle.react_miss++;
        g_battle.react_damage += g_battle.react_power;
        g_battle.last_result = 3;
        g_battle.result_timer = 20;
        audio_play_sfx(SFX_MISS);
        g_battle.react_index++;
        if (g_battle.react_index >= g_battle.react_hits) {
            battle_finish_reaction();
        } else {
            g_battle.react_gap = 12;
        }
    }
}

void battle_system_update(void)
{
    Combatant *c;

    if (!g_battle.active) { return; }
    if (g_battle.message_timer > 0) { g_battle.message_timer--; }
    if (g_battle.result_timer > 0) { g_battle.result_timer--; }

    switch (g_battle.phase) {
        case BP_INTRO:
            if (g_battle.timer > 0) { g_battle.timer--; }
            if (g_battle.timer == 0) {
                battle_build_order();
                g_battle.phase = BP_TURN_START;
            }
            break;
        case BP_TURN_START:
            if (g_battle.order_count <= 0) { battle_build_order(); }
            if (g_battle.order_pos >= g_battle.order_count) {
                battle_next_turn();
                break;
            }
            g_battle.current = g_battle.order[g_battle.order_pos];
            c = battle_current();
            if (c == NULL || !combatant_is_alive(c)) {
                battle_next_turn();
                break;
            }
            if (c->side == CT_ENEMY) {
                battle_begin_enemy_attack();
            } else {
                combatant_clear_guard(c);
                g_battle.command = BCMD_ATTACK;
                g_battle.phase = BP_COMMAND;
            }
            break;
        case BP_COMMAND:
        case BP_TARGET:
        case BP_SKILL:
        case BP_PAINT:
            battle_handle_input();
            break;
        case BP_RESOLVE:
        case BP_ENEMY_RESOLVE:
        case BP_GRADIENT:
            if (g_battle.timer > 0) { g_battle.timer--; }
            if (g_battle.timer == 0) {
                if (!battle_check_end()) { battle_next_turn(); }
            }
            break;
        case BP_ENEMY_TELEGRAPH:
            if (g_battle.timer > 0) { g_battle.timer--; }
            if (g_battle.timer == 0) { g_battle.phase = BP_REACTION; }
            break;
        case BP_REACTION:
            battle_update_reaction();
            break;
        case BP_VICTORY:
        case BP_DEFEAT:
            battle_handle_input();
            break;
        default:
            g_battle.phase = BP_TURN_START;
            break;
    }
}