/* ============================================================================
 * battle_system.c — ядро боя: состояние, очередь, действия (часть 1 из 3).
 *
 * ЧТО ТУТ:
 *   Собирает партию и врагов, строит очередь ходов по скорости, исполняет
 *   команды игрока, применяет краску в конце раунда, начисляет награды.
 *   Всплывающие числа урона/лечения (battle_spawn_number/update/draw).
 *   Реакция и главный цикл — в battle_system_part3.c.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Файл кладётся в src/battle/. Обязательны также part2 и part3.
 * ==========================================================================*/

#include <pspctrl.h>
#include <stdio.h>
#include <string.h>
#include "battle_system.h"
#include "../game/game_state.h"
#include "../game/scene_manager.h"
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
    int e;
    if (index >= 0 && index < PARTY_SLOTS) {
        if (index < g_battle.party_count) { return &g_battle.party[index]; }
        return NULL;
    }
    if (index >= BATTLE_ENEMY_OFFSET &&
        index < BATTLE_ENEMY_OFFSET + ENEMY_SLOTS) {
        e = index - BATTLE_ENEMY_OFFSET;
        if (e < g_battle.enemy_count) { return &g_battle.enemy[e]; }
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

void battle_spawn_number(float x, float y, int value, unsigned int color)
{
    int i;
    for (i = 0; i < FLOATING_NUM_MAX; i++) {
        if (g_battle.numbers[i].life <= 0) {
            g_battle.numbers[i].x = x;
            g_battle.numbers[i].y = y;
            g_battle.numbers[i].value = value;
            g_battle.numbers[i].color = color;
            g_battle.numbers[i].life = 45;
            g_battle.numbers[i].vy = -0.9f;
            return;
        }
    }
}

void battle_update_numbers(void)
{
    int i;
    for (i = 0; i < FLOATING_NUM_MAX; i++) {
        if (g_battle.numbers[i].life > 0) {
            g_battle.numbers[i].y += g_battle.numbers[i].vy;
            g_battle.numbers[i].vy *= 0.96f;
            g_battle.numbers[i].life--;
        }
    }
}

void battle_draw_numbers(void)
{
    int i;
    char buf[16];
    unsigned int c;
    int alpha;
    for (i = 0; i < FLOATING_NUM_MAX; i++) {
        if (g_battle.numbers[i].life <= 0) { continue; }
        snprintf(buf, sizeof(buf), "%d", g_battle.numbers[i].value);
        alpha = g_battle.numbers[i].life < 12
                ? g_battle.numbers[i].life * 21
                : 255;
        if (alpha > 255) { alpha = 255; }
        c = (g_battle.numbers[i].color & 0xFFFFFF00u) | (unsigned int)alpha;
        renderer_text_shadow((int)g_battle.numbers[i].x - 12,
                             (int)g_battle.numbers[i].y, 2, c, buf);
    }
}

void battle_system_init(void)
{
    int i;
    if (g_registered) { return; }
    combatant_system_init();
    memset(&g_battle, 0, sizeof(g_battle));
    for (i = 0; i < FLOATING_NUM_MAX; i++) {
        g_battle.numbers[i].life = 0;
    }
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
    int id;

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
    g_battle.pending_skill = -1;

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
        if (is_boss) {
            if (encounter_id >= 0 && encounter_id < ENEMY_TEMPLATE_COUNT) {
                id = encounter_id;
            } else {
                id = ENEMY_DUELLIST;
            }
        } else if (i == 0 && encounter_id >= 0 &&
                   encounter_id < ENEMY_TEMPLATE_COUNT - 2) {
            id = encounter_id;
        } else {
            id = (int)(game_rand() % (unsigned int)(ENEMY_TEMPLATE_COUNT - 4));
        }
        combatant_make_enemy(&g_battle.enemy[i], id, level);
    }

    g_battle.exp_reward = 30 * count + (is_boss ? 220 : 0);
    g_battle.gold_reward = 24 * count + (is_boss ? 180 : 0);
    battle_message(is_boss ? "A GREAT FIGURE BLOCKS THE PATH"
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
    int ex;
    int ey;

    if (ochre > 0) {
        for (i = 0; i < g_battle.party_count; i++) {
            int healed = combatant_heal(&g_battle.party[i], ochre * 3);
            if (healed > 0) {
                battle_spawn_number(300.0f + (float)i * 56, 120.0f,
                                    healed, 0xFF40FF40u);
            }
        }
    }
    for (i = 0; i < g_battle.enemy_count; i++) {
        if (!combatant_is_alive(&g_battle.enemy[i])) { continue; }
        ex = 20 + i * 62;
        ey = 44 + (i % 2) * 12;
        if (indigo > 0) {
            combatant_add_rupture(&g_battle.enemy[i], indigo * 4);
            g_battle.enemy[i].mark = 2;
            battle_spawn_number((float)ex, (float)(ey - 12),
                                indigo * 4, 0xFF6080FFu);
        }
        if (verm > 0) {
            int dmg = verm * 3;
            g_battle.enemy[i].burn = 2;
            combatant_damage(&g_battle.enemy[i], dmg);
            battle_spawn_number((float)ex, (float)(ey - 12),
                                dmg, 0xFFFF6040u);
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

void battle_execute_attack(int target)
{
    Combatant *self = battle_current();
    Combatant *foe = battle_get(target);
    int damage;
    int ei;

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

    ei = target - BATTLE_ENEMY_OFFSET;
    battle_spawn_number(20.0f + (float)ei * 62.0f,
                        30.0f + (float)((ei % 2) * 12),
                        damage, 0xFFFF4040u);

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
    int ei;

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
            int healed = combatant_heal(&g_battle.party[i], sd->power);
            if (healed > 0) {
                battle_spawn_number(300.0f + (float)i * 56, 120.0f,
                                    healed, 0xFF40FF40u);
            }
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
        ei = (int)(foe - g_battle.enemy);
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
        battle_spawn_number(20.0f + (float)ei * 62.0f,
                            30.0f + (float)((ei % 2) * 12),
                            damage * hits, 0xFFFF8040u);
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
    int ei;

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

    ei = (int)(foe - g_battle.enemy);
    battle_spawn_number(20.0f + (float)ei * 62.0f,
                        20.0f + (float)((ei % 2) * 12),
                        damage, 0xFFFFD040u);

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
            battle_message("THERE IS NO ESCAPE");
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
